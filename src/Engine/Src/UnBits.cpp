// archives that count in bits.
#include "UnBits.h"

static BYTE BitOf(INT index) { return static_cast<BYTE>(1 << (index & 7)); }

// the bits a value below max can take
static INT BitsFor(DWORD max) { return max > 1 ? 32 - __builtin_clz(max - 1) : 0; }

// 82568d20: the parts of one byte of the destination at a time
void appBitsCpy(BYTE* dest, INT destBit, const BYTE* src, INT srcBit, INT bitCount)
{
    while (bitCount > 0) {
        const INT destShift = destBit & 7;
        const INT srcShift = srcBit & 7;
        const INT count = std::min(8 - destShift, bitCount);
        DWORD bits = src[srcBit >> 3] >> srcShift;
        if (srcShift + count > 8)
            bits |= src[(srcBit >> 3) + 1] << (8 - srcShift);

        const DWORD mask = ((1 << count) - 1) << destShift;
        BYTE& target = dest[destBit >> 3];
        target = static_cast<BYTE>((target & ~mask) | ((bits << destShift) & mask));
        destBit += count;
        srcBit += count;
        bitCount -= count;
    }
}

FBitWriter::FBitWriter(INT maxBits)
    : Num(0)
    , Max(maxBits)
{
    Buffer.AddZeroed((maxBits + 7) >> 3);
    ArIsSaving = 1;
    ArIsPersistent = 1;
    ArNetVer |= 0x80000000;
}

void FBitWriter::SerializeBits(void* data, INT bits)
{
    if (Num + bits > Max) {
        ArIsError = 1;
        return;
    }
    const BYTE* const src = static_cast<const BYTE*>(data);
    if (bits == 1) {
        if (*src & 1)
            Buffer(Num >> 3) |= BitOf(Num);
    } else {
        appBitsCpy(Buffer.GetData(), Num, src, 0, bits);
    }
    Num += bits;
}

void FBitWriter::Serialize(void* data, INT length)
{
    const INT bits = length * 8;
    if (Num + bits > Max) {
        ArIsError = 1;
        return;
    }
    appBitsCpy(Buffer.GetData(), Num, static_cast<const BYTE*>(data), 0, bits);
    Num += bits;
}

void FBitWriter::WriteInt(DWORD value, DWORD max)
{
    if (Num + BitsFor(max) > Max) {
        ArIsError = 1;
        return;
    }
    // a bit that would reach max in any case is not written
    DWORD written = 0;
    for (DWORD mask = 1; mask && written + mask < max; mask *= 2, Num++) {
        if (value & mask) {
            Buffer(Num >> 3) += BitOf(Num);
            written += mask;
        }
    }
}

void FBitWriter::SerializeInt(DWORD& value, DWORD max) { WriteInt(value, max); }

void FBitWriter::WriteBit(BYTE bit)
{
    if (Num + 1 > Max) {
        ArIsError = 1;
        return;
    }
    if (bit)
        Buffer(Num >> 3) |= BitOf(Num);
    Num++;
}

void FBitWriterMark::Pop(FBitWriter& writer) const
{
    if (Num & 7)
        writer.Buffer(Num >> 3) &= BitOf(Num) - 1;
    const INT start = (Num + 7) >> 3;
    const INT end = writer.GetNumBytes();
    if (end != start)
        std::memset(&writer.Buffer(start), 0, end - start);
    writer.ArIsError = Overflowed;
    writer.Num = Num;
}

FBitReader::FBitReader(const BYTE* src, INT countBits)
    : Num(countBits)
{
    const INT bytes = (countBits + 7) >> 3;
    Buffer.AddZeroed(bytes);
    ArIsLoading = 1;
    ArIsPersistent = 1;
    ArNetVer |= 0x80000000;
    if (src)
        std::memcpy(Buffer.GetData(), src, bytes);
}

void FBitReader::SerializeBits(void* data, INT bits)
{
    BYTE* const dest = static_cast<BYTE*>(data);
    std::memset(dest, 0, (bits + 7) >> 3);
    if (Pos + bits > Num) {
        ArIsError = 1;
        return;
    }
    if (bits == 1) {
        if (Buffer(Pos >> 3) & BitOf(Pos))
            *dest |= 1;
    } else {
        appBitsCpy(dest, 0, Buffer.GetData(), Pos, bits);
    }
    Pos += bits;
}

void FBitReader::SerializeInt(DWORD& value, DWORD max)
{
    value = 0;
    for (DWORD mask = 1; mask && value + mask < max; mask *= 2, Pos++) {
        if (Pos >= Num) {
            ArIsError = 1;
            return;
        }
        if (Buffer(Pos >> 3) & BitOf(Pos))
            value |= mask;
    }
}
