#include "ShapeQueries.h"

#include <cmath>

// 82a45c70: the minimum of a quadratic in s and t over the unit square, by the region the free minimum is in.
NxReal NxSegmentSegmentDistanceSquared(const NxSegment& a, const NxSegment& b, NxReal* s, NxReal* t)
{
    const NxVec3 directionA = a.p1 - a.p0;
    const NxVec3 directionB = b.p1 - b.p0;
    const NxVec3 delta = a.p0 - b.p0;
    const NxReal a00 = directionA.Dot(directionA);
    const NxReal a01 = -directionA.Dot(directionB);
    const NxReal a11 = directionB.Dot(directionB);
    const NxReal b0 = delta.Dot(directionA);
    const NxReal b1 = -delta.Dot(directionB);
    const NxReal c = delta.Dot(delta);
    const NxReal det = std::fabs(a00 * a11 - a01 * a01);
    NxReal atS = 0.0f;
    NxReal atT = 0.0f;
    NxReal distance = 0.0f;

    // the minimum over s with t at 0 or 1. linear is half the slope at s = 0.
    const auto alongS = [&](NxReal edgeT, NxReal linear, NxReal rest) {
        atT = edgeT;
        if (linear >= 0.0f)
        {
            atS = 0.0f;
            distance = rest;
        }
        else if (-linear >= a00)
        {
            atS = 1.0f;
            distance = a00 + linear * 2.0f + rest;
        }
        else
        {
            atS = -(linear / a00);
            distance = linear * atS + rest;
        }
    };
    const auto alongT = [&](NxReal edgeS, NxReal linear, NxReal rest) {
        atS = edgeS;
        if (linear >= 0.0f)
        {
            atT = 0.0f;
            distance = rest;
        }
        else if (-linear >= a11)
        {
            atT = 1.0f;
            distance = a11 + linear * 2.0f + rest;
        }
        else
        {
            atT = -(linear / a11);
            distance = linear * atT + rest;
        }
    };
    const auto s0 = [&] { alongT(0.0f, b1, c); };
    const auto s1 = [&] { alongT(1.0f, a01 + b1, a00 + b0 * 2.0f + c); };
    const auto t0 = [&] { alongS(0.0f, b0, c); };
    const auto t1 = [&] { alongS(1.0f, a01 + b0, a11 + b1 * 2.0f + c); };

    if (det >= 0.01f)
    {
        const NxReal freeS = a01 * b1 - a11 * b0;
        const NxReal freeT = a01 * b0 - a00 * b1;
        if (freeS >= 0.0f)
        {
            if (freeS <= det)
            {
                if (freeT < 0.0f)
                    t0();
                else if (freeT > det)
                    t1();
                else
                {
                    const NxReal inverse = 1.0f / det;
                    atS = inverse * freeS;
                    atT = inverse * freeT;
                    distance = (b1 * 2.0f + (atT * a11 + atS * a01)) * atT + (b0 * 2.0f + (atT * a01 + atS * a00)) * atS + c;
                }
            }
            else if (freeT < 0.0f)
                -b0 < a00 ? t0() : s1();
            else if (freeT > det)
                -(a01 + b0) > a00 ? s1() : t1();
            else
                s1();
        }
        else if (freeT < 0.0f)
            b0 < 0.0f ? t0() : s0();
        else if (freeT > det)
            a01 + b0 < 0.0f ? t1() : s0();
        else
            s0();
    }
    else if (a01 > 0.0f)
    {
        // parallel, in opposite directions.
        if (-b0 <= a00)
            t0();
        else
        {
            atS = 1.0f;
            const NxReal over = b0 + a00;
            if (-over >= a01)
            {
                atT = 1.0f;
                distance = (b1 + b0 + a01) * 2.0f + c + a11 + a00;
            }
            else
            {
                atT = -(over / a01);
                distance = ((b1 + a01) * 2.0f + atT * a11) * atT + b0 * 2.0f + c + a00;
            }
        }
    }
    else if (-b0 >= a00)
    {
        // a segment without length ends here too.
        atS = 1.0f;
        distance = b0 * 2.0f + c + a00;
    }
    else if (b0 <= 0.0f)
        t0();
    else
    {
        atS = 0.0f;
        if (b0 >= -a01)
        {
            atT = 1.0f;
            distance = b1 * 2.0f + c + a11;
        }
        else
        {
            atT = -(b0 / a01);
            distance = (atT * a11 + b1 * 2.0f) * atT + c;
        }
    }
    if (s)
        *s = atS;
    if (t)
        *t = atT;
    return std::fabs(distance);
}

