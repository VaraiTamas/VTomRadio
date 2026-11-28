#include "../src/displays/widgets/bitrate_layout.h"

constexpr auto square = bitrateLayout(54, false, false);
static_assert(square.width == 54 && square.height == 54);
static_assert(square.fieldWidth == 54 && square.fieldHeight == 27);
static_assert(square.valueX == 27 && square.valueY == 13);
static_assert(square.formatX == 27 && square.formatY == 40 && !square.horizontal);

constexpr auto horizontal = bitrateLayout(54, true, false);
static_assert(horizontal.width == 108 && horizontal.height == 27);
static_assert(horizontal.fieldWidth == 54 && horizontal.fieldHeight == 27);
static_assert(horizontal.valueX == 27 && horizontal.valueY == 13);
static_assert(horizontal.formatX == 81 && horizontal.formatY == 13 && horizontal.horizontal);

constexpr auto oddHorizontal = bitrateLayout(41, true, false);
static_assert(oddHorizontal.width == 82 && oddHorizontal.height == 20);
static_assert(oddHorizontal.fieldWidth == 41 && oddHorizontal.fieldHeight == 20);
static_assert(oddHorizontal.valueX == 20 && oddHorizontal.formatX == 61);

constexpr auto oddSquare = bitrateLayout(41, false, false);
static_assert(oddSquare.width == 41 && oddSquare.height == 41);
static_assert(oddSquare.fieldWidth == 41 && oddSquare.fieldHeight == 20);
static_assert(oddSquare.valueY == 10 && oddSquare.formatY == 30);

constexpr auto bluetoothWithoutNameday = bitrateLayout(54, false, true);
constexpr auto bluetoothWithNameday = bitrateLayout(54, true, true);
static_assert(bluetoothWithoutNameday.horizontal &&
              bluetoothWithoutNameday.width == 108 && bluetoothWithoutNameday.height == 27);
static_assert(bluetoothWithNameday.width == bluetoothWithoutNameday.width &&
              bluetoothWithNameday.height == bluetoothWithoutNameday.height);
constexpr auto bluetoothSmall = bitrateLayout(41, false, true);
static_assert(bluetoothSmall.horizontal && bluetoothSmall.width == 82 && bluetoothSmall.height == 20);

constexpr auto largeBadge = bluetoothBadgeLayout(108, 27, 79);
static_assert(largeBadge.textMaxWidth == 79 && largeBadge.iconHeight == 18);
static_assert(largeBadge.iconX - largeBadge.iconHalfWidth >= 4 &&
              largeBadge.textX + 79 <= 104);
static_assert(largeBadge.textX - (largeBadge.iconX + largeBadge.iconHalfWidth + 1) == 8);
constexpr auto smallBadge = bluetoothBadgeLayout(82, 20, 57);
static_assert(smallBadge.textMaxWidth == 57 && smallBadge.iconHeight == 14);
static_assert(smallBadge.iconX - smallBadge.iconHalfWidth == 4 &&
              smallBadge.textX + 57 == 78);
static_assert(smallBadge.textX - (smallBadge.iconX + smallBadge.iconHalfWidth + 1) == 8);
