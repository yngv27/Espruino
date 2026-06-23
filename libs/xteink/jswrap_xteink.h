/*
 * Xteink e-ink reader family (X4, X3, …) — shared JS/C API.
 */
#pragma once

#include "jsutils.h"
#include "jsvar.h"

#if defined(XTEINK_X4)
#include "pins_x4.h"
#elif defined(XTEINK_X3)
#error "XTEINK_X3 pin map not yet implemented — add libs/xteink/pins_x3.h"
#else
#error "Xteink build requires XTEINK_X4 or XTEINK_X3"
#endif

// Button indices (same on X3/X4 community-sdk InputManager)
#define XTEINK_BTN_BACK    0
#define XTEINK_BTN_CONFIRM 1
#define XTEINK_BTN_LEFT    2
#define XTEINK_BTN_RIGHT   3
#define XTEINK_BTN_UP      4
#define XTEINK_BTN_DOWN    5
#define XTEINK_BTN_POWER   6

void jswrap_xteink_init(void);
bool jswrap_xteink_idle(void);
JsVarInt jswrap_xteink_getBattery(void);
void jswrap_xteink_sleepDisplay(void);
void jswrap_xteink_wakeDisplay(void);
bool jswrap_xteink_refreshWindow(int x, int y, int w, int h);
JsVar *jswrap_xteink_getModel(void);

void jswrap_xteink_update(void);
int jswrap_xteink_getButtonState(void);
bool jswrap_xteink_isPressed(int buttonIndex);
bool jswrap_xteink_wasPressed(int buttonIndex);
bool jswrap_xteink_wasReleased(int buttonIndex);
bool jswrap_xteink_wasAnyPressed(void);
bool jswrap_xteink_wasAnyReleased(void);
int jswrap_xteink_getHeldTime(void);
int jswrap_xteink_getPowerHeldTime(void);
