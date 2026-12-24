// memory from the system. the vita's page range is in HostVitaMemory.cpp.
#include <cstdlib>
#if !defined(__vita__)
#include <execinfo.h>
#include <sys/mman.h>

#include <chrono>
#include <cstdio>
#include <mutex>
#include <vector>
#endif

#include "BinkXdk.h"
#include "SystemSettings.h"
#include "UnMalloc.h"
#include "XeDrvXdk.h"

BYTE* SystemPages::Base;

#if !defined(__vita__)
namespace {

// the range the game's allocator works in. the system backs a page when it is first touched.
class FPageRange {
public:
    void* Allocate(DWORD bytes)
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        if (!SystemPages::Base && !Reserve())
            return nullptr;
        const DWORD count = (bytes + PageSize - 1) / PageSize;
        // from the last place on, then once more from the start. page 0 stays free: an offset of 0 means none
        for (const DWORD start : {Next, 1u}) {
            DWORD run = 0;
            for (DWORD page = start; page < NumPages; page++) {
                if (Counts[page]) {
                    page += Counts[page] - 1;
                    run = 0;
                } else if (++run == count) {
                    const DWORD first = page + 1 - count;
                    Counts[first] = count;
                    Used += count;
                    if (LogSeconds >= 0)
                        Log(first, count);
                    Next = page + 1 < NumPages ? page + 1 : 1;
                    return SystemPages::Base + static_cast<size_t>(first) * PageSize;
                }
            }
        }
        return nullptr;
    }
    void Free(void* memory)
    {
        if (!memory)
            return;
        const std::lock_guard<std::mutex> lock(Mutex);
        const DWORD page = static_cast<DWORD>((static_cast<BYTE*>(memory) - SystemPages::Base) / PageSize);
        // mapped anew, so the next owner finds zeros
        mmap(memory, static_cast<size_t>(Counts[page]) * PageSize, PROT_READ | PROT_WRITE, MAP_FIXED | MAP_PRIVATE | MAP_ANON, -1, 0);
        Used -= Counts[page];
        Counts[page] = 0;
    }

private:
    static constexpr DWORD PageSize = 0x10000;
    static constexpr DWORD NumPages = 0x10000;

    bool Reserve()
    {
        constexpr size_t range = static_cast<size_t>(PageSize) * NumPages;
        BYTE* const memory = static_cast<BYTE*>(mmap(nullptr, range + PageSize, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANON | MAP_NORESERVE, -1, 0));
        if (memory == MAP_FAILED)
            return false;
        SystemPages::Base = reinterpret_cast<BYTE*>((reinterpret_cast<uintptr_t>(memory) + PageSize - 1) & ~uintptr_t(PageSize - 1));
        Counts.assign(NumPages, 0);
        return true;
    }

    // development aid: EDAY_MEMORY_LOG=n writes the size every 5 seconds, and 30 seconds after second n who took the blocks since
    // then that are at least 10 seconds old
    struct FTaker {
        double Time = 0;
        void* Frames[20];
        int Depth = 0;
    };
    void Log(DWORD first, DWORD count)
    {
        const double now = std::chrono::duration<double>(std::chrono::steady_clock::now() - LogStart).count();
        if (now >= NextLog) {
            std::fprintf(stderr, "memory: %.0f s %u MB\n", now, Used / 16);
            NextLog = now + 5;
        }
        if (now < LogSeconds)
            return;
        Takers.resize(NumPages);
        Takers[first].Time = now;
        Takers[first].Depth = backtrace(Takers[first].Frames, 20);
        if (bTakersShown || now < LogSeconds + 30)
            return;
        bTakersShown = true;
        for (DWORD page = 0; page < NumPages; page++) {
            const FTaker& taker = Takers[page];
            if (!Counts[page] || !taker.Depth || taker.Time > now - 10)
                continue;
            std::fprintf(stderr, "memory block of %u pages:\n", Counts[page]);
            backtrace_symbols_fd(taker.Frames + 3, taker.Depth - 3, 2);
        }
    }

    std::mutex Mutex;
    DWORD Used = 0; // pages
    const int LogSeconds = std::getenv("EDAY_MEMORY_LOG") ? std::atoi(std::getenv("EDAY_MEMORY_LOG")) : -1;
    const std::chrono::steady_clock::time_point LogStart = std::chrono::steady_clock::now();
    double NextLog = 0;
    std::vector<FTaker> Takers;
    bool bTakersShown = false;
    std::vector<DWORD> Counts; // pages of the block that starts here, 0 where none does
    DWORD Next = 1;
};
FPageRange& PageRange()
{
    static auto& range = *new FPageRange;
    return range;
}

}

void* SystemPages::Allocate(DWORD bytes) { return PageRange().Allocate(bytes); }
void SystemPages::Free(void* memory) { PageRange().Free(memory); }
void* SystemPages::AllocatePhysical(DWORD bytes, ECache) { return PageRange().Allocate(bytes); }
void SystemPages::FreePhysical(void* memory) { PageRange().Free(memory); }
#endif

// the parts of the program file hold checksums of the disc's files, the host does without
UBOOL SystemSettings::GetProgramSection(const char*, const BYTE*&, DWORD&) { return 0; }

namespace Xdk {

void* DefaultAlloc(u32 size, u32)
{
    constexpr size_t alignment = 4096;
    void* memory = nullptr;
    return posix_memalign(&memory, alignment, size) ? nullptr : memory;
}
void DefaultFree(void* memory, u32) { std::free(memory); }
u32 XQueryMemoryProtect(const void*)
{
    constexpr u32 readWrite = 4;
    return readWrite;
}

}
