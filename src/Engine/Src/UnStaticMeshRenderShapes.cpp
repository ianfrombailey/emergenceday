// lines, moving boxes and boxes against the simple shapes of a body: spheres, boxes, capsules and convex hulls.
// like the other checks they give 0 for a hit.
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnParticle.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"
#include <algorithm>
#include <cmath>

UBOOL LineExtentBoxIntersection(const FBox& box, const FVector& start, const FVector& end, const FVector& extent, FVector& hitLocation,
                                FVector& hitNormal, FLOAT& hitTime); // 8238b848

namespace {

constexpr FLOAT MaxFloat = 3.4e38f;
constexpr double SmallNumber = 1.e-8;
constexpr double ShortLength = 1.e-4;
constexpr FLOAT TouchDistance = 0.01f;

struct FInterval {
    FLOAT Min = MaxFloat;
    FLOAT Max = -MaxFloat;

    void Add(FLOAT f)
    {
        Min = std::min(Min, f);
        Max = std::max(Max, f);
    }
    void Grow(FLOAT f)
    {
        Min -= f;
        Max += f;
    }
};

FLOAT GetBoxRadius(const FVector& axis, const FVector& extent, const FVector (&axes)[3])
{
    return extent.X * std::fabs(Dot(axes[0], axis)) + extent.Y * std::fabs(Dot(axes[1], axis)) + extent.Z * std::fabs(Dot(axes[2], axis));
}
FBox MakeBox(const FVector& min, const FVector& max)
{
    FBox box;
    box.Min = min;
    box.Max = max;
    box.IsValid = 1;
    return box;
}
FVector Lerp(const FVector& start, const FVector& end, FLOAT time) { return start + (end - start) * time; }
// from the space of the parent into the space of a matrix without scale
FVector ToLocal(const FMatrix& m, const FVector& v)
{
    const FVector offset = v - m.WPlane;
    return MakeVector(Dot(offset, MatrixRow(m, 0)), Dot(offset, MatrixRow(m, 1)), Dot(offset, MatrixRow(m, 2)));
}
UBOOL HasUniformScale(const FVector& scale)
{
    constexpr FLOAT tolerance = 1.e-4f;
    return std::fabs(scale.X - scale.Y) < tolerance && std::fabs(scale.Y - scale.Z) < tolerance;
}
FMatrix ScaleRows(const FMatrix& m, const FVector& scale)
{
    FMatrix scaled = m;
    const FLOAT factors[3] = {scale.X, scale.Y, scale.Z};
    for (INT i = 0; i < 3; i++) {
        MatrixRow(scaled, i) = MatrixRow(m, i) * factors[i];
        (&scaled.XPlane)[i].W = (&m.XPlane)[i].W * factors[i];
    }
    return scaled;
}

// a convex hull in its own space against a box that is turned
struct FHullTest {
    const FKConvexElem& Elem;
    FVector BoxAxes[3];
    const FVector& Extent;

    FHullTest(const FKConvexElem& elem, const FMatrix& worldToLocal, const FVector& extent)
        : Elem(elem), BoxAxes{MatrixRow(worldToLocal, 0), MatrixRow(worldToLocal, 1), MatrixRow(worldToLocal, 2)}, Extent(extent)
    {
    }
    // where the centre of the box can be when the two overlap along an axis
    FInterval GetTouchRange(const FVector& axis) const
    {
        FInterval range;
        for (INT i = 0; i < Elem.VertexData.Num(); i++)
            range.Add(Dot(Elem.VertexData(i), axis));
        range.Grow(GetBoxRadius(axis, Extent, BoxAxes));
        return range;
    }
    // the faces of the box, the faces of the hull, then an edge of each. stops at the first test that gives 0.
    template <typename T>
    UBOOL TestAllAxes(T&& test) const
    {
        const auto testLongAxis = [&](const FVector& axis) { return Dot(axis, axis) < ShortLength || test(axis); };
        for (INT i = 0; i < 3; i++)
            if (!testLongAxis(Cross(BoxAxes[i], BoxAxes[(i + 1) % 3])))
                return 0;
        for (INT i = 0; i < Elem.FaceNormalDirections.Num(); i++)
            if (!testLongAxis(Elem.FaceNormalDirections(i)))
                return 0;
        for (INT i = 0; i < Elem.EdgeDirections.Num(); i++)
            for (const FVector& axis : BoxAxes)
                if (!testLongAxis(Cross(Elem.EdgeDirections(i), axis)))
                    return 0;
        return 1;
    }
};

// when a moving box and a hull begin and stop to touch
struct FHullSweep {
    FLOAT EntryTime = -MaxFloat;
    FLOAT ExitTime = MaxFloat;
    FVector EntryNormal{};
    FVector ExitNormal{};
    UBOOL bTouching = 0; // it hardly moves along an axis and starts right beside the hull, 82bfaa38
    FVector TouchNormal{}; // 82c0da20

