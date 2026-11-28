#pragma once

#include "ui_config.h"

#if LVGL_UI_AVAILABLE
namespace menu_ui {
bool show();
void move(int delta);
void activateSelected();
}
#endif
