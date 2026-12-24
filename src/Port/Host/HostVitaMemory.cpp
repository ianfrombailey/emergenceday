// the vita's memory: one block of main memory, taken at the start, which the gpu reads in place. the game's allocator, the
// graphics and what does not fit in newlib's heap all take 64 KB pages of it.
#if defined(__vita__)

#include <malloc.h>
#include <psp2/kernel/sysmem.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>

#include "HostCensus.h"
#include "HostVita.h"
#include "PortLock.h"
#include "UnMalloc.h"

extern "C" unsigned int _newlib_heap_size_user; // (VitaApp.cpp)

namespace {

constexpr size_t Megabyte = 1024 * 1024;

enum EOwner : BYTE { OWNER_Game, OWNER_Physical, OWNER_Graphics, OWNER_Overflow, OWNER_Newlib, OWNER_Max };
const char* const OwnerNames[OWNER_Max] = {"game", "game, for the gpu", "lent to the graphics", "vitaGL's overflow", "newlib's overflow"};

// where the block lies, 0 until it is made: a free asks before, and must not be what makes it (the dev settings are not read yet)
std::atomic<uintptr_t> GStart{0}, GEnd{0};
std::atomic<unsigned> GNewlibBlocks{0};
bool InBlock(const void* memory)
{
    const uintptr_t at = reinterpret_cast<uintptr_t>(memory);
    return at >= GStart.load(std::memory_order_relaxed) && at < GEnd.load(std::memory_order_relaxed);
}

class FPageRange {
public:
    static constexpr size_t PageSize = 0x10000;

    FPageRange()
    {
        const char* const megabytes = std::getenv("EDAY_ARENA_MB");
        Bytes = static_cast<size_t>(megabytes ? std::atoi(megabytes) : 260) * Megabyte;
        SceUID block = Take(Bytes);
        // the console has less than the emulator: the largest block there is, less what vitaGL and the system still need
        if (block < 0) {
            constexpr size_t step = 8 * Megabyte, leftOver = 24 * Megabyte, smallest = 96 * Megabyte;
            while (block < 0 && Bytes > smallest) {
                Bytes -= step;
                block = Take(Bytes);
            }
            if (block >= 0) {
                sceKernelFreeMemBlock(block);
                Bytes -= leftOver;
                block = Take(Bytes);
            }
        }
        // (nothing is printed here: the log's thread frees memory, which asks this object while it is being made)
        void* memory = nullptr;
        if (block < 0 || sceKernelGetMemBlockBase(block, &memory) < 0) {
            Bytes = 0;
            return;
        }
        Start = static_cast<BYTE*>(memory);
        // the first page starts at or after the block. page 0 lies before it and is never given out: an offset of 0 means none
        BYTE* const first = reinterpret_cast<BYTE*>((reinterpret_cast<uintptr_t>(Start) + PageSize - 1) & ~(PageSize - 1));
        SystemPages::Base = first - PageSize;
        EndPage = static_cast<DWORD>((Start + Bytes - first) / PageSize) + 1;
        GEnd = reinterpret_cast<uintptr_t>(Start) + Bytes;
        GStart = reinterpret_cast<uintptr_t>(Start);
    }

    // single pages (the small blocks' pools) come from the top and larger blocks from the bottom, so the small ones do not
    // cut up the room of the large. keep: bytes that stay free, or the request is refused
    void* Allocate(size_t bytes, EOwner owner, size_t keep = 0)
    {
        const DWORD count = static_cast<DWORD>((std::max<size_t>(bytes, 1) + PageSize - 1) / PageSize);
        DWORD first = 0;
        {
            const std::lock_guard<port::Lock> lock(Lock);
            if (Used + count + keep / PageSize > EndPage - 1)
                return nullptr;
            if (count == 1) {
                for (DWORD page = EndPage - 1; page > 0 && !first; page -= Blocks[page] ? Blocks[page] : 1)
                    if (!Blocks[page])
                        first = page;
            } else {
                DWORD run = 0;
                for (DWORD page = 1; page < EndPage && !first;) {
                    if (Blocks[page]) {
                        page += Blocks[page];
                        run = 0;
                    } else if (++run == count) {
                        first = page + 1 - count;
                    } else {
                        page++;
                    }
                }
            }
            if (!first)
                return nullptr;
            // a block's length stands at both its ends, for the walks from either side
            Blocks[first] = Blocks[first + count - 1] = static_cast<u16>(count);
            Heads[first] = static_cast<BYTE>(owner + 1);
            Used += count;
            Peak = std::max(Peak, Used);
            OwnedPages[owner] += count;
        }
        CENSUS_ADD("system/memory", "page range: bytes taken", count * PageSize);
        // the system's memory is zero, as the console's
        void* const memory = SystemPages::Base + first * PageSize;
        std::memset(memory, 0, count * PageSize);
        return memory;
    }

