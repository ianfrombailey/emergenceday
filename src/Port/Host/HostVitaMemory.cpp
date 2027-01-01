// the vita's memory: one block of main memory, taken at the start, which the gpu reads in place. the game's allocator, the
// graphics and what does not fit in newlib's heap all take pages of it.
#if defined(__vita__)

#include <malloc.h>
#include <psp2/io/fcntl.h>
#include <psp2/kernel/clib.h>
#include <psp2/kernel/dmac.h>
#include <psp2/kernel/sysmem.h>
#include <psp2/kernel/threadmgr.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>

#include "UnClass.h"
#include "HostCensus.h"
#include "HostVita.h"
#include "PortLock.h"
#include "UnMalloc.h"

// frees of what is not taken. told with the memory's lock held, where the log's lock must not be asked for: the console's own print,
// and a line of the next report
static std::atomic<unsigned> GBadFrees;
static std::atomic<void*> GBadFree, GBadFrom;
static void TellBadFree(const char* line, void* memory, void* from)
{
    GBadFree = memory;
    GBadFrom = from;
    if (GBadFrees++ < 16)
        sceClibPrintf(line, memory, from);
}

extern "C" unsigned int _newlib_heap_size_user; // (VitaApp.cpp)

namespace port::gfx {
extern int GpuThreadId; // (VitaSubmit.cpp)
}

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

// how much the block may be: what the system has free, less what vitaGL, the threads' stacks and the system's own objects take
// after it. a vita has some 35 MB less than the emulator shows, so the size is worked out and not fixed. (the skinned vertices'
// block is among the others: the two grow together)
// (vitaGL takes all of the others' part but 20 MB for its main heap, and 8 MB of that heap stood free through whole sessions: 6
// of them are the block's. EDAY_OLD_MEMORY_MAP=1: they stay with vitaGL)
constexpr size_t IdleInVitaGL = 6 * Megabyte;
constexpr size_t LeftForOthers = 55 * Megabyte - IdleInVitaGL;
// (EDAY_SKIN_CONTIGUOUS=1: the skinned vertices are in contiguous memory and the block has their part of the main memory. that leaves
// the graphics without contiguous memory)
constexpr size_t SkinBlockBytes = 6 * Megabyte;
constexpr size_t LargestBlock = 260 * Megabyte + IdleInVitaGL + SkinBlockBytes;

// a block of memory of its own, given out by pages. nothing in it is made or freed by the allocators it stands beside
template <DWORD MaxPages>
class FSideBlock {
public:
    static constexpr size_t PageSize = 0x1000;

    void Take(const char* name, SceKernelMemBlockType type, size_t bytes)
    {
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        if (Base)
            return;
        const SceUID block = bytes && bytes <= MaxPages * PageSize ? sceKernelAllocMemBlock(name, type, static_cast<SceSize>(bytes), nullptr) : -1;
        void* base = nullptr;
        if (block < 0 || sceKernelGetMemBlockBase(block, &base) < 0)
            return;
        Base = static_cast<BYTE*>(base);
        Pages = static_cast<DWORD>(bytes / PageSize);
    }
    void* Allocate(size_t bytes)
    {
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        const DWORD wanted = static_cast<DWORD>((std::max<size_t>(bytes, 1) + PageSize - 1) / PageSize);
        // (the first place it fits in, from where the last one was found)
        for (DWORD round = 0; round < 2 && Ready; round++) {
            for (DWORD page = round ? 0 : Next, room = 0; page < Pages;) {
                if (Length[page]) {
                    page += Length[page];
                    room = 0;
                    continue;
                }
                page++;
                if (++room < wanted)
                    continue;
                const DWORD first = page - wanted;
                Length[first] = static_cast<u16>(wanted);
                Used += wanted;
                Peak = std::max(Peak, Used);
                Next = page < Pages ? page : 0;
                return Base + first * PageSize;
            }
        }
        Refused += wanted;
        return nullptr;
    }
    bool Free(void* memory)
    {
        BYTE* const at = static_cast<BYTE*>(memory);
        if (!Base || at < Base || at >= Base + Pages * PageSize)
            return false;
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        const DWORD page = static_cast<DWORD>((at - Base) / PageSize);
        Used -= Length[page];
        Length[page] = 0;
        // (a place found from the middle of a taken block would lie inside it)
        Next = 0;
        return true;
    }
    void Report(const char* what) const
    {
        std::fprintf(stderr, "memory: %s %u of %u KB used, peak %u, %u KB in all found no room there\n", what, unsigned(Used * 4), unsigned(Pages * 4), unsigned(Peak * 4),
                     unsigned(Refused * 4));
    }

    BYTE* Base = nullptr;
    DWORD Pages = 0;
    std::atomic<bool> Ready{false};

private:
    port::RecursiveLock Lock;
    DWORD Next = 0, Used = 0, Peak = 0, Refused = 0;
    u16 Length[MaxPages] = {}; // of the block that begins at a page
};
// (the contiguous memory is 26 MB and only targets that found no other room use it: they keep 6)
// (skinned vertices: a buffer rests two frames before another mesh takes it, so the block is some three times what the meshes hold)
constexpr size_t SoundBlockBytes = 20 * Megabyte;
// (used by the first malloc, before anything is constructed)
__constinit FSideBlock<SoundBlockBytes / 0x1000> GSoundBlock;
__constinit FSideBlock<SkinBlockBytes / 0x1000> GSkinBlock;

class FPageRange {
public:
    static constexpr size_t PageSize = 0x1000;

    // (read without the lock: a moment's count is enough)
    size_t FreeBytes() const { return size_t(EndPage - 1 - std::min(EndPage - 1, Used)) * PageSize; }

