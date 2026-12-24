#include "Pruners.h"

#include <cmath>

namespace
{
constexpr u32 OCTREE_DEPTH = 5;

struct ObjectList
{
    PrunedObjects& Objects;
    bool operator()(ShapePrunable& prunable) const
    {
        Objects.PushBack(&prunable);
        return true;
    }
};

struct NothingInside
{
    bool operator()(const NxBounds3&) const { return false; }
};

// 82a33700
template<class Report>
void ReportAll(const ShapeOctree& octree, u32 index, u32 groups, const Report& report)
{
    const OctreeCell* cell = octree.GetCell(index);
    if (!cell || !cell->Count)
        return;
    for (ShapePrunable* prunable = cell->First; prunable; prunable = prunable->NextInCell)
        if (prunable->GroupBit & groups)
            report(*prunable);
    for (u32 child = 0; child < ShapeOctree::CHILDREN; ++child)
        ReportAll(octree, ShapeOctree::GetChild(index, child), groups, report);
}

// when report gives false only this cell and the ones below it are left.
template<class Test, class Inside, class Report>
void Visit(const ShapeOctree& octree, u32 index, u32 groups, const Test& test, const Inside& inside, const Report& report)
{
    const OctreeCell* cell = octree.GetCell(index);
    if (!cell || !cell->Count || !test(cell->Bounds))
        return;
    if (inside(cell->Bounds))
    {
        ReportAll(octree, index, groups, report);
        return;
    }
    for (ShapePrunable* prunable = cell->First; prunable;)
    {
        ShapePrunable* next = prunable->NextInCell;
        if (prunable->GroupBit & groups && test(prunable->RefreshBox()) && !report(*prunable))
            return;
        prunable = next;
    }
    for (u32 child = 0; child < ShapeOctree::CHILDREN; ++child)
        Visit(octree, ShapeOctree::GetChild(index, child), groups, test, inside, report);
}
}

// 82a30540
void OctreePruner::DeleteOctree()
{
    delete Octree;
    Octree = nullptr;
}

// 82a32b48
void OctreePruner::BuildOctree()
{
    DeleteOctree();
    const u32 count = Pool.GetQueryCount();
    if (!count)
        return;
    Octree = new ShapeOctree;
    NxBounds3 bounds{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};
    for (u32 i = 0; i < count; ++i)
        Opcode::AddBounds(bounds, Pool.GetObject(i)->RefreshBox());
    if (!(WorldBox.min.x > WorldBox.max.x) && !(WorldBox.min.y > WorldBox.max.y) && !(WorldBox.min.z > WorldBox.max.z))
        bounds = WorldBox;
    Octree->Init(OCTREE_DEPTH, bounds);
    for (u32 i = 0; i < count; ++i)
        Octree->Insert(*Pool.GetObject(i), nullptr);
}

bool OctreePruner::HasOctree()
{
    if (!Octree)
        BuildOctree();
    return Octree != nullptr;
}

// 82a32d70
bool OctreePruner::AddObject(ShapePrunable& prunable)
{
    if (Octree && prunable.Section != PRUNING_COMPOUND)
        Octree->Insert(prunable, nullptr);
    ++ChangeCount;
    return Pool.Add(prunable);
}

// 82a32de8
bool OctreePruner::RemoveObject(ShapePrunable& prunable)
{
    if (Octree)
    {
        Octree->Remove(prunable);
        if (Octree->IsEmpty())
            DeleteOctree();
    }
    ++ChangeCount;
    Pool.Remove(prunable);
    return true;
}

// 82a32e88
bool OctreePruner::UpdateObject(ShapePrunable& prunable)
{
    ++ChangeCount;
    if (prunable.Handle != NO_PRUNER_HANDLE)
        prunable.RefreshBox();
    if (Octree && prunable.Section != PRUNING_COMPOUND)
        Octree->Update(prunable);
    return true;
}

