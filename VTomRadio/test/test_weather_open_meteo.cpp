#include "../src/core/weather_open_meteo.h"

#include <assert.h>

static const char RESPONSE[] =
    "HTTP/1.1 200 OK\r\nContent-Type: application/json; charset=utf-8\r\nConnection: close\r\n\r\n"
    "{\"latitude\":46.38,\"longitude\":18.15,\"current_units\":{\"time\":\"iso8601\",\"temperature_2m\":\"\xC2\xB0"
    "C\",\"relative_humidity_2m\":\"%\",\"apparent_temperature\":\"\xC2\xB0"
    "C\",\"pressure_msl\":\"hPa\",\"wind_speed_10m\":\"m/s\",\"wind_direction_10m\":\"\xC2\xB0\",\"weather_code\":\"wmo code\"},"
    "\"current\":{\"time\":\"2026-12-06T10:15\",\"interval\":900,\"temperature_2m\":-2.3,\"relative_humidity_2m\":84,"
    "\"apparent_temperature\":-5.6,\"pressure_msl\":1040.7,\"wind_speed_10m\":1.00,\"wind_direction_10m\":250,\"weather_code\":61}}";

static_assert(open_meteo::descIndex(0) == 0, "clear sky");
static_assert(open_meteo::descIndex(48) == open_meteo::descIndex(45), "fog variants share text");
static_assert(open_meteo::descIndex(99) == open_meteo::DESC_COUNT - 1, "last description");
static_assert(open_meteo::descIndex(4) == -1, "unknown code");

int main() {
    open_meteo::Reading r{};
    assert(open_meteo::parse(RESPONSE, r));
    assert(r.temp < -2.29f && r.temp > -2.31f);
    assert(r.feelsLike < -5.59f && r.feelsLike > -5.61f);
    assert(r.windSpeed > 0.99f && r.windSpeed < 1.01f);
    assert(r.pressure == 1041);
    assert(r.humidity == 84);
    assert(r.windDeg == 250);
    assert(r.code == 61);

    assert(!open_meteo::parse("HTTP/1.1 429 Too Many Requests\r\n\r\n{\"error\":true,\"reason\":\"limit\"}", r));
    assert(!open_meteo::parse("{\"current\":{\"temperature_2m\":1.0}}", r));
    return 0;
}
