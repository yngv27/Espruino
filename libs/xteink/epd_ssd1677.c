/*
 * SSD1677 driver for ED043WC1 / GDEQ0426T82 (800x480) e-ink panel.
 * Ported from crosspoint-reader/community-sdk EInkDisplay library (X4 path).
 */
#include "epd_ssd1677.h"
#include "xteink_spi.h"
#include "jshardware.h"
#include "jshardwareSpi.h"
#include <string.h>
#include <stdlib.h>

#define CMD_SOFT_RESET              0x12
#define CMD_BOOSTER_SOFT_START      0x0C
#define CMD_DRIVER_OUTPUT_CONTROL   0x01
#define CMD_BORDER_WAVEFORM         0x3C
#define CMD_TEMP_SENSOR_CONTROL     0x18
#define CMD_DATA_ENTRY_MODE         0x11
#define CMD_SET_RAM_X_RANGE         0x44
#define CMD_SET_RAM_Y_RANGE         0x45
#define CMD_SET_RAM_X_COUNTER       0x4E
#define CMD_SET_RAM_Y_COUNTER       0x4F
#define CMD_WRITE_RAM_BW            0x24
#define CMD_WRITE_RAM_RED           0x26
#define CMD_AUTO_WRITE_BW_RAM       0x46
#define CMD_AUTO_WRITE_RED_RAM      0x47
#define CMD_DISPLAY_UPDATE_CTRL1    0x21
#define CMD_DISPLAY_UPDATE_CTRL2    0x22
#define CMD_MASTER_ACTIVATION       0x20
#define CMD_WRITE_TEMP              0x1A
#define CMD_DEEP_SLEEP              0x10
#define CTRL1_NORMAL                0x00
#define CTRL1_BYPASS_RED            0x40

static bool epd_screen_on;
static bool epd_deep_sleep;
static uint8_t epd_framebuffer[XTEINK_EPD_BUFFER_SIZE];
static uint8_t *epd_draw_buffer = epd_framebuffer;

static uint32_t epd_millis(void) {
  return (uint32_t)jshGetMillisecondsFromTime(jshGetSystemTime());
}

static void epd_delay_ms(uint32_t ms) {
  JsSysTime t = jshGetSystemTime();
  JsSysTime until = t + (JsSysTime)ms * 1000;
  while (jshGetSystemTime() < until) {
    jshBusyIdle();
  }
}

static void epd_gpio_write(Pin pin, bool value) {
  jshPinSetValue(pin, value);
}

static bool epd_gpio_read(Pin pin) {
  return jshPinGetValue(pin);
}

static void epd_spi_transfer(const uint8_t *data, size_t len) {
  if (!len) return;
  jshPinSetValue(XTEINK_SD_CS, 1);
  jshSPISendMany(xteink_spi_device(), (unsigned char *)data, NULL, len, NULL);
}

static void epd_send_command(uint8_t command) {
  jshPinSetValue(XTEINK_EPD_DC, 0);
  jshPinSetValue(XTEINK_EPD_CS, 0);
  epd_spi_transfer(&command, 1);
  jshPinSetValue(XTEINK_EPD_CS, 1);
}

static void epd_send_data(uint8_t data) {
  jshPinSetValue(XTEINK_EPD_DC, 1);
  jshPinSetValue(XTEINK_EPD_CS, 0);
  epd_spi_transfer(&data, 1);
  jshPinSetValue(XTEINK_EPD_CS, 1);
}

static void epd_send_data_buf(const uint8_t *data, uint32_t len) {
  jshPinSetValue(XTEINK_EPD_DC, 1);
  jshPinSetValue(XTEINK_EPD_CS, 0);
  while (len > 0) {
    size_t chunk = len > 4092 ? 4092 : len;
    epd_spi_transfer(data, chunk);
    data += chunk;
    len -= chunk;
  }
  jshPinSetValue(XTEINK_EPD_CS, 1);
}

static void epd_wait_busy(void) {
  uint32_t start = epd_millis();
  while (epd_gpio_read(XTEINK_EPD_BUSY)) {
    jshBusyIdle();
    epd_delay_ms(1);
    if (epd_millis() - start > 30000) break;
  }
}

static void epd_reset(void) {
  epd_gpio_write(XTEINK_EPD_RST, true);
  epd_delay_ms(20);
  epd_gpio_write(XTEINK_EPD_RST, false);
  epd_delay_ms(2);
  epd_gpio_write(XTEINK_EPD_RST, true);
  epd_delay_ms(20);
}

