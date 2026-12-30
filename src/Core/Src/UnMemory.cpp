#include "UnMalloc.h"

#include <algorithm>
#include <iterator>
#include <cstdio>
#include <cstdlib>
#include <cstring>

FMalloc* GMalloc;
static UBOOL GIsOutOfMemory;           // 82c0e8c0

#if defined(__vita__)
FMalloc* MakeHostMalloc(); // HostVitaMemory.cpp
void appCreateMalloc() { GMalloc = MakeHostMalloc(); }
#elif defined(EDAY_SANITIZE)
// dev aid: every block from the system, so that the sanitizer sees each one's ends and when it was freed
extern "C" int __sanitizer_get_ownership(const volatile void*);
extern "C" size_t __sanitizer_get_allocated_size(const volatile void*);

class FMallocSanitized final : public FMallocXenon {
public:
    void* Malloc(DWORD count, DWORD alignment) override
    {
        void* memory = nullptr;
        return posix_memalign(&memory, std::max<size_t>(alignment, 16), count) ? nullptr : memory;
    }
    void* Realloc(void* original, DWORD count, DWORD alignment) override
    {
        if (!original)
            return Malloc(count, alignment);
        if (!count) {
            Free(original);
            return nullptr;
        }
        if (!__sanitizer_get_ownership(original))
            return FMallocXenon::Realloc(original, count, alignment);
        void* const moved = Malloc(count, alignment);
        std::memcpy(moved, original, std::min<size_t>(count, __sanitizer_get_allocated_size(original)));
        std::free(original);
        return moved;
    }
    void Free(void* original) override
    {
        if (!original || __sanitizer_get_ownership(original))
            std::free(original);
        else
            FMallocXenon::Free(original);
    }
};
void appCreateMalloc()
{
    FMalloc* const made = new (std::calloc(1, sizeof(FMallocSanitized))) FMallocSanitized;
    GMalloc = new (std::malloc(sizeof(FMallocThreadSafeProxy))) FMallocThreadSafeProxy(made);
    GMalloc->Init();
}
#else
void appCreateMalloc()
{
    // the allocator itself comes from the c library
    FMalloc* made = new (std::calloc(1, sizeof(FMallocXenon))) FMallocXenon;
    GMalloc = made;
    if (!made->IsInternallyThreadSafe())
        GMalloc = new (std::malloc(sizeof(FMallocThreadSafeProxy))) FMallocThreadSafeProxy(made);
    GMalloc->Init();
}
#endif

static FMalloc* GetMalloc()
{
    if (!GMalloc)
        appCreateMalloc();
    return GMalloc;
}

// 821702e0
void* appMalloc(DWORD count, DWORD alignment) { return GetMalloc()->Malloc(count, alignment); }

void* appRealloc(void* original, DWORD count, DWORD alignment) { return GetMalloc()->Realloc(original, count, alignment); }

// 82170268
void appFree(void* original) { GetMalloc()->Free(original); }

FPageAllocator::FPageAllocator() : FirstFree(nullptr)
{
    for (FEntry& entry : Entries) {
        entry = {};
        entry.Next = FirstFree;
        entry.Link = &FirstFree;
        if (FirstFree)
            FirstFree->Link = &entry.Next;
        FirstFree = &entry;
    }
}

FPageAllocator::FEntry* FPageAllocator::Allocate(DWORD bytes, UBOOL physical, UBOOL pooled, DWORD cacheMode)
{
    FEntry* entry = FirstFree;
    if (entry->Next)
        entry->Next->Link = entry->Link;
    *entry->Link = entry->Next;
    entry->Used = 1;
    entry->Pooled = pooled != 0;
    entry->Physical = physical != 0;
    entry->WriteCombine = physical && cacheMode == SystemPages::CACHE_WriteCombine;
    entry->NoCache = physical && cacheMode == SystemPages::CACHE_NoCache;
    entry->Size = bytes;
    entry->Base = physical ? SystemPages::AllocatePhysical(bytes, static_cast<SystemPages::ECache>(cacheMode))
                           : SystemPages::Allocate(bytes);
    return entry;
}

