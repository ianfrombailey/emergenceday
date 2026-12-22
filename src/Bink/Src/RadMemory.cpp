#include "RadMemory.h"

#include <cstdlib>
#include <cstring>

namespace
{
RADMEMALLOC gUserMalloc;  // 82bca348
RADMEMFREE gUserFree;     // 82bca34c

u32 gPushedSize;              // 82c1f44c
u32 gPushedCount;             // 82c1f450
void*** gPushedPointers;      // 82c1f454
u32* gPushedSizes;            // 82c1f458
u32 gPushedCapacity;          // 82c1f45c
void** gFirstPointers[0x40];  // the tables before the first growth
u32 gFirstSizes[0x40];

// sits right before every block
struct BlockHeader
{
    void* Memory;
    RADMEMFREE Free;
};
}  // namespace

void* RadMalloc(u32 size)
{
    if (size == 0 || size == 0xffffffff)
        return nullptr;
    void* memory = gUserMalloc ? gUserMalloc(size + 0x40) : nullptr;
    RADMEMFREE release = gUserFree;
    if (memory == reinterpret_cast<void*>(static_cast<intptr_t>(-1)))
        return nullptr;
    if (!memory)
    {
        memory = std::malloc(size + 0x40);
        if (!memory)
            return nullptr;
        release = std::free;
    }
    u8* block = static_cast<u8*>(memory) + (0x40 - (reinterpret_cast<uintptr_t>(memory) & 0x1f));
    reinterpret_cast<BlockHeader*>(block)[-1] = {memory, release};
    return block;
}

void RadFree(void* memory)
{
    if (!memory)
        return;
    const BlockHeader header = static_cast<BlockHeader*>(memory)[-1];
    header.Free(header.Memory);
}

void RadPushMalloc(void** pointer, u32 size)
{
    if (!gPushedCapacity)
    {
        gPushedPointers = gFirstPointers;
        gPushedSizes = gFirstSizes;
        gPushedCapacity = 0x40;
    }
    if (gPushedCapacity == gPushedCount)
    {
        const u32 count = gPushedCapacity;
        void*** pointers = static_cast<void***>(RadMalloc(count * 2 * (sizeof(void**) + sizeof(u32))));
        u32* sizes = reinterpret_cast<u32*>(pointers + count * 2);
        std::memcpy(pointers, gPushedPointers, count * sizeof(void**));
        std::memcpy(sizes, gPushedSizes, count * sizeof(u32));
        if (count != 0x40)
            RadFree(gPushedPointers);
        gPushedPointers = pointers;
        gPushedSizes = sizes;
        gPushedCapacity = count * 2;
    }
    // the padding moves each block to its own cache line offset
    const u32 aligned = (size + 0x1f) & ~0x1fu;
    const u32 padded = ((((gPushedSize >> 5) - (aligned >> 5)) + 1) << 5 & 0x3e0) + aligned;
    gPushedPointers[gPushedCount] = pointer;
    gPushedSizes[gPushedCount] = padded;
    ++gPushedCount;
    gPushedSize += padded;
}

u32 RadPushedSize()
{
    return gPushedSize;
}

void* RadPopMalloc(u32 size)
{
    const u32 aligned = (size + 0x1f) & ~0x1fu;
    u8* memory = static_cast<u8*>(RadMalloc(gPushedSize + aligned));
    gPushedSize = 0;
    if (memory)
    {
        u8* block = memory + aligned;
        for (u32 i = 0; i < gPushedCount; ++i)
        {
            *gPushedPointers[i] = block;
            block += gPushedSizes[i];
        }
    }
    gPushedCount = 0;
    return memory;
}
