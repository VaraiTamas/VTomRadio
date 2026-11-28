#include "../src/ui_lvgl/btdevices_navigation.h"

using namespace btdevices_ui::navigation;

constexpr bool verifyFocusCycle() {
    for (int devices = 0; devices <= 8; ++devices) {
        for (int mode = 0; mode < 2; ++mode) {
            const int first = mode == 0 ? 0 : addFocus;
            const int count = focusCount(devices);
            int focus = first;
            for (int step = 0; step < count - first; ++step) {
                if (focus != first + step) return false;
                if (focus >= deviceFocusStart) {
                    const int index = focusedDevice(focus);
                    if (index < 0 || index >= devices) return false;
                    if (focus != deviceFocus(index) && focus != deviceFocus(index, true)) return false;
                }
                focus = nextFocus(focus, 1, first, count);
            }
            if (focus != first || nextFocus(first, -1, first, count) != count - 1) return false;
        }
    }
    return true;
}

static_assert(verifyFocusCycle(), "Every device body and details button must be reachable in both focus cycles");
static_assert(focusedDevice(addFocus) == -1, "The add button must not scroll to a device");
static_assert(focusedDevice(deviceFocus(7, true)) == 7, "Details focus must keep its device visible");
static_assert(nextFocus(0, 19, 0, focusCount(8)) == 19, "Multi-step rotary movement");
static_assert(nextFocus(0, -20, 0, focusCount(8)) == 0, "Full reverse cycle");
