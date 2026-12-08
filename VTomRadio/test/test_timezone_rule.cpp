#include "../src/core/timezone_rule.h"

constexpr bool sameText(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

constexpr bool offsetIs(int hour, int minute, const char* expected) {
    char out[12] = {};
    return tz_rule::fixedOffset(hour, minute, out, sizeof(out)) && sameText(out, expected);
}

static_assert(tz_rule::valid(tz_rule::DEFAULT_RULE), "default Budapest rule");
static_assert(tz_rule::valid("CET-1CEST,M3.5.0,M10.5.0/3"), "EU rule");
static_assert(tz_rule::valid("EST5EDT,M3.2.0,M11.1.0"), "US rule");
static_assert(tz_rule::valid("EST5EDT,M3.2.0/2:00:00,M11.1.0/2:00:00"), "rule with full times");
static_assert(tz_rule::valid("<+0330>-3:30"), "quoted name with minutes");
static_assert(tz_rule::valid("UTC+0"), "fixed offset");
static_assert(tz_rule::valid("UTC-2"), "fixed offset, no daylight saving");
static_assert(tz_rule::valid("CET-1CEST"), "daylight saving name without rules");
static_assert(tz_rule::valid("CET-1CEST-2,J60,300"), "Julian and day-of-year dates");
static_assert(tz_rule::valid("IST-2IDT,M3.4.4/26,M10.5.0"), "transition time beyond 24 hours");
static_assert(tz_rule::valid("<-03>3"), "quoted name, west of Greenwich");
static_assert(tz_rule::valid("IST-5:30"), "half hour zone");
static_assert(tz_rule::valid("AEST-10AEDT,M10.1.0,M4.1.0/3"), "southern hemisphere: DST starts after it ends");

static_assert(!tz_rule::valid(nullptr), "missing text");
static_assert(!tz_rule::valid(""), "empty");
static_assert(!tz_rule::valid("CET"), "offset missing");
static_assert(!tz_rule::valid("CE-1"), "name too short");
static_assert(!tz_rule::valid("1CET"), "starts with a digit");
static_assert(!tz_rule::valid("Europe/Budapest"), "Olson names are not POSIX rules");
static_assert(!tz_rule::valid("CET-1CEST,M3.5.0"), "second date missing");
static_assert(!tz_rule::valid("CET-1CEST,M3.5,M10.5.0/3"), "incomplete month rule");
static_assert(!tz_rule::valid("CET-1CEST,M3.5.0,M10.5.0/3,x"), "trailing text");
static_assert(!tz_rule::valid("CET-1 CEST"), "space");
static_assert(!tz_rule::valid("CET-1\"CEST"), "quote would break the JSON");
static_assert(!tz_rule::valid("CET-1CEST,M3.5.0,M10.5.0/30000000000000000000000"), "longer than the stored field");

static_assert(offsetIs(2, 0, "UTC-2"), "summer time offset");
static_assert(offsetIs(1, 0, "UTC-1"), "winter time offset");
static_assert(offsetIs(0, 0, "UTC+0"), "UTC");
static_assert(offsetIs(-5, 0, "UTC+5"), "west of Greenwich");
static_assert(offsetIs(5, 30, "UTC-5:30"), "half hour zone");
static_assert(offsetIs(12, 45, "UTC-12:45"), "quarter hour zone");

constexpr bool fixedOffsetIsValid(int hour, int minute) {
    char out[12] = {};
    return tz_rule::fixedOffset(hour, minute, out, sizeof(out)) && tz_rule::valid(out);
}
static_assert(fixedOffsetIsValid(14, 0), "easternmost zone");
static_assert(fixedOffsetIsValid(-12, 0), "westernmost zone");
static_assert(fixedOffsetIsValid(-127, 45), "extreme stored values stay valid");

constexpr bool tooSmall() {
    char out[11] = {};
    return tz_rule::fixedOffset(1, 0, out, sizeof(out));
}
static_assert(!tooSmall(), "output buffer must hold the longest result");

int main() { return 0; }
