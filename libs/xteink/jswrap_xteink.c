/*
 * JavaScript bindings for Xteink e-ink readers (X4, X3, …).
 */
#include "jswrap_xteink.h"
#include "epd_ssd1677.h"
#include "input_manager.h"
#include "xteink_spi.h"
#include "jshardware.h"
#include "jsparse.h"
#include "jsinteractive.h"
#include "jsnative.h"
#include "jswrap_graphics.h"
#include "graphics.h"
#include "lcd_arraybuffer.h"
#include <string.h>
#include <stdint.h>

static JsVar *xteink_graphics;

static void xteink_gfx_flip(JsVar *parent, int mode) {
  NOT_USED(parent);
  epd_set_draw_buffer(epd_get_buffer());
  if (mode < 0 || mode > 2) mode = 0;
  epd_refresh((EpdRefreshMode)mode);
}

static bool xteink_gfx_rect_to_device(int gx, int gy, int gw, int gh,
    uint16_t *dx, uint16_t *dy, uint16_t *dw, uint16_t *dh) {
  if (gw <= 0 || gh <= 0) return false;

  JsVar *g = jsvObjectGetChildIfExists(execInfo.root, "g");
  if (!g) return false;
  JsGraphics gfx;
  if (!graphicsGetFromVar(&gfx, g)) {
    jsvUnLock(g);
    return false;
  }
  jsvUnLock(g);

  int x1 = gx;
  int y1 = gy;
  int x2 = gx + gw - 1;
  int y2 = gy + gh - 1;
  graphicsToDeviceCoordinates(&gfx, &x1, &y1);
  graphicsToDeviceCoordinates(&gfx, &x2, &y2);

  int minX = x1 < x2 ? x1 : x2;
  int maxX = x1 > x2 ? x1 : x2;
  int minY = y1 < y2 ? y1 : y2;
  int maxY = y1 > y2 ? y1 : y2;

  if (minX < 0) minX = 0;
  if (minY < 0) minY = 0;
  if (maxX >= (int)XTEINK_EPD_WIDTH) maxX = (int)XTEINK_EPD_WIDTH - 1;
  if (maxY >= (int)XTEINK_EPD_HEIGHT) maxY = (int)XTEINK_EPD_HEIGHT - 1;
  if (minX > maxX || minY > maxY) return false;

  int byteMinX = minX & ~7;
  int byteMaxX = ((maxX + 8) / 8) * 8;
  if (byteMaxX > (int)XTEINK_EPD_WIDTH) byteMaxX = (int)XTEINK_EPD_WIDTH;

  *dx = (uint16_t)byteMinX;
  *dy = (uint16_t)minY;
  *dw = (uint16_t)(byteMaxX - byteMinX);
  *dh = (uint16_t)(maxY - minY + 1);
  return true;
}

static void xteink_set_model_property(void) {
  JsVar *Xteink = jsvObjectGetChildIfExists(execInfo.root, "Xteink");
  if (!Xteink) return;
#if defined(XTEINK_X3)
  jsvObjectSetChildAndUnLock(Xteink, "MODEL", jsvNewFromString("X3"));
#else
  jsvObjectSetChildAndUnLock(Xteink, "MODEL", jsvNewFromString("X4"));
#endif
  jsvUnLock(Xteink);
}

/* DO_NOT_INCLUDE_IN_DOCS - this is a special token for common.py */

/*JSON{
  "type" : "init",
  "ifdef" : "XTEINK",
  "generate" : "jswrap_xteink_init"
}*/
void jswrap_xteink_init(void) {
  JsVar *graphics = jspNewObject(0, "Graphics");
  if (!graphics) return;

  JsGraphics gfx;
  graphicsStructInit(&gfx, XTEINK_EPD_WIDTH, XTEINK_EPD_HEIGHT, 1);
  gfx.data.type = JSGRAPHICSTYPE_ARRAYBUFFER;
  gfx.data.flags = JSGRAPHICSFLAGS_ARRAYBUFFER_MSB;
  // Panel is mounted portrait (480x800 viewing); rotation 3 maps logical coords correctly
  gfx.data.flags |= JSGRAPHICSFLAGS_SWAP_XY | JSGRAPHICSFLAGS_INVERT_Y;
  gfx.graphicsVar = graphics;
  // Use the driver's static framebuffer - a 48KB ArrayBuffer would exhaust the JsVar heap
  lcdSetCallbacks_ArrayBuffer_ptr(&gfx, epd_get_buffer());
  graphicsSetVarInitial(&gfx);

  JsVar *fn = jsvNewNativeFunction((void (*)(void))xteink_gfx_flip, JSWAT_VOID | JSWAT_THIS_ARG | (JSWAT_INT32 << (JSWAT_BITS * 1)));
  if (!fn) {
    jsvUnLock(graphics);
    return;
  }
  jsvObjectSetChildAndUnLock(graphics, "flip", fn);

  xteink_graphics = jsvLockAgain(graphics);
  jsvObjectSetChild(execInfo.root, "g", graphics);
  jsvObjectSetChild(execInfo.hiddenRoot, JS_GRAPHICS_VAR, graphics);

  epd_init();
  input_manager_init();
  xteink_set_model_property();
}

