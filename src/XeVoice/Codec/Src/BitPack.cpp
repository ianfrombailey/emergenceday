#include "CodecTypes.h"

namespace VoiceCodec
{

// 82948030
void PutBits(FBitCursor& Cursor, int16_t Value, int BitCount)
{
    uint8_t& Bit = *Cursor.Bit;
    uint16_t& Byte = *Cursor.Byte;
    uint8_t* Target = Cursor.Bits + Byte;
    *Target = Bit == 0 ? uint8_t(Value) : uint8_t(Value << Bit | *Target);
    Bit = uint8_t(Bit + BitCount);
    if (Bit > 8)
    {
        ++Byte;
        ++Target;
        if (Byte >= Cursor.Capacity)
        {
            Byte = 0;
            Target = Cursor.Bits;
        }
        *Target = uint8_t(Value >> (BitCount - Bit + 8));
        Bit = uint8_t(Bit - 8);
    }
    else if (Bit == 8)
    {
        Bit = 0;
        ++Byte;
        if (Byte >= Cursor.Capacity) Byte = 0;
    }
}

// 82944d10
void PackParameters(int32_t* Parameters, uint8_t* Bits, uint16_t* Byte, uint8_t* Bit, uint16_t Capacity, uint16_t Flag)
{
    FBitCursor Cursor = { Bits, Capacity, Byte, Bit };
    Parameters[15] = 0;
    Parameters[16] = Flag;
    for (int i = 0; i < ParameterCount; ++i)
        PutBits(Cursor, uint8_t(Parameters[i]), ParameterBits[i]);
}

}
