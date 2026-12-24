// allocators.
#pragma once

#include <mutex>

#include "UnMemory.h"

// memory from the system in pages of 64 kb. every address it gives lies in one range of 4 gb that starts at Base, which is 0 on the
// console: the allocator below finds the pool of a pointer by its offset in the range.
namespace SystemPages {
enum ECache { CACHE_Normal, CACHE_NoCache, CACHE_WriteCombine };

extern BYTE* Base;
void* Allocate(DWORD bytes);                         // 82612770
void Free(void* memory);                             // 82612658
void* AllocatePhysical(DWORD bytes, ECache cache);   // 826126c0, 82612748
void FreePhysical(void* memory);                     // 82612758
}

// remembers what came from the system (0x28004 bytes on the console)
class FPageAllocator {
public:
    struct FEntry {
        void* Base;
        DWORD Size;
        DWORD Used : 1;
        DWORD Pooled : 1;
        DWORD Physical : 1;
        DWORD WriteCombine : 1;
        DWORD NoCache : 1;
        FEntry* Next;   // 0x0c, in the list of free entries
        FEntry** Link;  // 0x10, where that list points at this one
    };

    FPageAllocator();
    // the entry is there even when its Base is null
    FEntry* Allocate(DWORD bytes, UBOOL physical, UBOOL pooled, DWORD cacheMode); // 82214b58
    void Free(FEntry* entry, UBOOL physical);                                    // 82214c70
    void GetTotals(DWORD& virtualBytes, DWORD& physicalBytes) const;             // 82214d08

private:
    // one for each page the host has. the console has 8192, the pages of its 512 MB, but pointers take twice the room here
    static constexpr INT NumEntries = 65536;
    FEntry Entries[NumEntries];
    FEntry* FirstFree;
};

// keeps small blocks of one size together in pools of 64 kb (0x4916c bytes, 820bc2e8)
class FMallocXenon : public FMalloc {
public:
    void* Malloc(DWORD count, DWORD alignment) override;
    void* Realloc(void* original, DWORD count, DWORD alignment) override;
    void Free(void* original) override;
    void* PhysicalAlloc(DWORD count, DWORD cacheMode) override;
    void PhysicalFree(void* original) override;
    void OutOfMemory(DWORD size, DWORD alignment) override;
    void HeapCheck() override {} // walks the lists and looks at nothing
    void Init() override;
    void GetAllocationInfo(DWORD& virtualBytes, DWORD& physicalBytes) override;

private:
    static constexpr DWORD MaxPooled = 0x8000;
    static constexpr DWORD PageSize = 0x10000;
    static constexpr INT PoolCount = 42;
    static constexpr INT NumGroups = 4; // physical memory by its cache mode, then normal memory

    // a run of free blocks, kept in the first of them. 8 bytes, the size of the smallest block.
    struct FFreeBlocks {
        DWORD Next; // offset from the start of the range of addresses. 0 for none.
        DWORD Blocks;
    };
    struct FPool;
    struct FPoolTable {
        UBOOL Physical;   // 0x00
        DWORD CacheMode;  // 0x04
        FPool* First;     // 0x08, with room
        FPool* Exhausted; // 0x0c
        DWORD BlockSize;  // 0x10
    };
    // one allocation from the system (0x20 bytes)
    struct FPool {
        DWORD Bytes;                   // 0x00
        DWORD SystemBytes;             // 0x04
        DWORD Taken;                   // 0x08, blocks in use
        FPoolTable* Table;             // 0x0c
        FFreeBlocks* FirstFree;        // 0x10
        FPageAllocator::FEntry* Entry; // 0x14
        FPool* Next;                   // 0x18
        FPool** Link;                  // 0x1c

        void Unlink();
        void LinkBefore(FPool*& first);
    };

    FPoolTable& TableFor(DWORD count, UBOOL physical, DWORD cacheMode);
    FPool& PoolOf(const void* memory) const;
    // the same, and makes the pools of that 16 mb the first time
    FPool& MakePoolOf(const void* memory);

    FPoolTable Tables[NumGroups][PoolCount]; // 0x04
    FPoolTable SystemTable;                  // 0xd24, for what is too big for a pool
    FPool* Pools[256];                       // 0xd38, by the top byte of the address
    INT SizeToTable[MaxPooled + 1];          // 0x1138
    UBOOL Initialized;                       // 0x2113c
    FPageAllocator Pages;                    // 0x21160
    UBOOL UsePhysical;                       // 0x49164, for the call that is running
    DWORD PhysicalCacheMode;                 // 0x49168
};

// lets one thread at a time into an allocator (0x28 bytes, 820bc330)
class FMallocThreadSafeProxy : public FMalloc {
    template <class F> auto Locked(F call)
    {
        std::lock_guard<std::recursive_mutex> lock(Mutex);
        return call();
    }

public:
    explicit FMallocThreadSafeProxy(FMalloc* used) : Used(used) {}

    UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) override { return Locked([&] { return Used->Exec(cmd, ar); }); }
    void* Malloc(DWORD count, DWORD alignment) override { return Locked([&] { return Used->Malloc(count, alignment); }); }
    void* Realloc(void* original, DWORD count, DWORD alignment) override { return Locked([&] { return Used->Realloc(original, count, alignment); }); }
    void Free(void* original) override { Locked([&] { Used->Free(original); }); }
    void* PhysicalAlloc(DWORD count, DWORD cacheMode) override { return Locked([&] { return Used->PhysicalAlloc(count, cacheMode); }); }
    void PhysicalFree(void* original) override { Locked([&] { Used->PhysicalFree(original); }); }
    void OutOfMemory(DWORD size, DWORD alignment) override { Locked([&] { Used->OutOfMemory(size, alignment); }); }
    void HeapCheck() override { Locked([&] { Used->HeapCheck(); }); }
    void Init() override { Locked([&] { Used->Init(); }); }
    void GetAllocationInfo(DWORD& virtualBytes, DWORD& physicalBytes) override { Locked([&] { Used->GetAllocationInfo(virtualBytes, physicalBytes); }); }

private:
    FMalloc* Used;              // 0x04
    std::recursive_mutex Mutex; // 0x08
};
