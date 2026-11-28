#pragma once

#include "ui_config.h"

#if LVGL_UI_AVAILABLE
#include <lvgl.h>

namespace lvgl_ui {
bool initialize();
lv_obj_t* root();
const lv_font_t* largeFont();
const lv_font_t* smallFont();
lv_color_t color(uint16_t rgb565);
void activate(lv_obj_t* view, lv_event_cb_t eventHandler, void (*onHide)() = nullptr);
void hide();
bool active(const lv_obj_t* view = nullptr);
void encoderStep(int8_t delta);
void loop();
void refresh();
}
#endif
