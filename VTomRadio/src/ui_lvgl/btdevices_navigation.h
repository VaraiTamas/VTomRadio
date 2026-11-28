#pragma once

namespace btdevices_ui::navigation {
constexpr int addFocus = 3;
constexpr int deviceFocusStart = addFocus + 1;

constexpr int deviceFocus(int index, bool details = false) {
    return deviceFocusStart + 2 * index + (details ? 1 : 0);
}

constexpr int focusedDevice(int focus) {
    return focus < deviceFocusStart ? -1 : (focus - deviceFocusStart) / 2;
}

constexpr int focusCount(int devices) {
    return deviceFocusStart + 2 * devices;
}

constexpr int nextFocus(int focus, int delta, int first, int count) {
    const int length = count - first;
    if (length <= 0) return -1;
    const int current = focus < first ? (delta > 0 ? -1 : 0) : focus - first;
    return first + ((current + delta) % length + length) % length;
}
}