    FPageRange()
    {
        // dev aid: EDAY_AS_VITA=n takes n megabytes away first (the console's logs show the same free memory at the start as the
        // emulator's, so 1 takes nothing: the block has the console's size)
        if (const char* const asVita = std::getenv("EDAY_AS_VITA"); asVita && std::atoi(asVita) > 1)
            sceKernelAllocMemBlock("as on a vita", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, static_cast<SceSize>(std::atoi(asVita)) * Megabyte, nullptr);
        // (before the graphics start, which take all that is left of it. EDAY_SOUND_BLOCK=0: they keep it)
        if (const char* const sounds = std::getenv("EDAY_SOUND_BLOCK"); !sounds || std::atoi(sounds))
            GSoundBlock.Take("sounds", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_RW, SoundBlockBytes);
        GSoundBlock.Ready = GSoundBlock.Base != nullptr;
        const char* const skin = std::getenv("EDAY_SKIN_BLOCK");
        const char* const contiguous = std::getenv("EDAY_SKIN_CONTIGUOUS");
        if ((!skin || std::atoi(skin)) && contiguous && std::atoi(contiguous))
            GSkinBlock.Take("skinned vertices", SCE_KERNEL_MEMBLOCK_TYPE_USER_MAIN_PHYCONT_NC_RW, SkinBlockBytes);
        const size_t skinPart = GSkinBlock.Base ? SkinBlockBytes : 0;
        SceKernelFreeMemorySizeInfo free = {};
        free.size = sizeof(free);
        sceKernelGetFreeMemorySize(&free);
        FreeAtStart = static_cast<size_t>(free.size_user);
        const char* const megabytes = std::getenv("EDAY_ARENA_MB");
        const char* const oldMap = std::getenv("EDAY_OLD_MEMORY_MAP");
        const size_t kept = oldMap && std::atoi(oldMap) ? IdleInVitaGL : 0;
        LeftAtStart = LeftForOthers + kept - skinPart;
        Bytes = megabytes ? static_cast<size_t>(std::atoi(megabytes)) * Megabyte
                          : std::min(LargestBlock - kept - (SkinBlockBytes - skinPart), FreeAtStart > LeftAtStart ? (FreeAtStart - LeftAtStart) & ~(Megabyte - 1) : 0);
        SceUID block = Bytes ? Take(Bytes) : -1;
        // (one that is refused all the same: the next smaller)
        for (constexpr size_t step = 4 * Megabyte, smallest = 96 * Megabyte; block < 0 && Bytes > smallest;) {
            Bytes -= step;
            block = Take(Bytes);
        }
        // (nothing is printed here: the log's thread frees memory, which asks this object while it is being made)
        void* memory = nullptr;
        if (block < 0 || sceKernelGetMemBlockBase(block, &memory) < 0) {
            Bytes = 0;
            return;
        }
        Start = static_cast<BYTE*>(memory);
        // page 0 lies before the first one and is never given out: an offset of 0 means none
        BYTE* const first = reinterpret_cast<BYTE*>((reinterpret_cast<uintptr_t>(Start) + PageSize - 1) & ~(PageSize - 1));
        SystemPages::Base = first - PageSize;
        EndPage = static_cast<DWORD>(std::min<size_t>((Start + Bytes - first) / PageSize + 1, MaxPages));
        PutFree(1, EndPage - 1);
        // the last pages are only ever newlib's: the gpu reads none of them, so an index too high for its vertices ends in mapped
        // memory and not in a page fault
        if (Bytes >= 96 * Megabyte)
            Guard = TakePages(GuardPages, OWNER_Newlib, 0, 1, true);
        GEnd = reinterpret_cast<uintptr_t>(Start) + Bytes;
        GStart = reinterpret_cast<uintptr_t>(Start);
    }

    // the pages of the small blocks come from the top and larger blocks from the bottom, so the small ones do not cut up the room
    // of the large. the piece that fits best is taken. keep: bytes that stay free, or the request is refused
    void* Allocate(size_t bytes, EOwner owner, size_t keep = 0, size_t alignment = PageSize)
    {
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        const DWORD count = static_cast<DWORD>((std::max<size_t>(bytes, 1) + PageSize - 1) / PageSize);
        const DWORD page = TakePages(count, owner, keep, static_cast<DWORD>(std::max(alignment, PageSize) / PageSize), false);
        if (!page)
            return nullptr;
        // the system's memory is zero, as the console's
        return std::memset(AddressOf(page), 0, count * PageSize);
    }

    // false for memory that is not the start of a block
    bool Free(void* memory)
    {
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        const DWORD count = CountAt(memory);
        if (!count)
            return false;
        GivePages(PageOf(memory), count);
        return true;
    }
    size_t SizeOf(const void* memory)
    {
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        return CountAt(memory) * PageSize;
    }
    // makes a block shorter or longer where it is. false when what lies behind it is taken
    bool Resize(void* memory, size_t bytes)
    {
        const DWORD count = CountAt(memory), wanted = static_cast<DWORD>((bytes + PageSize - 1) / PageSize);
        if (!count || !wanted)
            return false;
        const DWORD page = PageOf(memory);
        const BYTE head = Heads[page];
        if (wanted < count) {
            SetTaken(page, wanted, head);
            SetTaken(page + wanted, count - wanted, head);
            Trace(5, page, wanted);
            GivePages(page + wanted, count - wanted);
        } else if (wanted > count) {
            const DWORD next = page + count, more = wanted - count;
            if (next >= EndPage || (Info[next] & KindMask) != KIND_Free || (Info[next] & ~KindMask) < more)
                return false;
            const DWORD room = Info[next] & ~KindMask;
            TakeOff(next, room);
            if (room > more)
                PutFree(next + more, room - more);
            SetTaken(page, wanted, head);
            Used += more;
            Peak = std::max(Peak, Used);
            OwnedPages[head - 1] += more;
            Trace(4, page, wanted);
            std::memset(AddressOf(next), 0, more * PageSize);
        }
        return true;
    }

    // the pages of a pool of small blocks: each knows the way back to the first
    BYTE* AllocateSpan(DWORD count)
    {
        const DWORD page = TakePages(count, OWNER_Game, 0, 1, true);
        if (!page)
            return nullptr;
        for (DWORD i = 0; i < count; i++)
            Info[page + i] = KIND_Span | count << 8 | i;
        return static_cast<BYTE*>(std::memset(AddressOf(page), 0, count * PageSize));
    }
    void FreeSpan(BYTE* span, DWORD count)
    {
        const DWORD page = PageOf(span);
        SetTaken(page, count, Heads[page]);
        GivePages(page, count);
    }
    // the start of the pool a small block lies in, null for any other memory
    BYTE* SpanOf(const void* memory) const
    {
        const DWORD page = PageOf(memory);
        return (Info[page] & KindMask) == KIND_Span ? AddressOf(page - (Info[page] & 0xff)) : nullptr;
    }
    // a pool of newlib's small blocks, from the pages behind all that the gpu reads while there are any
    // isFirst: newlib has room itself, so those pages and the last of the block are left alone
    BYTE* AllocateNewlibSpan(bool isFirst)
    {
        DWORD page;
        if (isFirst) {
            page = TakePages(NewlibSpanPages, OWNER_Newlib, 8 * Megabyte, 1, true);
        } else if (GuardFreed) {
            page = GuardFreed;
            GuardFreed = LinksOf(page).Next;
        } else if (Guard && GuardUsed + NewlibSpanPages <= GuardPages) {
            page = Guard + GuardUsed;
            GuardUsed += NewlibSpanPages;
        } else {
            page = TakePages(NewlibSpanPages, OWNER_Newlib, 0, 1, true);
        }
        if (!page)
            return nullptr;
        for (DWORD i = 0; i < NewlibSpanPages; i++)
            Info[page + i] = KIND_Span | NewlibSpanPages << 8 | i;
        Heads[page] = OWNER_Newlib + 1;
        return AddressOf(page);
    }
    void FreeNewlibSpan(BYTE* span)
    {
        const DWORD page = PageOf(span);
        if (Guard && page >= Guard) {
            LinksOf(page).Next = GuardFreed;
            GuardFreed = page;
        } else {
            FreeSpan(span, NewlibSpanPages);
        }
    }
    bool IsNewlibSpan(const BYTE* span) const { return Heads[PageOf(span)] == OWNER_Newlib + 1; }
    static constexpr DWORD NewlibSpanPages = 4;

    size_t SpanBytes(const BYTE* span) const { return ((Info[PageOf(span)] & ~KindMask) >> 8) * PageSize; }

