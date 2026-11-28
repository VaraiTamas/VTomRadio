#include "../src/core/ir_nec_decoder.h"
#include <array>

constexpr std::array<ir_nec::pulse_t, 67> makeNecFrame(uint32_t value) {
    std::array<ir_nec::pulse_t, 67> pulses{};
    pulses[0] = {9000, 0};
    pulses[1] = {4500, 1};
    size_t index = 2;
    for (int bit = 31; bit >= 0; --bit) {
        pulses[index++] = {560, 0};
        pulses[index++] = {static_cast<uint16_t>((value & (1UL << bit)) ? 1690U : 560U), 1};
    }
    pulses[index] = {560, 0};
    return pulses;
}

constexpr bool decodesFrame(uint32_t expected) {
    const auto pulses = makeNecFrame(expected);
    uint32_t value = 0;
    bool repeat = true;
    return ir_nec::decode(pulses.data(), pulses.size(), 35, value, repeat) && value == expected && !repeat;
}

constexpr ir_nec::pulse_t repeatFrame[] = {{9000, 0}, {2250, 1}, {560, 0}};
constexpr ir_nec::pulse_t invalidFrame[] = {{9000, 0}, {4500, 1}, {560, 0}, {900, 1}};

constexpr bool decodesRepeat() {
    uint32_t value = 0;
    bool repeat = false;
    return ir_nec::decode(repeatFrame, 3, 35, value, repeat) && value == 0xFFFFFFFFU && repeat;
}

constexpr bool rejectsInvalidFrame() {
    uint32_t value = 0;
    bool repeat = false;
    return !ir_nec::decode(invalidFrame, 4, 35, value, repeat);
}

static_assert(decodesFrame(0x20DF10EF), "NEC data must preserve the received MSB-first value");
static_assert(decodesRepeat(), "NEC repeat frame must decode");
static_assert(rejectsInvalidFrame(), "Malformed NEC frames must be rejected");
