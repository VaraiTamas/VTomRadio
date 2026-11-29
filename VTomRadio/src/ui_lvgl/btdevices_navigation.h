#pragma once

#include "../core/bt_pcm_gain.h"

namespace btdevices_ui::navigation {
constexpr int addFocus = 0;
constexpr int modeFocusStart = 1;
constexpr int modeCount = 3;
constexpr int volumeFocus = modeFocusStart + modeCount;
constexpr int deviceFocusStart = volumeFocus + 1;

constexpr int modeFocus(int mode) { return modeFocusStart + mode; }

constexpr int focusedMode(int focus) {
    return focus >= modeFocusStart && focus < volumeFocus ? focus - modeFocusStart : -1;
}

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

constexpr int nextControlFocus(int focus, int delta, int devices, bool sink) {
    if (!sink) return nextFocus(focus, delta, addFocus, focusCount(devices));
    const int current = focus == addFocus ? 0
        : focus >= deviceFocusStart ? focus - deviceFocusStart + 1 : -1;
    const int next = nextFocus(current, delta, 0, 1 + 2 * devices);
    return next == 0 ? addFocus : deviceFocusStart + next - 1;
}

struct VolumeEdit {
    bool active = false;

    constexpr void activate(int focus, bool sink) {
        active = focus == volumeFocus && !sink ? !active : false;
    }

    constexpr int valueAfterMove(int db, int delta) const {
        if (!active) return db;
        const int64_t next = static_cast<int64_t>(db) + delta;
        return next < btpcm::MIN_TRIM_DB ? btpcm::MIN_TRIM_DB
             : next > btpcm::MAX_TRIM_DB ? btpcm::MAX_TRIM_DB : static_cast<int>(next);
    }
};

constexpr int volumeKnobOffset(int db, int width, int height) {
    const int range = btpcm::MAX_TRIM_DB - btpcm::MIN_TRIM_DB;
    return ((width - height) * (db - btpcm::MIN_TRIM_DB) + range / 2) / range;
}

// Fill length in inner-track pixels: the knob centre at minimum, growing to the full
// inner width at maximum, so the fill end always stays under the knob.
constexpr int volumeFillLength(int db, int width, int height) {
    const int knob = height - 4;
    const int travel = width - height;
    const int offset = volumeKnobOffset(db, width, height);
    return offset + knob / 2 + (offset * (knob - knob / 2) + travel / 2) / travel;
}

constexpr int volumeDbAtPosition(int x, int width, int height) {
    const int travel = width - height;
    const int offset = x - height / 2;
    const int position = offset < 0 ? 0 : offset > travel ? travel : offset;
    return btpcm::MIN_TRIM_DB +
        (position * (btpcm::MAX_TRIM_DB - btpcm::MIN_TRIM_DB) + travel / 2) / travel;
}

enum class HeaderTarget { None, Back, Add };

constexpr HeaderTarget headerTarget(int x, int y, int width, int height) {
    if (x < 0 || x >= width || y < 0 || y >= height) return HeaderTarget::None;
    // The 24 px icon gets a finger-sized target, separate from the back label.
    if (x >= width - 44) return HeaderTarget::Add;
    return x < width / 2 ? HeaderTarget::Back : HeaderTarget::None;
}
}
