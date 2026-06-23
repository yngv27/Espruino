/*
 * Xteink X4 (ESP32-C3) pin map — ED043WC1 / SSD1677, resistor-ladder buttons.
 * Pin map from crosspoint-reader/community-sdk.
 */
#pragma once

#include "jspininfo.h"

// Shared SPI bus (display + SD card)
#define XTEINK_SPI_SCLK  (JSH_PORTD_OFFSET + 8)
#define XTEINK_SPI_MOSI  (JSH_PORTD_OFFSET + 10)
#define XTEINK_SPI_MISO  (JSH_PORTD_OFFSET + 7)

// E-ink display (SSD1677, 800x480)
#define XTEINK_EPD_SCLK  XTEINK_SPI_SCLK
#define XTEINK_EPD_MOSI  XTEINK_SPI_MOSI
#define XTEINK_EPD_CS    (JSH_PORTD_OFFSET + 21)
#define XTEINK_EPD_DC    (JSH_PORTD_OFFSET + 4)
#define XTEINK_EPD_RST   (JSH_PORTD_OFFSET + 5)
#define XTEINK_EPD_BUSY  (JSH_PORTD_OFFSET + 6)

// microSD (shared SPI, CS on D12)
#define XTEINK_SD_CS     (JSH_PORTD_OFFSET + 12)

// Resistor-ladder buttons + power
#define XTEINK_BTN_ADC1       (JSH_PORTD_OFFSET + 1)
#define XTEINK_BTN_ADC2       (JSH_PORTD_OFFSET + 2)
#define XTEINK_PIN_BTN_POWER  (JSH_PORTD_OFFSET + 3)

#define XTEINK_EPD_WIDTH        800
#define XTEINK_EPD_HEIGHT       480
#define XTEINK_EPD_WIDTH_BYTES  100
#define XTEINK_EPD_BUFFER_SIZE  48000

#define XTEINK_BAT_ADC  (JSH_PORTD_OFFSET + 0)
