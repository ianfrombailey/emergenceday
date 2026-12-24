#include "Pruners.h"

using namespace Opcode;

static_assert(sizeof(Plane) == sizeof(NxPlane));

namespace
{
struct CullTarget
{
    PrunedObjects& Objects;
    const PruningPool& Pool;
    u32 Flags;
};

// 82a320c8
void ReportCulled(u32 count, const u32* primitives, bool clipped, void* userData)
{
    const auto& target = *static_cast<const CullTarget*>(userData);
    for (u32 i = 0; i < count; ++i)
    {
        ShapePrunable* prunable = target.Pool.GetObject(primitives[i]);
        if (target.Flags & PRUNING_CULL_HIDDEN || !(prunable->Flags & PRUNABLE_HIDDEN))
            target.Objects.PushBack(MarkClipped(prunable, clipped && target.Flags & PRUNING_CULL_MARK));
    }
}

u32 ColliderFlags(const PruningQuery& query) { return query.First ? u32(VolumeCollider::FIRST_CONTACT) : 0; }
}

void TreePruner::DeleteTree()
{
    delete Tree;
    Tree = nullptr;
}

void TreePruner::InitBuilder(AABBTreeOfAABBsBuilder& builder) const
{
    builder.Settings.Limit = 1;
    builder.Settings.Rules = SPLIT_SPLATTER_POINTS;
    builder.NbPrimitives = Pool.GetQueryCount();
    builder.Boxes = Pool.GetBoxes();
}

// 82a31da0
void TreePruner::BuildTree()
{
    DeleteTree();
    const u32 count = Pool.GetQueryCount();
    if (!count)
        return;
    Tree = new AABBTree;
    for (u32 i = 0; i < count; ++i)
        Pool.GetObject(i)->RefreshBox();
    AABBTreeOfAABBsBuilder builder;
    InitBuilder(builder);
    Tree->Build(builder);
}

bool TreePruner::HasTree()
{
    if (!Tree)
        BuildTree();
    return Tree != nullptr;
}

// 82a31f70
bool TreePruner::AddObject(ShapePrunable& prunable)
{
    DeleteTree();
    ++ChangeCount;
    return Pool.Add(prunable);
}

// 82a31fe0
bool TreePruner::RemoveObject(ShapePrunable& prunable)
{
    DeleteTree();
    ++ChangeCount;
    Pool.Remove(prunable);
    return true;
}

// 82a32050
bool TreePruner::UpdateObject(ShapePrunable&)
{
    DeleteTree();
    ++ChangeCount;
    return true;
}

// 82a31f58
void TreePruner::OnObjectsUpdated() { HasTree(); }

// 82a32260
void TreePruner::Report(const PruningTemps& temps, const PruningQuery& query) const
{
    const u32* places = temps.Touched.GetEntries();
    for (u32 i = 0; i < temps.Touched.GetNbEntries(); ++i)
    {
        ShapePrunable* prunable = Pool.GetObject(places[i]);
        if (prunable->GroupBit & query.Groups)
            query.Objects->PushBack(prunable);
    }
}

// 82a32a00
bool TreePruner::Cull(PruningTemps&, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags)
{
    if (!HasTree())
        return false;
    CullTarget target{objects, Pool, flags};
    CullTree(*Tree, reinterpret_cast<const Plane*>(planes), (1u << count) - 1, ReportCulled, &target);
    return true;
}

// 82a32408
bool TreePruner::Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups)
{
    if (!HasTree())
        return false;
    temps.Touched.Reset();
    RayCollider collider;
    collider.MaxDist = maxDistance;
    collider.Collide({ray.orig, ray.dir}, Tree, temps.Touched);
    const u32* places = temps.Touched.GetEntries();
    for (u32 i = 0; i < temps.Touched.GetNbEntries(); ++i)
    {
        ShapePrunable& prunable = *Pool.GetObject(places[i]);
        if (prunable.GroupBit & groups && !callback(prunable, userData))
            break;
    }
    return true;
}

// 82a32300
bool TreePruner::Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance)
{
    if (!HasTree())
        return false;
    temps.Touched.Reset();
    RayCollider collider;
    collider.Flags = query.First ? u32(RayCollider::FIRST_CONTACT) : 0;
    collider.MaxDist = maxDistance;
    collider.Collide({ray.orig, ray.dir}, Tree, temps.Touched);
    Report(temps, query);
    return true;
}

// 82a32888
bool TreePruner::OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Capsule& capsule)
{
    if (!HasTree())
        return false;
    CapsuleCollider collider;
    collider.SetFlags(ColliderFlags(query));
    collider.Collide(temps.Capsule, capsule, Tree);
    Report(temps, query);
    return true;
}

// 82a327a0
bool TreePruner::OverlapBox(PruningTemps& temps, const PruningQuery& query, const OrientedBox& box)
{
    if (!HasTree())
        return false;
    BoxCollider collider;
    collider.SetFlags(ColliderFlags(query));
    collider.Collide(temps.Box, box, Tree);
    Report(temps, query);
    return true;
}

// 82a32628
bool TreePruner::OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds)
{
    if (!HasTree())
        return false;
    BoundsCollider collider;
    collider.SetFlags(ColliderFlags(query));
    collider.Collide(temps.Bounds, {(bounds.max + bounds.min) * 0.5f, (bounds.max - bounds.min) * 0.5f}, Tree);
    Report(temps, query);
    return true;
}

// 82a32540
bool TreePruner::OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere)
{
    if (!HasTree())
        return false;
    SphereCollider collider;
    collider.SetFlags(ColliderFlags(query));
    collider.Collide(temps.Sphere, {sphere.center, sphere.radius}, Tree);
    Report(temps, query);
    return true;
}

// 82a31930
void RefitTreePruner::Refit()
{
    if (!Pool.GetQueryCount())
        return;
    AABBTreeOfAABBsBuilder builder;
    InitBuilder(builder);
    if (HasTree())
        Tree->Refit(builder);
}

// 82a318b0
bool RefitTreePruner::UpdateObject(ShapePrunable& prunable)
{
    if (prunable.Handle != NO_PRUNER_HANDLE)
        prunable.RefreshBox();
    ++ChangeCount;
    return true;
}

// 82a31a70
void RefitTreePruner::OnObjectsUpdated()
{
    TreePruner::OnObjectsUpdated();
    Refit();
}

// 82a31aa8
bool RefitTreePruner::Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags)
{
    Refit();
    return TreePruner::Cull(temps, objects, planes, count, flags);
}

// 82a31b60
bool RefitTreePruner::Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups)
{
    Refit();
    return TreePruner::Raycast(temps, callback, userData, ray, maxDistance, groups);
}

// 82a31b00
bool RefitTreePruner::Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance)
{
    Refit();
    return TreePruner::Raycast(temps, query, ray, maxDistance);
}

// 82a31cb0
bool RefitTreePruner::OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Capsule& capsule)
{
    Refit();
    return TreePruner::OverlapCapsule(temps, query, capsule);
}

// 82a31c60
bool RefitTreePruner::OverlapBox(PruningTemps& temps, const PruningQuery& query, const OrientedBox& box)
{
    Refit();
    return TreePruner::OverlapBox(temps, query, box);
}

// 82a31c10
bool RefitTreePruner::OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds)
{
    Refit();
    return TreePruner::OverlapBounds(temps, query, bounds);
}

// 82a31bc0
bool RefitTreePruner::OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere)
{
    Refit();
    return TreePruner::OverlapSphere(temps, query, sphere);
}
