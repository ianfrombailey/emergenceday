// the vita's threads by name, for the log.
#if defined(__vita__)

#include <psp2/kernel/modulemgr.h>
#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "HostCensus.h"
#include "HostVita.h"
#include "PortAudio.h"
#include "PortLock.h"

namespace host {

namespace {
struct NotedThread {
    std::atomic<SceUID> Id;
    char Name[32];
    unsigned long long LastRun;
    std::atomic<const void*> Stack; // where its last wait began
    std::atomic<const uint32_t*> SleepsFor; // the lock it sleeps for
#ifdef EDAY_CENSUS
    uint32_t* StackBase; // painted from here up to where the thread was when it was noted
    uint32_t Painted;    // words
    uint32_t Least;      // bytes never used, at the last look
#endif
};
constexpr int MostNoted = 128;
// (read without a lock: a wait or an allocation can ask for a name)
NotedThread GNoted[MostNoted];

NotedThread* FindNoted(SceUID id)
{
    for (NotedThread& noted : GNoted)
        if (noted.Id.load(std::memory_order_acquire) == id)
            return &noted;
    return nullptr;
}
#ifdef EDAY_CENSUS
constexpr uint32_t StackPaint = 0x5ac5c5a5;
#endif
bool GetInfo(SceUID id, SceKernelThreadInfo& info)
{
    std::memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    return sceKernelGetThreadInfo(id, &info) >= 0;
}
NotedThread* NewNoted(SceUID id)
{
    SceKernelThreadInfo info;
    for (NotedThread& noted : GNoted) {
        SceUID had = noted.Id.load();
        if (had && GetInfo(had, info))
            continue;
        if (noted.Id.compare_exchange_strong(had, -1)) {
            noted.LastRun = 0;
            noted.Name[0] = 0;
            noted.Id.store(id, std::memory_order_release);
            return &noted;
        }
    }
    return nullptr;
}
}

void NoteThread(const char* name)
{
    const SceUID id = sceKernelGetThreadId();
    NotedThread* noted = FindNoted(id);
    if (!noted) {
        noted = NewNoted(id);
#ifdef EDAY_CENSUS
        SceKernelThreadInfo info;
        if (noted && GetInfo(id, info)) {
            noted->StackBase = static_cast<uint32_t*>(info.stack);
            const intptr_t free = static_cast<char*>(__builtin_frame_address(0)) - static_cast<char*>(info.stack) - 1024;
            noted->Painted = free > 0 && free < info.stackSize ? static_cast<uint32_t>(free) / 4 : 0;
            for (volatile uint32_t *at = noted->StackBase, *const end = at + noted->Painted; at < end; at++)
                *at = StackPaint;
            noted->Least = noted->Painted * 4;
        }
#endif
    }
    if (noted && name)
        std::snprintf(noted->Name, sizeof(noted->Name), "%s", name);
    // the kernel leaves a thread on the core it began on: the game and the render thread shared one while another stood idle. the
    // heavy ones get a core each: the game alone, as a fight's frame is as long as its tick; the render thread with the gpu
    // thread, which it waits for anyway; the mixer with the second recorder, which draws beside the gpu thread.
    // a movie is made beside the game's core: the one that loops while a level loads took a third of the core that loads it.
    // the physics and the files' thread go before the game's: on its core each took its time from the tick. they and the workers
    // keep to the other two.
    // EDAY_NO_PINNING: as before. EDAY_GPU_CORE (1): the gpu thread's core
    static const bool pins = std::getenv("EDAY_NO_PINNING") == nullptr;
    static const int gpuCore = std::getenv("EDAY_GPU_CORE") ? std::atoi(std::getenv("EDAY_GPU_CORE")) : 1;
    static const int gpuMask = gpuCore == 0 ? SCE_KERNEL_CPU_MASK_USER_0 : gpuCore == 2 ? SCE_KERNEL_CPU_MASK_USER_2 : SCE_KERNEL_CPU_MASK_USER_1;
    static const struct {
        const char* Name;
        int Mask;
    } places[] = {{"game", SCE_KERNEL_CPU_MASK_USER_0}, {"gpu", gpuMask}, {"render", SCE_KERNEL_CPU_MASK_USER_1}, {"audio out", SCE_KERNEL_CPU_MASK_USER_2},
                  {"physics", SCE_KERNEL_CPU_MASK_USER_2}, {"files", SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2},
                  {"pool", SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2}, {"occlusion", SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2},
                  {"recorder", SCE_KERNEL_CPU_MASK_USER_2}, {"movie builder", SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2},
                  {"movie helper", SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2}, {"movie reader", SCE_KERNEL_CPU_MASK_USER_1 | SCE_KERNEL_CPU_MASK_USER_2}};
    for (const auto& place : places)
        if (pins && name && !std::strcmp(name, place.Name))
            sceKernelChangeThreadCpuAffinityMask(id, place.Mask);
}

#ifdef EDAY_CENSUS
// the next thread's stack: how much of it was never used, in the log when that got less
void LookAtStacks()
{
    static int next;
    for (int looks = 0; looks < MostNoted; looks++) {
        NotedThread& noted = GNoted[next = (next + 1) % MostNoted];
        const SceUID id = noted.Id.load(std::memory_order_acquire);
        SceKernelThreadInfo info;
        if (id <= 0 || !noted.Painted || !GetInfo(id, info) || info.stack != noted.StackBase)
            continue;
        uint32_t words = 0;
        while (words < noted.Painted && noted.StackBase[words] == StackPaint)
            words++;
        if (words * 4 + 4096 <= noted.Least || (words * 4 < 32 * 1024 && words * 4 < noted.Least)) {
            noted.Least = words * 4;
            std::fprintf(stderr, "stack of %s (0x%08x): %u of %u KB never used%s\n", noted.Name[0] ? noted.Name : info.name, static_cast<unsigned>(id),
                         static_cast<unsigned>(words / 256), static_cast<unsigned>(info.stackSize / 1024), words * 4 < 32 * 1024 ? ", LOW" : "");
        }
        return;
    }
}
#endif

static bool GWatched;
void NoteWait()
{
    if (GWatched)
        if (NotedThread* const noted = FindNoted(sceKernelGetThreadId()))
            noted->Stack = __builtin_frame_address(0);
}
static void NoteSleep(const void* key)
{
    if (NotedThread* const noted = FindNoted(sceKernelGetThreadId())) {
        noted->Stack = __builtin_frame_address(0);
        noted->SleepsFor = static_cast<const uint32_t*>(key);
    }
}
// what looks like return addresses above a waiting thread's last wait, for addr2line
static void LogCalls(const NotedThread& noted, const SceKernelThreadInfo& info)
{
    static uintptr_t first, last;
    if (!last) {
        SceKernelModuleInfo module = {};
        module.size = sizeof(module);
        if (sceKernelGetModuleInfo(sceKernelGetModuleIdByAddr(reinterpret_cast<void*>(&LogCalls)), &module) < 0)
            return;
        first = reinterpret_cast<uintptr_t>(module.segments[0].vaddr);
        last = first + module.segments[0].memsz;
    }
    // (the state, then the owner's thread register and depth when it is a recursive one)
    if (const uint32_t* const lock = noted.SleepsFor.load()) {
        std::fprintf(stderr, "watch: %s sleeps for the lock at %p: %x %x %x\n", noted.Name[0] ? noted.Name : info.name, static_cast<const void*>(lock),
                     static_cast<unsigned>(lock[0]), static_cast<unsigned>(lock[1]), static_cast<unsigned>(lock[2]));
        for (int row = -4; row < 4; row++)
            std::fprintf(stderr, "watch:   %p: %08x %08x %08x %08x\n", static_cast<const void*>(lock + row * 4), static_cast<unsigned>(lock[row * 4]),
                         static_cast<unsigned>(lock[row * 4 + 1]), static_cast<unsigned>(lock[row * 4 + 2]), static_cast<unsigned>(lock[row * 4 + 3]));
    }
    const uintptr_t base = reinterpret_cast<uintptr_t>(info.stack), end = base + static_cast<uintptr_t>(info.stackSize);
    const uintptr_t from = reinterpret_cast<uintptr_t>(noted.Stack.load());
    if (from < base || from >= end) {
        // it never waited: its whole stack from the outermost call on, older calls among them
        std::string calls;
        int found = 0;
        for (const uintptr_t* at = reinterpret_cast<const uintptr_t*>(end) - 1; reinterpret_cast<uintptr_t>(at) >= base && found < 60; at--)
            if ((*at & 1) && *at > first && *at < last) {
                char one[12];
                std::snprintf(one, sizeof(one), " %x", static_cast<unsigned>(*at));
                calls += one;
                found++;
            }
        std::fprintf(stderr, "watch calls (outermost first): %s%s\n", noted.Name[0] ? noted.Name : info.name, calls.c_str());
        return;
    }
    char line[512];
    int used = std::snprintf(line, sizeof(line), "watch calls: %s", noted.Name[0] ? noted.Name : info.name);
    int found = 0;
    for (const uintptr_t* at = reinterpret_cast<const uintptr_t*>(from & ~uintptr_t(3)); reinterpret_cast<uintptr_t>(at) < end && found < 40; at++)
        if ((*at & 1) && *at > first && *at < last) {
            used += std::snprintf(line + used, sizeof(line) - used, " %x", static_cast<unsigned>(*at));
            found++;
        }
    std::fprintf(stderr, "%s\n", line);
}

// the calling thread's calls, from here outwards: an abort's address alone names only the check that failed
void LogOwnCalls(const char* why)
{
    SceKernelThreadInfo info;
    static NotedThread self;
    if (!GetInfo(sceKernelGetThreadId(), info))
        return;
    self.Stack = __builtin_frame_address(0);
    std::snprintf(self.Name, sizeof(self.Name), "%s", why);
    LogCalls(self, info);
}

#ifdef EDAY_CENSUS
// a name that stays for the calls that lead to caller, whose own frame ends at frame, the nearest first: whose a block of memory is when
// nobody said. it is called with the memory's lock held
const char* NameOfCalls(const void* caller, const void* frame)
{
    static uintptr_t first, last;
    if (!first) {
        SceKernelModuleInfo module = {};
        module.size = sizeof(module);
        if (sceKernelGetModuleInfo(sceKernelGetModuleIdByAddr(reinterpret_cast<void*>(&NameOfCalls)), &module) < 0)
            return "no tag";
        first = reinterpret_cast<uintptr_t>(module.segments[0].vaddr);
        last = first + module.segments[0].memsz;
    }
    static thread_local uintptr_t stackEnd;
    if (!stackEnd) {
        SceKernelThreadInfo info;
        if (!GetInfo(sceKernelGetThreadId(), info))
            return "no tag";
        stackEnd = reinterpret_cast<uintptr_t>(info.stack) + static_cast<uintptr_t>(info.stackSize);
    }
    constexpr uint32_t Depth = 5, Names = 8192, Words = 60;
    uint32_t calls[Depth] = {}, found = 1, hash = (2166136261u ^ static_cast<uint32_t>(reinterpret_cast<uintptr_t>(caller))) * 16777619u;
    calls[0] = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(caller));
    const uintptr_t* at = static_cast<const uintptr_t*>(frame);
    for (uint32_t i = 0; i < Words && found < Depth && reinterpret_cast<uintptr_t>(at + i) < stackEnd; i++) {
        const uintptr_t value = at[i];
        if (!(value & 1) || value < first + 8 || value >= last)
            continue;
        // only behind a call: bl or blx to a place, or blx to a register
        const uint16_t* const code = reinterpret_cast<const uint16_t*>(value - 1);
        if (!((code[-2] & 0xf800) == 0xf000 && (code[-1] & 0xc000) == 0xc000) && (code[-1] & 0xff87) != 0x4780)
            continue;
        calls[found++] = static_cast<uint32_t>(value);
        hash = (hash ^ static_cast<uint32_t>(value)) * 16777619u;
    }
    static struct {
        uint32_t Hash;
        char Text[Depth * 9 + 8];
    } names[Names];
    for (uint32_t looks = 0; looks < 256; looks++) {
        auto& name = names[(hash + looks) % Names];
        if (name.Text[0] && name.Hash != hash)
            continue;
        if (!name.Text[0]) {
            name.Hash = hash;
            std::snprintf(name.Text, sizeof(name.Text), "calls %x %x %x %x %x", unsigned(calls[0]), unsigned(calls[1]), unsigned(calls[2]), unsigned(calls[3]), unsigned(calls[4]));
        }
        return name.Text;
    }
    return "no tag";
}
#endif