    UBOOL TestAxis(const FVector& axis, const FInterval& range, FLOAT start, FLOAT end);
};

// 825766c0, the caller 82576930 finds the range
UBOOL FHullSweep::TestAxis(const FVector& axis, const FInterval& range, FLOAT start, FLOAT end)
{
    const FLOAT delta = end - start;
    if (std::fabs(delta) < TouchDistance) {
        if (start < range.Min && start > range.Min - TouchDistance) {
            TouchNormal = axis * -1.f;
            bTouching = 1;
        }
        if (start > range.Max && start < range.Max + TouchDistance) {
            TouchNormal = axis;
            bTouching = 1;
        }
        if (std::fabs(delta) < SmallNumber)
            return !(start < range.Min) && !(start > range.Max);
    }

    const FLOAT scale = 1.f / delta;
    const bool forward = delta > 0.f;
    const FLOAT entry = ((forward ? range.Min : range.Max) - start) * scale;
    const FLOAT exit = ((forward ? range.Max : range.Min) - start) * scale;
    const FVector normal = forward ? axis * -1.f : axis;
    if (entry > EntryTime) {
        EntryTime = entry;
        EntryNormal = normal;
    }
    if (exit < ExitTime) {
        ExitTime = exit;
        ExitNormal = normal * -1.f;
    }
    return !(ExitTime < EntryTime) && !(ExitTime < 0.f);
}

UBOOL ConvexPlanesLineCheck(const FKConvexElem& elem, FCheckResult& result, const FVector& end, const FVector& start)
{
    const FVector delta = end - start;
    FLOAT entry = -MaxFloat, exit = MaxFloat;
    FVector normal{};
    for (INT i = 0; i < elem.FacePlaneData.Num(); i++) {
        const FPlane& plane = elem.FacePlaneData(i);
        const FLOAT speed = Dot(plane, delta);
        const FLOAT distance = Dot(plane, start) - plane.W;
        if (std::fabs(speed) < SmallNumber) {
            if (distance > 0.f)
                return 1;
            continue;
        }
        const FLOAT time = -(distance / speed);
        if (speed > 0.f) {
            exit = std::min(exit, time);
        } else if (time > entry) {
            entry = time;
            normal = plane;
        }
        if (entry > exit || exit < 0.f)
            return 1;
    }
    if (entry > result.Time)
        return 1;
    if (entry < 0.f) {
        result.Time = 0.f;
        result.Normal = SafeNormal(delta) * -1.f;
    } else {
        result.Time = entry;
        result.Normal = normal;
    }
    return 0;
}

// 82576a68: everything in the space of the hull, only the extent is in the world's
UBOOL ConvexLineCheck(const FKConvexElem& elem, FCheckResult& result, const FMatrix& worldToLocal, const FVector& end, const FVector& start,
                      const FVector& extent)
{
    if (!elem.FaceTriData.Num() || !elem.FacePlaneData.Num())
        return 1;
    if (IsZero(extent))
        return ConvexPlanesLineCheck(elem, result, end, start);

    const FHullTest hull(elem, worldToLocal, extent);
    FHullSweep sweep;
    if (!hull.TestAllAxes([&](const FVector& axis) { return sweep.TestAxis(axis, hull.GetTouchRange(axis), Dot(start, axis), Dot(end, axis)); }))
        return 1;

    const FVector direction = SafeNormal(end - start);
    if (sweep.bTouching) {
        result.Time = 0.f;
        result.Normal = SafeNormal(sweep.TouchNormal - direction * 0.05f);
        return 0;
    }
    if (sweep.EntryTime > result.Time)
        return 1;
    if (sweep.EntryTime < 0.f) {
        // it starts inside. let it go when it is on the way out and the way is short.
        if (sweep.ExitTime < -sweep.EntryTime && Dot(SafeNormal(sweep.ExitNormal), direction) > 0.9f) {
            result.Time = 1.f;
            return 1;
        }
        result.Time = 0.f;
        result.LevelIndex = 1;
        result.Normal = direction * -1.f;
    } else {
        result.Time = sweep.EntryTime;
        result.Normal = sweep.EntryNormal;
    }
    return 0;
}

// 82574690
UBOOL SphereLineCheck(FCheckResult& result, const FVector& center, const FVector& start, const FVector& direction, FLOAT radius, FLOAT length)
{
    const FVector offset = center - start;
    const FLOAT distanceSquared = Dot(offset, offset);
    if (distanceSquared < radius * radius) {
        result.Time = 0.f;
        result.Location = start;
        result.Normal = SafeNormal(offset) * -1.f;
        return 0;
    }
    if (length < ShortLength)
        return 1;
    const FLOAT along = Dot(direction, offset);
    if (along < 0.f)
        return 1;
    const FLOAT missSquared = distanceSquared - along * along;
    if (missSquared > radius * radius)
        return 1;
    const FLOAT distance = along - std::sqrt(radius * radius - missSquared);
    if (distance > length)
        return 1;
    result.Location = start + direction * distance;
    result.Normal = (result.Location - center) * (1.f / radius);
    result.Time = distance * (1.f / length);
    return 0;
}

struct FOrientedBox {
    FVector Center;
    FVector Axes[3];
    FVector Extent;
};

// two boxes, one of them moves
struct FBoxSweep {
    const FOrientedBox& Moving;
    const FOrientedBox& Fixed;
    const FVector& Start;
    const FVector& End;
    FLOAT EntryTime = -1.f;
    FLOAT ExitTime = 1.f;
    FVector HitNormal{};