    size_t LargestFree()
    {
        const std::lock_guard<port::RecursiveLock> lock(Lock);
        DWORD largest = 0;
        for (const DWORD first : FirstFree)
            for (DWORD page = first; page; page = LinksOf(page).Next)
                largest = std::max(largest, Info[page] & ~KindMask);
        return size_t(largest) * PageSize;
    }
    void Report(const char* when)
    {
        DWORD owned[OWNER_Max], used, peak, largest = 0, pieces = 0;
        {
            const std::lock_guard<port::RecursiveLock> lock(Lock);
            std::copy(std::begin(OwnedPages), std::end(OwnedPages), owned);
            used = Used;
            peak = Peak;
            for (const DWORD first : FirstFree)
                for (DWORD page = first; page; page = LinksOf(page).Next) {
                    largest = std::max(largest, Info[page] & ~KindMask);
                    pieces++;
                }
        }
        constexpr DWORD kilobytes = PageSize / 1024;
        char line[480];
        int at = std::snprintf(line, sizeof(line),
                               "memory (%s): page range %u of %u KB used, peak %u KB, largest free piece %u KB of %u; %u KB were free at the start, %u KB of them left for the others;",
                               when, unsigned(used * kilobytes), unsigned((EndPage - 1) * kilobytes), unsigned(peak * kilobytes), unsigned(largest * kilobytes),
                               unsigned(pieces), unsigned(FreeAtStart / 1024), unsigned(LeftAtStart / 1024));
        for (int i = 0; i < OWNER_Max && at < static_cast<int>(sizeof(line)); i++)
            at += std::snprintf(line + at, sizeof(line) - at, " %s %u KB%s", OwnerNames[i], unsigned(owned[i] * kilobytes), i + 1 < OWNER_Max ? "," : "");
        std::fprintf(stderr, "%s\n", line);
    }
    DWORD GetOwned(EOwner owner) const { return OwnedPages[owner] * PageSize; }

    port::RecursiveLock Lock; // the game's allocator holds it too
    BYTE* Start = nullptr;
    size_t Bytes = 0;

private:
    static constexpr DWORD MaxPages = LargestBlock / PageSize + 2;
    // (as far as an index of 16 bits reaches with 48 bytes a vertex)
    static constexpr DWORD GuardPages = 768;
    // what a page is: an end of a free piece or of a block, with its length, or a page of a pool, with the way back to its start.
    // the pages between two ends say nothing
    static constexpr DWORD KindMask = 0xc0000000, KIND_Free = 0x40000000, KIND_Taken = 0x80000000, KIND_Span = 0xc0000000;
    static constexpr DWORD ExactBins = 64, NumBins = ExactBins + 48;

    struct FLinks {
        DWORD Next, Previous; // pages, 0 for none
    };

    static SceUID Take(size_t bytes) { return sceKernelAllocMemBlock("game memory", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW, bytes, nullptr); }
    static DWORD PageOf(const void* memory) { return static_cast<DWORD>((static_cast<const BYTE*>(memory) - SystemPages::Base) / PageSize); }
    static BYTE* AddressOf(DWORD page) { return SystemPages::Base + page * PageSize; }
    static FLinks& LinksOf(DWORD page) { return *reinterpret_cast<FLinks*>(AddressOf(page)); }
    DWORD CountAt(const void* memory) const
    {
        if (!InBlock(memory) || (static_cast<const BYTE*>(memory) - SystemPages::Base) % PageSize)
            return 0;
        const DWORD page = PageOf(memory);
        return page < EndPage && Heads[page] && (Info[page] & KindMask) == KIND_Taken ? Info[page] & ~KindMask : 0;
    }
    // one list for each length up to 64 pages, then four for each doubling
    static DWORD BinOf(DWORD count)
    {
        if (count <= ExactBins)
            return count - 1;
        const DWORD top = 31 - __builtin_clz(count);
        return std::min(ExactBins + (top - 6) * 4 + (count >> (top - 2) & 3), NumBins - 1);
    }
    void SetTaken(DWORD page, DWORD count, BYTE head)
    {
        Info[page] = Info[page + count - 1] = KIND_Taken | count;
        Heads[page] = head;
    }
    void PutFree(DWORD page, DWORD count)
    {
        Info[page] = Info[page + count - 1] = KIND_Free | count;
        Heads[page] = 0;
        const DWORD bin = BinOf(count);
        LinksOf(page) = {FirstFree[bin], 0};
        if (FirstFree[bin])
            LinksOf(FirstFree[bin]).Previous = page;
        FirstFree[bin] = page;
        BinsUsed[bin / 32] |= 1u << bin % 32;
    }
    void TakeOff(DWORD page, DWORD count)
    {
        const DWORD bin = BinOf(count);
        const FLinks links = LinksOf(page);
        if (links.Next)
            LinksOf(links.Next).Previous = links.Previous;
        if (links.Previous)
            LinksOf(links.Previous).Next = links.Next;
        else if (!(FirstFree[bin] = links.Next))
            BinsUsed[bin / 32] &= ~(1u << bin % 32);
    }
    DWORD TakePages(DWORD count, EOwner owner, size_t keep, DWORD alignment, bool fromTop)
    {
        if (!Bytes || Used + count + keep / PageSize > EndPage - 1)
            return 0;
        // where the block would start in a free piece, 0 when it does not fit
        const auto place = [&](DWORD page, DWORD length) -> DWORD {
            if (length < count)
                return 0;
            if (fromTop)
                return page + length - count;
            const uintptr_t address = reinterpret_cast<uintptr_t>(AddressOf(page)) / PageSize;
            const DWORD skip = static_cast<DWORD>((alignment - address % alignment) % alignment);
            return skip + count <= length ? page + skip : 0;
        };
        DWORD from = 0, start = 0;
        for (DWORD bin = BinOf(count); bin < NumBins && !from; bin++) {
            const DWORD left = BinsUsed[bin / 32] >> bin % 32;
            if (!left) {
                bin |= 31;
                continue;
            }
            bin += __builtin_ctz(left);
            // of those of one length the lowest, or for the pools the highest
            DWORD looks = 0;
            for (DWORD page = FirstFree[bin]; page && looks < 64; page = LinksOf(page).Next, looks++)
                if (const DWORD at = place(page, Info[page] & ~KindMask); at && (!from || (fromTop ? page > from : page < from))) {
                    from = page;
                    start = at;
                }
        }
        if (!from)
            return 0;
        const DWORD length = Info[from] & ~KindMask;
        TakeOff(from, length);
        if (start > from)
            PutFree(from, start - from);
        if (start + count < from + length)
            PutFree(start + count, from + length - start - count);
        SetTaken(start, count, static_cast<BYTE>(owner + 1));
        Used += count;
        Peak = std::max(Peak, Used);
        OwnedPages[owner] += count;
        Trace(fromTop ? 2 : 1, start, count);
        return start;
    }
    // dev aid: EDAY_PAGE_TRACE=1 writes every block taken and given back to pages.bin, for trying other rules on a real session
    void Trace(DWORD what, DWORD page, DWORD count)
    {
        static const bool on = std::getenv("EDAY_PAGE_TRACE") != nullptr;
        if (!on)
            return;
        static const SceUID file = sceIoOpen("ux0:data/emergenceday/pages.bin", SCE_O_WRONLY | SCE_O_CREAT | SCE_O_TRUNC, 0666);
        static QWORD lines[2048];
        static DWORD used;
        lines[used++] = QWORD(what) << 60 | QWORD(page) << 30 | count;
        if (used == std::size(lines)) {
            sceIoWrite(file, lines, sizeof(lines));
            used = 0;
        }
    }
    void GivePages(DWORD page, DWORD count)
    {
        Trace(3, page, count);
        OwnedPages[Heads[page] - 1] -= count;
        Heads[page] = 0;
        Used -= count;
        if (const DWORD next = page + count; next < EndPage && (Info[next] & KindMask) == KIND_Free) {
            const DWORD more = Info[next] & ~KindMask;
            TakeOff(next, more);
            count += more;
        }
        if (page > 1 && (Info[page - 1] & KindMask) == KIND_Free) {
            const DWORD more = Info[page - 1] & ~KindMask;
            TakeOff(page - more, more);
            page -= more;
            count += more;
        }
        PutFree(page, count);
    }

