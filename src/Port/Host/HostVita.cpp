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
#include "PortLock.h"

namespace host {

namespace {
struct NotedThread {
    std::atomic<SceUID> Id;
    char Name[32];
    unsigned long long LastRun;
    std::atomic<const void*> Stack; // where its last wait began
    std::atomic<const uint32_t*> SleepsFor; // the lock it sleeps for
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
    if (!noted)
        noted = NewNoted(id);
    if (noted && name)
        std::snprintf(noted->Name, sizeof(noted->Name), "%s", name);
}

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
