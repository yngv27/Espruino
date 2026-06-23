/*
 * Resistor-ladder button input for Xteink X4-style hardware.
 * Ported from crosspoint-reader/community-sdk InputManager library.
 */
#include "jswrap_xteink.h"
#include "jshardware.h"
#include <limits.h>

#define ADC_NO_BUTTON 3900
#define DEBOUNCE_DELAY 5

static const int adc_ranges_1[] = {ADC_NO_BUTTON, 3100, 2090, 750, INT32_MIN};
static const int adc_ranges_2[] = {ADC_NO_BUTTON, 1120, INT32_MIN};
static const char *button_names[] = {"Back", "Confirm", "Left", "Right", "Up", "Down", "Power"};

static uint8_t current_state;
static uint8_t last_state;
static uint8_t pressed_events;
static uint8_t released_events;
static unsigned long last_debounce_time;
static unsigned long button_press_start;
static unsigned long button_press_finish;
static unsigned long power_press_start;
static unsigned long power_press_finish;

static uint32_t input_millis(void) {
  return (uint32_t)jshGetMillisecondsFromTime(jshGetSystemTime());
}

static int read_adc_raw(Pin pin) {
  return jshPinAnalogFast(pin) >> 4;
}

static int button_from_adc(int adcValue, const int ranges[], int numButtons) {
  for (int i = 0; i < numButtons; i++) {
    if (ranges[i + 1] < adcValue && adcValue <= ranges[i]) {
      return i;
    }
  }
  return -1;
}

void input_manager_init(void) {
  current_state = 0;
  last_state = 0;
  pressed_events = 0;
  released_events = 0;
  last_debounce_time = 0;
  button_press_start = 0;
  button_press_finish = 0;
  power_press_start = 0;
  power_press_finish = 0;

  jshPinSetState(XTEINK_BTN_ADC1, JSHPINSTATE_ADC_IN);
  jshPinSetState(XTEINK_BTN_ADC2, JSHPINSTATE_ADC_IN);
  jshPinSetState(XTEINK_PIN_BTN_POWER, JSHPINSTATE_GPIO_IN_PULLUP);
}

uint8_t input_manager_get_state(void) {
  uint8_t state = 0;

  int button1 = button_from_adc(read_adc_raw(XTEINK_BTN_ADC1), adc_ranges_1, 4);
  if (button1 >= 0) state |= (1 << button1);

  int button2 = button_from_adc(read_adc_raw(XTEINK_BTN_ADC2), adc_ranges_2, 2);
  if (button2 >= 0) state |= (1 << (button2 + 4));

  if (!jshPinGetValue(XTEINK_PIN_BTN_POWER)) {
    state |= (1 << XTEINK_BTN_POWER);
  }

  return state;
}

void input_manager_update(void) {
  unsigned long now = input_millis();
  uint8_t state = input_manager_get_state();

  pressed_events = 0;
  released_events = 0;

  if (state != last_state) {
    last_debounce_time = now;
    last_state = state;
  }

  if ((now - last_debounce_time) > DEBOUNCE_DELAY) {
    if (state != current_state) {
      pressed_events = state & ~current_state;
      released_events = current_state & ~state;

      if (pressed_events > 0 && current_state == 0) {
        button_press_start = now;
      }
      if (released_events > 0 && state == 0) {
        button_press_finish = now;
      }
      if (pressed_events & (1 << XTEINK_BTN_POWER)) {
        power_press_start = now;
      }
      if (released_events & (1 << XTEINK_BTN_POWER)) {
        power_press_finish = now;
      }

      current_state = state;
    }
  }
}

bool input_manager_is_pressed(uint8_t buttonIndex) {
  return (current_state & (1 << buttonIndex)) != 0;
}

bool input_manager_was_pressed(uint8_t buttonIndex) {
  return (pressed_events & (1 << buttonIndex)) != 0;
}

bool input_manager_was_released(uint8_t buttonIndex) {
  return (released_events & (1 << buttonIndex)) != 0;
}

bool input_manager_was_any_pressed(void) {
  return pressed_events > 0;
}

bool input_manager_was_any_released(void) {
  return released_events > 0;
}

unsigned long input_manager_get_held_time(void) {
  if (current_state > 0) {
    return input_millis() - button_press_start;
  }
  return button_press_finish - button_press_start;
}

unsigned long input_manager_get_power_held_time(void) {
  if (input_manager_is_pressed(XTEINK_BTN_POWER)) {
    return input_millis() - power_press_start;
  }
  return power_press_finish - power_press_start;
}

const char *input_manager_get_button_name(uint8_t buttonIndex) {
  if (buttonIndex <= XTEINK_BTN_POWER) {
    return button_names[buttonIndex];
  }
  return "Unknown";
}