    size_t FreeAtStart = 0;
    size_t LeftAtStart = 0; // what of it was not asked for: the graphics, the stacks and newlib take it later
    DWORD Guard = 0, GuardUsed = 0, GuardFreed = 0; // the first page, how many were ever used, a list of pools given back
    DWORD EndPage = 1;
    DWORD Used = 0, Peak = 0; // pages
    DWORD OwnedPages[OWNER_Max] = {};
    DWORD FirstFree[NumBins] = {};
    DWORD BinsUsed[(NumBins + 31) / 32] = {};
    DWORD Info[MaxPages] = {};
    BYTE Heads[MaxPages] = {}; // the owner + 1 at a block's first page
};

FPageRange& PageRange()
{
    static auto& range = *new (std::calloc(1, sizeof(FPageRange))) FPageRange;
    return range;
}

// newlib's small blocks once its heap is full, many to a page. a request came to a whole page before, and some six thousand of
// 24 bytes took 24 MB
class FNewlibPools {
public:
    static constexpr DWORD MostBytes = 1024;

    void* Get(size_t bytes, bool isFirst = false)
    {
        FPageRange& range = PageRange();
        const std::lock_guard<port::RecursiveLock> lock(range.Lock);
        const DWORD index = IndexOf(static_cast<DWORD>(std::max<size_t>(bytes, 1)));
        FPool* pool = WithRoom[index];
        if (!pool) {
            BYTE* const start = range.AllocateNewlibSpan(isFirst);
            if (!start)
                return nullptr;
            pool = PoolAt(start);
            *pool = {nullptr, nullptr, nullptr, start, 0, index};
            Link(pool);
        }
        void* memory = pool->Free;
        if (memory) {
            pool->Free = *static_cast<void**>(memory);
        } else {
            memory = pool->Fresh;
            pool->Fresh += SizeOf(index);
        }
        pool->Taken++;
        if (IsFull(*pool))
            Unlink(pool);
        return memory;
    }
    void Give(void* memory, BYTE* start)
    {
        FPool* const pool = PoolAt(start);
        const bool wasFull = IsFull(*pool);
        *static_cast<void**>(memory) = pool->Free;
        pool->Free = memory;
        if (wasFull)
            Link(pool);
        // (the last pool of a size stays)
        if (!--pool->Taken && (pool->Next || pool->Previous)) {
            Unlink(pool);
            PageRange().FreeNewlibSpan(start);
        }
    }
    static size_t Held(BYTE* start) { return SizeOf(PoolAt(start)->Index); }

private:
    // stands behind the last block of a pool
    struct FPool {
        void* Free;
        FPool *Next, *Previous; // of the pools with room
        BYTE* Fresh;            // from here on no block was ever given out
        DWORD Taken, Index;
    };
    static constexpr DWORD NumSizes = 28;

    // steps of 8 up to 64, then four sizes to a doubling, and a last one for the rest
    static DWORD IndexOf(DWORD bytes)
    {
        if (bytes <= 64)
            return (bytes + 7) / 8 - 1;
        const DWORD top = 31 - __builtin_clz(bytes - 1);
        return 8 + (top - 6) * 4 + ((bytes - 1) >> (top - 2) & 3);
    }
    static DWORD SizeOf(DWORD index)
    {
        if (index < 8)
            return (index + 1) * 8;
        const DWORD doubling = (index - 8) / 4, step = (index - 8) % 4;
        return (64u << doubling) + ((16u << doubling) * (step + 1));
    }
    static FPool* PoolAt(BYTE* start) { return reinterpret_cast<FPool*>(start + FPageRange::NewlibSpanPages * FPageRange::PageSize) - 1; }
    static bool IsFull(FPool& pool) { return !pool.Free && pool.Fresh + SizeOf(pool.Index) > reinterpret_cast<BYTE*>(&pool); }
    void Link(FPool* pool)
    {
        FPool*& first = WithRoom[pool->Index];
        pool->Previous = nullptr;
        pool->Next = first;
        if (first)
            first->Previous = pool;
        first = pool;
    }
    void Unlink(FPool* pool)
    {
        if (pool->Next)
            pool->Next->Previous = pool->Previous;
        if (pool->Previous)
            pool->Previous->Next = pool->Next;
        else
            WithRoom[pool->Index] = pool->Next;
        pool->Next = pool->Previous = nullptr;
    }

    FPool* WithRoom[NumSizes] = {};
};
FNewlibPools GNewlibPools;

}

