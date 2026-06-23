#pragma once

#include "jswrap_xteink.h"
#include <stdint.h>

typedef enum {
  EPD_REFRESH_FAST = 0,
  EPD_REFRESH_HALF = 1,
  EPD_REFRESH_FULL = 2
} EpdRefreshMode;

void epd_set_draw_buffer(uint8_t *buffer);
void epd_init(void);
void epd_clear(uint8_t color);
uint8_t *epd_get_buffer(void);
void epd_refresh(EpdRefreshMode mode);
bool epd_refresh_window(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void epd_sleep(void);
void epd_wake(void);
bool epd_is_asleep(void);
