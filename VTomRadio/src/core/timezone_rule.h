#pragma once
#include <stddef.h>

// POSIX TZ rule helpers (e.g. "CET-1CEST,M3.5.0,M10.5.0/3"). The libc applies the
// daylight saving switch by itself, once the rule is set with setenv("TZ") + tzset().
namespace tz_rule {

constexpr size_t MAX_LEN = 47; // the stored field is 48 bytes with the terminator
constexpr const char* DEFAULT_RULE = "CET-1CEST,M3.5.0,M10.5.0/3";

namespace detail {

constexpr bool isAlpha(char c) { return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z'); }
constexpr bool isDigit(char c) { return c >= '0' && c <= '9'; }

constexpr bool skipChar(const char*& p, char c) {
    if (*p != c) { return false; }
    ++p;
    return true;
}

constexpr bool skipNumber(const char*& p) {
    const char* start = p;
    while (isDigit(*p)) { ++p; }
    return p != start;
}

// Zone name: at least three letters, or any <+03> style quoted name.
constexpr bool skipName(const char*& p) {
    const char* start = p;
    if (*p == '<') {
        ++p;
        const char* inner = p;
        while (isAlpha(*p) || isDigit(*p) || *p == '+' || *p == '-') { ++p; }
        return p != inner && skipChar(p, '>');
    }
    while (isAlpha(*p)) { ++p; }
    return p - start >= 3;
}

// [+-]hh[:mm[:ss]]
constexpr bool skipTime(const char*& p) {
    if (*p == '+' || *p == '-') { ++p; }
    if (!skipNumber(p)) { return false; }
    for (int i = 0; i < 2 && *p == ':'; ++i) {
        ++p;
        if (!skipNumber(p)) { return false; }
    }
    return true;
}

// Mm.w.d, Jn or n, each with an optional /time
constexpr bool skipDate(const char*& p) {
    if (*p == 'M') {
        ++p;
        if (!skipNumber(p) || !skipChar(p, '.') || !skipNumber(p) || !skipChar(p, '.') || !skipNumber(p)) { return false; }
    } else {
        if (*p == 'J') { ++p; }
        if (!skipNumber(p)) { return false; }
    }
    return !skipChar(p, '/') || skipTime(p);
}

constexpr size_t length(const char* s) {
    size_t n = 0;
    while (s[n]) { ++n; }
    return n;
}

} // namespace detail

constexpr bool valid(const char* rule) {
    if (!rule || detail::length(rule) > MAX_LEN) { return false; }
    const char* p = rule;
    if (!detail::skipName(p) || !detail::skipTime(p)) { return false; }
    if (*p == '\0') { return true; } // fixed offset, no daylight saving
    if (!detail::skipName(p)) { return false; }
    if (*p != ',' && *p != '\0' && !detail::skipTime(p)) { return false; }
    if (*p == '\0') { return true; }
    return detail::skipChar(p, ',') && detail::skipDate(p) && detail::skipChar(p, ',') && detail::skipDate(p) && *p == '\0';
}

// Fixed-offset rule for the old hour/minute settings, e.g. 2, 0 -> "UTC-2" (POSIX offsets are inverted).
constexpr bool fixedOffset(int hour, int minute, char* out, size_t cap) {
    long offset = -(hour * 3600L + minute * 60L);
    const char sign = offset < 0 ? '-' : '+';
    if (offset < 0) { offset = -offset; }
    const long hours = offset / 3600;
    const long minutes = (offset % 3600) / 60;
    size_t n = 0;
    const char prefix[4] = {'U', 'T', 'C', sign};
    if (cap < 12) { return false; } // longest result: "UTC-129:59"
    for (char c : prefix) { out[n++] = c; }
    if (hours >= 100) { out[n++] = static_cast<char>('0' + hours / 100); }
    if (hours >= 10) { out[n++] = static_cast<char>('0' + (hours / 10) % 10); }
    out[n++] = static_cast<char>('0' + hours % 10);
    if (minutes) {
        out[n++] = ':';
        out[n++] = static_cast<char>('0' + minutes / 10);
        out[n++] = static_cast<char>('0' + minutes % 10);
    }
    out[n] = '\0';
    return true;
}

} // namespace tz_rule
