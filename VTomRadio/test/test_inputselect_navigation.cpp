#include "../src/core/inputselect_navigation.h"

constexpr inputSource_e webOnly[] = {INPUT_WEB};
constexpr inputSource_e webDlna[] = {INPUT_WEB, INPUT_DLNA};
constexpr inputSource_e allInputs[] = {INPUT_WEB, INPUT_SD, INPUT_DLNA, INPUT_BLUETOOTH};

static_assert(inputSelect_next(webOnly, 1, INPUT_WEB, -3) == INPUT_WEB, "Single input must wrap");
static_assert(inputSelect_next(webDlna, 2, INPUT_WEB, 1) == INPUT_DLNA, "Skip disabled inputs");
static_assert(inputSelect_next(webDlna, 2, INPUT_WEB, -1) == INPUT_DLNA, "Wrap backwards");
static_assert(inputSelect_next(webDlna, 2, INPUT_SD, 1) == INPUT_DLNA, "Normalize unavailable input");
static_assert(inputSelect_next(allInputs, 4, INPUT_WEB, 3) == INPUT_BLUETOOTH, "Honor multi-step movement");
static_assert(inputSelect_next(allInputs, 4, INPUT_WEB, -2) == INPUT_DLNA, "Honor negative multi-step movement");
static_assert(inputSelect_next(allInputs, 4, INPUT_BLUETOOTH, 5) == INPUT_WEB, "Wrap multiple turns");