/*JSON{
  "type" : "idle",
  "ifdef" : "XTEINK",
  "generate" : "jswrap_xteink_idle"
}*/
bool jswrap_xteink_idle(void) {
  static JsSysTime lastButtonPoll;
  JsSysTime now = jshGetSystemTime();
  if (now - lastButtonPoll < jshGetTimeFromMilliseconds(20)) {
    return false;
  }
  lastButtonPoll = now;

  input_manager_update();

  if (!input_manager_was_any_pressed() && !input_manager_was_any_released()) {
    return false;
  }

  JsVar *Xteink = jsvObjectGetChildIfExists(execInfo.root, "Xteink");
  if (!Xteink) return false;

  for (int i = 0; i <= XTEINK_BTN_POWER; i++) {
    if (!input_manager_was_pressed(i) && !input_manager_was_released(i)) continue;

    JsVar *o = jspNewObject(0, NULL);
    if (!o) continue;
    jsvObjectSetIntChild(o, "id", i);
    jsvObjectSetChildAndUnLock(o, "name", jsvNewFromString(input_manager_get_button_name(i)));
    jsvObjectSetBoolChild(o, "pressed", input_manager_was_pressed(i));
    jsvObjectSetBoolChild(o, "released", input_manager_was_released(i));
    jsiQueueObjectCallbacks(Xteink, JS_EVENT_PREFIX"button", &o, 1);
    jsvUnLock(o);
  }

  jsvUnLock(Xteink);
  return false;
}

/*JSON{
  "type" : "class",
  "class" : "Xteink",
  "ifdef" : "XTEINK"
}
Class containing utility functions for [Xteink](https://www.xteink.com) e-ink
readers (X4, X3, …): display power, buttons, and battery.
*/

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "sleepDisplay",
  "generate" : "jswrap_xteink_sleepDisplay"
}
Powers down the e-ink panel (SSD1677 deep sleep). Call this before
`ESP32.deepSleep()` or `ESP32.lightSleep()` to minimise power draw. The physical
image is retained, but the controller must be woken with `Xteink.wakeDisplay()`
(or `g.flip()`, which wakes automatically) before the next update.
*/
void jswrap_xteink_sleepDisplay(void) {
  epd_sleep();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "wakeDisplay",
  "generate" : "jswrap_xteink_wakeDisplay"
}
Wakes the e-ink panel after `Xteink.sleepDisplay()`. Toggles the RST pin and
re-initialises the SSD1677 controller. `g.flip()` calls this automatically when
the panel is asleep.
*/
void jswrap_xteink_wakeDisplay(void) {
  epd_wake();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "refreshWindow",
  "generate" : "jswrap_xteink_refreshWindow",
  "params" : [
    ["x", "int", "Left edge in `g` coordinates"],
    ["y", "int", "Top edge in `g` coordinates"],
    ["w", "int", "Width in pixels"],
    ["h", "int", "Height in pixels"]
  ],
  "return" : ["bool", "True if the window was refreshed"]
}
Refresh only a rectangular region of the screen using a fast differential update.
Draw into `g` first, then call this with the changed area — useful for cursors,
status bars, and other small UI updates without re-driving the whole panel.

Coordinates are in the same space as `g.drawString()` / `g.fillRect()`. The
driver expands the horizontal range to the nearest 8-pixel (byte) boundaries
required by the SSD1677.

