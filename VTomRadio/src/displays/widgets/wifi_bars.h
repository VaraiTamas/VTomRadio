#pragma once

#include <stdint.h>

namespace wifi_bars {
constexpr int count = 5;

constexpr int strength(int rssi, const int (&thresholds)[count - 1]) {
    if (rssi >= 0) return 0;
    for (int i = 0; i < count - 1; ++i) {
        if (rssi >= thresholds[i]) return count - i;
    }
    return 1;
}

template <typename Canvas>
constexpr void draw(Canvas& sprite, int width, int height, int level, uint16_t active, uint16_t inactive) {
    constexpr int gap = 1;
    const int barWidth = (width - (count - 1) * gap) / count;
    const int left = (width - count * barWidth - (count - 1) * gap) / 2;
    for (int i = 0; i < count; ++i) {
        const int barHeight = height * (i + 1) / count;
        sprite.fillRect(left + i * (barWidth + gap), height - barHeight,
                        barWidth, barHeight, i < level ? active : inactive);
    }
}
} // namespace wifi_bars
