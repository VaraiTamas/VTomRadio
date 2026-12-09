#include "../src/ui_lvgl/stations_layout.h"

using namespace stations_ui::layout;

constexpr bool verifyLayout() {
    if (rowCount != 7 || selectedRow(0, 0, true) != -1) return false;
    for (int total = 1; total <= 40; ++total) {
        for (int selected = 1; selected <= total; ++selected) {
            for (int mode = 0; mode < 2; ++mode) {
                bool moving = mode != 0;
                int first = firstStation(selected, moving);
                int cursor = selectedRow(selected, total, moving);
                if (cursor < 0 || cursor >= rowCount || first + cursor != selected) return false;
                if (moving && (first - 1) % rowCount != 0) return false;
                if (!moving && cursor != centerRow) return false;
                if (first < selected - cacheRadius || first + rowCount - 1 > selected + cacheRadius) return false;
            }
        }
    }
    return true;
}

static_assert(verifyLayout(), "Playlist paging or name cache window is incorrect");
static_assert(firstStation(7, true) == 1 && firstStation(8, true) == 8, "Forward page boundary");
static_assert(firstStation(65535, true) == 65535, "Maximum playlist index");
static_assert(selectedRow(65535, 65535, true) == 0, "Maximum playlist cursor");
static_assert(dragSelectionDelta(-1, true) == 1 && dragSelectionDelta(1, true) == -1,
              "Moving cursor must follow the drag direction");
static_assert(dragSelectionDelta(-3, true) == 3 && dragSelectionDelta(3, true) == -3,
              "Moving cursor must follow multi-row drags");
static_assert(dragSelectionDelta(-3, false) == -3 && dragSelectionDelta(3, false) == 3,
              "Fixed cursor drag direction must stay unchanged");
static_assert(firstStation(7 + dragSelectionDelta(-1, true), true) == 8,
              "Downward dragging must advance to the next page");
static_assert(firstStation(8 + dragSelectionDelta(1, true), true) == 1,
              "Upward dragging must return to the previous page");
constexpr bool verifyRowColors() {
    for (int row = 0; row < rowCount; ++row) {
        if (rowColorIndex(row, true) != 1) return false;
        int distance = row < centerRow ? centerRow - row : row - centerRow;
        if (rowColorIndex(row, false) != (distance ? distance : 1)) return false;
    }
    return true;
}
static_assert(verifyRowColors(), "Moving cursor rows must use PLAYLIST_1; fixed cursor rows retain their gradient");
