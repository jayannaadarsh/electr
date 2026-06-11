#pragma once

#include "esp_err.h"
#include "motor.h"
#include "cmd.h"

#define SAFETY_IDLE_WIFI_MS     5000
#define SAFETY_IDLE_BT_MS       8000
#define SAFETY_ESTOP_GPIO       4

esp_err_t safety_init(void);
void safety_feed(void);
void safety_set_cmd_source(cmd_source_t src);
void safety_apply_command(const motor_command_t *cmd);
motor_command_t safety_get_command(void);
bool safety_is_estop_pressed(void);
void safety_start_task(void);
