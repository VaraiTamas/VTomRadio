#pragma once

struct BitrateLayout {
    int width;
    int height;
    int fieldWidth;
    int fieldHeight;
    int valueX;
    int valueY;
    int formatX;
    int formatY;
    bool horizontal;
};

constexpr BitrateLayout bitrateLayout(int dimension, bool nameday, bool bluetooth) {
    const bool horizontal = nameday || bluetooth;
    const int width = horizontal ? dimension * 2 : dimension;
    const int height = horizontal ? dimension / 2 : dimension;
    return {width, height,
            horizontal ? width / 2 : width,
            horizontal ? height : height / 2,
            horizontal ? width / 4 : width / 2,
            horizontal ? height / 2 : height / 4,
            horizontal ? width * 3 / 4 : width / 2,
            horizontal ? height / 2 : height * 3 / 4,
            horizontal};
}

struct BluetoothBadgeLayout {
    int iconX;
    int iconTop;
    int iconHeight;
    int iconHalfWidth;
    int textX;
    int textMaxWidth;
};

constexpr BluetoothBadgeLayout bluetoothBadgeLayout(int width, int height, int textWidth) {
    const int iconHeight = height - 6 < 18 ? height - 6 : 18;
    const int halfIconWidth = iconHeight / 3;
    const int iconWidth = halfIconWidth * 2 + 1;
    const int gap = 8;
    const int iconLeft = (width - iconWidth - gap - textWidth) / 2;
    return {iconLeft + halfIconWidth, (height - iconHeight) / 2,
            iconHeight, halfIconWidth, iconLeft + iconWidth + gap,
            width - 8 - iconWidth - gap};
}
