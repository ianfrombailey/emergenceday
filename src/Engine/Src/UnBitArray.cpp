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
void FBitArray::Init(UBOOL value, INT count)
{
    appFree(Words);
    Words = nullptr;
    NumBits = MaxBits = count;
    if (!count)
        return;
    Words = static_cast<DWORD*>(appMalloc(GetNumBytes(count)));
    memset(Words, value ? 0xff : 0, GetNumBytes(count));
    // the bits after the last one stay clear for the iterator
    if (value && (count & 31))
        Words[count / 32] = (1u << (count & 31)) - 1;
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

// 82493fe8
FSetBitIterator::FSetBitIterator(const FBitArray& array) : Words(array.Words), NumWords((array.NumBits + 31) / 32)
{
    // AddSetBit leaves what was in the memory after the last bit
    if (NumWords) {
        if (const INT used = array.NumBits & 31)
            array.Words[NumWords - 1] &= (1u << used) - 1;
        Remaining = Words[0];
    }
    FindNext();
}
void FSetBitIterator::FindNext()
{
    while (!Remaining) {
        if (++WordIndex >= NumWords)
            return;
        Remaining = Words[WordIndex];
    }
    Index = WordIndex * 32 + __builtin_ctz(Remaining);
}
