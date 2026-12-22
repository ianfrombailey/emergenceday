#include "NxStream.h"

#include <cstring>

static u16 Flip(u16 value) { return __builtin_bswap16(value); }
static u32 Flip(u32 value) { return __builtin_bswap32(value); }

static u32 FloatBits(f32 value)
{
    u32 bits;
    memcpy(&bits, &value, sizeof(bits));
    return bits;
}

// 82908980
u16 ReadWord(bool mismatch, const NxStream& stream)
{
    const u16 value = stream.readWord();
    return mismatch ? Flip(value) : value;
}

// 829089e0
u32 ReadDword(bool mismatch, const NxStream& stream)
{
    const u32 value = stream.readDword();
    return mismatch ? Flip(value) : value;
}

// 82908a50: goes through an integer, a swapped float may not pass a float register unchanged.
f32 ReadFloat(bool mismatch, const NxStream& stream)
{
    const u32 bits = ReadDword(mismatch, stream);
    f32 value;
    memcpy(&value, &bits, sizeof(value));
    return value;
}

// 82908ac8
void WriteWord(u16 value, bool mismatch, NxStream& stream)
{
    stream.storeWord(mismatch ? Flip(value) : value);
}

// 82908b28
void WriteDword(u32 value, bool mismatch, NxStream& stream)
{
    stream.storeDword(mismatch ? Flip(value) : value);
}

// 82908b98
void WriteFloat(f32 value, bool mismatch, NxStream& stream)
{
    if (mismatch)
    {
        const u32 bits = Flip(FloatBits(value));
        memcpy(&value, &bits, sizeof(value));
    }
    stream.storeFloat(value);
}

// 82908c08
bool ReadFloatBuffer(f32* values, u32 count, bool mismatch, const NxStream& stream)
{
    stream.readBuffer(values, count * sizeof(f32));
    if (mismatch)
    {
        for (u32 i = 0; i < count; ++i)
        {
            const u32 bits = Flip(FloatBits(values[i]));
            memcpy(&values[i], &bits, sizeof(bits));
        }
    }
    return true;
}

// 82908d80
void WriteWordBuffer(const u16* values, u32 count, bool mismatch, NxStream& stream)
{
    for (; count; --count)
        WriteWord(*values++, mismatch, stream);
}

// 82908df8
void WriteFloatBuffer(const f32* values, u32 count, bool mismatch, NxStream& stream)
{
    for (; count; --count)
        WriteFloat(*values++, mismatch, stream);
}

// bit 0 of the flag byte marks little endian data. the console tests it alone, as its own order is always big.
static bool FlagMeansMismatch(u8 flag)
{
    return ((flag & 1) != 0) == NxHostIsBigEndian;
}

// 82908e88
bool WriteHeader(s8 a, s8 b, s8 c, s8 d, u32 version, bool mismatch, NxStream& stream)
{
    const bool littleEndian = mismatch == NxHostIsBigEndian;
    stream.storeByte('N').storeByte('X').storeByte('S').storeByte(littleEndian ? 1 : 0);
    stream.storeByte(static_cast<u8>(a)).storeByte(static_cast<u8>(b)).storeByte(static_cast<u8>(c)).storeByte(static_cast<u8>(d));
    WriteDword(version, mismatch, stream);
    return true;
}

// 8292a188
void ReadChunk(s8& a, s8& b, s8& c, s8& d, const NxStream& stream)
{
    a = static_cast<s8>(stream.readByte());
    b = static_cast<s8>(stream.readByte());
    c = static_cast<s8>(stream.readByte());
    d = static_cast<s8>(stream.readByte());
}

// 82908fc0
bool ReadHeader(s8 a, s8 b, s8 c, s8 d, u32& version, bool& mismatch, const NxStream& stream)
{
    s8 h1, h2, h3, h4;
    ReadChunk(h1, h2, h3, h4, stream);
    if (h1 != 'N' || h2 != 'X' || h3 != 'S')
        return false;
    mismatch = FlagMeansMismatch(static_cast<u8>(h4));
    ReadChunk(h1, h2, h3, h4, stream);
    if (h1 != a || h2 != b || h3 != c || h4 != d)
        return false;
    version = ReadDword(mismatch, stream);
    return true;
}

// 829090c8
u32 ComputeMaxIndex(const u32* indices, u32 count)
{
    u32 result = 0;
    for (; count; --count, ++indices)
        if (*indices > result)
            result = *indices;
    return result;
}

// 82909100: bytes, words or dwords, whichever holds the largest index.
void StoreIndices(u32 maxIndex, u32 count, const u32* indices, NxStream& stream, bool mismatch)
{
    if (maxIndex <= 0xff)
    {
        for (; count; --count)
            stream.storeByte(static_cast<u8>(*indices++));
    }
    else if (maxIndex <= 0xffff)
    {
        for (; count; --count)
            WriteWord(static_cast<u16>(*indices++), mismatch, stream);
    }
    else
    {
        // the console passes them to the float writer, on the host that could change bits.
        for (; count; --count)
            WriteDword(*indices++, mismatch, stream);
    }
}

// 829091e8
void ReadIndices(u32 maxIndex, u32 count, u32* indices, const NxStream& stream, bool mismatch)
{
    if (maxIndex <= 0xff)
    {
        for (; count; --count)
            *indices++ = stream.readByte();
    }
    else if (maxIndex <= 0xffff)
    {
        for (; count; --count)
            *indices++ = ReadWord(mismatch, stream);
    }
    else
    {
        stream.readBuffer(indices, count * sizeof(u32));
        if (mismatch)
        {
            for (u32 i = 0; i < count; ++i)
                indices[i] = Flip(indices[i]);
        }
    }
}