namespace {

#ifdef EDAY_CENSUS
constexpr DWORD TagBytes = 8; // behind each block: who asked for it, and how much
#define NOTE_CALLER() (Caller = __builtin_return_address(0), Frame = __builtin_dwarf_cfa())
#else
constexpr DWORD TagBytes = 0;
#define NOTE_CALLER() (void)0
#endif

// memory the gpu still reads in buffers that are gone: a free of it waits until the gpu is past the last draw. under the range's lock
class FGpuHolds {
public:
    bool Add(const void* data, size_t bytes, QWORD place)
    {
        if (!bytes || !InBlock(data) || Count == Most)
            return false;
        const uintptr_t from = reinterpret_cast<uintptr_t>(data);
        Ranges[Count++] = {from, from + bytes, place};
        Mark(from, from + bytes);
        return true;
    }
    // the place in the gpu's work that a block waits for, 0 when nothing of it is read
    QWORD PlaceOf(const void* memory, size_t bytes) const
    {
        if (!Count || !InBlock(memory))
            return 0;
        const uintptr_t from = reinterpret_cast<uintptr_t>(memory), to = from + bytes;
        bool isMarked = false;
        for (uintptr_t page = PageAt(from); page <= PageAt(to - 1) && !isMarked; page++)
            isMarked = Pages[page / 32] >> page % 32 & 1;
        QWORD place = 0;
        for (DWORD i = 0; isMarked && i < Count; i++)
            if (Ranges[i].From < to && from < Ranges[i].To)
                place = std::max(place, Ranges[i].Place);
        return place;
    }
    bool Keep(void* memory, size_t bytes)
    {
        const QWORD place = PlaceOf(memory, bytes);
        if (!place)
            return false;
        // (each block has a range of its own at least, so there is always room)
        Frees[NumFrees++] = {memory, place};
        return true;
    }
    template <class T> void LetGo(QWORD done, T give)
    {
        if (!Count)
            return;
        std::memset(Pages, 0, sizeof(Pages));
        DWORD left = 0;
        for (DWORD i = 0; i < Count; i++)
            if (Ranges[i].Place > done) {
                Ranges[left++] = Ranges[i];
                Mark(Ranges[i].From, Ranges[i].To);
            }
        Count = left;
        left = 0;
        for (DWORD i = 0; i < NumFrees; i++) {
            if (Frees[i].Place > done)
                Frees[left++] = Frees[i];
            else
                give(Frees[i].Memory);
        }
        NumFrees = left;
    }
    DWORD Waiting() const { return NumFrees; }
    bool HasAny() const { return Count != 0; }

private:
    static constexpr DWORD Most = 2048;
    static uintptr_t PageAt(uintptr_t address) { return (address - GStart.load(std::memory_order_relaxed)) / 0x1000; }
    void Mark(uintptr_t from, uintptr_t to)
    {
        for (uintptr_t page = PageAt(from); page <= PageAt(to - 1); page++)
            Pages[page / 32] |= 1u << page % 32;
    }
    struct {
        uintptr_t From, To;
        QWORD Place;
    } Ranges[Most];
    struct {
        void* Memory;
        QWORD Place;
    } Frees[Most];
    DWORD Count = 0, NumFrees = 0;
    DWORD Pages[LargestBlock / 0x1000 / 32 + 2];
};

// the game's allocator on the vita. small blocks of one size share a pool of a few pages, larger ones have pages of their own.
// memory for the gpu is memory like any other here, as the whole block is mapped for it.
class FMallocVita final : public FMalloc {
public:
    FMallocVita() : Range(PageRange())
    {
        // steps of 8 up to 64, then eight sizes to a doubling at most, each a multiple of 16
        DWORD count = 0;
        for (DWORD size = sizeof(FFreeRun); size <= MaxPooled; size += size < 64 ? 8 : std::max(16u, 1u << (31 - __builtin_clz(size)) >> 3))
            Sizes[count++] = static_cast<u16>(size);
        NumSizes = count;
        DWORD index = 0;
        for (DWORD size = 0; size <= MaxPooled; size += 8) {
            while (Sizes[index] < size)
                index++;
            SizeToIndex[size / 8] = static_cast<BYTE>(index);
        }
    }

    UBOOL IsInternallyThreadSafe() const override { return 1; }
    void* Malloc(DWORD count, DWORD alignment) override
    {
        TellLarge(count);
        for (DWORD tries = 0;; tries++) {
            {
                const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
                NOTE_CALLER();
                if (void* const memory = Get(count, alignment, false))
                    return memory;
            }
            MakeRoom(count, alignment, tries);
        }
    }
    void Free(void* original) override
    {
        if (!original)
            return;
        const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
        if (!KeepForGpu(original))
            Give(original);
    }
    void LetGo(QWORD done)
    {
        const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
        Holds.LetGo(done, [this](void* memory) { Give(memory); });
    }
    void* Realloc(void* original, DWORD count, DWORD alignment) override
    {
        if (!count) {
            Free(original);
            return original ? nullptr : Malloc(count, alignment);
        }
        TellLarge(count);
        for (DWORD tries = 0;; tries++) {
            {
                const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
                NOTE_CALLER();
                if (void* const memory = original ? Move(original, count, alignment) : Get(count, alignment, false))
                    return memory;
            }
            MakeRoom(count, alignment, tries);
        }
    }
    void* PhysicalAlloc(DWORD count, DWORD alignment) override
    {
        // (the gpu wants some of what it reads on 16 bytes)
        TellLarge(count);
        for (DWORD tries = 0;; tries++) {
            {
                const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
                NOTE_CALLER();
                if (void* const memory = Get((count + TagBytes + 15 & ~15u) - TagBytes, 16, true))
                    return memory;
            }
            MakeRoom(count, alignment, tries);
        }
    }
    // one piece kept back for the request that finds none: long play leaves the free memory in hundreds of small pieces, and a
    // level's next chunk of a megabyte ended the game with 26 MB free. EDAY_RESERVE_MB (4, 0: none)
    void TakeReserve()
    {
        static const size_t bytes = static_cast<size_t>(std::getenv("EDAY_RESERVE_MB") ? std::atoi(std::getenv("EDAY_RESERVE_MB")) : 4) * Megabyte;
        // (the log is never written with this lock held: its own strings come from here)
        bool again = false;
        {
            const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
            if (Reserve)
                return;
            // (a smaller one when the free pieces are small: most requests are for less than a megabyte)
            for (size_t size = bytes; !Reserve && size >= Megabyte; size /= 2)
                if (!ReserveGiven || Range.LargestFree() >= 3 * size) {
                    Reserve = Range.Allocate(size, OWNER_Game);
                    ReserveBytes = Reserve ? size : 0;
                    again = Reserve && ReserveGiven;
                }
        }
        if (again)
            std::fprintf(stderr, "memory: the reserve of %u KB is kept back again\n", unsigned(ReserveBytes / 1024));
    }
    bool GiveReserve(DWORD count)
    {
        size_t bytes;
        unsigned time;
        {
            const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
            if (!Reserve)
                return false;
            Range.Free(Reserve);
            Reserve = nullptr;
            bytes = ReserveBytes;
            time = unsigned(++ReserveGiven);
        }
        std::fprintf(stderr, "memory: the reserve of %u KB given up for a request of %u KB (time %u)\n", unsigned(bytes / 1024), unsigned(count / 1024), time);
        return true;
    }
    // null when there is no piece, nothing is given back for it
    void* TryPhysical(DWORD count)
    {
        const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
        return Get((count + TagBytes + 15 & ~15u) - TagBytes, 16, true);
    }
    void PhysicalFree(void* original) override { Free(original); }
    void OutOfMemory(DWORD size, DWORD alignment) override
    {
        std::fprintf(stderr, "out of memory: %u bytes, alignment %u\n", unsigned(size), unsigned(alignment));
        ReportPools();
        std::abort();
    }
    void GetAllocationInfo(DWORD& virtualBytes, DWORD& physicalBytes) override
    {
        virtualBytes = Range.GetOwned(OWNER_Game);
        physicalBytes = Range.GetOwned(OWNER_Physical);
    }
    void ReportPools()
    {
        DWORD pools = 0, taken = 0;
        {
            const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
            for (DWORD i = 0; i < NumSizes; i++) {
                pools += PoolCounts[i] * PoolBytes(i);
                taken += TakenCounts[i] * Sizes[i];
            }
        }
        std::fprintf(stderr, "memory: small blocks %u KB in pools of %u KB, those of packages %u in %u\n", unsigned(taken / 1024), unsigned(pools / 1024),
                     unsigned(SetTakenBytes[1] / 1024), unsigned(SetPoolBytes[1] / 1024));
#ifdef EDAY_CENSUS
        ReportTags();
#endif
    }

private:
    static constexpr DWORD MaxPooled = 0x2000;
    static constexpr DWORD NumParts = 4;
    void* Reserve = nullptr;
    size_t ReserveBytes = 0;
    DWORD ReserveGiven = 0;

