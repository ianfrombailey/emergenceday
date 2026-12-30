#include "PxsContext.h"

#include <cstdio>

// 82a75f00
void PxsSolverBodies::Begin(u32 capacity)
{
    if (capacity > Capacity)
    {
        PxcAlignedFree(Bodies);
        Bodies = static_cast<PxsSolverBody*>(PxcAlignedAlloc(capacity * sizeof(PxsSolverBody), 0x10));
        Capacity = capacity;
    }
    Size = 0;
}

// 82a70788
bool PxsDynamicsContext::SetTimeStep(float dt)
{
    TimeStep = dt;
    InvTimeStep = dt == 0.0f ? 0.0f : 1.0f / dt;
    SolveIslands();
    return true;
}

// 82a6fb00
void PxsDynamicsContext::SolveIsland(PxsBody* island, PxsThreadContext& thread)
{
    if (!island)
        return;
    thread.Bodies.Begin(island->IslandCount + 1);
    u32 passCount = 0;
    for (PxsBody* body = island; body; body = body->IslandNext)
    {
        IntegrateVelocity(*body);
        thread.Bodies.Add().Load(*body);
        if (body->Solver->SolverIterations > passCount)
            passCount = body->Solver->SolverIterations;
    }
    PxsSolverBody& world = thread.Bodies.Add();
    world.LoadWorld();

    PxsSolverRows& rows = thread.Rows;
    rows.Begin(island->IslandCount, &world);
    for (PxsBody* body = island; body; body = body->IslandNext)
    {
        for (auto* link = body->Constraints.Next; link != &body->Constraints; link = link->Next)
            link->Owner->PrepareRows(rows, TimeStep);
        for (auto* link = body->ContactManagers.Next; link != &body->ContactManagers; link = link->Next)
            link->Owner->PrepareRows(rows, TimeStep, thread);
    }
    if (rows.GetSize())
        Solver->Solve(passCount, thread.Bodies.Begin(), thread.Bodies.GetSize(), &rows[0], rows.GetSize(), TimeStep);

    for (PxsBody* body = island; body; body = body->IslandNext)
    {
        body->Solver->Store();
        body->Solver = nullptr;
        IntegratePose(*body);
    }
}

// port: a sleeping body still has the list of the last island it was in. as the root of a new one it would tie two islands together
// and make the solver write past its bodies, so only two bodies that are awake are joined. the rows see a sleeping one as the world
static bool BothAwake(const PxsBody& a, const PxsBody& b)
{
    if (a.IsActive() && b.IsActive())
        return true;
    static unsigned times;
    if ((++times & (times - 1)) == 0)
        std::fprintf(stderr, "physics: an awake body was tied to a sleeping one, time %u\n", times);
    return false;
}

// the first part of 82a6ffd0: bodies that touch or are joined get the same root, and the bodies of a root become a list.
void PxsDynamicsContext::BuildIslands(PxcSet<PxsBody*>& islands)
{
    IslandRoots.Resize(ActiveBodies.FindLast() + 1);
    PxcBitMap::Iterator bodies(ActiveBodies);
    for (s32 index = bodies.Next(); index != -1; index = bodies.Next())
    {
        PxsBody* body = Bodies.Find(static_cast<u32>(index));
        body->IslandNext = nullptr;
        body->IslandLast = body;
        body->IslandCount = 1;
        for (auto* link = body->Constraints.Next; link != &body->Constraints; link = link->Next)
        {
            const PxsConstraint& constraint = *link->Owner;
            if (constraint.BodyA && constraint.BodyB && BothAwake(*constraint.BodyA, *constraint.BodyB))
                IslandRoots.Unite(constraint.BodyA->Index, constraint.BodyB->Index);
        }
    }

    PxcBitMap::Iterator managers(Context->ActiveManagers);
    for (s32 index = managers.Next(); index != -1; index = managers.Next())
    {
        const PxsContactManager& manager = Context->ContactManagers.At(static_cast<u32>(index));
        if (!manager.IsTouching() || manager.HasNoResponse())
            continue;
        PxsAtom* atomA;
        PxsAtom* atomB;
        manager.GetAtoms(atomA, atomB);
        const PxsBody* bodyA = atomA ? atomA->GetBody() : nullptr;
        const PxsBody* bodyB = atomB ? atomB->GetBody() : nullptr;
        if (bodyA && bodyB && BothAwake(*bodyA, *bodyB))
            IslandRoots.Unite(bodyA->Index, bodyB->Index);
    }

    PxcBitMap::Iterator members(ActiveBodies);
    for (s32 index = members.Next(); index != -1; index = members.Next())
    {
        const u32 item = static_cast<u32>(index);
        const u32 root = IslandRoots.Find(item);
        PxsBody* body = Bodies.Find(item);
        PxsBody* island = Bodies.Find(root);
        if (root != item)
        {
            island->IslandLast->IslandNext = body;
            island->IslandLast = body->IslandLast;
            island->IslandCount += body->IslandCount;
        }
        // an island of frozen bodies only is left alone.
        if (!body->Frozen)
            islands.Insert(island, nullptr);
    }
}

// 82a6ffd0
void PxsDynamicsContext::SolveIslands()
{
    PxcSet<PxsBody*> islands(0x10);
    {
        PxcProfileScope scope(Context->Profiler.GetZone(PXS_ZONE_ISLANDS));
        BuildIslands(islands);
    }

    const u32 count = islands.GetSize();
    if (Context->TaskCallback == PxdRunTaskNow)
    {
        PxsThreadContext* thread = Context->GetThread();
        for (u32 i = 0; i < count; ++i)
            SolveIsland(islands[i], *thread);
        Context->PutThread(thread);
        return;
    }
    for (u32 first = 0; first < count;)
    {
        PxsIslandTask* task = Tasks.Get();
        task->Dynamics = this;
        task->Islands = &islands[first];
        task->Count = first + 0x20 > count ? count - first : 0x20;
        first += task->Count;
        Context->TaskCallback(PXD_TASK_RUN, RunIslandTask, task, Context->TaskUser);
    }
    Context->TaskCallback(PXD_TASK_WAIT, nullptr, nullptr, Context->TaskUser);
}

// 82a77d10
void PxsDynamicsContext::RunIslandTask(void* data)
{
    auto* task = static_cast<PxsIslandTask*>(data);
    PxsDynamicsContext& dynamics = *task->Dynamics;
    PxsThreadContext* thread = dynamics.Context->GetThread();
    for (u32 i = 0; i < task->Count; ++i)
        dynamics.SolveIsland(task->Islands[i], *thread);
    dynamics.Context->PutThread(thread);
    dynamics.Tasks.Put(task);
}

PxsSolverBody& PxsSolverBodies::Add()
{
    return Bodies[Size++];
}