    UBOOL TestAxis(const FVector& axis);
    UBOOL TestEdges(const FVector& a, const FVector& b);
    UBOOL Run();
};

// 825748d0, the fixed box: 825793b0. the moving box counts a little smaller than it is.
UBOOL FBoxSweep::TestAxis(const FVector& axis)
{
    constexpr FLOAT slowest = 1.e-5f;
    FInterval range;
    range.Add(Dot(Fixed.Center, axis));
    range.Grow(GetBoxRadius(axis, Fixed.Extent, Fixed.Axes) + GetBoxRadius(axis, Moving.Extent, Moving.Axes) * 0.95f);

    const FLOAT start = Dot(Start, axis);
    const FLOAT delta = Dot(End, axis) - start;
    const auto enter = [&](FLOAT time, const FVector& normal) {
        if (time > EntryTime) {
            EntryTime = time;
            HitNormal = normal;
        }
    };
    FLOAT exit = ExitTime;
    if (start < range.Min) {
        if (delta < slowest)
            return 0;
        enter((range.Min - start) / delta, axis * -1.f);
        exit = (range.Max - start) / delta;
    } else if (start > range.Max) {
        if (delta > -slowest)
            return 0;
        enter((range.Max - start) / delta, axis);
        exit = (range.Min - start) / delta;
    } else if (delta > slowest) {
        exit = (range.Max - start) / delta;
    } else if (delta < -slowest) {
        exit = (range.Min - start) / delta;
    }
    ExitTime = std::min(ExitTime, exit);
    return !(ExitTime < EntryTime);
}

// 82574b28
UBOOL FBoxSweep::TestEdges(const FVector& a, const FVector& b)
{
    const FVector axis = Cross(a, b);
    return Dot(axis, axis) < 1.e-5f || TestAxis(axis);
}

// 82574bd0: not 0 for a hit
UBOOL FBoxSweep::Run()
{
    for (const FVector& axis : Moving.Axes)
        if (!TestAxis(axis))
            return 0;
    for (const FVector& axis : Fixed.Axes)
        if (!TestAxis(axis))
            return 0;
    for (const FVector& a : Moving.Axes)
        for (const FVector& b : Fixed.Axes)
            if (!TestEdges(a, b))
                return 0;
    return EntryTime >= 0.f;
}

// 82575118
UBOOL BoxLineCheck(const FKBoxElem& elem, FCheckResult& result, const FMatrix& toWorld, FLOAT scale, const FVector& end, const FVector& start,
                   const FVector& extent)
{
    const FVector localStart = ToLocal(toWorld, start), localEnd = ToLocal(toWorld, end);
    const FVector half = MakeVector(elem.X, elem.Y, elem.Z) * (scale * 0.5f);
    if (IsZero(extent)) {
        FVector location, normal;
        FLOAT time;
        if (!LineExtentBoxIntersection(MakeBox(half * -1.f, half), localStart, localEnd, extent, location, normal, time))
            return 1;
        result.Location = TransformPoint(toWorld, location);
        result.Normal = TransformNormal(toWorld, normal);
        result.Time = time;
        return 0;
    }

    FOrientedBox moving{localStart, {}, extent};
    moving.Axes[0] = MakeVector(toWorld.XPlane.X, toWorld.YPlane.X, toWorld.ZPlane.X);
    moving.Axes[1] = MakeVector(toWorld.XPlane.Y, toWorld.YPlane.Y, toWorld.ZPlane.Y);
    moving.Axes[2] = MakeVector(toWorld.XPlane.Z, toWorld.YPlane.Z, toWorld.ZPlane.Z);
    const FOrientedBox fixed{{}, {MakeVector(1.f, 0.f, 0.f), MakeVector(0.f, 1.f, 0.f), MakeVector(0.f, 0.f, 1.f)}, half};
    FBoxSweep sweep{moving, fixed, localStart, localEnd};
    if (!sweep.Run())
        return 1;
    result.Normal = NormalizeOrKeep(TransformNormal(toWorld, sweep.HitNormal));
    result.Time = sweep.EntryTime;
    result.Location = Lerp(start, end, sweep.EntryTime);
    return 0;
}

// 82575fe8: a line against a capsule along its z axis, in the space of the capsule
UBOOL SphylLineCheck(const FKSphylElem& elem, FCheckResult& result, const FMatrix& toWorld, FLOAT scale, const FVector& end, const FVector& start)
{
    const FLOAT half = elem.Length * scale * 0.5f;
    const FLOAT radius = elem.Radius * scale;
    const FVector localStart = ToLocal(toWorld, start), localEnd = ToLocal(toWorld, end);
    FVector direction = localEnd - localStart;
    const FLOAT length = std::sqrt(Dot(direction, direction));
    if (length > ShortLength)
        direction = direction * (1.f / length);

    // which of the three parts the line can reach
    const bool startsAbove = localStart.Z >= half, endsAbove = localEnd.Z >= half;
    const bool startsBelow = localStart.Z < -half, endsBelow = localEnd.Z < -half;

    FCheckResult local;
    UBOOL missed = 1;
    if (startsAbove || endsAbove) {
        missed = SphereLineCheck(local, MakeVector(0.f, 0.f, half), localStart, direction, radius, length);
        if (!missed && local.Location.Z < half)
            missed = 1;
    }
    if ((startsBelow || endsBelow) && missed) {
        missed = SphereLineCheck(local, MakeVector(0.f, 0.f, -half), localStart, direction, radius, length);
        if (!missed && local.Location.Z > -half)
            missed = 1;
    }
    if (!(startsAbove && endsAbove) && !(startsBelow && endsBelow) && missed) {
        const FLOAT c = localStart.X * localStart.X + localStart.Y * localStart.Y - radius * radius;
        if (c <= 0.f && localStart.Z <= half && localStart.Z >= -half) {
            // the console leaves this normal in the space of the capsule
            result.Location = start;
            result.Normal = direction * -1.f;
            result.Time = 0.f;
            return 0;
        }
        const FLOAT a = direction.X * direction.X + direction.Y * direction.Y;
        const FLOAT b = 2.f * (direction.X * localStart.X + direction.Y * localStart.Y);
        const FLOAT root = b * b - 4.f * a * c;
        if (root >= 0.f && std::fabs(a) > SmallNumber) {
            const FLOAT distance = (-b - std::sqrt(root)) / (2.f * a);
            const FVector location = localStart + direction * distance;
            if (distance > 0.f && distance < length && location.Z <= half && location.Z >= -half) {
                local.Location = location;
                local.Normal = NormalizeOrKeep(MakeVector(location.X, location.Y, 0.f));
                local.Time = distance * (1.f / length);
                missed = 0;
            }
        }
    }
    if (missed)
        return 1;
    result.Location = TransformPoint(toWorld, local.Location);
    result.Normal = TransformNormal(toWorld, local.Normal);
    result.Time = local.Time;
    return 0;
}

// a shape that a box must leave on the shortest way
struct FShapePush {
    FLOAT BestDistance = MaxFloat;
    FVector Normal = MakeVector(1.f, 0.f, 0.f);

