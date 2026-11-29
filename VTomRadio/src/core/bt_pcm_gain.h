#pragma once

#include <stdint.h>

namespace btpcm {

constexpr int8_t MIN_TRIM_DB = -20;
constexpr int8_t MAX_TRIM_DB = 6;
constexpr int32_t UNITY_GAIN_Q16 = 65536;

constexpr bool validTrimDb(long db) {
    return db >= MIN_TRIM_DB && db <= MAX_TRIM_DB;
}

constexpr int16_t gainSample(int32_t sample, int32_t gainQ16) {
    // Apply gain before reducing 32-bit PCM to 16 bits; saturate, never wrap.
    const int64_t scaled = (static_cast<int64_t>(sample) * gainQ16) >> 32;
    return scaled > INT16_MAX ? INT16_MAX
         : scaled < INT16_MIN ? INT16_MIN : static_cast<int16_t>(scaled);
}

class GainRamp {
  public:
    constexpr void reset(int32_t gainQ16) {
        _current = _start = _target = gainQ16;
        _elapsed = _frames = 0;
    }

    constexpr void setTarget(int32_t gainQ16, uint32_t sampleRate) {
        if (gainQ16 == _target) return;
        _start = _current;
        _target = gainQ16;
        _elapsed = 0;
        _frames = static_cast<uint32_t>(
            static_cast<uint64_t>(sampleRate) * 30U / 1000U);
        if (_frames == 0) _frames = 1;
    }

    constexpr int32_t next() {
        if (_elapsed < _frames) {
            ++_elapsed;
            _current = _start + static_cast<int32_t>(
                static_cast<int64_t>(_target - _start) * _elapsed / _frames);
        }
        return _current;
    }

  private:
    int32_t _current = UNITY_GAIN_Q16;
    int32_t _start = UNITY_GAIN_Q16;
    int32_t _target = UNITY_GAIN_Q16;
    uint32_t _elapsed = 0;
    uint32_t _frames = 0;
};

} // namespace btpcm
