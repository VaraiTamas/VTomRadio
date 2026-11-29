#include "../src/ui_lvgl/btdevices_navigation.h"

using namespace btdevices_ui::navigation;

constexpr bool verifyFocusCycle() {
    for (int devices = 0; devices <= 8; ++devices) {
        for (int mode = 0; mode < 2; ++mode) {
            const bool sink = mode != 0;
            const int count = sink ? 1 + 2 * devices : focusCount(devices);
            int focus = addFocus;
            for (int step = 0; step < count; ++step) {
                const int expected = sink && step > 0 ? deviceFocusStart + step - 1 : step;
                if (focus != expected) return false;
                if (focus >= deviceFocusStart) {
                    const int index = focusedDevice(focus);
                    if (index < 0 || index >= devices) return false;
                    if (focus != deviceFocus(index) && focus != deviceFocus(index, true)) return false;
                }
                focus = nextControlFocus(focus, 1, devices, sink);
            }
            const int last = sink && devices == 0 ? addFocus : focusCount(devices) - 1;
            if (focus != addFocus || nextControlFocus(addFocus, -1, devices, sink) != last) return false;
        }
    }
    return true;
}

static_assert(verifyFocusCycle(), "Every device body and details button must be reachable in both focus cycles");
static_assert(focusedDevice(addFocus) == -1, "The add button must not scroll to a device");
static_assert(focusedDevice(deviceFocus(7, true)) == 7, "Details focus must keep its device visible");
static_assert(nextControlFocus(addFocus, 1, 8, false) == modeFocus(0), "Plus precedes BT output");
static_assert(nextControlFocus(modeFocus(2), 1, 8, false) == volumeFocus, "Volume follows DAC output");
static_assert(nextControlFocus(volumeFocus, 1, 8, false) == deviceFocus(0), "Devices follow volume");
static_assert(nextControlFocus(volumeFocus, 1, 0, false) == addFocus, "Empty list wraps after volume");
static_assert(nextControlFocus(addFocus, 1, 1, true) == deviceFocus(0), "Input mode skips output controls");
static_assert(nextFocus(0, 19, 0, focusCount(8)) == 19, "Multi-step rotary movement");
static_assert(nextFocus(0, -21, 0, focusCount(8)) == 0, "Full reverse cycle");

constexpr bool verifyVolumeEditing() {
    VolumeEdit edit;
    if (edit.valueAfterMove(-6, 1) != -6) return false;
    edit.activate(volumeFocus, false);
    if (!edit.active || edit.valueAfterMove(-6, 1) != -5) return false;
    if (edit.valueAfterMove(5, 100) != 6 || edit.valueAfterMove(-19, -100) != -20) return false;
    edit.activate(volumeFocus, false);
    if (edit.active || edit.valueAfterMove(-6, 1) != -6) return false;
    edit.activate(volumeFocus, true);
    if (edit.active) return false;
    edit.activate(volumeFocus, false);
    edit.activate(addFocus, false);
    return !edit.active;
}
static_assert(verifyVolumeEditing(), "Click enters/exits volume editing; input mode never edits output volume");

constexpr bool verifyVolumeKnobTravel() {
    constexpr int widths[] = {140, 280};
    constexpr int heights[] = {17, 24};
    for (int width : widths) {
        for (int height : heights) {
            if (volumeKnobOffset(-20, width, height) != 0) return false;
            if (2 + volumeKnobOffset(6, width, height) + height - 4 != width - 2) return false;
            if (volumeDbAtPosition(-10, width, height) != -20) return false;
            if (volumeDbAtPosition(width + 10, width, height) != 6) return false;
            const int inner = width - 4;
            const int knob = height - 4;
            if (volumeFillLength(6, width, height) != inner) return false;
            if (volumeFillLength(-20, width, height) != knob / 2) return false;
            int previous = -1;
            for (int db = -20; db <= 6; ++db) {
                const int offset = volumeKnobOffset(db, width, height);
                const int fill = volumeFillLength(db, width, height);
                if (fill < offset + knob / 2 || fill > offset + knob || fill > inner) return false;
                if (offset <= previous || offset > width - height) return false;
                if (volumeDbAtPosition(offset + height / 2, width, height) != db) return false;
                previous = offset;
            }
        }
    }
    return true;
}
static_assert(verifyVolumeKnobTravel(), "Knob stays inside the track and touch matches its position at every volume");

constexpr bool verifyHeaderTouch() {
    constexpr int widths[] = {320, 480};
    for (int width : widths) {
        const int height = width == 320 ? 30 : 40;
        if (headerTarget(width - 24, height / 2, width, height) != HeaderTarget::Add) return false;
        if (headerTarget(width - 43, 1, width, height) != HeaderTarget::Add) return false;
        if (headerTarget(width - 1, height - 1, width, height) != HeaderTarget::Add) return false;
        if (headerTarget(width - 44, height, width, height) != HeaderTarget::None) return false;
        if (headerTarget(12, height / 2, width, height) != HeaderTarget::Back) return false;
        if (headerTarget(width / 2, height / 2, width, height) != HeaderTarget::None) return false;
    }
    return true;
}
static_assert(verifyHeaderTouch(), "Plus icon and surrounding header must open search, never return to menu");
