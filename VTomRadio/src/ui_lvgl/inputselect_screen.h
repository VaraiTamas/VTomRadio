#pragma once

#include "ui_config.h"

#if LVGL_UI_AVAILABLE
#include <stdint.h>

namespace inputselect_ui {
bool show(uint8_t selected);
void update(uint8_t selected);
}
#endif