// clamps value and adds the square of what was cut off.
static NxReal ClampOutside(NxReal value, NxReal extent, NxReal& distanceSq)
{
    if (value < -extent)
    {
        distanceSq += (extent + value) * (extent + value);
        return -extent;
    }
    if (value > extent)
    {
        distanceSq += (value - extent) * (value - extent);
        return extent;
    }
    return value;
}

// 82a6d770
NxReal NxPointBoxDistanceSquared(const NxVec3& point, const NxBox& box, NxVec3* boxPoint)
{
    NxVec3 local = box.rot.MultiplyByTranspose(point - box.center);
    NxReal distanceSq = 0.0f;
    local.x = ClampOutside(local.x, box.extents.x, distanceSq);
    local.y = ClampOutside(local.y, box.extents.y, distanceSq);
    local.z = ClampOutside(local.z, box.extents.z, distanceSq);
    if (boxPoint)
        *boxPoint = local;
    return distanceSq;
}

namespace
{
// a line and a box in the space of the box, turned so that the line's direction is never negative.
struct LineBox
{
    NxReal Point[3];
    NxReal Direction[3];
    NxReal Extents[3];
    NxReal T = 0.0f;
    NxReal DistanceSq = 0.0f;

    // 82a456f0: the direction is zero.
    void AllZero()
    {
        for (int i = 0; i < 3; ++i)
            Point[i] = ClampOutside(Point[i], Extents[i], DistanceSq);
        T = 0.0f;
    }

    // 82a45608: the line runs along axis a.
    void TwoZero(int a, int b, int c)
    {
        T = (Extents[a] - Point[a]) / Direction[a];
        Point[a] = Extents[a];
        Point[b] = ClampOutside(Point[b], Extents[b], DistanceSq);
        Point[c] = ClampOutside(Point[c], Extents[c], DistanceSq);
    }

    // the line leaves through the side of a, or passes the edge a, b below the side of b.
    void LeaveThrough(int a, int b)
    {
        const NxReal pastA = Point[a] - Extents[a];
        Point[a] = Extents[a];
        const NxReal above = Extents[b] + Point[b];
        const NxReal miss = pastA * Direction[b] - Direction[a] * above;
        if (miss >= 0.0f)
        {
            const NxReal inverse = 1.0f / (Direction[b] * Direction[b] + Direction[a] * Direction[a]);
            DistanceSq += inverse * miss * miss;
            T = -((above * Direction[b] + pastA * Direction[a]) * inverse);
            Point[b] = -Extents[b];
        }
        else
        {
            const NxReal inverse = 1.0f / Direction[a];
            Point[b] = Point[b] - inverse * (pastA * Direction[b]);
            T = -(inverse * pastA);
        }
    }

    // 82aa2a38: the line has no part along c.
    void OneZero(int a, int b, int c)
    {
        if ((Point[a] - Extents[a]) * Direction[b] >= (Point[b] - Extents[b]) * Direction[a])
            LeaveThrough(a, b);
        else
            LeaveThrough(b, a);
        Point[c] = ClampOutside(Point[c], Extents[c], DistanceSq);
    }

    // the closest point is on the edge of the sides a and -c. free is how far along b it is, times the squared length of the direction across.
    void OnEdge(int a, int b, int c, NxReal free, const NxReal (&past)[3], const NxReal (&above)[3])
    {
        const NxReal across = Direction[c] * Direction[c] + Direction[a] * Direction[a];
        const bool pastEnd = free > across * Extents[b] * 2.0f;
        const NxReal at = free / across;
        const NxReal rest = pastEnd ? past[b] : above[b] - at;
        const NxReal delta = Direction[b] * rest + (above[c] * Direction[c] + past[a] * Direction[a]);
        T = -1.0f / (Direction[b] * Direction[b] + across) * delta;
        DistanceSq += rest * rest + (T * delta + (above[c] * above[c] + past[a] * past[a]));
        Point[a] = Extents[a];
        Point[b] = pastEnd ? Extents[b] : at - Extents[b];
        Point[c] = -Extents[c];
    }

