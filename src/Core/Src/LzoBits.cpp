#include "LzoBits.h"

// 82558378, 8255ca30, 8255cba8
void LzoBits::Put(DWORD bit)
{
    if (Count == UnitBits) {
        Flush();
        Count = 0;
        Bits = 0;
    }
    if (!Count) {
        Unit = Out;
        Out += UnitBits / 8;
    }
    Bits = Bits << 1 | bit;
    Count++;
}

// 8255ad18
void LzoBits::Flush()
{
    for (DWORD i = 0; i < UnitBits; i += 8)
        Unit[i / 8] = static_cast<BYTE>(Bits >> (HighByteFirst ? UnitBits - 8 - i : i));
}

// 8255be10, 8255bfd0, 8255c350
void LzoBits::Number(DWORD value)
{
    if (value > 1) {
        value += 2;
        DWORD bit = 2;
        while (bit <= value >> 2)
            bit <<= 1;
        for (; bit > 1; bit >>= 1) {
            Put((value & bit) != 0);
            Put(0);
        }
    }
    Put(value & 1);
    Put(1);
}

// 8255c190, 8255c270, 8255c410
void LzoBits::LargeNumber(DWORD value)
{
    if (value > 1) {
        value -= 2;
        DWORD bit = 8;
        for (; value >= bit; bit <<= 2)
            value -= bit;
        for (; bit > 2; bit >>= 2) {
            Put((value & bit >> 1) != 0);
            Put(0);
            Put((value & bit >> 2) != 0);
        }
    }
    Put(value & 1);
    Put(1);
}

bool LzoBits::ShortLength(DWORD value)
{
    const bool isShort = value < 3;
    const DWORD code = isShort ? value + 1 : 0;
    Put(code >> 1);
    Put(code & 1);
    return isShort;
}

// 8255bed0, 8255c098, 8255c4f0
void LzoBits::Length(DWORD value)
{
    if (!ShortLength(value))
        Number(value - 3);
}

// 8255c910, 8255ca88, 8255cc28
void LzoBits::LargeLength(DWORD value)
{
    if (!ShortLength(value))
        LargeNumber(value - 3);
}
