#include "UnTextureMemory.h"

#include <cstdlib>

#include "PortCensus.h"

#include "EngineXdk.h"
#include "UnConfig.h"
#include "UnMemory.h"
#include "UnRHI.h"
#include "UnShader.h"
#include "UnSystem.h"

extern FCommandContextRHI* GDirect3DDevice;

UBOOL GIsTexturePoolFull;

FBestFitAllocator::~FBestFitAllocator()
{
    while (FirstChunk) {
        FMemoryChunk* const chunk = FirstChunk;
        FirstChunk = chunk->NextChunk;
        delete chunk;
    }
}
void FBestFitAllocator::Initialize(BYTE* base, INT size, INT alignment)
{
    MemoryBase = base;
    MemorySize = size;
    AllocationAlignment = alignment;
    AvailableSize = size;
    AddChunk(base, size, nullptr);
}
void FBestFitAllocator::LinkFree(FMemoryChunk* chunk)
{
    chunk->bIsAvailable = 1;
    chunk->PreviousFreeChunk = nullptr;
    chunk->NextFreeChunk = FirstFreeChunk;
    if (FirstFreeChunk)
        FirstFreeChunk->PreviousFreeChunk = chunk;
    FirstFreeChunk = chunk;
}
void FBestFitAllocator::UnlinkFree(FMemoryChunk* chunk)
{
    chunk->bIsAvailable = 0;
    if (chunk->PreviousFreeChunk)
        chunk->PreviousFreeChunk->NextFreeChunk = chunk->NextFreeChunk;
    else
        FirstFreeChunk = chunk->NextFreeChunk;
    if (chunk->NextFreeChunk)
        chunk->NextFreeChunk->PreviousFreeChunk = chunk->PreviousFreeChunk;
    chunk->PreviousFreeChunk = nullptr;
    chunk->NextFreeChunk = nullptr;
}
void FBestFitAllocator::AddChunk(BYTE* base, INT size, FMemoryChunk* after)
{
    FMemoryChunk* const chunk = new FMemoryChunk;
    chunk->Base = base;
    chunk->Size = size;
    if (after) {
        chunk->NextChunk = after->NextChunk;
        chunk->PreviousChunk = after;
        after->NextChunk = chunk;
        if (chunk->NextChunk)
            chunk->NextChunk->PreviousChunk = chunk;
    } else {
        FirstChunk = chunk;
    }
    LinkFree(chunk);
}
void* FBestFitAllocator::Allocate(INT size)
{
    size = (size + AllocationAlignment - 1) & ~(AllocationAlignment - 1);
    FMemoryChunk* best = nullptr;
    for (FMemoryChunk* chunk = FirstFreeChunk; chunk; chunk = chunk->NextFreeChunk) {
        if (size > chunk->Size)
            continue;
        if (!best || chunk->Size < best->Size)
            best = chunk;
        if (best->Size == size)
            break;
    }
    if (!best)
        return nullptr;

    UnlinkFree(best);
    if (size < best->Size) {
        AddChunk(best->Base + size, best->Size - size, best);
        best->Size = size;
    }
    AllocatedSize += best->Size;
    AvailableSize -= best->Size;
    CENSUS_HOLD("memory/textures", "bytes of the texture pool in use", best->Size);
    PointerToChunk[best->Base] = best;
    return best->Base;
}
void FBestFitAllocator::Free(void* memory)
{
    const auto found = PointerToChunk.find(memory);
    FMemoryChunk* const chunk = found->second;
    PointerToChunk.erase(found);
    AllocatedSize -= chunk->Size;
    AvailableSize += chunk->Size;
    CENSUS_HOLD("memory/textures", "bytes of the texture pool in use", -chunk->Size);
    FreeChunk(chunk);
}
void FBestFitAllocator::FreeChunk(FMemoryChunk* chunk)
{
    LinkFree(chunk);
    FMemoryChunk* const previous = chunk->PreviousChunk;
    FMemoryChunk* const next = chunk->NextChunk;
    if (previous && previous->bIsAvailable) {
        // the one before takes this and what is free behind it
        do {
            if (!chunk->bIsAvailable)
                return;
            previous->Size += chunk->Size;
            chunk = DeleteChunk(chunk);
        } while (chunk);
    } else if (next && next->bIsAvailable) {
        next->Base -= chunk->Size;
        next->Size += chunk->Size;
        DeleteChunk(chunk);
    }
}
FBestFitAllocator::FMemoryChunk* FBestFitAllocator::DeleteChunk(FMemoryChunk* chunk)
{
    FMemoryChunk* const next = chunk->NextChunk;
    if (chunk->PreviousChunk)
        chunk->PreviousChunk->NextChunk = next;
    else
        FirstChunk = next;
    if (next)
        next->PreviousChunk = chunk->PreviousChunk;
    UnlinkFree(chunk);
    delete chunk;
    return next;
}

