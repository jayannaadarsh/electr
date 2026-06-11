#include "safety.h"

#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "motor.h"

#define TAG "safety"

static SemaphoreHandle_t s_lock;
static motor_command_t s_cmd = {0, 0};
static int64_t s_last_feed_us = 0;
static volatile bool s_estop = false;
static cmd_source_t s_cmd_source = CMD_SRC_WIFI;

static void IRAM_ATTR estop_isr(void *arg)
{
    (void)arg;
    s_estop = true;
}

esp_err_t safety_init(void)
{
    s_lock = xSemaphoreCreateMutex();
    if (!s_lock) {
        return ESP_ERR_NO_MEM;
    }

    gpio_config_t estop = {
        .pin_bit_mask = 1ULL << SAFETY_ESTOP_GPIO,
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_NEGEDGE,
    };
    ESP_ERROR_CHECK(gpio_config(&estop));
    ESP_ERROR_CHECK(gpio_install_isr_service(0));
    ESP_ERROR_CHECK(gpio_isr_handler_add(SAFETY_ESTOP_GPIO, estop_isr, NULL));

    s_last_feed_us = esp_timer_get_time();
    ESP_LOGI(TAG, "Safety init (WiFi idle %d ms, BT idle %d ms, E-stop GPIO %d)",
             SAFETY_IDLE_WIFI_MS, SAFETY_IDLE_BT_MS, SAFETY_ESTOP_GPIO);
    return ESP_OK;
}

void safety_feed(void)
{
    s_last_feed_us = esp_timer_get_time();
}

void safety_set_cmd_source(cmd_source_t src)
{
    s_cmd_source = src;
}

static int idle_timeout_ms(void)
{
    return (s_cmd_source == CMD_SRC_BT) ? SAFETY_IDLE_BT_MS : SAFETY_IDLE_WIFI_MS;
}

void safety_apply_command(const motor_command_t *cmd)
{
    if (!cmd) {
        return;
    }

    if (s_estop || gpio_get_level(SAFETY_ESTOP_GPIO) == 0) {
        motor_all_stop();
        return;
    }

    xSemaphoreTake(s_lock, portMAX_DELAY);
    s_cmd = *cmd;
    xSemaphoreGive(s_lock);
    safety_feed();
}

motor_command_t safety_get_command(void)
{
    motor_command_t cmd = {0, 0};
    xSemaphoreTake(s_lock, portMAX_DELAY);
    cmd = s_cmd;
    xSemaphoreGive(s_lock);
    return cmd;
}

bool safety_is_estop_pressed(void)
{
    return s_estop || gpio_get_level(SAFETY_ESTOP_GPIO) == 0;
}

static void safety_task(void *arg)
{
    (void)arg;

    while (true) {
        if (safety_is_estop_pressed()) {
            xSemaphoreTake(s_lock, portMAX_DELAY);
            s_cmd.drive = 0;
            s_cmd.steer = 0;
            xSemaphoreGive(s_lock);
            motor_all_stop();
            vTaskDelay(pdMS_TO_TICKS(100));
            continue;
        }

        int64_t idle_ms = (esp_timer_get_time() - s_last_feed_us) / 1000;
        if (idle_ms > idle_timeout_ms()) {
            xSemaphoreTake(s_lock, portMAX_DELAY);
            s_cmd.drive = 0;
            s_cmd.steer = 0;
            xSemaphoreGive(s_lock);
        }

        motor_command_t cmd = safety_get_command();
        motor_apply_command(&cmd);
        vTaskDelay(pdMS_TO_TICKS(15));
    }
}

void safety_start_task(void)
{
    xTaskCreate(safety_task, "safety", 3072, NULL, 6, NULL);
}