After a full `g.flip()`, use `refreshWindow()` for subsequent small changes.
If ghosting builds up, call `g.flip(1)` or `g.flip(2)` occasionally on the
full screen.
*/
bool jswrap_xteink_refreshWindow(int x, int y, int w, int h) {
  epd_set_draw_buffer(epd_get_buffer());

  uint16_t dx, dy, dw, dh;
  if (!xteink_gfx_rect_to_device(x, y, w, h, &dx, &dy, &dw, &dh)) {
    return false;
  }
  return epd_refresh_window(dx, dy, dw, dh);
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "getBattery",
  "generate" : "jswrap_xteink_getBattery",
  "return" : ["int","Battery charge percentage 0–100 (estimate from voltage)"]
}
Returns the battery charge percentage. Same reading as `E.getBattery()` on this
board (LiPo via GPIO0 voltage divider).
*/

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "getModel",
  "generate" : "jswrap_xteink_getModel",
  "return" : ["JsVar","Model name string, e.g. `\"X4\"`"]
}
Returns the reader model name for this firmware build (`"X4"`, `"X3"`, …).
The same value is also available as `Xteink.MODEL` after boot.
*/
JsVar *jswrap_xteink_getModel(void) {
#if defined(XTEINK_X3)
  return jsvNewFromString("X3");
#else
  return jsvNewFromString("X4");
#endif
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "update",
  "generate" : "jswrap_xteink_update"
}
Poll the button hardware (normally done automatically in the idle loop).
*/
void jswrap_xteink_update(void) {
  input_manager_update();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "getState",
  "generate" : "jswrap_xteink_getButtonState",
  "return" : ["int","Bitmask of currently pressed buttons"]
}*/
int jswrap_xteink_getButtonState(void) {
  return input_manager_get_state();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "isPressed",
  "generate" : "jswrap_xteink_isPressed",
  "params" : [["id","int","Button index (0–6, see `Xteink.BTN_*`)"]],
  "return" : ["bool","True if button is held"]
}*/
bool jswrap_xteink_isPressed(int buttonIndex) {
  return input_manager_is_pressed((uint8_t)buttonIndex);
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "wasPressed",
  "generate" : "jswrap_xteink_wasPressed",
  "params" : [["id","int","Button index (0–6)"]],
  "return" : ["bool","True on press edge since last update"]
}*/
bool jswrap_xteink_wasPressed(int buttonIndex) {
  return input_manager_was_pressed((uint8_t)buttonIndex);
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "wasReleased",
  "generate" : "jswrap_xteink_wasReleased",
  "params" : [["id","int","Button index (0–6)"]],
  "return" : ["bool","True on release edge since last update"]
}*/
bool jswrap_xteink_wasReleased(int buttonIndex) {
  return input_manager_was_released((uint8_t)buttonIndex);
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "wasAnyPressed",
  "generate" : "jswrap_xteink_wasAnyPressed",
  "return" : ["bool","True if any button was pressed since last update"]
}*/
bool jswrap_xteink_wasAnyPressed(void) {
  return input_manager_was_any_pressed();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "wasAnyReleased",
  "generate" : "jswrap_xteink_wasAnyReleased",
  "return" : ["bool","True if any button was released since last update"]
}*/
bool jswrap_xteink_wasAnyReleased(void) {
  return input_manager_was_any_released();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "getHeldTime",
  "generate" : "jswrap_xteink_getHeldTime",
  "return" : ["int","Milliseconds any button was held (last press cycle)"]
}*/
int jswrap_xteink_getHeldTime(void) {
  return (int)input_manager_get_held_time();
}

/*JSON{
  "type" : "staticmethod",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "getPowerHeldTime",
  "generate" : "jswrap_xteink_getPowerHeldTime",
  "return" : ["int","Milliseconds the power button was held"]
}*/
int jswrap_xteink_getPowerHeldTime(void) {
  return (int)input_manager_get_power_held_time();
}

/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_BACK",
  "generate_full" : "XTEINK_BTN_BACK",
  "return" : ["int","Back button index"]
}*/
/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_CONFIRM",
  "generate_full" : "XTEINK_BTN_CONFIRM",
  "return" : ["int","Confirm button index"]
}*/
/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_LEFT",
  "generate_full" : "XTEINK_BTN_LEFT",
  "return" : ["int","Left button index"]
}*/
/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_RIGHT",
  "generate_full" : "XTEINK_BTN_RIGHT",
  "return" : ["int","Right button index"]
}*/
/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_UP",
  "generate_full" : "XTEINK_BTN_UP",
  "return" : ["int","Up button index"]
}*/
/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_DOWN",
  "generate_full" : "XTEINK_BTN_DOWN",
  "return" : ["int","Down button index"]
}*/
/*JSON{
  "type" : "variable",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "BTN_POWER",
  "generate_full" : "XTEINK_BTN_POWER",
  "return" : ["int","Power button index"]
}*/

/*JSON{
  "type" : "event",
  "class" : "Xteink",
  "ifdef" : "XTEINK",
  "name" : "button",
  "params" : [["e","JsVar","An object `{id,name,pressed,released}`"]]
}
Called when a front-panel or power button is pressed or released:

```
Xteink.on("button", function(e) {
  print(e.name, e.pressed ? "down" : "up");
});
```
*/