static FBestFitAllocator GTexturePool; // 82bfac20
static UBOOL GIsPoolInDeviceMemory;

// the sounds and the render targets have a part of the pool's memory, for which as much of the textures may go to main memory: the
// streaming has the same room with them there
static std::unordered_map<const BYTE*, DWORD> GTexturesBesidePool;
INT GTextureBytesBesidePool;

// port: all the room the streaming has (0 before the pool is made): the pool with the shares counted beside it
INT GetTextureMemoryRoom()
{
    if (!GTexturePool.IsInitialized())
        return 0;
    INT sounds = 0;
    if (GIsPoolInDeviceMemory)
        Xdk::GetSoundMemory(sounds);
    return GTexturePool.GetMemorySize() + sounds + (GIsPoolInDeviceMemory ? Xdk::GetTargetShare() : 0);
}

INT GetAvailableTextureMemory()
{
    INT sounds = 0;
    if (GIsPoolInDeviceMemory)
        Xdk::GetSoundMemory(sounds);
    return GTexturePool.GetAvailableSize() + sounds + (GIsPoolInDeviceMemory ? Xdk::GetTargetShare() : 0) - GTextureBytesBesidePool;
}

#if defined(__vita__)
namespace host {
void* TryGpuBlock(size_t bytes); // HostVita.h
}
static BYTE* OwnTextureMemory(DWORD size, UBOOL bMayFail)
{
    return static_cast<BYTE*>(bMayFail ? host::TryGpuBlock(size) : GMalloc->PhysicalAlloc(size, 1));
}
#else
static BYTE* OwnTextureMemory(DWORD size, UBOOL) { return static_cast<BYTE*>(GMalloc->PhysicalAlloc(size, 1)); }
#endif

BYTE* AllocateTextureMemory(DWORD size, ETextureMemory& source, UBOOL bHasDeviceLayout, UBOOL bMayFail)
{
#if defined(__vita__)
    // dev aid, EDAY_REFUSE_DETAIL=n: every nth request that may fail does, to see the game go on without
    if (bMayFail) {
        static const INT every = std::getenv("EDAY_REFUSE_DETAIL") ? std::atoi(std::getenv("EDAY_REFUSE_DETAIL")) : 0;
        static INT turn;
        if (every > 0 && ++turn % every == 0)
            return nullptr;
    }
#endif
    constexpr INT PageSize = 0x1000;
    if (!GTexturePool.IsInitialized()) {
        INT poolSize = 0; // in megabytes
        if (GConfig)
            GConfig->GetInt(TEXT("TextureStreaming"), TEXT("PoolSize"), poolSize, GEngineIni);
        poolSize *= 0x100000;
        if (BYTE* const memory = Xdk::GetTexturePool(poolSize)) {
            GIsPoolInDeviceMemory = 1;
            GTexturePool.Initialize(memory, poolSize, PageSize);
        } else {
            // on the console the page before the pool stands in for textures that do not fit
            BYTE* const own = static_cast<BYTE*>(GMalloc->PhysicalAlloc(poolSize + PageSize, 1));
            GTexturePool.Initialize(own + PageSize, poolSize, PageSize);
        }
    }
    if (bHasDeviceLayout || !GIsPoolInDeviceMemory) {
        source = TM_Pool;
        if (void* const memory = GTexturePool.Allocate(size))
            return static_cast<BYTE*>(memory);
        GIsTexturePoolFull = 1;
        CENSUS_ADD("memory/textures", "bytes the pool refused", size);
        CENSUS_ADD("memory/textures", "bytes the pool refused with as much free in pieces", static_cast<INT>(size) <= GTexturePool.GetAvailableSize() ? size : 0);
        CENSUS_OWNER("textures the pool had no room for");
        source = TM_Own;
        BYTE* const memory = OwnTextureMemory(size, bMayFail);
        if (!memory)
            return nullptr;
        GTexturesBesidePool[memory] = size;
        GTextureBytesBesidePool += static_cast<INT>(size);
        return memory;
    }
    CENSUS_OWNER("textures without the gpu's layout");
    source = TM_Own;
    return OwnTextureMemory(size, bMayFail);
}

