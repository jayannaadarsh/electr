#pragma once

#include "esp_err.h"

typedef enum {
    CMD_SRC_WIFI = 0,
    CMD_SRC_BT,
} cmd_source_t;

esp_err_t cmd_handle_json(const char *json, size_t len);
esp_err_t cmd_handle_bt_line(const char *line, size_t len);
