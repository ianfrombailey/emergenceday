// the vita's threads by name, for the log.
#if defined(__vita__)

#include <psp2/kernel/threadmgr.h>
#include <psp2/kernel/processmgr.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "HostCensus.h"
#include "HostVita.h"

namespace host {

namespace {
struct NotedThread {
    std::atomic<SceUID> Id;
    char Name[32];
    unsigned long long LastRun;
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

void StartWatch()
{
    static int seconds;
    if (const char* const every = std::getenv("EDAY_WATCH"))
        seconds = std::atoi(every);
    if (seconds <= 0)
        return;
    const SceUID watch = sceKernelCreateThread("watch", [](SceSize, void*) -> int {
        for (;;) {
            sceKernelDelayThread(static_cast<SceUInt>(seconds) * 1000000);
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
                std::fprintf(stderr, "watch: %s 0x%08x status %x wait type %x %s, %llu ms run\n", noted.Name[0] ? noted.Name : info.name, static_cast<unsigned>(id),
                             static_cast<unsigned>(info.status), static_cast<unsigned>(info.waitType), what, static_cast<unsigned long long>(info.runClocks / 1000));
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
