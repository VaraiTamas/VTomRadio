#pragma once

namespace stations_ui {
namespace layout {
constexpr int rowCount = 7;
constexpr int centerRow = rowCount / 2;
constexpr int cacheRadius = rowCount;
constexpr int cacheSize = cacheRadius * 2 + 1;

constexpr int dragSelectionDelta(int steps, bool moving) {
    return moving ? -steps : steps;
}

constexpr int firstStation(int selected, bool moving) {
    return moving ? ((selected > 0 ? selected - 1 : 0) / rowCount) * rowCount + 1
                  : selected - centerRow;
}

constexpr int selectedRow(int selected, int total, bool moving) {
    return selected >= 1 && selected <= total ? selected - firstStation(selected, moving) : -1;
}

constexpr int rowColorIndex(int row, bool moving) {
    if (moving || row == centerRow) return 1;
    return row < centerRow ? centerRow - row : row - centerRow;
}

constexpr bool cacheCovers(int cacheCenter, int first, int last, int total) {
    return cacheCenter >= 0 &&
           (first < 1 ? 1 : first) >= cacheCenter - cacheRadius &&
           (last > total ? total : last) <= cacheCenter + cacheRadius;
}
}
}