struct FPendingTextureMemory {
    BYTE* Memory;          // 0x04
    ETextureMemory Source; // 0x08, two bits
    QWORD DevicePlace;     // the device reads it until it is past this place
};
static TArray<FPendingTextureMemory> GPendingTextureMemory[2]; // 82c0daac
static INT GPendingTextureMemoryIndex;                         // 82bfaa54, the list of this frame

void ReleaseTextureMemory(BYTE* memory, ETextureMemory source)
{
    if (memory)
        GPendingTextureMemory[GPendingTextureMemoryIndex].AddItem({memory, source, Xdk::GetDevicePlace()});
}

// the textures of a block that was given back, and the block (0x10 bytes)
struct FPendingSharedMemory {
    TArray<const FRHITexture*> Textures; // 0x00
    BYTE* Memory;                        // 0x0c, null when the entry can be used again
};
static TArray<FPendingSharedMemory> GPendingSharedMemory; // 82c0dac4

// 825889f0
static void ReleaseSharedMemory(const TArray<const FRHITexture*>& textures, BYTE* memory)
{
    INT index = 0;
    while (index < GPendingSharedMemory.Num() && GPendingSharedMemory(index).Memory)
        index++;
    if (index == GPendingSharedMemory.Num())
        GPendingSharedMemory.AddZeroed(1);
    GPendingSharedMemory(index).Textures = textures;
    GPendingSharedMemory(index).Memory = memory;
}
static UBOOL IsSetOnDevice(const FRHITexture* texture)
{
    if (GDirect3DDevice)
        for (const auto& sampler : GDirect3DDevice->Samplers)
            if (sampler.Texture == texture)
                return 1;
    return 0;
}
// 82588b08: a block goes when the device has let go of all its textures
static void ReleasePendingSharedMemory()
{
    INT numWaiting = 0;
    for (INT i = 0; i < GPendingSharedMemory.Num(); i++) {
        FPendingSharedMemory& pending = GPendingSharedMemory(i);
        if (!pending.Memory)
            continue;
        INT numSet = 0;
        for (INT j = 0; j < pending.Textures.Num(); j++) {
            if (!pending.Textures(j))
                continue;
            if (IsSetOnDevice(pending.Textures(j)))
                numSet++;
            else
                pending.Textures(j) = nullptr;
        }
        if (numSet) {
            numWaiting++;
            continue;
        }
        GMalloc->PhysicalFree(pending.Memory);
        pending.Textures.Empty();
        pending.Memory = nullptr;
    }
    if (!numWaiting)
        GPendingSharedMemory.Empty();
}

// 825888d0: what was given back in the frame before this one. what the device has not passed yet waits another frame.
void ReleasePendingResources()
{
    TArray<FPendingTextureMemory>& pending = GPendingTextureMemory[1 - GPendingTextureMemoryIndex];
    for (INT i = 0; i < pending.Num(); i++) {
        if (!Xdk::IsDevicePast(pending(i).DevicePlace)) {
            GPendingTextureMemory[GPendingTextureMemoryIndex].AddItem(pending(i));
            continue;
        }
        if (pending(i).Source == TM_Pool)
            GTexturePool.Free(pending(i).Memory);
        else if (pending(i).Source == TM_Own) {
            if (const auto beside = GTexturesBesidePool.find(pending(i).Memory); beside != GTexturesBesidePool.end()) {
                GTextureBytesBesidePool -= static_cast<INT>(beside->second);
                GTexturesBesidePool.erase(beside);
            }
            GMalloc->PhysicalFree(pending(i).Memory);
        }
    }
    pending.Empty();
    GPendingTextureMemoryIndex = 1 - GPendingTextureMemoryIndex;
    ReleasePendingSharedMemory();
}

// 8257b7a0
FRHISharedMemory::~FRHISharedMemory() { ReleaseSharedMemory(Textures, Memory); }
// 8257b198
FSharedMemoryRHIRef RHICreateSharedMemory(DWORD size)
{
    FRHISharedMemory* const shared = new FRHISharedMemory;
    shared->Memory = static_cast<BYTE*>(GMalloc->PhysicalAlloc(size, 1));
    shared->Size = shared->Memory ? size : 0;
    return shared;
}
