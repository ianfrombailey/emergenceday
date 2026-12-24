// writes single bits between the bytes, for the formats that keep their lengths and distances as bits
#pragma once

#include "UnMemory.h"

class LzoBits {
public:
    // a unit is 8, 16 or 32 bits. its room is taken from out when its first bit comes.
    LzoBits(BYTE*& out, DWORD unitBits, bool highByteFirst) : Out(out), UnitBits(unitBits), HighByteFirst(highByteFirst) {}

    void Put(DWORD bit);
    void Flush();

    // each bit of the number has a bit behind it that tells if more follow
    void Number(DWORD value);
    // only every third bit tells it, better for large numbers
    void LargeNumber(DWORD value);
    // 2 bits for 0 to 2, then as above
    void Length(DWORD value);
    void LargeLength(DWORD value);

private:
    bool ShortLength(DWORD value);

    BYTE*& Out;
    BYTE* Unit = nullptr;
    DWORD Bits = 0;
    DWORD Count = 0;
    const DWORD UnitBits;
    const bool HighByteFirst;
};
