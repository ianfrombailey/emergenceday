// the compressed samples that headsets send and take: g.726 at 32 kbit, and mu-law.
#pragma once

#include "Decomp.h"

namespace XeVoice
{
struct AdpcmState { // 27 values of 16 bits, by the names of the standard
    s16 A[2] = {};                              // 0x00
    s16 Ap = 0;                                 // 0x04
    s16 Unused = 0;
    s16 B[6] = {};                              // 0x08
    s16 DmLong = 0, DmShort = 0;                // 0x14
    s16 Reserved = 0;
    s16 Dq[6] = {32, 32, 32, 32, 32, 32};       // 0x1a, small floats
    s16 Pk[2] = {};                             // 0x26
    s16 Sr[2] = {32, 32};                       // 0x2a, small floats
    s16 Tone = 0;                               // 0x2e
    s16 YlLow = 0, YlHigh = 544;                // 0x30
    s16 Yu = 544;                               // 0x34

    // both work on 14 bit samples, a code has 4 bits
    u8 Encode(s16 sample) { return static_cast<u8>(Process(false, sample)); }
    s16 Decode(u8 code) { return Process(true, code); }

private:
    s16 Process(bool decode, s16 input);
};

s16 DecodeMuLaw(u8 code);
}  // namespace XeVoice