    UBOOL TestAxis(const FVector& axis, const FInterval& range, FLOAT position)
    {
        return PushAlongAxis(axis, position, range.Min, range.Max, BestDistance, Normal);
    }
};

// 825758e0, an axis: 825756a8
UBOOL BoxPointCheck(const FKBoxElem& elem, FShapePush& push, const FMatrix& toWorld, FLOAT scale, const FVector& location, const FVector& extent)
{
    const FVector half = MakeVector(elem.X, elem.Y, elem.Z) * (scale * 0.5f);
    const FVector rows[3] = {MatrixRow(toWorld, 0), MatrixRow(toWorld, 1), MatrixRow(toWorld, 2)};
    const FVector world[3] = {MakeVector(1.f, 0.f, 0.f), MakeVector(0.f, 1.f, 0.f), MakeVector(0.f, 0.f, 1.f)};
    const auto test = [&](const FVector& axis) -> UBOOL {
        if (Dot(axis, axis) < ShortLength)
            return 1;
        FInterval range;
        range.Add(Dot(toWorld.WPlane, axis));
        range.Grow(GetBoxRadius(axis, half, rows) + GetBoxRadius(axis, extent, world));
        return push.TestAxis(axis, range, Dot(location, axis));
    };
    for (const FVector& axis : rows)
        if (!test(axis))
            return 1;
    for (const FVector& axis : world)
        if (!test(axis))
            return 1;
    for (const FVector& a : world)
        for (const FVector& b : rows)
            if (!test(Cross(b, a)))
                return 1;
    return 0;
}

// 825777c8, an axis: 825776c0 and 82577550
UBOOL ConvexPointCheck(const FKConvexElem& elem, FShapePush& push, const FMatrix& worldToLocal, const FVector& location, const FVector& extent)
{
    const FHullTest hull(elem, worldToLocal, extent);
    return !hull.TestAllAxes([&](const FVector& axis) { return push.TestAxis(axis, hull.GetTouchRange(axis), Dot(location, axis)); });
}

// the normal of a surface in a space with any scale
FVector TransformHullNormal(const FMatrix& adjoint, FLOAT determinant, const FVector& normal)
{
    const FVector turned = TransformNormal(adjoint, normal);
    return SafeNormal(determinant < 0.f ? turned * -1.f : turned);
}

} // namespace

