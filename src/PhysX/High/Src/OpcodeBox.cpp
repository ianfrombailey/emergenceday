#include "OpcodeWalk.h"

#include <cmath>

namespace Opcode
{
static NxVec3 Abs(const NxVec3& v)
{
    return {std::fabs(v.x), std::fabs(v.y), std::fabs(v.z)};
}

// 82a2f5c8: true when other is completely inside.
bool OrientedBox::Contains(const OrientedBox& other) const
{
    const NxVec3 center = other.Center - Center;
    for (u32 i = 0; i < 3; ++i)
    {
        const f32 reach = std::fabs(other.Axes[0].Dot(Axes[i])) * other.Extents.x + std::fabs(other.Axes[1].Dot(Axes[i])) * other.Extents.y +
                          std::fabs(other.Axes[2].Dot(Axes[i])) * other.Extents.z;
        const f32 room = (i == 0 ? Extents.x : i == 1 ? Extents.y : Extents.z) - reach;
        const f32 at = center.Dot(Axes[i]);
        if (at > room || at < -room)
            return false;
    }
    return true;
}

// 82a53810
bool BoxCollider::Init(BoxCache& cache, const OrientedBox& box, const Matrix4x4* boxToWorld, const Matrix4x4* modelToWorld)
{
    VolumeTests = 0;
    PrimitiveTests = 0;
    Flags &= ~u32(CONTACT | TEMPORAL_HIT);
    Box = box;
    if (boxToWorld)
    {
        Box.Center = TransformPoint(Box.Center, *boxToWorld);
        const auto& m = boxToWorld->m;
        for (NxVec3& axis : Box.Axes)
            axis = {axis.x * m[0][0] + axis.y * m[1][0] + axis.z * m[2][0], axis.x * m[0][1] + axis.y * m[1][1] + axis.z * m[2][1],
                    axis.x * m[0][2] + axis.y * m[1][2] + axis.z * m[2][2]};
    }
    if (modelToWorld)
    {
        Box.Center = TransformPointInverse(Box.Center, *modelToWorld);
        for (NxVec3& axis : Box.Axes)
            axis = RotateInverse(axis, *modelToWorld);
    }
    Touched = cache.Touched;

    bool handled;
    const bool done = TestFirst(*this, cache, handled);
    if (handled)
        return done;
    if (Flags & TEMPORAL_COHERENCE)
    {
        // the last result is still good while the box is inside the larger one it was made with.
        if (cache.Model == CurrentModel && cache.Previous.Contains(Box))
        {
            if (Touched->GetNbEntries())
                Flags |= CONTACT | TEMPORAL_HIT;
            return true;
        }
        cache.Model = CurrentModel;
        Box.Extents = Box.Extents * cache.FatCoefficient;
        cache.Previous = Box;
    }
    Touched->Reset();
    return false;
}

// 82a52e58
void BoxCollider::PrepareWalk()
{
    constexpr f32 slack = 1e-6f;
    for (u32 i = 0; i < 3; ++i)
        AxesAbs[i] = Abs(Box.Axes[i]) + NxVec3(slack, slack, slack);
    const NxVec3 columns[3] = {{AxesAbs[0].x, AxesAbs[1].x, AxesAbs[2].x}, {AxesAbs[0].y, AxesAbs[1].y, AxesAbs[2].y}, {AxesAbs[0].z, AxesAbs[1].z, AxesAbs[2].z}};
    const NxVec3& e = Box.Extents;
    Reach = {columns[0].Dot(e), columns[1].Dot(e), columns[2].Dot(e)};
    for (u32 i = 0; i < 3; ++i)
        CrossReach[i] = {columns[i].z * e.y + columns[i].y * e.z, columns[i].z * e.x + columns[i].x * e.z, columns[i].x * e.y + columns[i].y * e.x};
}

// 82a531e0, 82a54a88: separating axes of the box and the node.
NodeState BoxCollider::TestNode(const NodeBox& box, u32&) const
{
    const NxVec3 delta = Box.Center - box.Center;
    const NxVec3& e = box.Extents;
    if (std::fabs(delta.x) > e.x + Reach.x || std::fabs(delta.y) > e.y + Reach.y || std::fabs(delta.z) > e.z + Reach.z)
        return NodeState::Outside;
    if (std::fabs(delta.Dot(Box.Axes[0])) > e.Dot(AxesAbs[0]) + Box.Extents.x || std::fabs(delta.Dot(Box.Axes[1])) > e.Dot(AxesAbs[1]) + Box.Extents.y ||
        std::fabs(delta.Dot(Box.Axes[2])) > e.Dot(AxesAbs[2]) + Box.Extents.z)
        return NodeState::Outside;
    if (FullTest || VolumeTests == 1)
    {
        for (u32 i = 0; i < 3; ++i)
        {
            const NxVec3 cross = delta.Cross(Box.Axes[i]);
            const NxVec3& a = AxesAbs[i];
            const auto reach = [i](const NxVec3& r) { return i == 0 ? r.x : i == 1 ? r.y : r.z; };
            if (std::fabs(cross.x) > e.y * a.z + e.z * a.y + reach(CrossReach[0]) || std::fabs(cross.y) > e.x * a.z + e.z * a.x + reach(CrossReach[1]) ||
                std::fabs(cross.z) > e.x * a.y + e.y * a.x + reach(CrossReach[2]))
                return NodeState::Outside;
        }
    }
    const NxVec3 center = Box.ToLocal(box.Center);
    const NxVec3 reach = {e.Dot(Abs(Box.Axes[0])), e.Dot(Abs(Box.Axes[1])), e.Dot(Abs(Box.Axes[2]))};
    const bool inside = std::fabs(center.x) + reach.x <= Box.Extents.x && std::fabs(center.y) + reach.y <= Box.Extents.y && std::fabs(center.z) + reach.z <= Box.Extents.z;
    return inside ? NodeState::Inside : NodeState::Partial;
}

bool BoxCollider::TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool) const
{
    return TriangleTouchesBox({0.0f, 0.0f, 0.0f}, Box.Extents, Box.ToLocal(a), Box.ToLocal(b), Box.ToLocal(c));
}

// 82a55630
bool BoxCollider::Collide(BoxCache& cache, const OrientedBox& box, const HybridModel* model, const Matrix4x4* boxToWorld, const Matrix4x4* modelToWorld)
{
    return CollideModel<BoxCollider>(*this, cache, model, [](const BoxCollider&) { return 0u; }, [&] {
        const bool done = Init(cache, box, boxToWorld, modelToWorld);
        if (!done)
            PrepareWalk();
        return done;
    });
}

// 82a569b0, the walk is 82a55048
bool BoxCollider::Collide(BoxCache& cache, const OrientedBox& box, const AABBTreeNode* tree)
{
    if (!tree)
        return false;
    if (!Init(cache, box, nullptr, nullptr))
    {
        PrepareWalk();
        WalkSource(*this, *tree, 0);
    }
    return true;
}
}
