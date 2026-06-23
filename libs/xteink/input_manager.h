#pragma once

#include <stdint.h>
#include <stdbool.h>
#include "jswrap_xteink.h"

void input_manager_init(void);
void input_manager_update(void);
uint8_t input_manager_get_state(void);
bool input_manager_is_pressed(uint8_t buttonIndex);
bool input_manager_was_pressed(uint8_t buttonIndex);
bool input_manager_was_released(uint8_t buttonIndex);
bool input_manager_was_any_pressed(void);
bool input_manager_was_any_released(void);
unsigned long input_manager_get_held_time(void);
unsigned long input_manager_get_power_held_time(void);
const char *input_manager_get_button_name(uint8_t buttonIndex);
