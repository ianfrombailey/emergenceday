#include "Pruners.h"

namespace
{
template<class Test>
bool Find(const PruningPool& pool, const PruningQuery& query, const Test& test)
{
    for (u32 i = 0; i < pool.GetQueryCount(); ++i)
    {
        ShapePrunable& prunable = *pool.GetObject(i);
        if (!(prunable.GroupBit & query.Groups) || !test(prunable.RefreshBox()))
            continue;
        query.Objects->PushBack(&prunable);
        if (query.First)
            break;
    }
    return true;
}
}

// 82a31d00
bool ListPruner::AddObject(ShapePrunable& prunable)
{
    ++ChangeCount;
    return Pool.Add(prunable);
}

// 82a31d18
bool ListPruner::RemoveObject(ShapePrunable& prunable)
{
    ++ChangeCount;
    Pool.Remove(prunable);
    return true;
}

// 82a31788
bool ListPruner::UpdateObject(ShapePrunable&)
{
    ++ChangeCount;
    return true;
}

// 82a34d98
bool ListPruner::Cull(PruningTemps&, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags)
{
    for (u32 i = 0; i < Pool.GetQueryCount(); ++i)
    {
        ShapePrunable& prunable = *Pool.GetObject(i);
        if (!(flags & PRUNING_CULL_HIDDEN) && prunable.Flags & PRUNABLE_HIDDEN)
            continue;
        u32 clipped;
        if (CullBounds(prunable.RefreshBox(), planes, (1u << count) - 1, clipped))
            objects.PushBack(MarkClipped(&prunable, flags & PRUNING_CULL_MARK && clipped));
    }
    return true;
}

// 82a35258
bool ListPruner::Raycast(PruningTemps&, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups)
{
    const RayTest test(ray, maxDistance);
    for (u32 i = 0; i < Pool.GetQueryCount(); ++i)
    {
        ShapePrunable& prunable = *Pool.GetObject(i);
        if (prunable.GroupBit & groups && test(prunable.RefreshBox()) && !callback(prunable, userData))
            break;
    }
    return true;
}

// 82a34fe8
bool ListPruner::Raycast(PruningTemps&, const PruningQuery& query, const NxRay& ray, NxReal maxDistance)
{
    return Find(Pool, query, RayTest(ray, maxDistance));
}

// 82a35700
bool ListPruner::OverlapCapsule(PruningTemps&, const PruningQuery& query, const Opcode::Capsule& capsule) { return Find(Pool, query, CapsuleTest{capsule}); }
// 82a35988
bool ListPruner::OverlapBox(PruningTemps&, const PruningQuery& query, const Opcode::OrientedBox& box) { return Find(Pool, query, BoxTest(box)); }
// 82a35598
bool ListPruner::OverlapBounds(PruningTemps&, const PruningQuery& query, const NxBounds3& bounds) { return Find(Pool, query, BoundsTest{bounds}); }
// 82a35470
bool ListPruner::OverlapSphere(PruningTemps&, const PruningQuery& query, const NxSphere& sphere) { return Find(Pool, query, SphereTest{sphere}); }
