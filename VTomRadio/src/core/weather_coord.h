#pragma once

#include <stddef.h>
#include <stdint.h>

namespace weather_coord {

constexpr bool isBlank(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }

// Parses decimal degrees such as "46.3873", "-18,1513" or " +5 " and writes them rounded
// to four decimals without trailing zeros. Rejects other text and values beyond +-limit.
constexpr bool normalize(const char* text, uint8_t limit, char* out, size_t outSize) {
    if (!text || !out) return false;
    while (isBlank(*text)) ++text;
    const bool negative = *text == '-';
    if (*text == '+' || *text == '-') ++text;

    bool     hasDigits = false;
    uint32_t whole = 0;
    for (; *text >= '0' && *text <= '9'; ++text) {
        whole = whole * 10U + static_cast<uint32_t>(*text - '0');
        if (whole > limit) return false;
        hasDigits = true;
    }

    uint32_t fraction = 0;
    uint8_t  decimals = 0;
    bool     roundUp = false;
    if (*text == '.' || *text == ',') {
        for (++text; *text >= '0' && *text <= '9'; ++text) {
            if (decimals < 4) {
                fraction = fraction * 10U + static_cast<uint32_t>(*text - '0');
                ++decimals;
            } else if (decimals == 4) {
                roundUp = *text >= '5';
                ++decimals;
            }
            hasDigits = true;
        }
    }
    while (isBlank(*text)) ++text;
    if (!hasDigits || *text != '\0') return false;

    for (; decimals < 4; ++decimals) fraction *= 10U;
    const uint32_t scaled = whole * 10000U + fraction + (roundUp ? 1U : 0U);
    if (scaled > limit * 10000U) return false;

    char   buffer[9] = {}; // longest result: "-255.9999"
    size_t length = 0;
    if (negative && scaled != 0) buffer[length++] = '-';
    char     reversed[3] = {};
    size_t   count = 0;
    uint32_t value = scaled / 10000U;
    do {
        reversed[count++] = static_cast<char>('0' + value % 10U);
        value /= 10U;
    } while (value != 0);
    while (count > 0) buffer[length++] = reversed[--count];
    uint32_t rest = scaled % 10000U;
    if (rest != 0) buffer[length++] = '.';
    for (uint32_t divisor = 1000U; rest != 0; divisor /= 10U) {
        buffer[length++] = static_cast<char>('0' + rest / divisor);
        rest %= divisor;
    }

    if (length >= outSize) return false;
    for (size_t i = 0; i < length; ++i) out[i] = buffer[i];
    out[length] = '\0';
    return true;
}

} // namespace weather_coord
