#ifndef IR_NEC_DECODER_H
#define IR_NEC_DECODER_H

#include <stddef.h>
#include <stdint.h>

namespace ir_nec {

struct pulse_t {
    uint16_t duration;
    uint8_t level;
};

constexpr bool matches(uint16_t measured, uint32_t desired, uint8_t tolerance, bool mark) {
    const uint32_t reference = mark ? desired + 50U : desired - 50U;
    const uint32_t boundedTolerance = tolerance > 100U ? 100U : tolerance;
    const uint32_t low = reference * (100U - boundedTolerance) / 100U;
    const uint32_t high = reference * (100U + boundedTolerance) / 100U;
    return measured >= low && measured <= high;
}

constexpr bool decode(const pulse_t* pulses, size_t count, uint8_t tolerance, uint32_t& value, bool& repeat) {
    value = 0;
    repeat = false;
    if (pulses == nullptr) return false;

    for (size_t start = 0; start + 1 < count; ++start) {
        if (pulses[start].level != 0 || !matches(pulses[start].duration, 9000, tolerance, true)) continue;
        if (pulses[start + 1].level != 1) continue;

        if (matches(pulses[start + 1].duration, 2250, tolerance, false)) {
            if (start + 2 < count && pulses[start + 2].level == 0 &&
                matches(pulses[start + 2].duration, 560, tolerance, true)) {
                value = 0xFFFFFFFFU;
                repeat = true;
                return true;
            }
            continue;
        }

        if (!matches(pulses[start + 1].duration, 4500, tolerance, false)) continue;

        size_t index = start + 2;
        uint32_t decoded = 0;
        bool valid = true;
        for (uint8_t bit = 0; bit < 32; ++bit) {
            if (index + 1 >= count || pulses[index].level != 0 || pulses[index + 1].level != 1 ||
                !matches(pulses[index].duration, 560, tolerance, true)) {
                valid = false;
                break;
            }

            decoded <<= 1;
            if (matches(pulses[index + 1].duration, 1690, tolerance, false)) {
                decoded |= 1U;
            } else if (!matches(pulses[index + 1].duration, 560, tolerance, false)) {
                valid = false;
                break;
            }
            index += 2;
        }

        if (valid && index < count && pulses[index].level == 0 &&
            matches(pulses[index].duration, 560, tolerance, true)) {
            value = decoded;
            return true;
        }
    }

    return false;
}

}  // namespace ir_nec

#endif
