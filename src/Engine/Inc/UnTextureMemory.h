// the memory of the textures: one large block that is taken at the start and handed out in parts.
#pragma once

#include <atomic>
#include <unordered_map>

#include "UnTemplate.h"

// gives out the smallest free part that is large enough. it never writes into the memory it manages. (0x40 bytes, 82bfac20)
class FBestFitAllocator {
public:
    ~FBestFitAllocator();
    void Initialize(BYTE* base, INT size, INT alignment);
    UBOOL IsInitialized() const { return MemoryBase != nullptr; }
    void* Allocate(INT size); // 82587a70, null when no part is large enough
    void Free(void* memory);  // 82587c48

    INT GetAllocatedSize() const { return AllocatedSize; }
    INT GetAvailableSize() const { return AvailableSize; }
    INT GetMemorySize() const { return MemorySize; }

private:
    // a part of the memory, in a list of all by address and, when it is free, in a second one (0x24 bytes)
    struct FMemoryChunk {
        BYTE* Base;                         // 0x00
        INT Size;                           // 0x04
        UBOOL bIsAvailable = 0;             // 0x08
        FMemoryChunk* PreviousChunk = nullptr;     // 0x14
        FMemoryChunk* NextChunk = nullptr;         // 0x18
        FMemoryChunk* PreviousFreeChunk = nullptr; // 0x1c
        FMemoryChunk* NextFreeChunk = nullptr;     // 0x20
    };
    void AddChunk(BYTE* base, INT size, FMemoryChunk* after); // 825879c8, as a free one
    void LinkFree(FMemoryChunk* chunk);
    void UnlinkFree(FMemoryChunk* chunk);
    void FreeChunk(FMemoryChunk* chunk);            // 82587d68, joins it with free neighbours
    FMemoryChunk* DeleteChunk(FMemoryChunk* chunk); // 82587e78, returns the one behind it

    INT MemorySize = 0;                    // 0x00
    BYTE* MemoryBase = nullptr;            // 0x04
    INT AllocationAlignment = 1;           // 0x08, a power of two
    FMemoryChunk* FirstChunk = nullptr;    // 0x0c
    FMemoryChunk* FirstFreeChunk = nullptr; // 0x10
    std::atomic<INT> AllocatedSize{0};     // 0x1c
    std::atomic<INT> AvailableSize{0};     // 0x20
    std::unordered_map<void*, FMemoryChunk*> PointerToChunk; // 0x24
};

INT GetAvailableTextureMemory(); // what is free in the pool, the texture streamer goes by it

extern UBOOL GIsTexturePoolFull; // 82bfa0d8, a texture did not fit once

// where the memory of a texture came from
enum ETextureMemory { TM_Pool, TM_Own, TM_Shared };

// the pool has the size the settings ask for. a texture that does not fit gets memory of its own.
// a pool in the device's own memory only takes textures in the device's layout, the processor reads there slowly.
// bMayFail (port): null when neither the pool nor the game's memory has a piece, in place of the end of the game
BYTE* AllocateTextureMemory(DWORD size, ETextureMemory& source, UBOOL bHasDeviceLayout, UBOOL bMayFail = 0); // 82587f30
// the device may still read it: the memory is free after the next frame
void ReleaseTextureMemory(BYTE* memory, ETextureMemory source);  // 8257b560