// 82571340
UBOOL AggregateLineCheck(const FKAggregateGeom& shapes, FCheckResult& result, const FMatrix& toWorld, const FVector& scale, const FVector& end,
                         const FVector& start, const FVector& extent, UBOOL stopAtAnyHit)
{
    const bool isLine = IsZero(extent);
    result.Time = 1.f;

    if (shapes.ConvexElems.Num() > 0) {
        const FMatrix scaledToWorld = ScaleRows(toWorld, scale);
        const FMatrix worldToLocal = MatrixInverse(scaledToWorld);
        const FVector localStart = TransformPoint(worldToLocal, start), localEnd = TransformPoint(worldToLocal, end);
        const FBox extentBox = TransformBox(MakeBox(extent * -1.f, extent), worldToLocal);
        const FVector reach = (extentBox.Max - extentBox.Min) * 0.5f + MakeVector(0.1f, 0.1f, 0.1f);
        const FVector low = MakeVector(std::min(localStart.X, localEnd.X), std::min(localStart.Y, localEnd.Y), std::min(localStart.Z, localEnd.Z));
        const FVector high = MakeVector(std::max(localStart.X, localEnd.X), std::max(localStart.Y, localEnd.Y), std::max(localStart.Z, localEnd.Z));
        const FBox sweptBox = MakeBox(low - reach, high + reach);

        for (INT i = 0; i < shapes.ConvexElems.Num(); i++) {
            const FKConvexElem& elem = shapes.ConvexElems(i);
            if (!isLine && !Intersects(elem.ElemBox, sweptBox))
                continue;
            FCheckResult hit;
            hit.Time = isLine ? result.Time : 1.f;
            ConvexLineCheck(elem, hit, worldToLocal, localEnd, localStart, extent);
            if (hit.Time < result.Time) {
                result.Time = hit.Time;
                result.Normal = hit.Normal;
                if (!isLine)
                    result.LevelIndex = hit.LevelIndex;
            }
        }
        if (result.Time < 1.f) {
            result.Normal = TransformHullNormal(TransposeAdjoint(scaledToWorld), MatrixDeterminant(scaledToWorld), result.Normal);
            result.Location = Lerp(start, end, result.Time);
        }
    }

    // the other shapes cannot be stretched
    if (HasUniformScale(scale)) {
        const auto keepNearest = [&](const FCheckResult& hit) {
            if (!(hit.Time < result.Time))
                return false;
            result = hit;
            return stopAtAnyHit != 0;
        };
        // spheres and capsules do not stop boxes
        for (INT i = 0; isLine && i < shapes.SphereElems.Num(); i++) {
            const FKSphereElem& elem = shapes.SphereElems(i);
            FVector direction = end - start;
            const FLOAT length = std::sqrt(Dot(direction, direction));
            if (length > ShortLength)
                direction = direction * (1.f / length);
            FCheckResult hit;
            SphereLineCheck(hit, TransformPoint(toWorld, elem.TM.WPlane), start, direction, elem.Radius * scale.X, length);
            if (keepNearest(hit))
                return 0;
        }
        for (INT i = 0; i < shapes.BoxElems.Num(); i++) {
            const FKBoxElem& elem = shapes.BoxElems(i);
            FCheckResult hit;
            BoxLineCheck(elem, hit, elem.TM * toWorld, scale.X, end, start, extent);
            if (keepNearest(hit))
                return 0;
        }
        for (INT i = 0; isLine && i < shapes.SphylElems.Num(); i++) {
            const FKSphylElem& elem = shapes.SphylElems(i);
            FCheckResult hit;
            SphylLineCheck(elem, hit, elem.TM * toWorld, scale.X, end, start);
            if (keepNearest(hit))
                return 0;
        }
    }
    return result.Time >= 1.f;
}

