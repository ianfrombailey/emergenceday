// dev aid: a sampling profiler for builds with -finstrument-functions on some libraries (cmake EDAY_PROFILE_LIBS).
// each thread keeps a stack of the instrumented functions it is in; with EDAY_PROFILE=1 a thread looks at every
// stack each millisecond and logs, every ten seconds, the functions seen most (self: at the top, all: anywhere).
#include "VitaPort.h"

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <unordered_map>
#include <vector>

#include <psp2/kernel/clib.h>
#include <psp2/kernel/threadmgr.h>

#define NO_PROFILE __attribute__((no_instrument_function))

namespace {

constexpr int MostDepth = 96;
constexpr int MostThreads = 64;

struct Stack {
    volatile int Depth;
    void* volatile Calls[MostDepth];
    unsigned Thread;
};

Stack GStacks[MostThreads];
std::atomic<int> GStackCount{0};

// a thread's stack, found by its thread register (emulated thread_local was a library call each time)
struct Owner {
    std::atomic<uintptr_t> Key;
    Stack* Of;
};
constexpr int OwnerSlots = 256;
Owner GOwners[OwnerSlots];

NO_PROFILE inline uintptr_t ThreadRegister()
{
    uintptr_t value;
    asm volatile("mrc p15, 0, %0, c13, c0, 3" : "=r"(value));
    return value;
}

NO_PROFILE Stack* OwnStack()
{
    const uintptr_t key = ThreadRegister();
    for (int i = (key >> 4) % OwnerSlots, n = 0; n < OwnerSlots; i = (i + 1) % OwnerSlots, n++) {
        const uintptr_t at = GOwners[i].Key.load(std::memory_order_acquire);
        if (at == key)
            return GOwners[i].Of;
        if (at != 0)
            continue;
        const int index = GStackCount.load();
        if (index >= MostThreads)
            return nullptr;
        uintptr_t empty = 0;
        // the stack is set before the key is: another reader sees either nothing or both
        if (!GOwners[i].Key.compare_exchange_strong(empty, ~uintptr_t(0)))
            continue;
        const int taken = GStackCount++;
        if (taken >= MostThreads)
            return nullptr;
        GStacks[taken].Thread = static_cast<unsigned>(sceKernelGetThreadId());
        GOwners[i].Of = &GStacks[taken];
        GOwners[i].Key.store(key, std::memory_order_release);
        return GOwners[i].Of;
    }
    return nullptr;
}

struct Counts {
    std::unordered_map<void*, unsigned> Self, All;
    unsigned Samples = 0;
};

NO_PROFILE void Report(Counts (&counts)[MostThreads])
{
    for (int t = 0; t < std::min(GStackCount.load(), MostThreads); t++) {
        Counts& c = counts[t];
        if (c.Samples < 200)
            continue;
        std::vector<std::pair<unsigned, void*>> self, all;
        for (auto& e : c.Self)
            self.push_back({e.second, e.first});
        for (auto& e : c.All)
            all.push_back({e.second, e.first});
        std::sort(self.rbegin(), self.rend());
        std::sort(all.rbegin(), all.rend());
        sceClibPrintf("prof thread 0x%08x: %u samples\n", GStacks[t].Thread, c.Samples);
        for (size_t i = 0; i < self.size() && i < 25; i++)
            sceClibPrintf("prof 0x%08x self %u %p\n", GStacks[t].Thread, self[i].first, self[i].second);
        for (size_t i = 0; i < all.size() && i < 40; i++)
            sceClibPrintf("prof 0x%08x all %u %p\n", GStacks[t].Thread, all[i].first, all[i].second);
        c = Counts();
    }
}

NO_PROFILE int Sampler(SceSize, void*)
{
    static Counts counts[MostThreads];
    unsigned ticks = 0;
    for (;;) {
        sceKernelDelayThread(1000);
        const int threads = std::min(GStackCount.load(), MostThreads);
        for (int t = 0; t < threads; t++) {
            const Stack& s = GStacks[t];
            const int depth = std::min(static_cast<int>(s.Depth), MostDepth);
            if (depth <= 0)
                continue;
            Counts& c = counts[t];
            c.Samples++;
            c.Self[static_cast<void*>(s.Calls[depth - 1])]++;
            // each function once a sample, however deep it recurses
            void* seen[MostDepth];
            int unique = 0;
            for (int i = 0; i < depth; i++) {
                void* f = static_cast<void*>(s.Calls[i]);
                if (std::find(seen, seen + unique, f) != seen + unique)
                    continue;
                seen[unique++] = f;
                c.All[f]++;
            }
        }
        if (++ticks % 10000 == 0)
            Report(counts);
    }
    return 0;
}

}

extern "C" NO_PROFILE void __cyg_profile_func_enter(void* function, void*)
{
    Stack* s = OwnStack();
    if (!s)
        return;
    const int depth = s->Depth;
    if (depth < MostDepth)
        s->Calls[depth] = function;
    s->Depth = depth + 1;
}

extern "C" NO_PROFILE void __cyg_profile_func_exit(void*, void*)
{
    if (Stack* s = OwnStack())
        s->Depth = s->Depth - 1;
}

namespace port::vita {

NO_PROFILE void StartProfiler()
{
    if (!std::getenv("EDAY_PROFILE"))
        return;
    const SceUID thread = sceKernelCreateThread("profiler", Sampler, 0x10000100 - 20, 64 * 1024, 0, 0, nullptr);
    if (thread >= 0)
        sceKernelStartThread(thread, 0, nullptr);
    Log("profiler started");
}

}
