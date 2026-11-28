#pragma once

#include <stdint.h>
#include "common.h"

void inputSelect_drawScreen(uint8_t selected);
bool inputSelect_available(inputSource_e source);
const char* inputSelect_label(inputSource_e source);
uint8_t inputSelect_moveSelection(uint8_t selected, int delta);
uint8_t inputSelect_normalizeSelection(uint8_t selected);