void FPageAllocator::Free(FEntry* entry, UBOOL physical)
{
    if (physical)
        SystemPages::FreePhysical(entry->Base);
    else
        SystemPages::Free(entry->Base);
    *entry = {};
    if (FirstFree)
        FirstFree->Link = &entry->Next;
    entry->Next = FirstFree;
    entry->Link = &FirstFree;
    FirstFree = entry;
}

void FPageAllocator::GetTotals(DWORD& virtualBytes, DWORD& physicalBytes) const
{
    virtualBytes = physicalBytes = 0;
    for (const FEntry& entry : Entries)
        if (entry.Used)
            (entry.Physical ? physicalBytes : virtualBytes) += entry.Size;
}

void FMallocXenon::FPool::Unlink()
{
    if (Next)
        Next->Link = Link;
    *Link = Next;
}

void FMallocXenon::FPool::LinkBefore(FPool*& first)
{
    if (first)
        first->Link = &Next;
    Link = &first;
    Next = first;
    first = this;
}

FMallocXenon::FPoolTable& FMallocXenon::TableFor(DWORD count, UBOOL physical, DWORD cacheMode)
{
    return Tables[physical ? cacheMode : NumGroups - 1][SizeToTable[count]];
}

FMallocXenon::FPool& FMallocXenon::PoolOf(const void* memory) const
{
    const DWORD offset = static_cast<DWORD>(static_cast<const BYTE*>(memory) - SystemPages::Base);
    return Pools[offset >> 24][offset >> 16 & 0xff];
}

FMallocXenon::FPool& FMallocXenon::MakePoolOf(const void* memory)
{
    FPool*& pools = Pools[static_cast<DWORD>(static_cast<const BYTE*>(memory) - SystemPages::Base) >> 24];
    if (!pools) {
        pools = static_cast<FPool*>(Pages.Allocate(256 * sizeof(FPool), 0, 1, 0)->Base);
        if (!pools)
            OutOfMemory(1, 0);
    }
    return PoolOf(memory);
}

// 82215648
void FMallocXenon::Init()
{
    Initialized = 1;
    UsePhysical = 0;
    PhysicalCacheMode = 0;
    SystemTable = { -1, NumGroups, nullptr, nullptr, 0 };
    for (INT group = 0; group < NumGroups; group++) {
        FPoolTable* tables = Tables[group];
        for (INT i = 0; i < PoolCount; i++) {
            DWORD size = 8;
            if (i >= 5)
                size = (4 + (i - 1 & 3)) << (1 + (i + 7 >> 2));
            else if (i >= 1)
                size = (8 << (i + 1 >> 2)) + (2 << i);
            tables[i] = { group != NumGroups - 1, static_cast<DWORD>(group), nullptr, nullptr, size };
        }
        INT i = 0;
        for (DWORD size = 0; size <= MaxPooled; size++) {
            while (tables[i].BlockSize < size)
                i++;
            SizeToTable[size] = i;
        }
    }
    std::fill(std::begin(Pools), std::end(Pools), nullptr);
}

// 82214e20
void FMallocXenon::OutOfMemory(DWORD size, DWORD alignment)
{
    // the console writes to address 0 to stop, and to 3 when it got here twice
    GIsOutOfMemory = 1;
    std::fprintf(stderr, "out of memory: %u bytes, alignment %u\n", static_cast<unsigned>(size), static_cast<unsigned>(alignment));
    abort();
}