static void epd_set_ram_area(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  y = XTEINK_EPD_HEIGHT - y - h;

  epd_send_command(CMD_DATA_ENTRY_MODE);
  epd_send_data(0x01);

  epd_send_command(CMD_SET_RAM_X_RANGE);
  epd_send_data(x % 256);
  epd_send_data(x / 256);
  epd_send_data((x + w - 1) % 256);
  epd_send_data((x + w - 1) / 256);

  epd_send_command(CMD_SET_RAM_Y_RANGE);
  epd_send_data((y + h - 1) % 256);
  epd_send_data((y + h - 1) / 256);
  epd_send_data(y % 256);
  epd_send_data(y / 256);

  epd_send_command(CMD_SET_RAM_X_COUNTER);
  epd_send_data(x % 256);
  epd_send_data(x / 256);

  epd_send_command(CMD_SET_RAM_Y_COUNTER);
  epd_send_data((y + h - 1) % 256);
  epd_send_data((y + h - 1) / 256);
}

static void epd_write_ram_buffer(uint8_t ramCmd, const uint8_t *data, uint32_t size) {
  epd_send_command(ramCmd);
  epd_send_data_buf(data, size);
}

static void epd_init_controller(void) {
  epd_send_command(CMD_SOFT_RESET);
  epd_wait_busy();

  epd_send_command(CMD_TEMP_SENSOR_CONTROL);
  epd_send_data(0x80);

  epd_send_command(CMD_BOOSTER_SOFT_START);
  epd_send_data(0xAE);
  epd_send_data(0xC7);
  epd_send_data(0xC3);
  epd_send_data(0xC0);
  epd_send_data(0x40);

  epd_send_command(CMD_DRIVER_OUTPUT_CONTROL);
  epd_send_data((XTEINK_EPD_HEIGHT - 1) % 256);
  epd_send_data((XTEINK_EPD_HEIGHT - 1) / 256);
  epd_send_data(0x02);

  epd_send_command(CMD_BORDER_WAVEFORM);
  epd_send_data(0x01);

  epd_set_ram_area(0, 0, XTEINK_EPD_WIDTH, XTEINK_EPD_HEIGHT);

  epd_send_command(CMD_AUTO_WRITE_BW_RAM);
  epd_send_data(0xF7);
  epd_wait_busy();

  epd_send_command(CMD_AUTO_WRITE_RED_RAM);
  epd_send_data(0xF7);
  epd_wait_busy();
}

static void epd_do_refresh(EpdRefreshMode mode, bool turnOffScreen) {
  if (!epd_screen_on && !turnOffScreen) {
    mode = EPD_REFRESH_HALF;
  }

  epd_send_command(CMD_DISPLAY_UPDATE_CTRL1);
  epd_send_data((mode == EPD_REFRESH_FAST) ? CTRL1_NORMAL : CTRL1_BYPASS_RED);

  uint8_t displayMode = 0x00;
  if (!epd_screen_on) {
    epd_screen_on = true;
    displayMode |= 0xC0;
  }
  if (turnOffScreen) {
    epd_screen_on = false;
    displayMode |= 0x03;
  }

  if (mode == EPD_REFRESH_FULL) {
    displayMode |= 0x34;
  } else if (mode == EPD_REFRESH_HALF) {
    epd_send_command(CMD_WRITE_TEMP);
    epd_send_data(0x5A);
    displayMode |= 0xD4;
  } else {
    displayMode |= 0x1C;
  }

  epd_send_command(CMD_DISPLAY_UPDATE_CTRL2);
  epd_send_data(displayMode);
  epd_send_command(CMD_MASTER_ACTIVATION);
  epd_wait_busy();
}

void epd_set_draw_buffer(uint8_t *buffer) {
  epd_draw_buffer = buffer ? buffer : epd_framebuffer;
}

void epd_init(void) {
  epd_screen_on = false;
  epd_deep_sleep = false;
  memset(epd_draw_buffer, 0xFF, XTEINK_EPD_BUFFER_SIZE);

  jshPinOutput(XTEINK_EPD_DC, 1);
  jshPinOutput(XTEINK_EPD_RST, 1);
  jshPinSetState(XTEINK_EPD_BUSY, JSHPINSTATE_GPIO_IN);
  jshPinSetValue(XTEINK_EPD_CS, 1);

  xteink_spi_init();
  epd_reset();
  epd_init_controller();
}

