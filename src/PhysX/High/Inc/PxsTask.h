// how the low level library spreads a step over threads, and the clocks it keeps for its profile.
#pragma once

#include "PxcFoundation.h"

class PxsContext;
class PxsDynamicsContext;
class PxsBody;
class PxsContactManager;

enum PxdTaskOp : s32
{
    PXD_TASK_RUN = 0,   // call function(data), now or on another thread
    PXD_TASK_WAIT = 1,  // return when everything that was started is done
};

using PxdTaskFunction = void (*)(void* data);
using PxdTaskCallback = void (*)(s32 op, PxdTaskFunction function, void* data, void* user);

// the callback a context starts with. it is recognized, then the step makes no tasks at all.
void PxdRunTaskNow(s32 op, PxdTaskFunction function, void* data, void* user);

enum PxdTaskStatus : u32
{
    PXD_TASK_PENDING = 1,
    PXD_TASK_DONE = 2,
    PXD_TASK_IDLE = 5,
};

// a part of the step the user can ask the state of.
struct PxsTaskHandle
{
    u32 Handle = 0;                // 4
    u32 Status = PXD_TASK_IDLE;    // 8

    void Reset() { Status = PXD_TASK_IDLE; }  // 82a647c0
};

// up to 32 contact managers to test.
struct PxsContactTask : PxcSListEntry
{
    PxsContactManager* Managers[32];  // 0
    u32 Count;                        // 80
    float TimeStep;                   // 84
    PxsContext* Context;              // 88
};

// up to 32 islands to solve.
struct PxsIslandTask : PxcSListEntry
{
    PxsBody* const* Islands;       // 0
    u32 Count;                     // 4
    PxsDynamicsContext* Dynamics;  // 8
};

// tasks are made 32 at a time and used again.
template <class T> class PxsTaskPool
{
public:
    PxsTaskPool() = default;
    ~PxsTaskPool()
    {
        while (Slabs)
        {
            Slab* next = Slabs->Next;
            PXC_FREE(Slabs);
            Slabs = next;
        }
    }
    PxsTaskPool(const PxsTaskPool&) = delete;
    PxsTaskPool& operator=(const PxsTaskPool&) = delete;

    T* Get()
    {
        T* task = static_cast<T*>(Free.Pop());
        return task ? task : Grow();
    }
    void Put(T* task) { Free.Push(task); }

private:
    struct Slab
    {
        Slab* Next;
        T Tasks[32];
    };

    // the first task of a new slab goes to the caller.
    T* Grow()
    {
        Slab* slab = new (PXC_ALLOC(sizeof(Slab))) Slab;
        for (u32 i = 32; --i != 0;)
            Free.Push(&slab->Tasks[i]);
        std::lock_guard<std::mutex> lock(Mutex);
        slab->Next = Slabs;
        Slabs = slab;
        return &slab->Tasks[0];
    }

    PxcSList Free;          // 0
    std::mutex Mutex;       // 4
    Slab* Slabs = nullptr;  // 20, an array on the console
};

struct PxcProfileZone
{
    u64 Time;          // 0
    const char* Name;  // 8
    s32 Parent;        // 10
};

struct PxcProfileResult
{
    const char* Name;  // 0
    u32 Time;          // 4
    s32 Parent;        // 8
};

u64 PxcReadClock();

class PxcProfiler
{
public:
    PxcProfiler() = default;
    ~PxcProfiler() { PXC_FREE(Zones); }
    PxcProfiler(const PxcProfiler&) = delete;
    PxcProfiler& operator=(const PxcProfiler&) = delete;

    void SetZoneCount(u32 count);
    void SetZone(u32 index, const char* name, s32 parent);
    void GetResults(PxcProfileResult* results, bool reset);
    // a zone that does not exist shares a spare one.
    PxcProfileZone& GetZone(u32 index) { return index < Count ? Zones[index] : Spare; }

private:
    PxcProfileZone* Zones = nullptr;  // 0
    PxcProfileZone Spare = {};        // 8
    u32 Count = 0;                    // 20
};

class PxcProfileScope
{
public:
    explicit PxcProfileScope(PxcProfileZone& zone) : Zone(zone), Start(PxcReadClock()) {}
    ~PxcProfileScope() { Zone.Time += PxcReadClock() - Start; }
    PxcProfileScope(const PxcProfileScope&) = delete;
    PxcProfileScope& operator=(const PxcProfileScope&) = delete;

private:
    PxcProfileZone& Zone;
    u64 Start;
};
