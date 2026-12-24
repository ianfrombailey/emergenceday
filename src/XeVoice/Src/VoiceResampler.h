// changes the sample rate of speech with a low pass of 32 steps.
#pragma once

#include "Decomp.h"

namespace XeVoice
{
class Resampler { // 0x108 bytes
public:
    enum class EMode : u32 {
        Halve,       // 16 to 8 kHz
        Double,      // 8 to 16 kHz
        DivideBySix, // 48 to 8 kHz
    };
    // gives the number of samples written. the input may be the output, except to double.
    u32 Process(s16* output, const s16* input, u32 count, EMode mode);

private:
    static constexpr u32 Steps = 32;

    double History[Steps] = {};
    u32 Position = 0; // 0x100
};
}  // namespace XeVoice