void epd_clear(uint8_t color) {
  memset(epd_draw_buffer, color, XTEINK_EPD_BUFFER_SIZE);
}

uint8_t *epd_get_buffer(void) {
  return epd_draw_buffer;
}

void epd_wake(void) {
  if (!epd_deep_sleep) return;

  jshPinSetValue(XTEINK_SD_CS, 1);
  xteink_spi_init();
  epd_reset();
  epd_init_controller();
  epd_deep_sleep = false;
  epd_screen_on = false;
}

bool epd_is_asleep(void) {
  return epd_deep_sleep;
}

void epd_refresh(EpdRefreshMode mode) {
  if (epd_deep_sleep) {
    epd_wake();
  }

  jshPinSetValue(XTEINK_SD_CS, 1);
  epd_set_ram_area(0, 0, XTEINK_EPD_WIDTH, XTEINK_EPD_HEIGHT);

  if (mode != EPD_REFRESH_FAST) {
    epd_write_ram_buffer(CMD_WRITE_RAM_BW, epd_draw_buffer, XTEINK_EPD_BUFFER_SIZE);
    epd_write_ram_buffer(CMD_WRITE_RAM_RED, epd_draw_buffer, XTEINK_EPD_BUFFER_SIZE);
  } else {
    epd_write_ram_buffer(CMD_WRITE_RAM_BW, epd_draw_buffer, XTEINK_EPD_BUFFER_SIZE);
  }

  epd_do_refresh(mode, false);

  epd_set_ram_area(0, 0, XTEINK_EPD_WIDTH, XTEINK_EPD_HEIGHT);
  epd_write_ram_buffer(CMD_WRITE_RAM_RED, epd_draw_buffer, XTEINK_EPD_BUFFER_SIZE);
}

static void epd_extract_window(const uint8_t *framebuffer, uint16_t x, uint16_t y,
    uint16_t w, uint16_t h, uint8_t *dest) {
  const uint16_t windowWidthBytes = w / 8;
  for (uint16_t row = 0; row < h; row++) {
    uint32_t srcOffset = (uint32_t)(y + row) * XTEINK_EPD_WIDTH_BYTES + (x / 8);
    uint32_t dstOffset = (uint32_t)row * windowWidthBytes;
    memcpy(&dest[dstOffset], &framebuffer[srcOffset], windowWidthBytes);
  }
}

bool epd_refresh_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h) {
  if (w == 0 || h == 0) return false;
  if (x % 8 != 0 || w % 8 != 0) return false;
  if ((uint32_t)x + w > XTEINK_EPD_WIDTH || (uint32_t)y + h > XTEINK_EPD_HEIGHT) {
    return false;
  }

  if (epd_deep_sleep) {
    epd_wake();
  }

  const uint16_t windowWidthBytes = w / 8;
  const uint32_t windowBufferSize = (uint32_t)windowWidthBytes * h;
  uint8_t *windowBuffer = (uint8_t *)malloc(windowBufferSize);
  if (!windowBuffer) return false;

  epd_extract_window(epd_draw_buffer, x, y, w, h, windowBuffer);

  jshPinSetValue(XTEINK_SD_CS, 1);
  epd_set_ram_area(x, y, w, h);
  epd_write_ram_buffer(CMD_WRITE_RAM_BW, windowBuffer, windowBufferSize);
  epd_do_refresh(EPD_REFRESH_FAST, false);

  // Single-buffer mode: sync RED RAM in this window for the next differential update
  epd_set_ram_area(x, y, w, h);
  epd_write_ram_buffer(CMD_WRITE_RAM_RED, windowBuffer, windowBufferSize);

  free(windowBuffer);
  return true;
}

void epd_sleep(void) {
  if (epd_deep_sleep) return;

  if (epd_screen_on) {
    epd_send_command(CMD_DISPLAY_UPDATE_CTRL1);
    epd_send_data(CTRL1_BYPASS_RED);
    epd_send_command(CMD_DISPLAY_UPDATE_CTRL2);
    epd_send_data(0x03);
    epd_send_command(CMD_MASTER_ACTIVATION);
    epd_wait_busy();
    epd_screen_on = false;
  }

  epd_send_command(CMD_DEEP_SLEEP);
  epd_send_data(0x01);
  epd_deep_sleep = true;
}
