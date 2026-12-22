// the small support library under opcode: allocator, growable array, radix sort and a stream of bytes and bits.
#pragma once

#include "NxMath.h"

#include <cstdio>

class IceAllocator
{
public:
    virtual void* malloc(size_t size, u32 type) = 0;
    virtual void* mallocDebug(size_t size, const char* file, u32 line, const char* className, u32 type) = 0;
    virtual void* realloc(void* memory, size_t size) = 0;
    virtual void free(void* memory) = 0;

protected:
    ~IceAllocator() = default;
};

IceAllocator* GetIceAllocator();
bool SetIceAllocator(IceAllocator* allocator);
// reports an invalid operation and returns false, so a failing function can return it.
bool IceError(const char* message, const char* file, u32 line);

class IceContainer
{
public:
    IceContainer() = default;
    IceContainer(const IceContainer& other);
    // uses memory of the caller, which can not grow.
    IceContainer& operator=(const IceContainer&) = delete;
    ~IceContainer() { Empty(); }

    bool Resize(u32 needed);
    bool SetSize(u32 count);
    void InitSharedBuffers(u32 count, u32* entries);
    bool Delete(u32 entry);
    void Empty();
    void Reset() { CurNbEntries = 0; }

    void Add(u32 entry)
    {
        if (CurNbEntries == MaxNbEntries && !Resize(1))
            return;
        Entries[CurNbEntries++] = entry;
    }

    u32 GetNbEntries() const { return CurNbEntries; }
    const u32* GetEntries() const { return Entries; }

private:
    u32 MaxNbEntries = 0;
    u32 CurNbEntries = 0;
    u32* Entries = nullptr;
    f32 GrowthFactor = 2.0f; // negative for shared memory
};

enum RadixHint
{
    RADIX_SIGNED = 0,
    RADIX_UNSIGNED = 1,
};

// sorts by ranks and starts from the ranks of the last call.
class RadixSort
{
public:
    RadixSort() = default;
    RadixSort(const RadixSort&) = delete;
    RadixSort& operator=(const RadixSort&) = delete;
    ~RadixSort();

    RadixSort& Sort(const u32* input, u32 count, RadixHint hint = RADIX_SIGNED);
    const u32* GetRanks() const { return Ranks; }

private:
    bool Resize(u32 count);
    bool RanksInvalid() const { return CurrentSize & 0x80000000; }

    u32 CurrentSize = 0x80000000; // the top bit marks invalid ranks
    u32* Ranks = nullptr;
    u32* Ranks2 = nullptr;
    u32 TotalCalls = 0;
    u32 NbHits = 0;
    bool DeleteRanks = true;
};

// a chain of memory blocks. words and floats are stored big endian, as on the console.
class CustomArray
{
public:
    explicit CustomArray(u32 startSize = 0x1000, const void* input = nullptr);
    explicit CustomArray(const char* fileName);
    CustomArray(const CustomArray&) = delete;
    CustomArray& operator=(const CustomArray&) = delete;
    ~CustomArray();

    CustomArray& Store(u8 value);
    CustomArray& Store(u16 value);
    CustomArray& Store(u32 value);
    CustomArray& Store(f32 value);
    CustomArray& Store(const void* buffer, u32 size);
    CustomArray& StoreBit(bool bit);
    // the low bits of value, highest first.
    void StoreBits(u32 value, u32 count);
    CustomArray& EndBits();

    u8 GetByte();
    u16 GetWord();
    u32 GetDword();
    u8* GetBytes(u32 size);
    bool GetBit();
    u32 GetBits(u32 count);

    // moves the position in the current block, for reading and for filling it by hand.
    void SetSize(u32 size);
    u32 GetOffset() const;
    void* Collapse(void* destination = nullptr);
    void* GetCurrentAddress() const { return Current->Item + Current->Size; }
    bool ExportToDisk(FILE* file);
    bool ExportToDisk(const char* fileName, const char* access = nullptr);

private:
    struct Block
    {
        u8* Item;
        u32 Size;
        u32 Max;
        Block* Next;
    };

    void Init(u32 startSize, const void* input, FILE* file, u32 usedSize);
    bool NewBlock(Block* previous, u32 size);
    static bool SaveBlock(const Block* block, FILE* file);
    u8* Advance(u32 size);
    u8* Take(u32 size);

    Block* Current = nullptr;
    Block* First = nullptr;
    void* Collapsed = nullptr;
    void** Addresses = nullptr;
    u8* LastAddress = nullptr;
    u8 BitCount = 0; // written bits, or the mask of the next bit to read
    u8 BitMask = 0;
};

NxReal IcePointTriangleSqrDist(const NxVec3& point, const NxVec3& p0, const NxVec3& p1, const NxVec3& p2, NxReal* s, NxReal* t);
int IceRand();
