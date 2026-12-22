// FaceFX's memory: the allocation policy and the pools of small blocks (828f0b00..828f1100).
#pragma once

#include "Decomp.h"

namespace OC3Ent {
namespace Face {

// where FaceFX gets its memory (82bb4c70..82bb4c80)
struct FxMemoryAllocationPolicy {
    // 828f0b00
    FxMemoryAllocationPolicy(s32 type, u8 usePools, void* (*allocate)(size_t), void* (*allocateDebug)(size_t),
                             void (*free)(void*, size_t))
        : AllocationType(type), UseMemoryPools(usePools), Allocate(allocate), AllocateDebug(allocateDebug), Free(free)
    {
    }

    // 0 operator new and delete (the engine's heap), 1 the crt's malloc and free, others the functions given
    s32 AllocationType;                         // 0x00
    u8 UseMemoryPools;                          // 0x04: blocks up to 0x80 bytes come from the pools
    void* (*Allocate)(size_t size);             // 0x08
    void* (*AllocateDebug)(size_t size);        // 0x0c
    void (*Free)(void* memory, size_t size);    // 0x10
};

// a run of equal blocks; a free block's first byte holds the next free block's index (0x10 bytes)
struct FxChunk {
    // 828f0bf8: room for count blocks of a size, all free
    void Init(u32 blockSize, u8 count);
    // 828f0b38: the blocks given back
    void Release();

    u8* Data;              // 0x00
    u32 Size;              // 0x04: the bytes held
    u8 FirstAvailable;     // 0x08
    u8 BlocksAvailable;    // 0x09
    FxChunk* Next;         // 0x0c
};

// the chunks of one block size (0x0c bytes)
struct FxFixedAllocator {
    // 828f0da8: as many blocks of a size as fit in 4 KB (at most 255), one chunk made
    void Init(u32 blockSize);
    // 828f0b90: every chunk released and freed
    void Destroy();

    u32 BlockSize;         // 0x00
    u8 BlocksPerChunk;     // 0x04
    FxChunk* Chunks;       // 0x08
};

// 82bb4c70: the policy in force
extern FxMemoryAllocationPolicy GFxMemoryPolicy;
// 82bd2590: the pools for blocks of 8 to 0x80 bytes
extern FxFixedAllocator GFxMemoryPools[16];

// 828f0e38: the policy taken (the defaults for the first two types) and the pools made when it asks for them
void FxMemoryStartup(const FxMemoryAllocationPolicy* policy);
// 828f0c70: the pools freed
void FxMemoryShutdown();
// 828f0fc8: a block from the first pool large enough, else from the policy
void* FxAlloc(size_t size);
// 828f0cd0: a block given back to the pool it came from, else to the policy
void FxFree(void* memory, size_t size);

} // namespace Face
} // namespace OC3Ent
