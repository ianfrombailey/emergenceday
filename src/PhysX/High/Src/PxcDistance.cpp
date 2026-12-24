#include "PxcDistance.h"

#include <cfloat>
#include <utility>

// 82aa0608: the minimum of a quadratic in s and t over the unit square, by the region the free minimum is in.
float PxcDistanceSegmentSegmentSquared(const PxcVec3& originA, const PxcVec3& directionA, const PxcVec3& originB, const PxcVec3& directionB, float* s, float* t)
{
    const PxcVec3 delta = PxcSub(originA, originB);
    const float a00 = PxcDot(directionA, directionA);
    const float a01 = -PxcDot(directionA, directionB);
    const float a11 = PxcDot(directionB, directionB);
    const float b0 = PxcDot(delta, directionA);
    const float b1 = -PxcDot(delta, directionB);
    const float c = PxcDot(delta, delta);
    const float det = std::fabs(a00 * a11 - a01 * a01);
    float atS = 0.0f;
    float atT = 0.0f;
    float distance = 0.0f;

    // the minimum over s with t at 0 or 1. linear is half the slope at s = 0.
    const auto alongS = [&](float edgeT, float linear, float rest) {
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
    const auto alongT = [&](float edgeS, float linear, float rest) {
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
        const float freeS = a01 * b1 - a11 * b0;
        const float freeT = a01 * b0 - a00 * b1;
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
                    const float inverse = 1.0f / det;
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
            const float over = b0 + a00;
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
        // a first segment without length ends here too.
        atS = 1.0f;
        distance = a00 + b0 * 2.0f + c;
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
static float ClampOutside(float value, float extent, float& distanceSq)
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

// 82aa3690, 82a77e00
float PxcDistancePointBoxSquared(const PxcVec3& point, const PxcOrientedBox& box, PxcVec3* closest)
{
    PxcVec3 local = box.Pose.TransformInverse(point);
    float distanceSq = 0.0f;
    local.x = ClampOutside(local.x, box.Extents.x, distanceSq);
    local.y = ClampOutside(local.y, box.Extents.y, distanceSq);
    local.z = ClampOutside(local.z, box.Extents.z, distanceSq);
    if (closest)
        *closest = local;
    return distanceSq;
}

namespace
{
// a line and a box in the space of the box, turned so that the line's direction is never negative.
struct LineBox
{
    float Point[3];
    float Direction[3];
    float Extents[3];
    float T = 0.0f;
    float DistanceSq = 0.0f;

    // 82a456f0: the direction is zero.
    void AllZero()
    {
        for (int i = 0; i < 3; ++i)
            Point[i] = ClampOutside(Point[i], Extents[i], DistanceSq);
        T = 0.0f;
    }

    // 82a45608, 82a47e58: the line runs along axis a.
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
        const float pastA = Point[a] - Extents[a];
        Point[a] = Extents[a];
        const float above = Extents[b] + Point[b];
        const float miss = pastA * Direction[b] - Direction[a] * above;
        if (miss >= 0.0f)
        {
            const float inverse = 1.0f / (Direction[b] * Direction[b] + Direction[a] * Direction[a]);
            DistanceSq += inverse * miss * miss;
            T = -((above * Direction[b] + pastA * Direction[a]) * inverse);
            Point[b] = -Extents[b];
        }
        else
        {
            const float inverse = 1.0f / Direction[a];
            Point[b] = Point[b] - inverse * (pastA * Direction[b]);
            T = -(inverse * pastA);
        }
    }

    // 82aa2a38, 82a670e0: the line has no part along c.
    void OneZero(int a, int b, int c)
    {
        if ((Point[a] - Extents[a]) * Direction[b] >= (Point[b] - Extents[b]) * Direction[a])
            LeaveThrough(a, b);
        else
            LeaveThrough(b, a);
        Point[c] = ClampOutside(Point[c], Extents[c], DistanceSq);
    }

    // the closest point is on the edge of the sides a and -c. free is how far along b it is, times the squared length of the direction across.
    void OnEdge(int a, int b, int c, float free, const float (&past)[3], const float (&above)[3])
    {
        const float across = Direction[c] * Direction[c] + Direction[a] * Direction[a];
        const bool pastEnd = free > across * Extents[b] * 2.0f;
        const float at = free / across;
        const float rest = pastEnd ? past[b] : above[b] - at;
        const float delta = Direction[b] * rest + (above[c] * Direction[c] + past[a] * Direction[a]);
        T = -1.0f / (Direction[b] * Direction[b] + across) * delta;
        DistanceSq += rest * rest + (T * delta + (above[c] * above[c] + past[a] * past[a]));
        Point[a] = Extents[a];
        Point[b] = pastEnd ? Extents[b] : at - Extents[b];
        Point[c] = -Extents[c];
    }

    // 82aa2310, 82a669b8: the line crosses the plane of side a first.
    void Face(int a, int b, int c, const float (&past)[3])
    {
        float above[3] = {};
        above[b] = Point[b] + Extents[b];
        above[c] = Point[c] + Extents[c];
        const auto free = [&](int along, int other) {
            const float across = Direction[other] * Direction[other] + Direction[a] * Direction[a];
            return above[along] * across - (above[other] * Direction[other] + Direction[a] * past[a]) * Direction[along];
        };
        const bool insideB = above[b] * Direction[a] >= Direction[b] * past[a];
        const bool insideC = above[c] * Direction[a] >= Direction[c] * past[a];
        if (insideB && insideC)
        {
            const float inverse = 1.0f / Direction[a];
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
        const float freeB = free(b, c);
        if (freeB >= 0.0f)
            return OnEdge(a, b, c, freeB, past, above);
        const float freeC = free(c, b);
        if (freeC >= 0.0f)
            return OnEdge(a, c, b, freeC, past, above);
        // the corner of the sides a, -b and -c.
        const float delta = above[c] * Direction[c] + (above[b] * Direction[b] + past[a] * Direction[a]);
        T = -1.0f / (Direction[c] * Direction[c] + (Direction[b] * Direction[b] + Direction[a] * Direction[a])) * delta;
        DistanceSq += T * delta + (above[c] * above[c] + (above[b] * above[b] + past[a] * past[a]));
        Point[a] = Extents[a];
        Point[b] = -Extents[b];
        Point[c] = -Extents[c];
    }

    // 82aa2908, 82a66fb0
    void NoZero()
    {
        const float past[3] = {Point[0] - Extents[0], Point[1] - Extents[1], Point[2] - Extents[2]};
        if (Direction[1] * past[0] >= Direction[0] * past[1])
            Direction[2] * past[0] >= Direction[0] * past[2] ? Face(0, 1, 2, past) : Face(2, 0, 1, past);
        else
            Direction[2] * past[1] >= Direction[1] * past[2] ? Face(1, 2, 0, past) : Face(2, 0, 1, past);
    }
};
}

// 82aa2c28, 82a672d0
float PxcDistanceLineBoxSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcOrientedBox& box, float* t, PxcVec3* closest)
{
    const PxcVec3 p = box.Pose.TransformInverse(origin);
    const PxcVec3 d = box.Pose.RotateInverse(direction);
    LineBox line = {{p.x, p.y, p.z}, {d.x, d.y, d.z}, {box.Extents.x, box.Extents.y, box.Extents.z}};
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
    if (t)
        *t = line.T;
    if (closest)
        *closest = {mirrored[0] ? -line.Point[0] : line.Point[0], mirrored[1] ? -line.Point[1] : line.Point[1], mirrored[2] ? -line.Point[2] : line.Point[2]};
    return line.DistanceSq;
}

// 82aa2f30, 82a675d8
float PxcDistanceSegmentBoxSquared(const PxcVec3& start, const PxcVec3& end, const PxcOrientedBox& box, float* t, PxcVec3* closest)
{
    float at;
    PxcVec3 onBox;
    const float distanceSq = PxcDistanceLineBoxSquared(start, PxcSub(end, start), box, &at, &onBox);
    if (at < 0.0f || at > 1.0f)
    {
        if (t)
            *t = at < 0.0f ? 0.0f : 1.0f;
        return PxcDistancePointBoxSquared(at < 0.0f ? start : end, box, closest);
    }
    if (t)
        *t = at;
    if (closest)
        *closest = onBox;
    return distanceSq;
}

// 82aa3030
s32 PxcRayBounds(const PxcVec3& min, const PxcVec3& max, const PxcVec3& origin, const PxcVec3& direction, float& enter, float& leave)
{
    const float small = 1.19e-07f;
    enter = -FLT_MAX;
    leave = FLT_MAX;
    s32 side = -1;
    for (s32 i = 0; i < 3; ++i)
    {
        const float o = (&origin.x)[i];
        const float d = (&direction.x)[i];
        const float low = (&min.x)[i];
        const float high = (&max.x)[i];
        if (d > -small && d < small)
        {
            if (o < low || o > high)
                return -1;
            continue;
        }
        const float inverse = 1.0f / d;
        float nearT = (low - o) * inverse;
        float farT = (high - o) * inverse;
        s32 nearSide = i;
        if (nearT > farT)
        {
            std::swap(nearT, farT);
            nearSide = i + 3;
        }
        if (nearT > enter)
        {
            enter = nearT;
            side = nearSide;
        }
        if (farT < leave)
            leave = farT;
        if (enter > leave || leave < small)
            return -1;
    }
    return enter > leave || leave < small ? -1 : side;
}

// 82aa2058
bool PxcSweepEdgeSegment(const PxcVec3& edge0, const PxcVec3& edge1, const PxcVec3& direction, const PxcVec3& start, const PxcVec3& end, float& t, PxcVec3& point)
{
    const PxcVec3 edge = PxcSub(edge1, edge0);
    // the plane the edge moves in.
    PxcVec3 normal = PxcCross(edge, direction);
    const float lengthSq = PxcDot(normal, normal);
    normal = lengthSq > 0.0f ? PxcScale(normal, 1.0f / std::sqrt(lengthSq)) : PxcVec3{};
    const float offset = -PxcDot(normal, edge0);
    const float startSide = PxcDot(start, normal) + offset;
    if ((PxcDot(end, normal) + offset) * startSide > 0.0f)
        return false;
    PxcVec3 along = PxcSub(end, start);
    const float alongSq = PxcDot(along, along);
    along = alongSq > 0.0f ? PxcScale(along, 1.0f / std::sqrt(alongSq)) : PxcVec3{};
    const float slope = PxcDot(along, normal);
    if (slope == 0.0f)
        return false;
    point = PxcAddScaled(start, along, -(startSide / slope));

    // solved in the two axes the plane is steepest over.
    const PxcVec3 size = {std::fabs(normal.x), std::fabs(normal.y), std::fabs(normal.z)};
    s32 u = 1;
    s32 v = 0;
    if (size.x > size.y && size.x > size.z)
    {
        u = 2;
        v = 1;
    }
    else if (!(size.x > size.y) && size.y > size.z)
        u = 2;
    const auto part = [](const PxcVec3& a, s32 i) { return (&a.x)[i]; };
    t = ((part(point, u) - part(edge0, u)) * part(edge, v) - (part(point, v) - part(edge0, v)) * part(edge, u)) /
        (part(direction, u) * part(edge, v) - part(direction, v) * part(edge, u));
    if (t < 0.0f)
        return false;
    point = PxcAddScaled(point, direction, -t);
    return PxcDot(PxcSub(edge0, point), PxcSub(edge1, point)) < 0.0f;
}

// 82aa3168
float PxcDistancePointTriangleSquared(const PxcVec3& point, const PxcVec3& a, const PxcVec3& edge0, const PxcVec3& edge1, float* u, float* v)
{
    const PxcVec3 delta = PxcSub(a, point);
    const float a00 = PxcDot(edge0, edge0);
    const float a01 = PxcDot(edge1, edge0);
    const float a11 = PxcDot(edge1, edge1);
    const float b0 = PxcDot(delta, edge0);
    const float b1 = PxcDot(delta, edge1);
    const float c = PxcDot(delta, delta);
    const float freeU = b1 * a01 - b0 * a11;
    const float freeV = b0 * a01 - b1 * a00;
    const float det = std::fabs(a11 * a00 - a01 * a01);
    float atU = 0.0f;
    float atV = 0.0f;
    float distance = c;

    const auto alongEdge = [&](float& at, float lengthSq, float slope) {
        if (slope >= 0.0f)
            return;
        at = -slope >= lengthSq ? 1.0f : -(slope / lengthSq);
        distance = -slope >= lengthSq ? slope * 2.0f + c + lengthSq : at * slope + c;
    };
    const auto inside = [&] { distance = (b1 * 2.0f + (atV * a11 + atU * a01)) * atV + (b0 * 2.0f + (atV * a01 + atU * a00)) * atU + c; };
    const auto endU = [&] { atU = 1.0f; distance = b0 * 2.0f + c + a00; };
    const auto endV = [&] { atV = 1.0f; distance = b1 * 2.0f + c + a11; };
    const float farSq = a00 - a01 * 2.0f + a11;

    if (!(freeV + freeU > det))
    {
        if (freeU < 0.0f)
            freeV < 0.0f && b0 < 0.0f ? alongEdge(atU, a00, b0) : alongEdge(atV, a11, b1);
        else if (freeV < 0.0f)
            alongEdge(atU, a00, b0);
        else if (det == 0.0f)
            distance = 3.4028234663852886e+38f;
        else
        {
            atU = 1.0f / det * freeU;
            atV = 1.0f / det * freeV;
            inside();
        }
    }
    else if (freeU < 0.0f)
    {
        const float low = b0 + a01;
        const float high = b1 + a11;
        if (!(high > low))
            high > 0.0f ? alongEdge(atV, a11, b1) : endV();
        else if (high - low >= farSq)
            endU();
        else
        {
            atU = (high - low) / farSq;
            atV = 1.0f - atU;
            inside();
        }
    }
    else if (freeV < 0.0f)
    {
        const float low = b1 + a01;
        const float high = b0 + a00;
        if (!(high > low))
            high > 0.0f ? alongEdge(atU, a00, b0) : endU();
        else if (high - low >= farSq)
            endV();
        else
        {
            atV = (high - low) / farSq;
            atU = 1.0f - atV;
            inside();
        }
    }
    else
    {
        const float over = b1 + a11 - a01 - b0;
        if (!(over > 0.0f))
            endV();
        else if (over >= farSq)
            endU();
        else
        {
            atU = over / farSq;
            atV = 1.0f - atU;
            inside();
        }
    }
    if (u)
        *u = atU;
    if (v)
        *v = atV;
    return std::fabs(distance);
}
