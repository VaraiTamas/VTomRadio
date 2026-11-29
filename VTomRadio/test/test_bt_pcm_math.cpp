#include "../src/core/bt_pcm_math.h"
#include "../src/core/bt_pcm_gain.h"

static_assert(btpcm::rateStep(48000, 48000) == 65536, "unity sample rate");
static_assert(btpcm::rateStep(44100, 48000) == 60211, "44.1 kHz to 48 kHz");
static_assert(btpcm::rateStep(96000, 48000) == 131072, "96 kHz to 48 kHz");
static_assert(btpcm::rateStep(48000, 0) == 0, "invalid output rate");
static_assert(btpcm::rateStep(UINT32_MAX, 1) == 0, "step overflow");
static_assert(btpcm::correctedStep(65536, -512) == 65024, "negative correction");
static_assert(btpcm::correctedStep(65536, 512) == 66048, "positive correction");
static_assert(btpcm::correctedStep(1, -1) == 0, "invalid corrected step");
static_assert(btpcm::correctedStep(0, 512) == 0, "invalid base step");
static_assert(btpcm::interpolate(-32768, 32767, 0) == -32768, "first sample");
static_assert(btpcm::interpolate(-32768, 32767, 128) == -1, "midpoint");
static_assert(btpcm::interpolate(1000, -1000, 128) == 0, "falling midpoint");
static_assert(btpcm::requiredFrames(65536, 0, 0) == 0, "empty block");
static_assert(btpcm::requiredFrames(65536, 0, 256) == 257, "unity interpolation");
static_assert(btpcm::requiredFrames(131072, 0, 256) == 512, "downsampling consumption");
static_assert(btpcm::requiredFrames(32768, 0, 256) == 129, "upsampling interpolation");

constexpr bool clockDriftRemainsBounded(int32_t producerCorrection) {
    int32_t buffered = 8192;
    uint32_t producerPhase = 0;
    uint32_t consumerPhase = 0;
    for (int i = 0; i < 10000; ++i) {
        const uint32_t produced = producerPhase +
            static_cast<uint32_t>(65536 + producerCorrection) * 256U;
        buffered += produced >> 16;
        producerPhase = produced & 0xFFFFU;
        int32_t correction = (buffered - 8192) / 16;
        if (correction > 512) correction = 512;
        if (correction < -512) correction = -512;
        const uint32_t step = btpcm::correctedStep(65536, correction);
        if (btpcm::requiredFrames(step, consumerPhase, 256) > static_cast<uint32_t>(buffered)) return false;
        const uint32_t consumed = consumerPhase + step * 256U;
        buffered -= consumed >> 16;
        consumerPhase = consumed & 0xFFFFU;
        if (buffered < 1024 || buffered > 15000) return false;
    }
    return true;
}

static_assert(clockDriftRemainsBounded(100), "faster input stays buffered");
static_assert(clockDriftRemainsBounded(-100), "slower input stays buffered");

static_assert(btpcm::gainSample(INT32_MAX, 65536) == 32767, "0 dB preserves positive full scale");
static_assert(btpcm::gainSample(INT32_MIN, 65536) == -32768, "0 dB preserves negative full scale");
static_assert(btpcm::gainSample(-1, 65536) == -1, "0 dB preserves original truncation");
static_assert(btpcm::gainSample(1000 * 65536, 32768) == 500, "attenuation");
static_assert(btpcm::gainSample(-1000 * 65536, 131072) == -2000, "boost with headroom");
static_assert(btpcm::gainSample(INT32_MAX, 131072) == 32767, "positive clipping saturates");
static_assert(btpcm::gainSample(INT32_MIN, 131072) == -32768, "negative clipping saturates");
static_assert(btpcm::gainSample(0, 131072) == 0, "boost cannot unmute silence");

constexpr bool trimRampCompletesIn30ms(uint32_t rate) {
    btpcm::GainRamp ramp;
    const uint32_t frames = rate * 30U / 1000U;
    int32_t previous = 65536;
    for (uint32_t i = 0; i < frames; ++i) {
        // Real callbacks repeat the target at each block boundary.
        if (i % 256 == 0) ramp.setTarget(32768, rate);
        const int32_t gain = ramp.next();
        if (gain >= previous || gain < 32768) return false;
        if (i + 1 < frames && gain == 32768) return false;
        previous = gain;
    }
    return previous == 32768 && ramp.next() == 32768;
}
static_assert(trimRampCompletesIn30ms(44100), "30 ms ramp across 44.1 kHz blocks");
static_assert(trimRampCompletesIn30ms(48000), "30 ms ramp across 48 kHz blocks");
static_assert(trimRampCompletesIn30ms(192000), "30 ms ramp across 192 kHz blocks");

constexpr bool trimRampRetargetsSmoothly() {
    btpcm::GainRamp ramp;
    ramp.reset(32768);
    ramp.setTarget(65536, 48000);
    for (int i = 0; i < 720; ++i) ramp.next();
    if (ramp.next() < 49152) return false;
    ramp.setTarget(32768, 48000);
    const int32_t first = ramp.next();
    if (first < 49100 || first > 49200) return false;
    for (int i = 1; i < 1440; ++i) ramp.next();
    return ramp.next() == 32768;
}
static_assert(trimRampRetargetsSmoothly(), "new trim ramps from current gain without a jump");

int main() { return 0; }