    // a run of free blocks, kept in the first of them: 8 bytes, the size of the smallest block
    struct FFreeRun {
        FFreeRun* Next;
        DWORD Blocks;
    };
    // stands behind the last block of a pool
    struct FPool {
        FFreeRun* Free;
        FPool *Next, *Previous; // of the pools with room
        BYTE* Start;
        u16 Taken, Index;
        DWORD Set;    // of WithRoom
        DWORD Blocks; // it has in all
        DWORD Part;   // of WithRoom: how full it is, in quarters
    };

    DWORD IndexOf(DWORD bytes) const { return SizeToIndex[(bytes + 7) / 8]; }
    static DWORD PoolPages(DWORD size) { return size <= 1024 ? 4 : 16; }
    DWORD PoolBytes(DWORD index) const { return PoolPages(Sizes[index]) * FPageRange::PageSize; }

    bool KeepForGpu(void* original)
    {
        if (!Holds.HasAny())
            return false;
        const BYTE* const start = Range.SpanOf(original);
        return !(start && Range.IsNewlibSpan(start)) && Holds.Keep(original, Held(original));
    }
    // makes a block longer or shorter, elsewhere when it must be. null when there is no room, the block is as it was then
    void* Move(void* original, DWORD count, DWORD alignment)
    {
        const DWORD held = Held(original);
        const bool isRead = Holds.PlaceOf(original, held) != 0;
        if (BYTE* const pool = Range.SpanOf(original)) {
            if (count + TagBytes <= held && Sizes[IndexOf(count + TagBytes)] == held)
                return Retag(original, held, count);
        } else if (count + TagBytes > MaxPooled && !isRead) {
            Untag(original, held);
            if (Range.Resize(original, count + TagBytes))
                return Tag(original, Held(original), count);
            Tag(original, held, held - TagBytes);
        }
        void* const moved = Get(count, alignment, false);
        if (!moved)
            return nullptr;
        std::memcpy(moved, original, std::min(count, held - TagBytes));
        if (!isRead || !Holds.Keep(original, held))
            Give(original);
        return moved;
    }

    // a request that found no piece of its size: what can be given back is, step by step, before the game ends for want of it.
    // the lock is not held here, the other threads free memory meanwhile
    void MakeRoom(DWORD count, DWORD alignment, DWORD step)
    {
        static thread_local bool making;
        if (making || step >= 3)
            OutOfMemory(count, alignment);
        making = true;
        static std::atomic<unsigned> told;
        const bool tells = told++ < 32;
        const size_t before = Range.FreeBytes();
        if (tells && !step) {
            Range.Report("no piece for a request");
            TellCallers(count);
        }
        const bool gpuThread = sceKernelGetThreadId() == port::gfx::GpuThreadId;
        if (step == 0 && host::GTakeBackVideo && !gpuThread) {
            host::GTakeBackVideo();
            if (host::GReleaseVideo)
                host::GReleaseVideo();
        } else if (step == 1 && host::GMakeRoom)
            host::GMakeRoom(count);
        else if (!GiveReserve(count))
            sceKernelDelayThread(100000);
        if (tells)
            std::fprintf(stderr, "memory: no piece of %u KB, step %u: %u KB free before, %u after\n", unsigned(count / 1024), unsigned(step), unsigned(before / 1024),
                         unsigned(Range.FreeBytes() / 1024));
        making = false;
    }

    // dev aid, EDAY_TELL_LARGE=<KB>: who asks for as much and more in one piece
    static void TellLarge(DWORD count)
    {
        static const DWORD least = std::getenv("EDAY_TELL_LARGE") ? static_cast<DWORD>(std::atoi(std::getenv("EDAY_TELL_LARGE"))) * 1024 : 0;
        static std::atomic<DWORD> told;
        if (!least || count < least || told >= 400)
            return;
        told++;
        TellCallers(count);
    }
    // what on the stack looks like a return address, for the program's symbols to name
    static void TellCallers(DWORD count)
    {
        constexpr uintptr_t reach = 32 * Megabyte;
        const uintptr_t here = reinterpret_cast<uintptr_t>(&TellCallers);
        const DWORD* at = static_cast<const DWORD*>(__builtin_frame_address(0));
        SceKernelThreadInfo info = {};
        info.size = sizeof(info);
        if (sceKernelGetThreadInfo(sceKernelGetThreadId(), &info) < 0)
            return;
        const DWORD* const end = std::min(at + 1024, reinterpret_cast<const DWORD*>(static_cast<const char*>(info.stack) + info.stackSize));
        char line[260];
        int used = 0;
        for (int found = 0; at < end && found < 20; at++)
            if (*at & 1 && *at - (here - reach) < 2 * reach) {
                used += std::snprintf(line + used, sizeof(line) - used, " %08x", unsigned(*at));
                found++;
            }
        std::fprintf(stderr, "memory: the request of %u KB comes from%s\n", unsigned(count / 1024), used ? line : " nowhere known");
    }