    // 82a44ee0: the line crosses the plane of side a first.
    void Face(int a, int b, int c, const NxReal (&past)[3])
    {
        NxReal above[3] = {};
        above[b] = Point[b] + Extents[b];
        above[c] = Point[c] + Extents[c];
        const auto free = [&](int along, int other) {
            const NxReal across = Direction[other] * Direction[other] + Direction[a] * Direction[a];
            return above[along] * across - (above[other] * Direction[other] + Direction[a] * past[a]) * Direction[along];
        };
        const bool insideB = above[b] * Direction[a] >= Direction[b] * past[a];
        const bool insideC = above[c] * Direction[a] >= Direction[c] * past[a];
        if (insideB && insideC)
        {
            const NxReal inverse = 1.0f / Direction[a];
            Point[a] = Extents[a];
            Point[b] = Point[b] - past[a] * inverse * Direction[b];
            Point[c] = Point[c] - Direction[c] * past[a] * inverse;
            T = -(past[a] * inverse);
            return;
        }
        if (insideB)
            return OnEdge(a, b, c, free(b, c), past, above);
        if (insideC)
            return OnEdge(a, c, b, free(c, b), past, above);
        const NxReal freeB = free(b, c);
        if (freeB >= 0.0f)
            return OnEdge(a, b, c, freeB, past, above);
        const NxReal freeC = free(c, b);
        if (freeC >= 0.0f)
            return OnEdge(a, c, b, freeC, past, above);
        // the corner of the sides a, -b and -c.
        const NxReal delta = above[c] * Direction[c] + (above[b] * Direction[b] + past[a] * Direction[a]);
        T = -1.0f / (Direction[c] * Direction[c] + (Direction[b] * Direction[b] + Direction[a] * Direction[a])) * delta;
        DistanceSq += T * delta + (above[c] * above[c] + (above[b] * above[b] + past[a] * past[a]));
        Point[a] = Extents[a];
        Point[b] = -Extents[b];
        Point[c] = -Extents[c];
    }

    // 82a454d8
    void NoZero()
    {
        const NxReal past[3] = {Point[0] - Extents[0], Point[1] - Extents[1], Point[2] - Extents[2]};
        if (Direction[1] * past[0] >= Direction[0] * past[1])
            Direction[2] * past[0] >= Direction[0] * past[2] ? Face(0, 1, 2, past) : Face(2, 0, 1, past);
        else
            Direction[2] * past[1] >= Direction[1] * past[2] ? Face(1, 2, 0, past) : Face(2, 0, 1, past);
    }
};
}

// 82a457f0
static NxReal LineBoxDistanceSquared(const NxVec3& origin, const NxVec3& direction, const NxBox& box, NxReal& t, NxVec3& boxPoint)
{
    const NxVec3 p = box.rot.MultiplyByTranspose(origin - box.center);
    const NxVec3 d = box.rot.MultiplyByTranspose(direction);
    LineBox line = {{p.x, p.y, p.z}, {d.x, d.y, d.z}, {box.extents.x, box.extents.y, box.extents.z}};
    bool mirrored[3];
    for (int i = 0; i < 3; ++i)
    {
        mirrored[i] = line.Direction[i] < 0.0f;
        if (mirrored[i])
        {
            line.Point[i] = -line.Point[i];
            line.Direction[i] = -line.Direction[i];
        }
    }
    const bool x = line.Direction[0] > 0.0f;
    const bool y = line.Direction[1] > 0.0f;
    const bool z = line.Direction[2] > 0.0f;
    if (x && y)
        z ? line.NoZero() : line.OneZero(0, 1, 2);
    else if (x)
        z ? line.OneZero(0, 2, 1) : line.TwoZero(0, 1, 2);
    else if (y)
        z ? line.OneZero(1, 2, 0) : line.TwoZero(1, 0, 2);
    else
        z ? line.TwoZero(2, 0, 1) : line.AllZero();
    t = line.T;
    for (int i = 0; i < 3; ++i)
        (&boxPoint.x)[i] = mirrored[i] ? -line.Point[i] : line.Point[i];
    return line.DistanceSq;
}

// 82a45b00
NxReal NxSegmentBoxDistanceSquared(const NxSegment& segment, const NxBox& box, NxReal* t, NxVec3* boxPoint)
{
    NxReal at;
    NxVec3 onBox;
    const NxReal distanceSq = LineBoxDistanceSquared(segment.p0, segment.p1 - segment.p0, box, at, onBox);
    if (at < 0.0f || at > 1.0f)
    {
        if (t)
            *t = at < 0.0f ? 0.0f : 1.0f;
        return NxPointBoxDistanceSquared(at < 0.0f ? segment.p0 : segment.p1, box, boxPoint);
    }
    if (t)
        *t = at;
    if (boxPoint)
        *boxPoint = onBox;
    return distanceSq;
}
