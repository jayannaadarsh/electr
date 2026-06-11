#pragma once

#include "esp_err.h"
#include <stdint.h>

#define MOTOR_DEFAULT_MAX_DUTY_PCT       60
#define MOTOR_DEFAULT_MAX_STEER_PCT      100

typedef struct {
    int8_t drive;
    int8_t steer;
} motor_command_t;

esp_err_t motor_init(void);
void motor_apply_command(const motor_command_t *cmd);
void motor_all_stop(void);
void motor_set_max_duty_pct(uint8_t pct);
void motor_set_max_steer_pct(uint8_t pct);
uint8_t motor_get_max_duty_pct(void);
uint8_t motor_get_max_steer_pct(void);
void motor_get_debug(int8_t *target_drive, int8_t *current_drive);
void motor_start_task(void);
