#include "../src/core/weather_coord.h"

constexpr bool sameText(const char* a, const char* b) {
    while (*a && *a == *b) {
        ++a;
        ++b;
    }
    return *a == *b;
}

constexpr bool normalizesTo(const char* text, uint8_t limit, const char* expected) {
    char out[10] = {};
    return weather_coord::normalize(text, limit, out, sizeof(out)) && sameText(out, expected);
}

constexpr bool rejects(const char* text, uint8_t limit, size_t outSize = 10) {
    char out[10] = {};
    return !weather_coord::normalize(text, limit, out, outSize);
}

static_assert(normalizesTo("46.3873", 90, "46.3873"), "default latitude is kept");
static_assert(normalizesTo("46,3873", 90, "46.3873"), "decimal comma");
static_assert(normalizesTo(" +18.1513\r\n", 180, "18.1513"), "plus sign and surrounding whitespace");
static_assert(normalizesTo("-122.41942", 180, "-122.4194"), "longitude beyond 90 degrees");
static_assert(normalizesTo("18.15135", 180, "18.1514"), "fifth decimal rounds half up");
static_assert(normalizesTo("46.38734999", 90, "46.3873"), "later decimals do not round");
static_assert(normalizesTo("0007.0500", 90, "7.05"), "leading and trailing zeros removed");
static_assert(normalizesTo(".5", 90, "0.5"), "missing whole part");
static_assert(normalizesTo("5.", 90, "5"), "missing fraction");
static_assert(normalizesTo("-0.00001", 90, "0"), "no negative zero");
static_assert(normalizesTo("-0.00005", 90, "-0.0001"), "tiny negative value rounds away from zero");
static_assert(normalizesTo("89.99995", 90, "90"), "rounding may reach the limit");
static_assert(normalizesTo("-179.99999", 180, "-180"), "rounding carries into the whole part");
static_assert(normalizesTo("-179.9999", 180, "-179.9999"), "longest result fits the stored field");

static_assert(rejects(nullptr, 90), "missing text");
static_assert(rejects("", 90), "empty");
static_assert(rejects(" \t", 90), "blank");
static_assert(rejects("-", 90), "sign only");
static_assert(rejects(".", 90), "separator only");
static_assert(rejects("- 5", 90), "space after the sign");
static_assert(rejects("abc", 90), "not a number");
static_assert(rejects("1e2", 180), "exponent");
static_assert(rejects("46.3873x", 90), "trailing text");
static_assert(rejects("1,234.5", 180), "thousands separator");
static_assert(rejects("90.0001", 90), "latitude above 90");
static_assert(rejects("-91", 90), "latitude below -90");
static_assert(rejects("90.00005", 90), "rounding above the limit");
static_assert(rejects("180.0001", 180), "longitude above 180");
static_assert(rejects("99999999999999999999", 180), "long numbers do not overflow");
static_assert(rejects("-179.9999", 180, 9), "result must fit the output buffer");

int main() { return 0; }