    // null when there is no room
    void* Get(DWORD count, DWORD alignment, bool forGpu)
    {
        DWORD bytes = count + TagBytes;
        // (sizes that are a multiple of 16 lie on 16 bytes)
        if (alignment > 8)
            bytes = bytes + 15 & ~15u;
        if (bytes > MaxPooled || alignment > 16) {
            void* const memory = Range.Allocate(bytes, forGpu ? OWNER_Physical : OWNER_Game, 0, alignment);
            if (!memory)
                return nullptr;
            return Tag(memory, Held(memory), count);
        }
        const DWORD index = IndexOf(bytes);
        // (what a package's load makes goes with its level, what play makes stays or goes on its own: in one pool a block that stays
        // holds the pages of all that went. EDAY_POOLS_TOGETHER=1: they share)
        static const bool together = std::getenv("EDAY_POOLS_TOGETHER") != nullptr;
        const DWORD set = UObject::GObjBeginLoadCount > 0 && !together ? 1 : 0;
        // (from the fullest: the others empty then, and their pages go back)
        FPool* pool = nullptr;
        for (DWORD part = NumParts; part-- && !pool;)
            pool = WithRoom[index][set][part];
        if (!pool && !(pool = MakePool(index, set)))
            return nullptr;
        // blocks are taken from the end of a run
        FFreeRun* const run = pool->Free;
        BYTE* const memory = reinterpret_cast<BYTE*>(run) + --run->Blocks * Sizes[index];
        pool->Taken++;
        if (!run->Blocks && !(pool->Free = run->Next))
            Unlink(pool);
        else
            Sort(pool);
        TakenCounts[index]++;
        SetTakenBytes[set] += Sizes[index];
        return Tag(memory, Sizes[index], count);
    }
    void Give(void* original)
    {
        BYTE* const start = Range.SpanOf(original);
        // (made by newlib's malloc and freed by the game's)
        if (start && Range.IsNewlibSpan(start)) {
            host::FreeLastResort(original);
            return;
        }
        Untag(original, Held(original));
        if (!start) {
            if (!Range.Free(original))
                TellBadFree("a free of %p that is not taken, from %p\n", original, __builtin_return_address(0));
            return;
        }
        FPool* const pool = PoolAt(start);
        const DWORD index = pool->Index;
        TakenCounts[index]--;
        SetTakenBytes[pool->Set] -= Sizes[index];
        // (the last pool of a small size stays, or a block that comes and goes would make it anew each time)
        if (!--pool->Taken && !(Sizes[index] <= 1024 && pool->Free && IsOnlyWithRoom(pool))) {
            if (pool->Free)
                Unlink(pool);
            PoolCounts[index]--;
            SetPoolBytes[pool->Set] -= PoolBytes(index);
            Range.FreeSpan(start, PoolPages(Sizes[index]));
            return;
        }
        FFreeRun* const run = static_cast<FFreeRun*>(original);
        const bool wasFull = !pool->Free;
        *run = {pool->Free, 1};
        pool->Free = run;
        if (wasFull)
            Link(pool);
        else
            Sort(pool);
    }
    // bytes of a block, the tag's with them
    DWORD Held(const void* memory)
    {
        if (BYTE* const start = Range.SpanOf(memory))
            return Sizes[PoolAt(start)->Index];
        return static_cast<DWORD>(Range.SizeOf(memory));
    }
    FPool* PoolAt(BYTE* start) const { return reinterpret_cast<FPool*>(start + Range.SpanBytes(start)) - 1; }
    FPool* MakePool(DWORD index, DWORD set)
    {
        const DWORD pages = PoolPages(Sizes[index]);
        BYTE* const start = Range.AllocateSpan(pages);
        if (!start)
            return nullptr;
        FPool* const pool = reinterpret_cast<FPool*>(start + pages * FPageRange::PageSize) - 1;
        const DWORD blocks = static_cast<DWORD>((pages * FPageRange::PageSize - sizeof(FPool)) / Sizes[index]);
        *pool = {reinterpret_cast<FFreeRun*>(start), nullptr, nullptr, start, 0, static_cast<u16>(index), set, blocks, 0};
        *pool->Free = {nullptr, blocks};
        PoolCounts[index]++;
        SetPoolBytes[set] += PoolBytes(index);
        Link(pool);
        return pool;
    }
    static DWORD PartOf(const FPool* pool) { return std::min(pool->Taken * NumParts / pool->Blocks, NumParts - 1); }
    void Link(FPool* pool)
    {
        pool->Part = PartOf(pool);
        FPool*& first = WithRoom[pool->Index][pool->Set][pool->Part];
        pool->Previous = nullptr;
        pool->Next = first;
        if (first)
            first->Previous = pool;
        first = pool;
    }
    void Unlink(FPool* pool)
    {
        if (pool->Next)
            pool->Next->Previous = pool->Previous;
        if (pool->Previous)
            pool->Previous->Next = pool->Next;
        else
            WithRoom[pool->Index][pool->Set][pool->Part] = pool->Next;
        pool->Next = pool->Previous = nullptr;
    }
    void Sort(FPool* pool)
    {
        if (pool->Part == PartOf(pool))
            return;
        Unlink(pool);
        Link(pool);
    }
    bool IsOnlyWithRoom(const FPool* pool) const
    {
        if (pool->Next || pool->Previous)
            return false;
        for (DWORD part = 0; part < NumParts; part++)
            if (part != pool->Part && WithRoom[pool->Index][pool->Set][part])
                return false;
        return true;
    }

#ifdef EDAY_CENSUS
    struct FTag {
        const char* Name;
        DWORD Bytes, Blocks;
    };
    void* Tag(void* memory, DWORD held, DWORD count)
    {
        const char* const name = host::GMemoryTag ? host::GMemoryTag : host::NameOfCalls(Caller, Frame);
        DWORD slot = (static_cast<DWORD>(reinterpret_cast<uintptr_t>(name)) * 2654435761u) >> 18;
        for (DWORD looks = 0; looks < 64 && Tags[slot].Name && Tags[slot].Name != name; looks++)
            slot = (slot + 1) % NumTags;
        // (with no place near its own a name goes to the last slot, which says so)
        if (Tags[slot].Name && Tags[slot].Name != name) {
            slot = NumTags;
            Tags[slot].Name = "names the table had no place for";
        }
        if (!Tags[slot].Name)
            Tags[slot].Name = name;
        Tags[slot].Bytes += held;
        Tags[slot].Blocks++;
        DWORD* const end = reinterpret_cast<DWORD*>(static_cast<BYTE*>(memory) + held) - 2;
        end[0] = slot;
        end[1] = count;
        return memory;
    }
    void Untag(void* memory, DWORD held)
    {
        FTag& tag = Tags[reinterpret_cast<DWORD*>(static_cast<BYTE*>(memory) + held)[-2] % (NumTags + 1)];
        tag.Bytes -= held;
        tag.Blocks--;
    }
    void* Retag(void* memory, DWORD held, DWORD count)
    {
        reinterpret_cast<DWORD*>(static_cast<BYTE*>(memory) + held)[-1] = count;
        return memory;
    }
    void ReportTags()
    {
        static FTag sorted[NumTags + 1];
        {
            const std::lock_guard<port::RecursiveLock> lock(Range.Lock);
            std::copy(std::begin(Tags), std::end(Tags), sorted);
        }
        std::sort(std::begin(sorted), std::end(sorted), [](const FTag& a, const FTag& b) { return a.Bytes > b.Bytes; });
        for (int i = 0; i < 400 && sorted[i].Bytes >= 64 * 1024; i++)
            std::fprintf(stderr, "memory by owner: %6u KB in %6u blocks: %s\n", unsigned(sorted[i].Bytes / 1024), unsigned(sorted[i].Blocks), sorted[i].Name);
    }
    static constexpr DWORD NumTags = 16384; // classes have a name each, and so have calls
    FTag Tags[NumTags + 1] = {};
    const void *Caller = nullptr, *Frame = nullptr; // of the request under way
#else
    static void* Tag(void* memory, DWORD, DWORD) { return memory; }
    static void Untag(void*, DWORD) {}
    static void* Retag(void* memory, DWORD, DWORD) { return memory; }
#endif

public:
    FGpuHolds Holds;

private:
    FPageRange& Range;
    u16 Sizes[96] = {};
    BYTE SizeToIndex[MaxPooled / 8 + 1] = {};
    DWORD NumSizes = 0;
    FPool* WithRoom[96][2][NumParts] = {};
    DWORD SetPoolBytes[2] = {}, SetTakenBytes[2] = {};
    DWORD PoolCounts[96] = {}, TakenCounts[96] = {};
};
FMallocVita* GVitaMalloc;

}

