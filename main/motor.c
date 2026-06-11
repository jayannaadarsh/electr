#include "motor.h"

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define TAG "motor"

#define PIN_PWMA   GPIO_NUM_25
#define PIN_AIN1   GPIO_NUM_26
#define PIN_AIN2   GPIO_NUM_27
#define PIN_PWMB   GPIO_NUM_14
#define PIN_BIN1   GPIO_NUM_12
#define PIN_BIN2   GPIO_NUM_13

#define LEDC_TIMER          LEDC_TIMER_0
#define LEDC_MODE           LEDC_LOW_SPEED_MODE
#define LEDC_DRIVE_CH       LEDC_CHANNEL_0
#define LEDC_STEER_CH       LEDC_CHANNEL_1
#define LEDC_DUTY_RES       LEDC_TIMER_10_BIT
#define LEDC_MAX_DUTY       ((1 << 10) - 1)
#define LEDC_FREQ_HZ        20000

#define MOTOR_TASK_HZ       50

static uint8_t s_max_duty_pct = MOTOR_DEFAULT_MAX_DUTY_PCT;
static uint8_t s_max_steer_pct = MOTOR_DEFAULT_MAX_STEER_PCT;
static int8_t s_drive = 0;
static int8_t s_steer = 0;

static uint32_t pct_to_duty(uint8_t pct)
{
    return (LEDC_MAX_DUTY * pct) / 100;
}

static void set_drive_outputs(int8_t drive_pct)
{
    uint8_t magnitude = (uint8_t)(drive_pct < 0 ? -drive_pct : drive_pct);
    uint32_t duty = pct_to_duty(magnitude);

    if (drive_pct > 0) {
        gpio_set_level(PIN_AIN1, 1);
        gpio_set_level(PIN_AIN2, 0);
        ledc_set_duty(LEDC_MODE, LEDC_DRIVE_CH, duty);
    } else if (drive_pct < 0) {
        gpio_set_level(PIN_AIN1, 0);
        gpio_set_level(PIN_AIN2, 1);
        ledc_set_duty(LEDC_MODE, LEDC_DRIVE_CH, duty);
    } else {
        gpio_set_level(PIN_AIN1, 0);
        gpio_set_level(PIN_AIN2, 0);
        ledc_set_duty(LEDC_MODE, LEDC_DRIVE_CH, 0);
    }
    ledc_update_duty(LEDC_MODE, LEDC_DRIVE_CH);
}

static void set_steer_outputs(int8_t steer)
{
    if (steer < 0) {
        gpio_set_level(PIN_BIN1, 1);
        gpio_set_level(PIN_BIN2, 0);
        ledc_set_duty(LEDC_MODE, LEDC_STEER_CH, pct_to_duty(s_max_steer_pct));
    } else if (steer > 0) {
        gpio_set_level(PIN_BIN1, 0);
        gpio_set_level(PIN_BIN2, 1);
        ledc_set_duty(LEDC_MODE, LEDC_STEER_CH, pct_to_duty(s_max_steer_pct));
    } else {
        gpio_set_level(PIN_BIN1, 0);
        gpio_set_level(PIN_BIN2, 0);
        ledc_set_duty(LEDC_MODE, LEDC_STEER_CH, 0);
    }
    ledc_update_duty(LEDC_MODE, LEDC_STEER_CH);
}

static void motor_task(void *arg)
{
    (void)arg;
    const TickType_t delay = pdMS_TO_TICKS(1000 / MOTOR_TASK_HZ);

    while (true) {
        set_drive_outputs(s_drive);
        set_steer_outputs(s_steer);
        vTaskDelay(delay);
    }
}

esp_err_t motor_init(void)
{
    gpio_config_t io = {
        .pin_bit_mask = (1ULL << PIN_AIN1) | (1ULL << PIN_AIN2) |
                        (1ULL << PIN_BIN1) | (1ULL << PIN_BIN2),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&io));

    ledc_timer_config_t timer = {
        .speed_mode = LEDC_MODE,
        .duty_resolution = LEDC_DUTY_RES,
        .timer_num = LEDC_TIMER,
        .freq_hz = LEDC_FREQ_HZ,
        .clk_cfg = LEDC_AUTO_CLK,
    };
    ESP_ERROR_CHECK(ledc_timer_config(&timer));

    ledc_channel_config_t ch_drive = {
        .gpio_num = PIN_PWMA,
        .speed_mode = LEDC_MODE,
        .channel = LEDC_DRIVE_CH,
        .timer_sel = LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch_drive));

    ledc_channel_config_t ch_steer = {
        .gpio_num = PIN_PWMB,
        .speed_mode = LEDC_MODE,
        .channel = LEDC_STEER_CH,
        .timer_sel = LEDC_TIMER,
        .duty = 0,
        .hpoint = 0,
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ch_steer));

    motor_all_stop();
    ESP_LOGI(TAG, "Motor ready (drive %u%%, steer %u%%)", s_max_duty_pct, s_max_steer_pct);
    return ESP_OK;
}

void motor_apply_command(const motor_command_t *cmd)
{
    if (!cmd) {
        return;
    }

    int8_t drive = cmd->drive;
    if (drive > 100) {
        drive = 100;
    } else if (drive < -100) {
        drive = -100;
    }

    int8_t steer = cmd->steer;
    if (steer > 1) {
        steer = 1;
    } else if (steer < -1) {
        steer = -1;
    }

    s_drive = (int8_t)((drive * (int)s_max_duty_pct) / 100);
    s_steer = steer;
}

void motor_all_stop(void)
{
    s_drive = 0;
    s_steer = 0;
    set_drive_outputs(0);
    set_steer_outputs(0);
}

void motor_set_max_duty_pct(uint8_t pct)
{
    if (pct > 100) {
        pct = 100;
    }
    s_max_duty_pct = pct;
}

void motor_set_max_steer_pct(uint8_t pct)
{
    if (pct > 100) {
        pct = 100;
    }
    s_max_steer_pct = pct;
}

uint8_t motor_get_max_duty_pct(void)
{
    return s_max_duty_pct;
}

uint8_t motor_get_max_steer_pct(void)
{
    return s_max_steer_pct;
}

void motor_get_debug(int8_t *target_drive, int8_t *current_drive)
{
    if (target_drive) {
        *target_drive = s_drive;
    }
    if (current_drive) {
        *current_drive = s_drive;
    }
}

void motor_start_task(void)
{
    xTaskCreate(motor_task, "motor", 3072, NULL, 5, NULL);
}
