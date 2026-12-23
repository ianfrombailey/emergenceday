// an array of single bits, 32 in a word, the lowest bit first.
#pragma once

#include "EngineTypes.h"

class FBitArray {
public:
    FBitArray() = default;
    FBitArray(const FBitArray& other) { *this = other; }
    ~FBitArray() { appFree(Words); }
    FBitArray& operator=(const FBitArray& other); // 825a6308
    void Init(UBOOL value, INT count);            // in 82551d40, all bits the same
    INT AddSetBit();                              // 825a6388, gives its index

    INT Num() const { return NumBits; }
    void Set(INT index) { Words[index / 32] |= 1u << (index & 31); }
    void Clear(INT index) { Words[index / 32] &= ~(1u << (index & 31)); }
    UBOOL IsSet(INT index) const { return (Words[index / 32] >> (index & 31)) & 1; }

private:
    void Realloc(); // 825a6428

    DWORD* Words = nullptr; // 0x00
    INT NumBits = 0;        // 0x04
    INT MaxBits = 0;        // 0x08

    friend class FSetBitIterator;
};

// goes over the bits that are set
class FSetBitIterator {
public:
    explicit FSetBitIterator(const FBitArray& array); // 82493fe8
    explicit operator bool() const { return Remaining != 0; }
    INT operator*() const { return Index; }
    void operator++()
    {
        Remaining &= Remaining - 1;
        FindNext();
    }

private:
    void FindNext();

    const DWORD* Words;
    INT NumWords;
    INT WordIndex = 0;
    DWORD Remaining = 0; // the bits of the word that are left
    INT Index = 0;
};

// an array that keeps the places of its items. a free place is used again.
template <class T>
class TSparseArray {
public:
    INT Add(T item)
    {
        INT index;
        if (FreeIndices.Num()) {
            index = FreeIndices(FreeIndices.Num() - 1);
            FreeIndices.Remove(FreeIndices.Num() - 1);
            Allocated.Set(index);
        }
        else {
            index = Items.AddItem(item);
            Allocated.AddSetBit();
        }
        Items(index) = item;
        return index;
    }
    void Remove(INT index)
    {
        FreeIndices.AddItem(index);
        Allocated.Clear(index);
        Items(index) = nullptr;
    }
    // how many places there are, free ones too
    INT Num() const { return Items.Num(); }
    T& operator()(INT index) { return Items(index); }
    const T& operator()(INT index) const { return Items(index); }
    FSetBitIterator Iterate() const { return FSetBitIterator(Allocated); }

private:
    TArray<T> Items;         // 0x00, null where one was taken out
    TArray<INT> FreeIndices; // 0x0c
    FBitArray Allocated;     // 0x18
};