// 82a32d58
void OctreePruner::OnObjectsUpdated() { HasOctree(); }

// 82a32f28
bool OctreePruner::Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags)
{
    if (!HasOctree())
        return false;
    temps.Clipped.Truncate(0);
    temps.Inside.Truncate(0);
    Octree->Cull(planes, count, temps.Clipped, temps.Inside);
    const auto isWanted = [flags](const ShapePrunable* prunable) { return flags & PRUNING_CULL_HIDDEN || !(prunable->Flags & PRUNABLE_HIDDEN); };
    for (ShapePrunable* prunable : temps.Clipped)
    {
        u32 clipped;
        if (isWanted(prunable) && CullBounds(prunable->RefreshBox(), planes, (1u << count) - 1, clipped))
            objects.PushBack(MarkClipped(prunable, flags & PRUNING_CULL_MARK && clipped));
    }
    for (ShapePrunable* prunable : temps.Inside)
        if (isWanted(prunable))
            objects.PushBack(prunable);
    return true;
}

// 82a33590, the walks are 82a33270 and 82a33400
bool OctreePruner::Raycast(PruningTemps&, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups)
{
    if (!HasOctree())
        return false;
    Visit(*Octree, 0, groups, RayTest(ray, maxDistance), NothingInside(), [=](ShapePrunable& prunable) { return callback(prunable, userData); });
    return true;
}

// 82a34388
bool OctreePruner::Raycast(PruningTemps&, const PruningQuery& query, const NxRay& ray, NxReal maxDistance)
{
    if (!HasOctree())
        return false;
    Visit(*Octree, 0, query.Groups, RayTest(ray, maxDistance), NothingInside(), ObjectList{*query.Objects});
    return true;
}

// 82a346c0, the walk is 82a33fd0
bool OctreePruner::OverlapCapsule(PruningTemps&, const PruningQuery& query, const Opcode::Capsule& capsule)
{
    if (!HasOctree())
        return false;
    Visit(*Octree, 0, query.Groups, CapsuleTest{capsule}, NothingInside(), ObjectList{*query.Objects});
    return true;
}

// 82a347d8, the walk is 82a33a00
bool OctreePruner::OverlapBox(PruningTemps&, const PruningQuery& query, const Opcode::OrientedBox& box)
{
    if (!HasOctree())
        return false;
    Visit(*Octree, 0, query.Groups, BoxTest(box), NothingInside(), ObjectList{*query.Objects});
    return true;
}

// 82a344f0, the walk is 82a337d8
bool OctreePruner::OverlapBounds(PruningTemps&, const PruningQuery& query, const NxBounds3& bounds)
{
    if (!HasOctree())
        return false;
    // 829379a8
    const auto inside = [&](const NxBounds3& cell) {
        return bounds.min.x <= cell.min.x && bounds.min.y <= cell.min.y && bounds.min.z <= cell.min.z && bounds.max.x >= cell.max.x &&
               bounds.max.y >= cell.max.y && bounds.max.z >= cell.max.z;
    };
    Visit(*Octree, 0, query.Groups, BoundsTest{bounds}, inside, ObjectList{*query.Objects});
    return true;
}

// 82a34620, the walk is 82a33cf0
bool OctreePruner::OverlapSphere(PruningTemps&, const PruningQuery& query, const NxSphere& sphere)
{
    if (!HasOctree())
        return false;
    const auto inside = [&](const NxBounds3& cell) {
        for (u32 corner = 0; corner < 8; ++corner)
        {
            const NxVec3 delta = sphere.center - NxVec3(corner & 1 ? cell.min.x : cell.max.x, corner & 2 ? cell.min.y : cell.max.y, corner & 4 ? cell.min.z : cell.max.z);
            if (delta.Dot(delta) >= sphere.radius * sphere.radius)
                return false;
        }
        return true;
    };
    Visit(*Octree, 0, query.Groups, SphereTest{sphere}, inside, ObjectList{*query.Objects});
    return true;
}
