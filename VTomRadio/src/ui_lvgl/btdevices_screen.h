#pragma once

#include "ui_config.h"

#if LVGL_BT_UI_AVAILABLE
namespace btdevices_ui {
bool show();
void tick();
void move(int delta);
void activateSelected();
void back();
}
#endif
