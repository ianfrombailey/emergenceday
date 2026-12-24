#include "Pruners.h"

#include "PxcDistance.h"
#include "PxcOverlap.h"
#include "ShapeQueries.h"

#include <cmath>

static PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }

bool CullBounds(const NxBounds3& bounds, const NxPlane* planes, u32 mask, u32& clipped)
{
    const NxVec3 center = (bounds.max + bounds.min) * 0.5f;
    const NxVec3 extents = bounds.max - center;
    u32 cut = 0;
    for (u32 bit = 1; bit <= mask; bit <<= 1, ++planes)
    {
        if (!(mask & bit))
            continue;
        const NxVec3& n = planes->normal;
        const NxReal distance = n.y * center.y + (n.x * center.x + n.z * center.z) + planes->d;
        const NxReal reach = std::fabs(n.x) * extents.x + (std::fabs(n.z) * extents.z + std::fabs(n.y) * extents.y);
        if (reach < distance)
            return false;
        if (-reach < distance)
            cut |= bit;
    }
    clipped = cut;
    return true;
}

RayTest::RayTest(const NxRay& ray, NxReal maxDistance) : Ray(ray), Endless(maxDistance == NX_MAX_REAL)
{
    if (!Endless)
        Line = {ray.orig, ray.orig + ray.dir * maxDistance};
}

// 82a66798: a ray without end.
static bool RayTouchesBounds(const NxRay& ray, const NxBounds3& bounds)
{
    const NxVec3 extents = (bounds.max - bounds.min) * 0.5f;
    const NxVec3 delta = ray.orig - (bounds.max + bounds.min) * 0.5f;
    const NxVec3& d = ray.dir;
    if ((std::fabs(delta.x) > extents.x && delta.x * d.x >= 0.0f) || (std::fabs(delta.y) > extents.y && delta.y * d.y >= 0.0f) ||
        (std::fabs(delta.z) > extents.z && delta.z * d.z >= 0.0f))
        return false;
    const NxVec3 size = {std::fabs(d.x), std::fabs(d.y), std::fabs(d.z)};
    return !(std::fabs(d.y * delta.z - d.z * delta.y) > size.y * extents.z + size.z * extents.y ||
             std::fabs(d.z * delta.x - d.x * delta.z) > size.x * extents.z + size.z * extents.x ||
             std::fabs(d.x * delta.y - d.y * delta.x) > size.x * extents.y + size.y * extents.x);
}

bool RayTest::operator()(const NxBounds3& bounds) const
{
    if (Endless)
        return RayTouchesBounds(Ray, bounds);
    return PxcSegmentTouchesBounds({ToPxc(Line.P0), ToPxc(Line.P1)}, ToPxc(bounds.min), ToPxc(bounds.max));
}

bool CapsuleTest::operator()(const NxBounds3& bounds) const
{
    PxcOrientedBox box;
    box.Pose.X = {1.0f, 0.0f, 0.0f};
    box.Pose.Y = {0.0f, 1.0f, 0.0f};
    box.Pose.Z = {0.0f, 0.0f, 1.0f};
    box.Pose.p = ToPxc((bounds.max + bounds.min) * 0.5f);
    box.Extents = ToPxc((bounds.max - bounds.min) * 0.5f);
    return PxcDistanceSegmentBoxSquared(ToPxc(Capsule.P0), ToPxc(Capsule.P1), box, nullptr, nullptr) < Capsule.Radius * Capsule.Radius;
}

BoxTest::BoxTest(const Opcode::OrientedBox& box) : Box{box.Center, box.Extents, {}}
{
    for (int i = 0; i < 3; ++i)
        Box.rot.SetColumn(i, box.Axes[i]);
}

// 82a348d0
bool BoxTest::operator()(const NxBounds3& bounds) const
{
    const NxVec3 center = (bounds.max + bounds.min) * 0.5f;
    const NxVec3 extents = (bounds.max - bounds.min) * 0.5f;
    return NxBoxBoxOverlap(Box.extents, Box.center, Box.rot, extents, center, {}, true);
}

bool BoundsTest::operator()(const NxBounds3& bounds) const
{
    return !(Bounds.max.x < bounds.min.x || bounds.max.x < Bounds.min.x || Bounds.max.y < bounds.min.y || bounds.max.y < Bounds.min.y ||
             Bounds.max.z < bounds.min.z || bounds.max.z < Bounds.min.z);
}

bool SphereTest::operator()(const NxBounds3& bounds) const
{
    return PxcSphereTouchesBounds(ToPxc(Sphere.center), Sphere.radius, ToPxc(bounds.min), ToPxc(bounds.max));
}