void LogThreadTimes()
{
    static unsigned long long last;
    const unsigned long long now = sceKernelGetProcessTimeWide(), span = now - last;
    last = now;
    char line[1000];
    int used = std::snprintf(line, sizeof(line), "threads (%% of a core over %u ms):", static_cast<unsigned>(span / 1000));
    unsigned perCore[4] = {};
    for (NotedThread& noted : GNoted) {
        SceKernelThreadInfo info;
        const SceUID id = noted.Id.load();
        if (id <= 0 || !GetInfo(id, info))
            continue;
        const unsigned long long ran = info.runClocks - noted.LastRun;
        noted.LastRun = info.runClocks;
        if (!span)
            continue;
        const unsigned share = static_cast<unsigned>(ran * 100 / span);
        if (info.lastExecutedCpuId >= 0 && info.lastExecutedCpuId < 4)
            perCore[info.lastExecutedCpuId] += share;
        if (share >= 1 && used < static_cast<int>(sizeof(line)) - 80)
            used += std::snprintf(line + used, sizeof(line) - used, " %s %u%% c%d,", noted.Name[0] ? noted.Name : info.name, share, static_cast<int>(info.lastExecutedCpuId));
    }
    std::fprintf(stderr, "%s by last core %u%% %u%% %u%% %u%%\n", line, perCore[0], perCore[1], perCore[2], perCore[3]);
    if (port::DescribeAudio(line, sizeof(line)))
        std::fprintf(stderr, "%s\n", line);
}

