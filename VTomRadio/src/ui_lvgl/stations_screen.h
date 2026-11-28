#pragma once

#include "ui_config.h"

#if LVGL_UI_AVAILABLE
#include <stdint.h>

namespace stations_ui {
bool show(uint16_t selected);
void update(uint16_t selected);
}
#endif
