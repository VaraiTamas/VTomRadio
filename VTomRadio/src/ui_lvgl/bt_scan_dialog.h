#pragma once

#include "ui_runtime.h"

#if LVGL_BT_UI_AVAILABLE
namespace bt_scan_ui {
bool create(lv_obj_t* parent);
void show();
void close();
bool active();
void update();
void move(int delta);
void activateSelected();
void event(lv_event_t* event);
}
#endif
