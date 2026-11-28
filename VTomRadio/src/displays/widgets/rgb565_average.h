#pragma once

#include <stdint.h>

constexpr uint16_t averageRgb565(uint16_t a, uint16_t b, uint16_t c, uint16_t d) {
    const uint32_t red = ((a >> 11) + (b >> 11) + (c >> 11) + (d >> 11) + 2) / 4;
    const uint32_t green = (((a >> 5) & 63) + ((b >> 5) & 63) +
                            ((c >> 5) & 63) + ((d >> 5) & 63) + 2) / 4;
    const uint32_t blue = ((a & 31) + (b & 31) + (c & 31) + (d & 31) + 2) / 4;
    return static_cast<uint16_t>((red << 11) | (green << 5) | blue);
}
