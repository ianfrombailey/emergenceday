#include "OpcodeWalk.h"

#include <cmath>

namespace Opcode
{
// 82a60e38
bool PlanesCollider::Init(VolumeCache& cache, const Plane* planes, u32 count, const Matrix4x4* modelToWorld)
{
    VolumeTests = 0;
    PrimitiveTests = 0;
    Flags &= ~u32(CONTACT | TEMPORAL_HIT);
    if (count > NbPlanes)
    {
        delete[] Planes;
        Planes = new Plane[count];
    }
    NbPlanes = count;
    for (u32 i = 0; i < count; ++i)
    {
        Planes[i] = planes[i];
        if (modelToWorld)
        {
            const auto& m = modelToWorld->m;
            const NxVec3& n = planes[i].Normal;
            Planes[i].Normal = {n.Dot({m[0][0], m[0][1], m[0][2]}), n.Dot({m[1][0], m[1][1], m[1][2]}), n.Dot({m[2][0], m[2][1], m[2][2]})};
            Planes[i].Distance = planes[i].Distance + n.Dot({m[3][0], m[3][1], m[3][2]});
        }
    }
    Touched = cache.Touched;
    bool handled;
    const bool done = TestFirst(*this, cache, handled);
    if (!handled)
        Touched->Reset();
    return done;
}

// 82a60930, 82a60b08. a plane the box is completely behind is not tested again below it.
NodeState PlanesCollider::TestNode(const NodeBox& box, u32& mask) const
{
    u32 crossed = 0;
    for (u32 i = 0; i < NbPlanes; ++i)
    {
        if (!(mask & (1u << i)))
            continue;
        const Plane& plane = Planes[i];
        const f32 distance = box.Center.Dot(plane.Normal) + plane.Distance;
        const f32 reach = std::fabs(plane.Normal.x) * box.Extents.x + std::fabs(plane.Normal.y) * box.Extents.y + std::fabs(plane.Normal.z) * box.Extents.z;
        if (reach < distance)
            return NodeState::Outside;
        if (-reach < distance)
            crossed |= 1u << i;
    }
    mask = crossed;
    return crossed ? NodeState::Partial : NodeState::Inside;
}

bool PlanesCollider::TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool) const
{
    for (u32 i = 0; i < NbPlanes; ++i)
    {
        const Plane& plane = Planes[i];
        if (a.Dot(plane.Normal) + plane.Distance > 0.0f && b.Dot(plane.Normal) + plane.Distance > 0.0f && c.Dot(plane.Normal) + plane.Distance > 0.0f)
            return false;
    }
    return true;
}

// 82a615d0
bool PlanesCollider::Collide(VolumeCache& cache, const Plane* planes, u32 count, const HybridModel* model, const Matrix4x4* modelToWorld)
{
    return CollideModel<PlanesCollider>(*this, cache, model, [](const PlanesCollider& c) { return c.NbPlanes < 32 ? (1u << c.NbPlanes) - 1 : ~0u; },
                                        [&] { return Init(cache, planes, count, modelToWorld); });
}
}
