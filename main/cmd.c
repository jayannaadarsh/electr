#include "cmd.h"

#include "esp_log.h"
#include "motor.h"
#include "safety.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define TAG "cmd"

static int parse_int_field(const char *json, const char *key, int *out)
{
    char pattern[32];
    snprintf(pattern, sizeof(pattern), "\"%s\"", key);
    const char *pos = strstr(json, pattern);
    if (!pos) {
        return -1;
    }
    pos = strchr(pos, ':');
    if (!pos) {
        return -1;
    }
    pos++;
    while (*pos == ' ') {
        pos++;
    }
    *out = (int)strtol(pos, NULL, 10);
    return 0;
}

static void normalize_line(char *dst, size_t dst_len, const char *src, size_t src_len)
{
    size_t j = 0;
    for (size_t i = 0; i < src_len && j + 1 < dst_len; i++) {
        char c = src[i];
        if (c == '\r' || c == '\n' || c == ' ' || c == '\t') {
            continue;
        }
        dst[j++] = (char)toupper((unsigned char)c);
    }
    dst[j] = '\0';
}

static esp_err_t apply_command(motor_command_t *cmd)
{
    if (cmd->drive > 100) {
        cmd->drive = 100;
    } else if (cmd->drive < -100) {
        cmd->drive = -100;
    }
    if (cmd->steer > 1) {
        cmd->steer = 1;
    } else if (cmd->steer < -1) {
        cmd->steer = -1;
    }

    safety_apply_command(cmd);
    ESP_LOGI(TAG, "drive=%d steer=%d (duty=%u steer=%u)",
             cmd->drive, cmd->steer,
             motor_get_max_duty_pct(), motor_get_max_steer_pct());
    return ESP_OK;
}

static esp_err_t parse_json_command(const char *json, size_t len)
{
    char buf[128];
    if (len >= sizeof(buf)) {
        len = sizeof(buf) - 1;
    }
    memcpy(buf, json, len);
    buf[len] = '\0';

    motor_command_t cmd = {0, 0};
    int max_duty = -1;
    int max_steer = -1;

    parse_int_field(buf, "drive", (int *)&cmd.drive);
    parse_int_field(buf, "steer", (int *)&cmd.steer);
    if (parse_int_field(buf, "max_duty", &max_duty) == 0 && max_duty >= 0 && max_duty <= 100) {
        motor_set_max_duty_pct((uint8_t)max_duty);
    }
    if (parse_int_field(buf, "max_steer", &max_steer) == 0 && max_steer >= 0 && max_steer <= 100) {
        motor_set_max_steer_pct((uint8_t)max_steer);
    }

    return apply_command(&cmd);
}

static esp_err_t parse_simple_command(const char *line)
{
    if (line[0] == '\0') {
        return ESP_OK;
    }

    if (strcmp(line, "S") == 0 || strcmp(line, "STOP") == 0 || strcmp(line, "X") == 0) {
        motor_command_t cmd = {0, 0};
        return apply_command(&cmd);
    }

    if (strcmp(line, "K") == 0 || strcmp(line, ".") == 0) {
        safety_feed();
        return ESP_OK;
    }

    if (line[0] == 'D' && line[1] != '\0') {
        int v = atoi(line + 1);
        if (v >= 10 && v <= 100) {
            motor_set_max_duty_pct((uint8_t)v);
            safety_feed();
            ESP_LOGI(TAG, "drive power set to %d%%", v);
        }
        return ESP_OK;
    }

    if (line[0] == 'T' && line[1] != '\0') {
        int v = atoi(line + 1);
        if (v >= 10 && v <= 100) {
            motor_set_max_steer_pct((uint8_t)v);
            safety_feed();
            ESP_LOGI(TAG, "steer power set to %d%%", v);
        }
        return ESP_OK;
    }

    motor_command_t cmd = {0, 0};

    if (strcmp(line, "F") == 0) {
        cmd.drive = 100;
    } else if (strcmp(line, "B") == 0) {
        cmd.drive = -100;
    } else if (strcmp(line, "L") == 0) {
        cmd.steer = -1;
    } else if (strcmp(line, "R") == 0) {
        cmd.steer = 1;
    } else if (strcmp(line, "FL") == 0) {
        cmd.drive = 100;
        cmd.steer = -1;
    } else if (strcmp(line, "FR") == 0) {
        cmd.drive = 100;
        cmd.steer = 1;
    } else if (strcmp(line, "BL") == 0) {
        cmd.drive = -100;
        cmd.steer = -1;
    } else if (strcmp(line, "BR") == 0) {
        cmd.drive = -100;
        cmd.steer = 1;
    } else {
        ESP_LOGW(TAG, "unknown command: %s", line);
        return ESP_ERR_INVALID_ARG;
    }

    return apply_command(&cmd);
}

esp_err_t cmd_handle_json(const char *json, size_t len)
{
    if (!json || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    safety_set_cmd_source(CMD_SRC_WIFI);
    while (len > 0 && (json[len - 1] == '\n' || json[len - 1] == '\r' || json[len - 1] == ' ')) {
        len--;
    }
    if (len > 0 && json[0] == '{') {
        return parse_json_command(json, len);
    }

    char norm[32];
    normalize_line(norm, sizeof(norm), json, len);
    return parse_simple_command(norm);
}

esp_err_t cmd_handle_bt_line(const char *line, size_t len)
{
    if (!line || len == 0) {
        return ESP_ERR_INVALID_ARG;
    }

    safety_set_cmd_source(CMD_SRC_BT);

    while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r' || line[len - 1] == ' ')) {
        len--;
    }
    if (len > 0 && line[0] == '{') {
        return parse_json_command(line, len);
    }

    char norm[32];
    normalize_line(norm, sizeof(norm), line, len);
    return parse_simple_command(norm);
}
