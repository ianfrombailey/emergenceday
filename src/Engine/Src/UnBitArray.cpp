#include "UnBitArray.h"
#include <cstring>

static size_t GetNumBytes(INT bits) { return static_cast<size_t>((bits + 31) / 32) * sizeof(DWORD); }

FBitArray& FBitArray::operator=(const FBitArray& other)
{
    if (this == &other)
        return *this;
    appFree(Words);
    Words = nullptr;
    NumBits = MaxBits = other.NumBits;
    if (NumBits) {
        Words = static_cast<DWORD*>(appMalloc(GetNumBytes(NumBits)));
        memcpy(Words, other.Words, GetNumBytes(NumBits));
    }
    return *this;
}
INT FBitArray::AddSetBit()
{
    const INT index = NumBits++;
    if (NumBits > MaxBits) {
        MaxBits = (NumBits * 3 / 8 + NumBits + 62) / 32 * 32;
        Realloc();
    }
    Words[index / 32] |= 1u << (index & 31);
    return index;
}
void FBitArray::Realloc()
{
    if (Words || MaxBits)
        Words = static_cast<DWORD*>(appRealloc(Words, GetNumBytes(MaxBits)));
}
