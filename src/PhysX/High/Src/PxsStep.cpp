#include "PxsContext.h"

// a free thread context, or a new one when all are in use.
PxsThreadContext* PxsContext::GetThread()
{
    PxcSListEntry* entry = Threads.Pop();
    return entry ? reinterpret_cast<PxsThreadContext*>(entry) : new PxsThreadContext;
}

// 82a65408
void PxsContext::DestroyThreads()
{
    while (PxcSListEntry* entry = Threads.Pop())
        delete reinterpret_cast<PxsThreadContext*>(entry);
}

// 82a64748: forgets the poses and touch changes of the last step.
void PxsThreadContext::BeginStep()
{
    Poses.Clear();
    TouchChanges.Clear();
    TouchFoundCount = 0;
    TouchLostCount = 0;
}

// 82a64bb0, with the end of the walk 82a64298
void PxsContext::PrepareThreads()
{
    TaskCallback(PXD_TASK_WAIT, nullptr, nullptr, TaskUser);
    PxcSListEntry* threads = Threads.Flush();
    for (PxcSListEntry* entry = threads; entry; entry = entry->Next)
        reinterpret_cast<PxsThreadContext*>(entry)->BeginStep();
    while (threads)
    {
        PxcSListEntry* next = threads->Next;
        Threads.Push(threads);
        threads = next;
    }
}

static bool Moved(const PxsAtom& atom, u32 testStamp, u32 dynamicsStamp)
{
    return atom.GetStamp() > testStamp || atom.GetShape()->GetStamp() > testStamp || (atom.GetBody() && dynamicsStamp < atom.GetBody()->GetMovedStamp());
}

// the loop body of 82a66138 and 82a77a90: tests the pair when one side moved. true when it began or stopped to touch.
bool PxsContactManager::UpdateTouch(PxsThreadContext& thread, bool& touching)
{
    const bool before = (Flags & PXS_CM_TOUCHING) != 0;
    if (before)
        Flags |= PXS_CM_WAS_TOUCHING;
    else
        Flags &= ~static_cast<u32>(PXS_CM_WAS_TOUCHING);
    if (Moved(*AtomA, TestStamp, DynamicsStamp) || Moved(*AtomB, TestStamp, DynamicsStamp))
    {
        touching = Unit->Update(Method, thread, &PairCache);
        TestStamp = Context->GetStamp();
        DynamicsStamp = Context->GetDynamicsStamp();
    }
    else
    {
        Unit->ClearViews();
        touching = before;
    }
    if (touching)
        Flags |= PXS_CM_TOUCHING;
    else
        Flags &= ~static_cast<u32>(PXS_CM_TOUCHING);
    return touching != before;
}

// 82a74a38
void PxsContactManager::PrepareRows(PxsSolverRows& rows, float dt, PxsThreadContext& thread)
{
    if ((Flags & PXS_CM_NO_RESPONSE) || !(Flags & PXS_CM_TOUCHING) || !(Flags & PXS_CM_ACTIVE))
        return;
    thread.InContactTest = 1;
    const PxcCachedPose* poseA;
    const PxcCachedPose* poseB;
    thread.GetPairPoses(*AtomA, *AtomB, poseA, poseB);
    Unit->PrepareRows(rows, dt, *poseA, *poseB);
    thread.InContactTest = 0;
}

// 82a63e48
u32 PxsContext::UpdateBroadPhase()
{
    PxcProfileScope scope(Profiler.GetZone(PXS_ZONE_BROAD_PHASE));
    Tasks[0].Status = BroadPhase.Update() ? PXD_TASK_DONE : PXD_TASK_IDLE;
    return Tasks[0].Handle;
}

