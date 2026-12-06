#pragma once

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace open_meteo {

constexpr int DESC_COUNT = 19;

struct Reading {
    float temp;
    float feelsLike;
    float windSpeed;
    int   pressure;
    int   humidity;
    int   windDeg;
    int   code;
};

// The "current" query fields that parse() reads.
constexpr const char CURRENT_FIELDS[] = "temperature_2m,relative_humidity_2m,apparent_temperature,pressure_msl,wind_speed_10m,wind_direction_10m,weather_code";

// Maps a WMO weather code to an index of the localized description table, -1 if unknown.
constexpr int descIndex(int code) {
    switch (code) {
        case 0: return 0;
        case 1: return 1;
        case 2: return 2;
        case 3: return 3;
        case 45:
        case 48: return 4;
        case 51:
        case 53:
        case 55: return 5;
        case 56:
        case 57: return 6;
        case 61: return 7;
        case 63: return 8;
        case 65: return 9;
        case 66:
        case 67: return 10;
        case 71: return 11;
        case 73: return 12;
        case 75: return 13;
        case 77: return 14;
        case 80:
        case 81:
        case 82: return 15;
        case 85:
        case 86: return 16;
        case 95: return 17;
        case 96:
        case 99: return 18;
        default: return -1;
    }
}

inline bool readNumber(const char* from, const char* key, double& out) {
    char pattern[40];
    snprintf(pattern, sizeof(pattern), "\"%s\":", key);
    const char* p = strstr(from, pattern);
    if (!p) { return false; }
    p += strlen(pattern);
    char* end = nullptr;
    out = strtod(p, &end);
    return end != p;
}

// Reads the "current" block of an Open-Meteo response (headers may precede the JSON).
// The "current_units" block repeats the key names, so the search starts inside "current".
inline bool parse(const char* response, Reading& r) {
    const char* cur = strstr(response, "\"current\":{");
    if (!cur) { return false; }
    double temp, feels, wind, press, hum, deg, code;
    if (!readNumber(cur, "temperature_2m", temp) || !readNumber(cur, "apparent_temperature", feels) || !readNumber(cur, "wind_speed_10m", wind) ||
        !readNumber(cur, "pressure_msl", press) || !readNumber(cur, "relative_humidity_2m", hum) || !readNumber(cur, "wind_direction_10m", deg) ||
        !readNumber(cur, "weather_code", code)) {
        return false;
    }
    r.temp = (float)temp;
    r.feelsLike = (float)feels;
    r.windSpeed = (float)wind;
    r.pressure = (int)(press + 0.5);
    r.humidity = (int)(hum + 0.5);
    r.windDeg = (int)deg;
    r.code = (int)code;
    return true;
}

} // namespace open_meteo
