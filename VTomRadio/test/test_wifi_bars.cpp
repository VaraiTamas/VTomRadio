#include "../src/displays/widgets/wifi_bars.h"

struct TestSprite {
    uint16_t pixels[20][24] = {};

    constexpr void fillRect(int x, int y, int width, int height, uint16_t color) {
        for (int row = y; row < y + height; ++row) {
            for (int col = x; col < x + width; ++col) pixels[row][col] = color;
        }
    }
};

constexpr bool rendersSignalLevels() {
    constexpr int thresholds[] = {-50, -60, -70, -80};
    constexpr int rssi[] = {0, -81, -80, -70, -60, -50};
    constexpr int barTops[] = {16, 12, 8, 4, 0};
    for (int level = 0; level <= 5; ++level) {
        TestSprite sprite;
        wifi_bars::draw(sprite, 24, 20, wifi_bars::strength(rssi[level], thresholds), 2, 1);
        for (int y = 0; y < 20; ++y) {
            for (int x = 0; x < 24; ++x) {
                const int bar = x / 5;
                const bool inside = x % 5 < 4 && y >= barTops[bar];
                const int expected = inside ? (bar < level ? 2 : 1) : 0;
                if (sprite.pixels[y][x] != expected) return false;
            }
        }
    }
    return true;
}

static_assert(rendersSignalLevels(), "Each signal level must light the correct 24x20 staircase pixels");
