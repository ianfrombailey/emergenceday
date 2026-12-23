// boxes against single triangles, by looking for an axis along which the two are apart.
#include "UnMath.h"
#include "UnStaticMeshRender.h"
#include <algorithm>
#include <cmath>

constexpr FLOAT MaxFloat = 3.4e38f;
constexpr double SmallNumber = 1.e-8;

namespace {

// half the length of a box along an axis
FLOAT GetBoxRadius(const FVector& axis, const FVector& extent, const FVector (&axes)[3])
{
    return extent.X * std::fabs(Dot(axes[0], axis)) + extent.Y * std::fabs(Dot(axes[1], axis)) + extent.Z * std::fabs(Dot(axes[2], axis));
}

// the part of an axis where a box touches the triangle, given by the centre of the box
void GetTouchRange(const FVector& axis, const FVector& v0, const FVector& v1, const FVector& v2, FLOAT radius, FLOAT& first, FLOAT& last)
{
    const FLOAT p0 = Dot(v0, axis), p1 = Dot(v1, axis), p2 = Dot(v2, axis);
    first = std::min({p0, p1, p2}) - radius;
    last = std::max({p0, p1, p2}) + radius;
}

struct FBoxSweep {
    const FVector &V0, &V1, &V2, &Start, &End, &Extent;
    const FVector (&Axes)[3];
    FLOAT EntryTime = -MaxFloat;
    FLOAT ExitTime = MaxFloat;
    FVector HitNormal{};

    UBOOL TestAxis(const FVector& a, const FVector& b);
    UBOOL TestInterval(const FVector& axis, FLOAT start, FLOAT end, FLOAT radius);
};

// 825b0c00: 0 when the box never touches the triangle along this axis
UBOOL FBoxSweep::TestInterval(const FVector& axis, FLOAT start, FLOAT end, FLOAT radius)
{
    FLOAT first, last;
    GetTouchRange(axis, V0, V1, V2, radius, first, last);
    const FLOAT delta = end - start;
    if (std::fabs(delta) < SmallNumber)
        return !(start < first) && !(start > last);

    const FLOAT scale = 1.f / delta;
    const bool forward = delta > 0.f;
    const FLOAT entry = ((forward ? first : last) - start) * scale;
    const FLOAT exit = ((forward ? last : first) - start) * scale;
    if (entry > EntryTime) {
        HitNormal = forward ? axis * -1.f : axis;
        EntryTime = entry;
    }
    ExitTime = ExitTime - exit >= 0.f ? exit : ExitTime;
    return !(ExitTime < EntryTime) && !(ExitTime < 0.f);
}

// 825b0d88: the axis at right angles to both, parallel ones say nothing
UBOOL FBoxSweep::TestAxis(const FVector& a, const FVector& b)
{
    const FVector axis = Cross(b, a);
    if (Dot(axis, axis) < SmallNumber)
        return 1;
    return TestInterval(axis, Dot(Start, axis), Dot(End, axis), GetBoxRadius(axis, Extent, Axes));
}

struct FBoxPush {
    FVector Normal{};                // 0x00
    FLOAT BestDistance;              // 0x0c
    const FVector &V0, &V1, &V2;     // 0x14
    const FVector &Center, &Extent;
    const FVector (&Axes)[3];

    UBOOL TestAxis(const FVector& axis);
    UBOOL TestInterval(const FVector& axis, FLOAT center, FLOAT radius);
    UBOOL FindSeparation();
};

// 824c8ca0: keeps the axis with the shortest way out
UBOOL FBoxPush::TestInterval(const FVector& axis, FLOAT center, FLOAT radius)
{
    FLOAT first, last;
    GetTouchRange(axis, V0, V1, V2, radius, first, last);
    return PushAlongAxis(axis, center, first, last, BestDistance, Normal);
}

// 824c8be0
UBOOL FBoxPush::TestAxis(const FVector& axis) { return TestInterval(axis, Dot(Center, axis), GetBoxRadius(axis, Extent, Axes)); }

// 824c8578: 0 as soon as one axis keeps the two apart
UBOOL FBoxPush::FindSeparation()
{
    for (INT i = 0; i < 3; i++)
        if (!TestAxis(Cross(Axes[i], Axes[(i + 1) % 3])))
            return 0;
    const FVector edges[3] = {V1 - V0, V2 - V1, V0 - V2};
    if (!TestAxis(Cross(edges[1], edges[0])))
        return 0;
    for (const FVector& axis : Axes)
        for (const FVector& edge : edges)
            if (!TestAxis(Cross(edge, axis)))
                return 0;
    return 1;
}

} // namespace

UBOOL PushAlongAxis(const FVector& axis, FLOAT position, FLOAT first, FLOAT last, FLOAT& bestDistance, FVector& normal)
{
    if (position < first || position > last)
        return 0;
    const FLOAT toUnit = static_cast<FLOAT>(1.0 / std::sqrt(Dot(axis, axis)));
    const FLOAT limit = bestDistance / toUnit;
    const FLOAT below = position - first, above = last - position;
    if (below < limit) {
        bestDistance = below * toUnit;
        normal = axis * -toUnit;
    }
    if (above < limit) {
        bestDistance = above * toUnit;
        normal = axis * toUnit;
    }
    return 1;
}

// 825b0ee0
UBOOL SweepBoxTriangle(const FVector& v0, const FVector& v1, const FVector& v2, const FVector& start, const FVector& end, const FVector& extent,
                       const FVector (&axes)[3], FLOAT& time, FVector& normal)
{
    const FVector edges[3] = {SafeNormal(v1 - v0), SafeNormal(v2 - v1), SafeNormal(v0 - v2)};
    FBoxSweep sweep{v0, v1, v2, start, end, extent, axes};

    for (INT i = 0; i < 3; i++)
        if (!sweep.TestAxis(axes[i], axes[(i + 1) % 3]))
            return 0;
    if (!sweep.TestAxis(edges[1], edges[0]))
        return 0;
    for (const FVector& axis : axes)
        for (const FVector& edge : edges)
            if (!sweep.TestAxis(edge, axis))
                return 0;

    if (sweep.EntryTime > time)
        return 0;
    if (sweep.EntryTime < 0.f) {
        // it touches the triangle from the start: send it back where it came from
        time = 0.f;
        normal = SafeNormal(end - start) * -1.f;
    } else {
        time = sweep.EntryTime;
        normal = sweep.HitNormal;
    }
    return 1;
}

// 824c84d0
UBOOL PushBoxOutOfTriangle(FLOAT bestDistance, const FVector& v0, const FVector& v1, const FVector& v2, const FVector& center,
                           const FVector& extent, const FVector (&axes)[3], FVector& normal, FLOAT& distance)
{
    FBoxPush push{{}, bestDistance, v0, v1, v2, center, extent, axes};
    const UBOOL touches = push.FindSeparation();
    normal = push.Normal;
    distance = push.BestDistance;
    return touches;
}
