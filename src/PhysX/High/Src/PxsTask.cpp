#include "PxsTask.h"

#include <chrono>

// 82a63fb0
void PxdRunTaskNow(s32 op, PxdTaskFunction function, void* data, void*)
{
    if (op == PXD_TASK_RUN)
        function(data);
}

// the time base register on the console.
u64 PxcReadClock()
{
    return static_cast<u64>(std::chrono::steady_clock::now().time_since_epoch().count());
}

// from the constructor of the context.
void PxcProfiler::SetZoneCount(u32 count)
{
    PXC_FREE(Zones);
    Count = count;
    Zones = static_cast<PxcProfileZone*>(PXC_ALLOC(count * sizeof(PxcProfileZone)));
    std::memset(static_cast<void*>(Zones), 0, count * sizeof(PxcProfileZone));
}

void PxcProfiler::SetZone(u32 index, const char* name, s32 parent)
{
    if (index >= Count)
        return;
    Zones[index].Name = name;
    Zones[index].Parent = parent;
}

// 82a63c30
void PxcProfiler::GetResults(PxcProfileResult* results, bool reset)
{
    for (u32 i = 0; i < Count; ++i)
    {
        const u64 time = Zones[i].Time;
        results[i] = {Zones[i].Name, time > 0xffffffffu ? 0xffffffffu : static_cast<u32>(time), Zones[i].Parent};
    }
    if (!reset)
        return;
    for (u32 i = 0; i < Count; ++i)
        Zones[i].Time = 0;
}