// dev aid: EDAY_WATCH_WORDS=first-end,low-high (hex): looks at the words in first-end all the time and tells when one gets a
// value in low-high, with every thread's calls. the watch prints the words that are not zero.
static unsigned GWordsFirst, GWordsEnd;
static void LogWords()
{
    for (unsigned at = GWordsFirst; at < GWordsEnd; at += 16) {
        const uint32_t* const row = reinterpret_cast<const uint32_t*>(at);
        if (row[0] | row[1] | row[2] | row[3])
            std::fprintf(stderr, "words %x: %08x %08x %08x %08x\n", at, static_cast<unsigned>(row[0]), static_cast<unsigned>(row[1]), static_cast<unsigned>(row[2]), static_cast<unsigned>(row[3]));
    }
}
static void StartWordWatch()
{
    static unsigned low, high;
    const char* const range = std::getenv("EDAY_WATCH_WORDS");
    if (!range || std::sscanf(range, "%x-%x,%x-%x", &GWordsFirst, &GWordsEnd, &low, &high) != 4)
        return;
    GWatched = true;
    const SceUID thread = sceKernelCreateThread("words", [](SceSize, void*) -> int {
        for (;;) {
            for (unsigned at = GWordsFirst; at < GWordsEnd; at += 4) {
                const uint32_t value = *reinterpret_cast<const volatile uint32_t*>(at);
                if (value < low || value > high)
                    continue;
                std::fprintf(stderr, "watch: the word at %x became %x\n", at, static_cast<unsigned>(value));
                for (NotedThread& noted : GNoted) {
                    SceKernelThreadInfo info;
                    const SceUID id = noted.Id.load();
                    if (id <= 0 || !GetInfo(id, info))
                        continue;
                    std::fprintf(stderr, "watch: %s 0x%08x status %x\n", noted.Name[0] ? noted.Name : info.name, static_cast<unsigned>(id), info.status);
                    LogCalls(noted, info);
                }
                return sceKernelExitDeleteThread(0);
            }
        }
    }, 0x10000100, 64 << 10, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (thread >= 0)
        sceKernelStartThread(thread, 0, nullptr);
    std::fprintf(stderr, "watch: words %x to %x, thread 0x%08x\n", GWordsFirst, GWordsEnd, static_cast<unsigned>(thread));
}

void StartWatch()
{
    StartWordWatch();
    static int seconds;
    if (const char* const every = std::getenv("EDAY_WATCH"))
        seconds = std::atoi(every);
    if (seconds <= 0)
        return;
    GWatched = true;
    port::park::GNoteSleep = NoteSleep;
    const SceUID watch = sceKernelCreateThread("watch", [](SceSize, void*) -> int {
        for (;;) {
            sceKernelDelayThread(static_cast<SceUInt>(seconds) * 1000000);
            LogWords();
            for (NotedThread& noted : GNoted) {
                SceKernelThreadInfo info;
                const SceUID id = noted.Id.load();
                if (id <= 0 || !GetInfo(id, info))
                    continue;
                char what[80] = "";
                SceKernelMutexInfo mutex = {};
                mutex.size = sizeof(mutex);
                SceKernelSemaInfo sema = {};
                sema.size = sizeof(sema);
                if (info.waitId > 0 && sceKernelGetMutexInfo(info.waitId, &mutex) >= 0)
                    std::snprintf(what, sizeof(what), "mutex '%s' owner 0x%08x", mutex.name, static_cast<unsigned>(mutex.currentOwnerId));
                else if (info.waitId > 0 && sceKernelGetSemaInfo(info.waitId, &sema) >= 0)
                    std::snprintf(what, sizeof(what), "semaphore '%s' count %d", sema.name, sema.currentCount);
                std::fprintf(stderr, "watch: %s 0x%08x stack %p status %x wait type %x %s, %llu ms run\n", noted.Name[0] ? noted.Name : info.name, static_cast<unsigned>(id), info.stack,
                             static_cast<unsigned>(info.status), static_cast<unsigned>(info.waitType), what, static_cast<unsigned long long>(info.runClocks / 1000));
                LogCalls(noted, info);
            }
        }
        return 0;
    }, 0x10000100, 0x4000, 0, SCE_KERNEL_CPU_MASK_USER_ALL, nullptr);
    if (watch >= 0)
        sceKernelStartThread(watch, 0, nullptr);
}

#ifdef EDAY_CENSUS
unsigned GCensusNews, GCensusNewBytes, GCensusSections;
const char* CensusThread()
{
    const NotedThread* const noted = FindNoted(sceKernelGetThreadId());
    return noted && noted->Name[0] ? noted->Name : "other";
}
#endif

}

#endif
