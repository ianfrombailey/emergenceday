#include "FxMemory.h"

#include <cstdlib>

#include <new>

namespace OC3Ent {
namespace Face {

FxMemoryAllocationPolicy GFxMemoryPolicy(0, 1, nullptr, nullptr, nullptr);
FxFixedAllocator GFxMemoryPools[16];

// 828f0b28 and 828f0b30: the engine's heap
static void* HeapAllocate(size_t size) { return ::operator new(size); }
static void HeapFree(void* memory, size_t) { ::operator delete(memory); }
// 828f0b18 and 828f0b20: the crt's
static void* CrtAllocate(size_t size) { return std::malloc(size); }
static void CrtFree(void* memory, size_t) { std::free(memory); }

void FxChunk::Init(u32 blockSize, u8 count)
{
    Size = count * blockSize;
    Data = static_cast<u8*>(GFxMemoryPolicy.Allocate(Size));
    BlocksAvailable = count;
    FirstAvailable = 0;
    u8* block = Data - blockSize;
    for (u32 i = 0; i != count; i = (i + 1) & 0xff) {
        block += blockSize;
        *block = static_cast<u8>(i + 1);
    }
}

void FxChunk::Release()
{
    GFxMemoryPolicy.Free(Data, Size);
    Data = nullptr;
    Size = 0;
    FirstAvailable = 0;
    BlocksAvailable = 0;
}

void FxFixedAllocator::Init(u32 blockSize)
{
    BlockSize = blockSize;
    u32 count = 0x1000 / blockSize;
    if (count >= 0x100)
        count = 0xff;
    else if (count == 0)
        count = blockSize * 8; // kept to a byte below, as the binary does
    BlocksPerChunk = static_cast<u8>(count);
    Chunks = static_cast<FxChunk*>(GFxMemoryPolicy.Allocate(sizeof(FxChunk)));
    Chunks->Next = nullptr;
    Chunks->Init(BlockSize, BlocksPerChunk);
}

void FxFixedAllocator::Destroy()
{
    FxChunk* chunk = Chunks;
    while (chunk) {
        chunk->Release();
        FxChunk* next = chunk->Next;
        GFxMemoryPolicy.Free(chunk, sizeof(FxChunk)); // 0x10
        chunk = next;
    }
    Chunks = nullptr;
    BlockSize = 0;
    BlocksPerChunk = 0;
}

void FxMemoryShutdown()
{
    if (!GFxMemoryPolicy.UseMemoryPools)
        return;
    for (FxFixedAllocator& pool : GFxMemoryPools)
        pool.Destroy();
}

void FxFree(void* memory, size_t size)
{
    if (!memory)
        return;
    if (GFxMemoryPolicy.UseMemoryPools) {
        for (FxFixedAllocator& pool : GFxMemoryPools) {
            if (size > pool.BlockSize)
                continue;
            u32 blockSize = pool.BlockSize;
            u32 span = pool.BlocksPerChunk * blockSize;
            u8* block = static_cast<u8*>(memory);
            FxChunk* chunk = pool.Chunks;
            while (chunk && (block < chunk->Data || chunk->Data + span <= block))
                chunk = chunk->Next;
            *block = chunk->FirstAvailable;
            chunk->FirstAvailable = static_cast<u8>(static_cast<u32>(block - chunk->Data) / blockSize);
            chunk->BlocksAvailable++;
            return;
        }
    }
    GFxMemoryPolicy.Free(memory, size);
}

void FxMemoryStartup(const FxMemoryAllocationPolicy* policy)
{
    if (policy != &GFxMemoryPolicy) {
        GFxMemoryPolicy.AllocationType = policy->AllocationType;
        GFxMemoryPolicy.UseMemoryPools = policy->UseMemoryPools;
        GFxMemoryPolicy.Allocate = policy->Allocate;
        GFxMemoryPolicy.AllocateDebug = policy->AllocateDebug;
        GFxMemoryPolicy.Free = policy->Free;
    }
    if (GFxMemoryPolicy.AllocationType == 0) {
        GFxMemoryPolicy.Allocate = HeapAllocate;
        GFxMemoryPolicy.AllocateDebug = HeapAllocate;
        GFxMemoryPolicy.Free = HeapFree;
    } else if (GFxMemoryPolicy.AllocationType == 1) {
        GFxMemoryPolicy.Allocate = CrtAllocate;
        GFxMemoryPolicy.AllocateDebug = CrtAllocate;
        GFxMemoryPolicy.Free = CrtFree;
    }
    if (GFxMemoryPolicy.UseMemoryPools) {
        for (u32 i = 0; i < 16; i++)
            GFxMemoryPools[i].Init((i + 1) * 8);
    }
}

void* FxAlloc(size_t size)
{
    if (GFxMemoryPolicy.UseMemoryPools) {
        for (FxFixedAllocator& pool : GFxMemoryPools) {
            if (size > pool.BlockSize)
                continue;
            FxChunk* previous = nullptr;
            FxChunk* chunk = pool.Chunks;
            while (chunk && !chunk->BlocksAvailable) {
                previous = chunk;
                chunk = chunk->Next;
            }
            if (!chunk) {
                chunk = static_cast<FxChunk*>(GFxMemoryPolicy.Allocate(sizeof(FxChunk)));
                chunk->Next = nullptr;
                previous->Next = chunk;
                chunk->Init(pool.BlockSize, pool.BlocksPerChunk);
                if (!chunk->BlocksAvailable)
                    return nullptr;
            }
            u8* block = chunk->Data + chunk->FirstAvailable * pool.BlockSize;
            u8 next = *block;
            chunk->BlocksAvailable--;
            chunk->FirstAvailable = next;
            return block;
        }
    }
    return GFxMemoryPolicy.Allocate(size);
}

} // namespace Face
} // namespace OC3Ent
