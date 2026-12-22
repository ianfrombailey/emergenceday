#include "PxcOverlap.h"

static float OutsideSquared(float value, float min, float max)
{
    if (value < min)
        return (value - min) * (value - min);
    if (value > max)
        return (value - max) * (value - max);
    return 0.0f;
}

// 82a66928
bool PxcSphereTouchesBounds(const PxcVec3& center, float radius, const PxcVec3& min, const PxcVec3& max)
{
    float distanceSq = OutsideSquared(center.x, min.x, max.x);
    distanceSq = OutsideSquared(center.y, min.y, max.y) + distanceSq;
    distanceSq = OutsideSquared(center.z, min.z, max.z) + distanceSq;
    return !(distanceSq > radius * radius);
}

// 82a66650: separating axes of the bounds, then the three at right angles to the segment.
bool PxcSegmentTouchesBounds(const PxcSegment& segment, const PxcVec3& min, const PxcVec3& max)
{
    const PxcVec3& p = segment.Start;
    const PxcVec3& q = segment.End;
    const PxcVec3 half = {(q.x - p.x) * 0.5f, (q.y - p.y) * 0.5f, (q.z - p.z) * 0.5f};
    const PxcVec3 size = {(max.x - min.x) * 0.5f, (max.y - min.y) * 0.5f, (max.z - min.z) * 0.5f};
    const PxcVec3 center = {(p.x + q.x - (max.x + min.x)) * 0.5f, (p.y + q.y - (max.y + min.y)) * 0.5f, (p.z + q.z - (max.z + min.z)) * 0.5f};
    const PxcVec3 reach = {std::fabs(half.x), std::fabs(half.y), std::fabs(half.z)};
    if (std::fabs(center.x) > reach.x + size.x || std::fabs(center.y) > reach.y + size.y || std::fabs(center.z) > reach.z + size.z)
        return false;
    if (std::fabs(center.z * half.y - half.z * center.y) > size.z * reach.y + reach.z * size.y)
        return false;
    if (std::fabs(half.z * center.x - center.z * half.x) > size.z * reach.x + reach.z * size.x)
        return false;
    return !(std::fabs(center.y * half.x - half.y * center.x) > size.y * reach.x + reach.y * size.x);
}

// 82a634a8: solved in the two axes where the directions differ most.
PxcVec3 PxcIntersectLines(const PxcVec3& a, const PxcVec3& directionA, const PxcVec3& b, const PxcVec3& directionB)
{
    const PxcVec3 delta = PxcSub(b, a);
    const PxcVec3& e = directionB;
    const PxcVec3 cross = PxcCross(directionA, e);
    float at;
    if (std::fabs(cross.z) > std::fabs(cross.x) && std::fabs(cross.z) > std::fabs(cross.y))
        at = (e.y * delta.x - e.x * delta.y) / cross.z;
    else if (std::fabs(cross.x) > std::fabs(cross.y))
        at = (e.z * delta.y - e.y * delta.z) / cross.x;
    else
        at = (e.x * delta.z - e.z * delta.x) / cross.y;
    return PxcAddScaled(a, directionA, at);
}

// 82a76c70
PxcVec3 PxcBoxHalfSize(const PxcOrientedBox& box)
{
    const auto part = [](const PxcVec3& axis, float extent) { return PxcVec3{extent * std::fabs(axis.x), extent * std::fabs(axis.y), extent * std::fabs(axis.z)}; };
    return PxcAdd(PxcAdd(part(box.Pose.X, box.Extents.x), part(box.Pose.Y, box.Extents.y)), part(box.Pose.Z, box.Extents.z));
}