    // false for memory that is not the start of a block
    bool Free(void* memory)
    {
        const std::lock_guard<port::Lock> lock(Lock);
        const DWORD count = CountAt(memory);
        if (!count)
            return false;
        const DWORD page = PageOf(memory);
        OwnedPages[Heads[page] - 1] -= count;
        Heads[page] = 0;
        Blocks[page] = Blocks[page + count - 1] = 0;
        Used -= count;
        return true;
    }
    size_t SizeOf(const void* memory)
    {
        const std::lock_guard<port::Lock> lock(Lock);
        return CountAt(memory) * PageSize;
    }
    void Report(const char* when)
    {
        DWORD owned[OWNER_Max], used, peak, largest = 0;
        {
            const std::lock_guard<port::Lock> lock(Lock);
            std::copy(std::begin(OwnedPages), std::end(OwnedPages), owned);
            used = Used;
            peak = Peak;
            DWORD run = 0;
            for (DWORD page = 1; page < EndPage;) {
                run = Blocks[page] ? 0 : run + 1;
                largest = std::max(largest, run);
                page += Blocks[page] ? Blocks[page] : 1;
            }
        }
        char line[320];
        int at = std::snprintf(line, sizeof(line), "memory (%s): page range %u of %u KB used, peak %u KB, largest free piece %u KB;", when, used * 64,
                               (EndPage - 1) * 64, peak * 64, largest * 64);
        for (int i = 0; i < OWNER_Max && at < static_cast<int>(sizeof(line)); i++)
            at += std::snprintf(line + at, sizeof(line) - at, " %s %u KB%s", OwnerNames[i], owned[i] * 64, i + 1 < OWNER_Max ? "," : "");
        std::fprintf(stderr, "%s\n", line);
    }

    BYTE* Start = nullptr;
    size_t Bytes = 0;

private:
    static constexpr DWORD MaxPages = 0x2000;

    static SceUID Take(size_t bytes) { return sceKernelAllocMemBlock("game memory", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, bytes, nullptr); }
    static DWORD PageOf(const void* memory) { return static_cast<DWORD>((static_cast<const BYTE*>(memory) - SystemPages::Base) / PageSize); }
    DWORD CountAt(const void* memory) const
    {
        if (!InBlock(memory) || (static_cast<const BYTE*>(memory) - SystemPages::Base) % PageSize)
            return 0;
        const DWORD page = PageOf(memory);
        return page < EndPage && Heads[page] ? Blocks[page] : 0;
    }

    port::Lock Lock;
    DWORD EndPage = 1;
    DWORD Used = 0, Peak = 0; // pages
    DWORD OwnedPages[OWNER_Max] = {};
    u16 Blocks[MaxPages] = {};
    BYTE Heads[MaxPages] = {}; // the owner + 1 at a block's first page
};

FPageRange& PageRange()
{
    static auto& range = *new (std::calloc(1, sizeof(FPageRange))) FPageRange;
    return range;
}

}

void* SystemPages::Allocate(DWORD bytes) { return PageRange().Allocate(bytes, OWNER_Game); }
void SystemPages::Free(void* memory)
{
    if (memory && !PageRange().Free(memory))
        std::fprintf(stderr, "a free of pages at %p that are not taken, from %p\n", memory, __builtin_return_address(0));
}
void* SystemPages::AllocatePhysical(DWORD bytes, ECache) { return PageRange().Allocate(bytes, OWNER_Physical); }
void SystemPages::FreePhysical(void* memory) { Free(memory); }

namespace host {

void (*GTakeBackVideo)() = nullptr;

void GameBlock(void** base, size_t* size)
{
    *base = PageRange().Start;
    *size = PageRange().Bytes;
}
void TextureBlock(void** base, size_t* size)
{
    struct FBlock {
        void* Base = nullptr;
        size_t Bytes = 0;
        FBlock()
        {
            const char* const megabytes = std::getenv("EDAY_TEXTURE_MB");
            Bytes = static_cast<size_t>(megabytes ? std::atoi(megabytes) : 72) * Megabyte;
            const SceUID block = Bytes ? sceKernelAllocMemBlock("texture pool", SCE_KERNEL_MEMBLOCK_TYPE_USER_CDRAM_RW, Bytes, nullptr) : -1;
            if (block < 0 || sceKernelGetMemBlockBase(block, &Base) < 0) {
                Base = nullptr;
                Bytes = 0;
            }
        }
    };
    static const FBlock block;
    *base = block.Base;
    *size = block.Bytes;
}
void ReportMemory(const char* when) { PageRange().Report(when); }

// the graphics may borrow what the game does not use, never its last 24 MB
void* LendBlock(size_t size) { return PageRange().Allocate(size, OWNER_Graphics, 24 * Megabyte); }
void FreeLentBlock(void* block) { PageRange().Free(block); }
// for vitaGL when its own pools are full: a failed allocation there is a scene that never begins
void* OverflowBlock(size_t size, size_t alignment)
{
    return alignment <= FPageRange::PageSize ? PageRange().Allocate(size, OWNER_Overflow, 8 * Megabyte) : nullptr;
}

// what newlib's heap could not give (VitaApp.cpp)
void* LastResortBlock(size_t size)
{
    void* const block = PageRange().Allocate(size, OWNER_Newlib);
    if (block)
        GNewlibBlocks++;
    return block;
}
size_t LastResortSize(void* block) { return InBlock(block) ? PageRange().SizeOf(block) : 0; }
bool FreeLastResort(void* block)
{
    if (!InBlock(block))
        return false;
    if (PageRange().Free(block)) {
        GNewlibBlocks--;
    } else {
        // newlib would break its heap with it
        static std::atomic<unsigned> told;
        if (told++ < 16)
            std::fprintf(stderr, "a free of the game's memory %p from %p: left out\n", block, __builtin_return_address(0));
    }
    return true;
}
unsigned LastResortBlocks() { return GNewlibBlocks; }

bool NewlibWanted(size_t bytes)
{
    const struct mallinfo heap = mallinfo();
    return _newlib_heap_size_user - heap.uordblks < bytes;
}

}

#endif