// 82a66138
u32 PxsContext::UpdateContacts(float dt)
{
    PxcProfileScope scope(Profiler.GetZone(PXS_ZONE_CONTACTS));
    Tasks[1].Status = PXD_TASK_PENDING;
    Dynamics.ClearIslands();
    TouchChanges.Clear();
    TouchLostCount = 0;
    TouchFoundCount = 0;
    ++Stamp;
    if (TaskCallback != PxdRunTaskNow)
    {
        StartContactTasks(dt);
        return Tasks[1].Handle;
    }

    PxsThreadContext* thread = GetThread();
    thread->BeginStep();
    PxcBitMap::Iterator managers(ActiveManagers);
    for (s32 index = managers.Next(); index != -1; index = managers.Next())
    {
        bool touching;
        if (!ContactManagers.At(static_cast<u32>(index)).UpdateTouch(*thread, touching))
            continue;
        TouchChanges.Set(static_cast<u32>(index));
        ++(touching ? TouchFoundCount : TouchLostCount);
    }
    PutThread(thread);
    Tasks[1].Status = PXD_TASK_DONE;
    return Tasks[1].Handle;
}

// 82a65e78
void PxsContext::StartContactTasks(float dt)
{
    PrepareThreads();
    PxcBitMap::Iterator managers(ActiveManagers);
    s32 index = managers.Next();
    while (index != -1)
    {
        PxsContactTask* task = ContactTasks.Get();
        task->Count = 0;
        task->TimeStep = dt;
        task->Context = this;
        do
        {
            task->Managers[task->Count++] = &ContactManagers.At(static_cast<u32>(index));
            index = managers.Next();
        } while (index != -1 && task->Count < 0x20);
        TaskCallback(PXD_TASK_RUN, RunContactTask, task, TaskUser);
    }
    TaskCallback(PXD_TASK_WAIT, nullptr, nullptr, TaskUser);

    PxcSListEntry* threads = Threads.Flush();
    for (PxcSListEntry* entry = threads; entry; entry = entry->Next)
    {
        const auto& thread = *reinterpret_cast<PxsThreadContext*>(entry);
        TouchFoundCount += thread.TouchFoundCount;
        TouchLostCount += thread.TouchLostCount;
        TouchChanges.Combine(thread.TouchChanges);
    }
    while (threads)
    {
        PxcSListEntry* next = threads->Next;
        Threads.Push(threads);
        threads = next;
    }
    Tasks[1].Status = PXD_TASK_DONE;
}

// 82a77a90
void PxsContext::RunContactTask(void* data)
{
    auto* task = static_cast<PxsContactTask*>(data);
    PxsContext& context = *task->Context;
    PxsThreadContext* thread = context.GetThread();
    u32 found = 0;
    u32 lost = 0;
    for (u32 i = 0; i < task->Count; ++i)
    {
        bool touching;
        if (!task->Managers[i]->UpdateTouch(*thread, touching))
            continue;
        thread->TouchChanges.Set(task->Managers[i]->GetIndex());
        ++(touching ? found : lost);
    }
    thread->TouchFoundCount += found;
    thread->TouchLostCount += lost;
    context.PutThread(thread);
    context.ContactTasks.Put(task);
}

// 82a63ef8
u32 PxsContext::UpdateDynamics(float dt)
{
    PxcProfileScope scope(Profiler.GetZone(PXS_ZONE_DYNAMICS));
    ++DynamicsStamp;
    Tasks[2].Status = Dynamics.SetTimeStep(dt) ? PXD_TASK_DONE : PXD_TASK_IDLE;
    return Tasks[2].Handle;
}

// 82a64c60
bool PxsContext::GetTouchChanges(PxsTouchChange* found, PxsTouchChange* lost)
{
    PxcBitMap::Iterator changes(TouchChanges);
    for (s32 index = changes.Next(); index != -1; index = changes.Next())
    {
        const PxsContactManager& manager = ContactManagers.At(static_cast<u32>(index));
        PxsTouchChange*& out = manager.IsTouching() ? found : lost;
        *out++ = {manager.GetHandle(), manager.GetUserData()};
    }
    return true;
}