// 82572288: the last shape that touches the box decides
UBOOL AggregatePointCheck(const FKAggregateGeom& shapes, FCheckResult& result, const FMatrix& toWorld, const FVector& scale,
                          const FVector& location, const FVector& extent)
{
    UBOOL touches = 0;
    if (HasUniformScale(scale))
        for (INT i = 0; i < shapes.BoxElems.Num(); i++) {
            const FKBoxElem& elem = shapes.BoxElems(i);
            FShapePush push;
            if (BoxPointCheck(elem, push, elem.TM * toWorld, scale.X, location, extent))
                continue;
            touches = 1;
            result.Normal = push.Normal;
            result.Location = location + push.Normal * push.BestDistance;
        }

    if (shapes.ConvexElems.Num() > 0) {
        const FMatrix scaledToWorld = ScaleRows(toWorld, scale);
        const FMatrix worldToLocal = MatrixInverse(scaledToWorld);
        const FMatrix adjoint = TransposeAdjoint(scaledToWorld);
        const FLOAT determinant = MatrixDeterminant(scaledToWorld);
        const FVector localLocation = TransformPoint(worldToLocal, location);
        const FBox localBox = TransformBox(MakeBox(location - extent, location + extent), worldToLocal);
        for (INT i = 0; i < shapes.ConvexElems.Num(); i++) {
            const FKConvexElem& elem = shapes.ConvexElems(i);
            FShapePush push;
            if (!Intersects(elem.ElemBox, localBox) || ConvexPointCheck(elem, push, worldToLocal, localLocation, extent))
                continue;
            touches = 1;
            result.Location = TransformPoint(scaledToWorld, localLocation + push.Normal * push.BestDistance);
            result.Normal = TransformHullNormal(adjoint, determinant, push.Normal);
        }
    }
    return !touches;
}

// 823fda30
void GetTransformAndScale(const UPrimitiveComponent* component, FMatrix& transform, FVector& scale)
{
    scale = component->Scale3D * component->Scale;
    if (const AActor* owner = component->Owner) {
        const FVector ownerScale = owner->DrawScale3D * owner->DrawScale;
        scale = MakeVector(scale.X * ownerScale.X, scale.Y * ownerScale.Y, scale.Z * ownerScale.Z);
    }
    transform = component->LocalToWorld;
    MatrixRow(transform, 0) = MatrixRow(transform, 0) * (1.f / scale.X);
    MatrixRow(transform, 1) = MatrixRow(transform, 1) * (1.f / scale.Y);
    MatrixRow(transform, 2) = MatrixRow(transform, 2) * (1.f / scale.Z);
}
