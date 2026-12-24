#include "OpcodeWalk.h"

#include <cmath>

namespace Opcode
{
static bool ContainsBox(const NodeBox& outer, const NodeBox& inner)
{
    const NxVec3 outerMin = outer.Center - outer.Extents, outerMax = outer.Center + outer.Extents;
    const NxVec3 innerMin = inner.Center - inner.Extents, innerMax = inner.Center + inner.Extents;
    return !(outerMin.x > innerMin.x || outerMin.y > innerMin.y || outerMin.z > innerMin.z || outerMax.x < innerMax.x || outerMax.y < innerMax.y ||
             outerMax.z < innerMax.z);
}

// 82a42a20
bool BoundsCollider::Init(BoundsCache& cache, const NodeBox& box)
{
    VolumeTests = 0;
    PrimitiveTests = 0;
    Flags &= ~u32(CONTACT | TEMPORAL_HIT);
    Box = box;
    Touched = cache.Touched;

    bool handled;
    const bool done = TestFirst(*this, cache, handled);
    if (handled && done)
        return true;
    if (!handled)
    {
        if (Flags & TEMPORAL_COHERENCE)
        {
            // the last result is still good while the box is inside the larger one it was made with.
            if (cache.Model == CurrentModel && ContainsBox(cache.Previous, Box))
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
    }
    Min = box.Center - box.Extents;
    Max = box.Center + box.Extents;
    return false;
}

// 82a42250, 82a42458 are the walks with this test in them.
NodeState BoundsCollider::TestNode(const NodeBox& box, u32&) const
{
    const NxVec3& c = box.Center;
    const NxVec3& e = box.Extents;
    if (std::fabs(Box.Center.x - c.x) > e.x + Box.Extents.x || std::fabs(Box.Center.y - c.y) > e.y + Box.Extents.y ||
        std::fabs(Box.Center.z - c.z) > e.z + Box.Extents.z)
        return NodeState::Outside;
    const bool outside = Min.x > c.x - e.x || Min.y > c.y - e.y || Min.z > c.z - e.z || Max.x < c.x + e.x || Max.y < c.y + e.y || Max.z < c.z + e.z;
    return outside ? NodeState::Partial : NodeState::Inside;
}

bool BoundsCollider::TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool) const
{
    return TriangleTouchesBox(Box.Center, Box.Extents, a, b, c);
}

// 82a426f8: compares the corners as they are.
void BoundsCollider::VisitTree(const AABBTreeNode* node)
{
    for (;; node = &node->GetNegative())
    {
        const NxVec3& low = node->Bounds.min;
        const NxVec3& high = node->Bounds.max;
        if (Min.x > high.x || Min.y > high.y || Min.z > high.z || low.x > Max.x || low.y > Max.y || low.z > Max.z)
            return;
        const bool inside = !(Min.x > low.x || Min.y > low.y || Min.z > low.z || high.x > Max.x || high.y > Max.y || high.z > Max.z);
        if (node->IsLeaf() || inside)
            break;
        VisitTree(&node->GetPositive());
    }
    Flags |= CONTACT;
    for (u32 i = 0; node->Primitives && i < node->NbPrimitives; ++i)
        Touched->Add(node->Primitives[i]);
}

// 82a43988
bool BoundsCollider::Collide(BoundsCache& cache, const NodeBox& box, const HybridModel* model)
{
    return CollideModel<BoundsCollider>(*this, cache, model, [](const BoundsCollider&) { return 0u; }, [&] { return Init(cache, box); });
}

// 82a438d0
bool BoundsCollider::Collide(BoundsCache& cache, const NodeBox& box, const AABBTreeNode* tree)
{
    if (!tree)
        return false;
    if (!Init(cache, box))
        VisitTree(tree);
    return true;
}
}