// 82214f50
void* FMallocXenon::Malloc(DWORD count, DWORD alignment)
{
    if (count > MaxPooled) {
        FPageAllocator::FEntry* entry = Pages.Allocate(count, UsePhysical, 0, PhysicalCacheMode);
        if (!entry->Base)
            OutOfMemory(count, alignment);
        FPool& pool = MakePoolOf(entry->Base);
        pool.Bytes = count;
        pool.SystemBytes = (count + PageSize - 1) & ~(PageSize - 1);
        pool.Table = &SystemTable;
        pool.Entry = entry;
        return entry->Base;
    }

    FPoolTable& table = TableFor(count, UsePhysical, PhysicalCacheMode);
    FPool* pool = table.First;
    if (!pool) {
        const DWORD blocks = PageSize / table.BlockSize;
        const DWORD bytes = blocks * table.BlockSize;
        FPageAllocator::FEntry* entry = Pages.Allocate(bytes, UsePhysical, 1, PhysicalCacheMode);
        FFreeBlocks* free = static_cast<FFreeBlocks*>(entry->Base);
        if (!free)
            OutOfMemory(bytes, alignment);
        pool = &MakePoolOf(free);
        pool->LinkBefore(table.First);
        pool->Bytes = bytes;
        pool->SystemBytes = (bytes + PageSize - 1) & ~(PageSize - 1);
        pool->Taken = 0;
        pool->Table = &table;
        pool->FirstFree = free;
        pool->Entry = entry;
        free->Blocks = blocks;
        free->Next = 0;
    }
    // blocks are taken from the end of a run
    pool->Taken++;
    FFreeBlocks* free = pool->FirstFree;
    BYTE* memory = reinterpret_cast<BYTE*>(free) + --free->Blocks * table.BlockSize;
    if (!free->Blocks) {
        pool->FirstFree = free->Next ? reinterpret_cast<FFreeBlocks*>(SystemPages::Base + free->Next) : nullptr;
        if (!pool->FirstFree) {
            pool->Unlink();
            pool->LinkBefore(table.Exhausted);
        }
    }
    return memory;
}

// 822153f0
void FMallocXenon::Free(void* original)
{
    if (!original)
        return;
    FPool& pool = PoolOf(original);
    FPoolTable* table = pool.Table;
    if (table == &SystemTable) {
        Pages.Free(pool.Entry, UsePhysical);
        return;
    }
    if (!pool.FirstFree) {
        pool.Unlink();
        pool.LinkBefore(table->First);
    }
    FFreeBlocks* free = static_cast<FFreeBlocks*>(original);
    free->Blocks = 1;
    free->Next = pool.FirstFree ? static_cast<DWORD>(reinterpret_cast<BYTE*>(pool.FirstFree) - SystemPages::Base) : 0;
    pool.FirstFree = free;
    if (!--pool.Taken) {
        pool.Unlink();
        Pages.Free(pool.Entry, table->Physical);
    }
}

// 822151f8
void* FMallocXenon::Realloc(void* original, DWORD count, DWORD alignment)
{
    if (!original)
        return Malloc(count, alignment);
    if (!count) {
        Free(original);
        return nullptr;
    }
    FPool& pool = PoolOf(original);
    DWORD held;
    if (pool.Table != &SystemTable) {
        held = pool.Table->BlockSize;
        if (count <= held && &TableFor(count, pool.Table->Physical, pool.Table->CacheMode) == pool.Table)
            return original;
    } else {
        // stays in place unless a third or more would go to waste
        if (count <= pool.SystemBytes && count * 3 >= pool.SystemBytes * 2) {
            pool.Bytes = count;
            return original;
        }
        held = pool.Bytes;
    }
    void* moved = Malloc(count, alignment);
    memcpy(moved, original, std::min(count, held));
    Free(original);
    return moved;
}

// 822154f8
void* FMallocXenon::PhysicalAlloc(DWORD count, DWORD cacheMode)
{
    UsePhysical = 1;
    PhysicalCacheMode = cacheMode;
    void* memory = Malloc(count, DEFAULT_ALIGNMENT);
    UsePhysical = 0;
    PhysicalCacheMode = 0;
    return memory;
}

// 82215568
void FMallocXenon::PhysicalFree(void* original)
{
    UsePhysical = 1;
    Free(original);
    UsePhysical = 0;
}

void FMallocXenon::GetAllocationInfo(DWORD& virtualBytes, DWORD& physicalBytes) { Pages.GetTotals(virtualBytes, physicalBytes); }
