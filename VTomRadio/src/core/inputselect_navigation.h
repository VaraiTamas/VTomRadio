#pragma once

#include <stdint.h>
#include "common.h"

constexpr uint8_t inputSelect_next(const inputSource_e* sources, uint8_t count, uint8_t selected, int delta) {
    uint8_t position = 0;
    for (uint8_t i = 0; i < count; ++i) {
        if (sources[i] == selected) {
            position = i;
            break;
        }
    }
    const int step = delta % count;
    return sources[(position + step + count) % count];
}
