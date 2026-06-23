/*
 * LiPo battery monitor for Xteink X4 (GPIO0 via 2:1 voltage divider).
 * Ported from crosspoint-reader/community-sdk BatteryMonitor library.
 */
#include "jswrap_xteink.h"
#include "jshardware.h"
#include "jshardwareAnalog.h"
#include "esp_adc_cal.h"
#include <math.h>

#define XTEINK_BAT_DIVIDER 2.0f
#define XTEINK_BAT_SAMPLES 8

static bool bat_adc_inited;

static void battery_adc_init(void) {
  if (bat_adc_inited) return;
  jshPinSetState(XTEINK_BAT_ADC, JSHPINSTATE_ADC_IN);
  rangeADC(XTEINK_BAT_ADC, 3600);
  bat_adc_inited = true;
}

static uint16_t battery_read_millivolts(void) {
  battery_adc_init();

  int rawSum = 0;
  int rawCount = 0;
  for (int i = 0; i < XTEINK_BAT_SAMPLES; i++) {
    int raw = readADC(XTEINK_BAT_ADC);
    if (raw >= 0) {
      rawSum += raw;
      rawCount++;
    }
  }
  if (rawCount == 0) return 0;

  int raw = rawSum / rawCount;

  esp_adc_cal_characteristics_t adc_chars;
  esp_adc_cal_characterize(ADC_UNIT_1, ADC_ATTEN_DB_11, ADC_WIDTH_BIT_12, 1100, &adc_chars);
  uint32_t mv = esp_adc_cal_raw_to_voltage(raw, &adc_chars);
  return (uint16_t)(mv * XTEINK_BAT_DIVIDER);
}

static int battery_percentage_from_millivolts(uint16_t millivolts) {
  double volts = millivolts / 1000.0;
  double y = -144.9390 * volts * volts * volts +
             1655.8629 * volts * volts -
             6158.8520 * volts +
             7501.3202;
  if (y < 0) y = 0;
  if (y > 100) y = 100;
  return (int)round(y);
}

JsVarInt jswrap_xteink_getBattery(void) {
  return battery_percentage_from_millivolts(battery_read_millivolts());
}
