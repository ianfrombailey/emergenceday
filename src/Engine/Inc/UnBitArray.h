// an array of single bits, 32 in a word, the lowest bit first.
#pragma once

#include "EngineTypes.h"

class FBitArray {
public:
    FBitArray() = default;
    FBitArray(const FBitArray& other) { *this = other; }
    ~FBitArray() { appFree(Words); }
    FBitArray& operator=(const FBitArray& other); // 825a6308
    INT AddSetBit();                              // 825a6388, gives its index

    INT Num() const { return NumBits; }
    UBOOL IsSet(INT index) const { return (Words[index / 32] >> (index & 31)) & 1; }

private:
    void Realloc(); // 825a6428

    DWORD* Words = nullptr; // 0x00
    INT NumBits = 0;        // 0x04
    INT MaxBits = 0;        // 0x08
};