FMalloc* MakeHostMalloc()
{
    if (!GVitaMalloc)
        GVitaMalloc = new (std::calloc(1, sizeof(FMallocVita))) FMallocVita;
    return GVitaMalloc;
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
void (*GReleaseVideo)() = nullptr;
void (*GMakeRoom)(size_t) = nullptr;

void GameBlock(void** base, size_t* size)
{
    *base = PageRange().Start;
    *size = PageRange().Bytes;
}
size_t TargetBytes()
{
    static const size_t bytes = [] {
        const char* const megabytes = std::getenv("EDAY_TARGET_BUDGET_MB");
        // (27 with the idle targets giving their memory back, which leaves 45 for the texture pool; 30 and 42 without. at 24 two
        // targets found no room at a chapter's start, before any had stood idle)
        return megabytes ? static_cast<size_t>(std::atoi(megabytes)) * Megabyte
                         : std::getenv("EDAY_TARGETS_IN_MAIN") ? 0 : (std::getenv("EDAY_KEEP_IDLE_TARGETS") ? 30 : 27) * Megabyte;
    }();
    return bytes;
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
            // (the render targets' share stays with vitaGL, which takes all that is left)
            if (Bytes >= TargetBytes() + 16 * Megabyte)
                Bytes -= TargetBytes();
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
size_t SoundBytes()
{
    constexpr size_t bytes = 17 * Megabyte;
    static const bool off = std::getenv("EDAY_SOUND_IN_MAIN") != nullptr;
    void* base;
    size_t size;
    TextureBlock(&base, &size);
    // (with the targets in video memory the sounds are in main memory: the textures need what is left of the pool more)
    return !off && !TargetBytes() && base && size >= 3 * bytes ? bytes : 0;
}
#ifdef EDAY_CENSUS
thread_local const char* GMemoryTag;
#endif
void* SoundMemory(size_t bytes) { return GSoundBlock.Allocate(bytes); }
bool FreeSoundMemory(void* memory) { return GSoundBlock.Free(memory); }
void* SkinMemory(size_t bytes) { return GSkinBlock.Allocate(bytes); }
bool FreeSkinMemory(void* memory) { return GSkinBlock.Free(memory); }
void TakeSkinBlock(void** base, size_t* size)
{
    // EDAY_SKIN_BLOCK=0: the skinned vertices stay in the game's block
    if (const char* const asked = std::getenv("EDAY_SKIN_BLOCK"); !asked || std::atoi(asked))
        GSkinBlock.Take("skinned vertices", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, SkinBlockBytes);
    *base = GSkinBlock.Base;
    *size = GSkinBlock.Pages * GSkinBlock.PageSize;
}
void SkinBlockReady() { GSkinBlock.Ready = true; }
bool GWritesBack = false;
void CopyByEngine(const void* from, size_t bytes)
{
    constexpr size_t Piece = 0x10000;
    // (what is copied is of no use, only that it was read)
    static void* const to = [] {
        void* base = nullptr;
        const SceUID block = sceKernelAllocMemBlock("cache write back", SCE_KERNEL_MEMBLOCK_TYPE_USER_RW_UNCACHE, Piece, nullptr);
        return block >= 0 && sceKernelGetMemBlockBase(block, &base) >= 0 ? base : nullptr;
    }();
    if (!to || !InBlock(from))
        return;
    for (size_t at = 0; at < bytes; at += Piece)
        sceDmacMemcpy(to, static_cast<const BYTE*>(from) + at, static_cast<SceSize>(std::min(Piece, bytes - at)));
}
void ReportMemory(const char* when)
{
    PageRange().Report(when);
    GSoundBlock.Report("long sounds");
    GSkinBlock.Report("skinned vertices");
    if (const unsigned bad = GBadFrees)
        std::fprintf(stderr, "memory: %u FREES OF WHAT IS NOT TAKEN so far, the last %p from %p\n", bad, GBadFree.load(), GBadFrom.load());
    if (GVitaMalloc) {
        GVitaMalloc->ReportPools();
        GVitaMalloc->TakeReserve();
    }
}

bool HoldForGpu(const void* data, size_t bytes, unsigned long long place)
{
    if (!GVitaMalloc)
        return false;
    const std::lock_guard<port::RecursiveLock> lock(PageRange().Lock);
    return GVitaMalloc->Holds.Add(data, bytes, place);
}
void LetGoOfHeld(unsigned long long done)
{
    if (GVitaMalloc)
        GVitaMalloc->LetGo(done);
}
bool HasHeldFrees() { return GVitaMalloc && GVitaMalloc->Holds.Waiting(); }

// dev aid, EDAY_CHOP_MEMORY=<KB>: no free piece is longer than that from here on, as after hours of play
void ChopMemory()
{
    static const int kilobytes = std::getenv("EDAY_CHOP_MEMORY") ? std::atoi(std::getenv("EDAY_CHOP_MEMORY")) : 0;
    static bool done;
    if (kilobytes <= 0 || done || !GVitaMalloc)
        return;
    done = true;
    while (GVitaMalloc->GiveReserve(0))
        ;
    // (each block keeps its first page, what lies between two of those is free)
    void* first = nullptr;
    while (void* const piece = PageRange().Allocate(size_t(kilobytes) * 1024 + FPageRange::PageSize, OWNER_Game)) {
        *static_cast<void**>(piece) = first;
        first = piece;
    }
    for (void* piece = first; piece; piece = *static_cast<void**>(piece)) {
        const std::lock_guard<port::RecursiveLock> lock(PageRange().Lock);
        PageRange().Resize(piece, FPageRange::PageSize);
    }
    PageRange().Report("chopped");
}

size_t FreeGameMemory() { return PageRange().FreeBytes(); }
size_t LargestFreeGamePiece() { return PageRange().LargestFree(); }
void* TryGpuBlock(size_t bytes) { return GVitaMalloc ? GVitaMalloc->TryPhysical(static_cast<DWORD>(bytes)) : nullptr; }
bool GiveReserve(size_t bytes) { return GVitaMalloc && GVitaMalloc->GiveReserve(static_cast<DWORD>(bytes)); }
// the graphics may borrow what the game does not use, never its last 24 MB
void* LendBlock(size_t size) { return PageRange().Allocate(size, OWNER_Graphics, 24 * Megabyte); }
void FreeLentBlock(void* block) { PageRange().Free(block); }
// for vitaGL when its own pools are full: a failed allocation there is a scene that never begins
void* OverflowBlock(size_t size, size_t alignment)
{
    return PageRange().Allocate(size, OWNER_Overflow, 8 * Megabyte, alignment);
}

// what newlib's heap could not give (VitaApp.cpp)
void* LastResortBlock(size_t size, size_t alignment)
{
    void* const block = size <= FNewlibPools::MostBytes && alignment <= 8 ? GNewlibPools.Get(size) : PageRange().Allocate(size, OWNER_Newlib, 0, alignment);
    if (block)
        GNewlibBlocks++;
    return block;
}
std::atomic<bool> GSmallFirst{false};
void StartSmallBlocks() { GSmallFirst.store(true, std::memory_order_release); }
void* SmallBlock(size_t size)
{
    if (!GSmallFirst.load(std::memory_order_acquire))
        return nullptr;
    void* const block = GNewlibPools.Get(size, true);
    if (block)
        GNewlibBlocks++;
    return block;
}
size_t LastResortSize(void* block)
{
    if (!InBlock(block))
        return 0;
    FPageRange& range = PageRange();
    const std::lock_guard<port::RecursiveLock> lock(range.Lock);
    BYTE* const span = range.SpanOf(block);
    return span && range.IsNewlibSpan(span) ? FNewlibPools::Held(span) : range.SizeOf(block);
}
bool FreeLastResort(void* block)
{
    if (!InBlock(block))
        return false;
    FPageRange& range = PageRange();
    const std::lock_guard<port::RecursiveLock> lock(range.Lock);
    BYTE* const span = range.SpanOf(block);
    if (span && range.IsNewlibSpan(span)) {
        GNewlibPools.Give(block, span);
        GNewlibBlocks--;
    } else if (range.Free(block)) {
        GNewlibBlocks--;
    } else {
        // newlib would break its heap with it
        TellBadFree("a free of the game's memory %p from %p: left out\n", block, __builtin_return_address(0));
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
