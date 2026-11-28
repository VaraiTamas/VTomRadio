#pragma once

#include <stdint.h>
#include <stddef.h>

namespace btpcm {

// Q16 source frames consumed for each output frame.
constexpr uint32_t rateStep(uint32_t sourceRate, uint32_t outputRate) {
    if (sourceRate == 0 || outputRate == 0) return 0;
    const uint64_t step = (static_cast<uint64_t>(sourceRate) << 16) / outputRate;
    return step > UINT32_MAX ? 0 : static_cast<uint32_t>(step);
}

constexpr uint32_t correctedStep(uint32_t baseStep, int32_t correction) {
    if (baseStep == 0) return 0;
    const int64_t result = static_cast<int64_t>(baseStep) + correction;
    return result <= 0 || result > UINT32_MAX ? 0
                                             : static_cast<uint32_t>(result);
}

constexpr int16_t interpolate(int16_t first, int16_t second, uint8_t fraction) {
    const int32_t delta = static_cast<int32_t>(second) - first;
    return static_cast<int16_t>(
        first + ((delta * static_cast<int32_t>(fraction)) >> 8));
}

constexpr uint64_t requiredFrames(uint32_t step, uint32_t phase, size_t outputFrames) {
    if (outputFrames == 0) return 0;
    const uint64_t last = static_cast<uint64_t>(phase) +
                          static_cast<uint64_t>(step) * (outputFrames - 1);
    const uint64_t end = static_cast<uint64_t>(phase) +
                         static_cast<uint64_t>(step) * outputFrames;
    const uint64_t interpolated = (last >> 16) + 2;
    const uint64_t consumed = end >> 16;
    return interpolated > consumed ? interpolated : consumed;
}

} // namespace btpcm
