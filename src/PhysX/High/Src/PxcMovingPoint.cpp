#include "PxcMovingPoint.h"
#include "PxcMath.h"
#include "PxcPolyhedron.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

static const float Skin = 0.01f;
static const float Offset = 1e-4f;
static const float Tiny = 1e-5f;

static PxcVec3 Normalized(const PxcVec3& v)
{
    const float length = std::sqrt(PxcDot(v, v));
    return length != 0.0f ? PxcScale(v, 1.0f / length) : v;
}

static float Clamp(float value, float extent)
{
    return value > extent ? extent : value < -extent ? -extent : value;
}

PxcVec3 PxcMovingPoint::At(float time) const
{
    return PxcAdd(PxcScale(Start, 1.0f - time), PxcScale(End, time));
}

// 82a67a48
void PxcMovingPoint::PushOut(const PxcVec3& position, const PxcVec3& normal, const void* shape)
{
    const PxcVec3 place = PxcAddScaled(position, normal, Offset);
    if (Time >= 1.0f)
    {
        // the average of all shapes it began in.
        const float inverse = 1.0f / (Time + 1.0f);
        Position = PxcScale(PxcAdd(PxcScale(Position, Time), place), inverse);
        Normal = PxcScale(PxcAdd(normal, PxcScale(Normal, Time)), inverse);
        Time += 1.0f;
    }
    else
    {
        Position = place;
        Normal = normal;
        Time = 1.0f;
    }
    Shape = shape;
    Start = Position;
}

// 82a67b80
bool PxcMovingPoint::TryHit(float time, const PxcVec3& normal, const void* shape)
{
    if (!(Time < 1.0f && time >= 0.0f && time < 1.0f && (Time < 0.0f || time < Time)))
        return false;
    Time = time;
    Position = PxcAddScaled(At(time), normal, Offset);
    Normal = normal;
    Shape = shape;
    return true;
}

// 82a67c88
bool PxcMovingPoint::TryNear(float distance, const PxcVec3& position, const PxcVec3& normal, const void* shape)
{
    if (!(Time < 0.0f && distance >= 0.0f && distance <= Skin))
        return false;
    // the closer, the higher.
    float time = distance * -100.0f;
    if (!(Time < time))
        return false;
    if (time >= 0.0f)
        time = -1e-4f;
    Time = time;
    Position = PxcAddScaled(position, normal, Offset);
    Normal = normal;
    Shape = shape;
    return true;
}

// 82a68600
bool PxcFirstRoot(float a, float b, float c, float low, float high, float& root)
{
    if (std::fabs(a) >= Tiny)
    {
        float half = b * 0.5f;
        const float square = half * half - a * c;
        if (square < 0.0f)
            return false;
        const float width = std::sqrt(square);
        if (a < 0.0f)
        {
            a = -a;
            half = -half;
        }
        root = (-half - width) * (1.0f / a);
        if (root > high)
            return false;
        if (root < low)
            root = (width - half) * (1.0f / a);
    }
    else if (b != 0.0f)
        root = -(c / b);
    else if (c != 0.0f)
        return false;
    else
        root = 0.0f;
    return !(root < low) && !(root > high);
}

// 82a686d8
bool PxcIsOverTriangle(const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, const PxcVec3& point)
{
    const PxcVec3 edge0 = PxcSub(b, a), edge1 = PxcSub(c, a), offset = PxcSub(a, point);
    const float a00 = PxcDot(edge0, edge0), a01 = PxcDot(edge1, edge0), a11 = PxcDot(edge1, edge1);
    const float b0 = PxcDot(offset, edge0), b1 = PxcDot(offset, edge1);
    const float s = b1 * a01 - b0 * a11;
    const float t = b0 * a01 - b1 * a00;
    return !(s < 0.0f) && !(t < 0.0f) && !(a11 * a00 - a01 * a01 < t + s);
}

// 82a687b8
PxcVec3 PxcClosestOnTriangle(const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, const PxcVec3& point)
{
    const PxcVec3 edge0 = PxcSub(b, a), edge1 = PxcSub(c, a), offset = PxcSub(a, point);
    const float a00 = PxcDot(edge0, edge0), a01 = PxcDot(edge1, edge0), a11 = PxcDot(edge1, edge1);
    const float b0 = PxcDot(offset, edge0), b1 = PxcDot(offset, edge1);
    const float determinant = a11 * a00 - a01 * a01;
    float s = b1 * a01 - b0 * a11;
    float t = b0 * a01 - b1 * a00;
    if (determinant == 0.0f || a00 == 0.0f || a11 == 0.0f)
        return a;
    if (determinant < t + s)
    {
        if (s < 0.0f)
            return c;
        if (t < 0.0f)
            return b;
        const float along = a11 + b1 - a01 - b0;
        const float length = a00 + a11 - a01 * 2.0f;
        s = along <= 0.0f ? 0.0f : along >= length ? 1.0f : along / length;
        t = 1.0f - s;
    }
    else if (s < 0.0f)
    {
        if (t < 0.0f)
            return a;
        s = 0.0f;
        t = b1 >= 0.0f ? 0.0f : b1 + a11 <= 0.0f ? 1.0f : -(b1 / a11);
    }
    else if (t < 0.0f)
    {
        s = b0 >= 0.0f ? 0.0f : b0 + a00 <= 0.0f ? 1.0f : -(b0 / a00);
        t = 0.0f;
    }
    else
    {
        const float inverse = 1.0f / determinant;
        s *= inverse;
        t *= inverse;
    }
    return PxcAddScaled(PxcAddScaled(a, edge0, s), edge1, t);
}

// 82a68a78
bool PxcLineTriangle(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& a, const PxcVec3& b, const PxcVec3& c, PxcVec3& position, float& time)
{
    const PxcVec3 edge0 = PxcSub(b, a), edge1 = PxcSub(c, a);
    const PxcVec3 across = PxcCross(direction, edge1);
    const float determinant = PxcDot(across, edge0);
    if (determinant > -1e-6f && determinant < 1e-6f)
        return false;
    const float inverse = 1.0f / determinant;
    const PxcVec3 offset = PxcSub(origin, a);
    const float u = PxcDot(offset, across) * inverse;
    if (!(u >= 0.0f && u <= 1.0f))
        return false;
    const PxcVec3 other = PxcCross(offset, edge0);
    const float v = PxcDot(direction, other) * inverse;
    if (!(v >= 0.0f && v + u <= 1.0f))
        return false;
    time = PxcDot(other, edge1) * inverse;
    position = PxcAddScaled(PxcAddScaled(a, edge0, u), edge1, v);
    return true;
}

// 82a68c28
bool PxcSweepSphereEdge(const PxcVec3& start, const PxcVec3& end, float radius, const PxcVec3& a, const PxcVec3& b, float& time, PxcVec3& closest)
{
    const PxcVec3 edge = PxcSub(b, a), offset = PxcSub(start, a), motion = PxcSub(end, start);
    const float lengthSq = PxcDot(edge, edge);
    const float inverse = lengthSq > Tiny ? 1.0f / lengthSq : 0.0f;
    // what is left of both across the edge.
    const PxcVec3 from = PxcAddScaled(offset, edge, -(PxcDot(offset, edge) * inverse));
    const PxcVec3 across = PxcAddScaled(motion, edge, -(PxcDot(motion, edge) * inverse));
    if (!PxcFirstRoot(PxcDot(across, across), PxcDot(from, across) * 2.0f, PxcDot(from, from) - radius * radius, 0.0f, 1.0f, time))
        return false;
    const PxcVec3 place = PxcAdd(PxcScale(start, 1.0f - time), PxcScale(end, time));
    const float at = PxcDot(PxcSub(place, a), edge) * inverse;
    if (!(at >= 0.0f && at <= 1.0f))
        return false;
    closest = PxcAddScaled(a, edge, at);
    return true;
}

// 82a680f0
bool PxcMovePointPlane(PxcMovingPoint& point, const PxcVec3& normal, float d, const void* shape)
{
    const float distance = PxcDot(point.Start, normal) + d;
    const PxcVec3 touch = PxcAddScaled(PxcAddScaled(point.Start, normal, -distance), normal, point.Radius);
    if (distance < point.Radius)
    {
        point.PushOut(touch, normal, shape);
        return true;
    }
    if (!(point.Time < 1.0f))
        return false;
    bool found = distance < point.Radius + Skin && point.TryNear(distance - point.Radius, touch, normal, shape);
    const float along = PxcDot(PxcSub(point.End, point.Start), normal);
    if (along != 0.0f && point.TryHit((point.Radius - d - PxcDot(point.Start, normal)) / along, normal, shape))
        found = true;
    return found;
}

// 82a695b8
bool PxcMovePointSphere(PxcMovingPoint& point, float radius, const void* shape)
{
    const float reach = point.Radius + radius;
    const PxcVec3 start = point.Start;
    const float distanceSq = PxcDot(start, start);
    if (distanceSq < reach * reach)
    {
        const PxcVec3 normal = Normalized(start);
        point.PushOut(PxcScale(normal, reach), normal, shape);
        return true;
    }
    if (!(point.Time < 1.0f))
        return false;
    bool found = false;
    const PxcVec3 motion = PxcSub(point.End, start);
    float time;
    if (PxcFirstRoot(PxcDot(motion, motion), PxcDot(start, motion) * 2.0f, distanceSq - reach * reach, 0.0f, 1.0f, time))
        found = point.TryHit(time, Normalized(point.At(time)), shape);
    if (distanceSq < (reach + Skin) * (reach + Skin))
    {
        const PxcVec3 normal = Normalized(start);
        if (point.TryNear(std::sqrt(distanceSq) - reach, PxcScale(normal, reach), normal, shape))
            found = true;
    }
    return found;
}

// 82a69080
bool PxcMovePointBox(PxcMovingPoint& point, const PxcVec3& extents, const void* shape)
{
    const float start[3] = {point.Start.x, point.Start.y, point.Start.z};
    const float reach[3] = {point.Radius + extents.x, point.Radius + extents.y, point.Radius + extents.z};
    const auto axis = [](int i, float sign) { return PxcVec3{i == 0 ? sign : 0.0f, i == 1 ? sign : 0.0f, i == 2 ? sign : 0.0f}; };
    bool inside = true;
    for (int i = 0; i < 3; ++i)
        inside = inside && -reach[i] < start[i] && start[i] < reach[i];
    if (inside)
    {
        float least = FLT_MAX;
        PxcVec3 normal = {};
        for (int i = 0; i < 3; ++i)
        {
            for (float sign : {-1.0f, 1.0f})
            {
                const float depth = reach[i] - sign * start[i];
                if (depth < least)
                {
                    least = depth;
                    normal = axis(i, sign);
                }
            }
        }
        point.PushOut(PxcAddScaled(point.Start, normal, least), normal, shape);
        return true;
    }
    if (point.Time >= 1.0f)
        return false;
    bool found = false;
    const PxcVec3 closest = {Clamp(start[0], reach[0]), Clamp(start[1], reach[1]), Clamp(start[2], reach[2])};
    const PxcVec3 offset = PxcSub(point.Start, closest);
    const float distanceSq = PxcDot(offset, offset);
    // a hundredth away at most.
    if (distanceSq < Offset)
        found = point.TryNear(std::sqrt(distanceSq), closest, Normalized(offset), shape);
    const float motion[3] = {point.End.x - start[0], point.End.y - start[1], point.End.z - start[2]};
    float enter = -FLT_MAX, leave = FLT_MAX;
    PxcVec3 normal = {};
    for (int i = 0; i < 3; ++i)
    {
        if (motion[i] == 0.0f)
        {
            if (start[i] < -reach[i] || start[i] > reach[i])
                return found;
            continue;
        }
        const float inverse = 1.0f / motion[i];
        const float side = motion[i] > 0.0f ? -1.0f : 1.0f;
        const float in = (side * reach[i] - start[i]) * inverse;
        const float out = (-side * reach[i] - start[i]) * inverse;
        if (in > enter)
        {
            enter = in;
            normal = axis(i, side);
        }
        if (out < leave)
            leave = out;
    }
    if (enter <= leave && enter < 1.0f && leave >= 0.0f && point.TryHit(enter, normal, shape))
        found = true;
    return found;
}

// 82a69890
bool PxcMovePointCapsule(PxcMovingPoint& point, float radius, float height, const void* shape)
{
    const float reach = point.Radius + radius;
    const float half = height * 0.5f;
    const PxcVec3 start = point.Start;
    const float middle = Clamp(start.y, half);
    const PxcVec3 offset = {start.x, start.y - middle, start.z};
    const float distanceSq = PxcDot(offset, offset);
    const PxcVec3 away = Normalized(offset);
    const PxcVec3 touch = {away.x * reach, away.y * reach + middle, away.z * reach};
    if (distanceSq < reach * reach)
    {
        point.PushOut(touch, away, shape);
        return true;
    }
    if (!(point.Time < 1.0f))
        return false;
    const PxcVec3 motion = PxcSub(point.End, start);
    const float acrossSq = motion.z * motion.z + motion.x * motion.x;
    const float lengthSq = motion.y * motion.y + acrossSq;
    const float along = start.z * motion.z + motion.x * start.x;
    const float side = start.z * start.z + start.x * start.x;
    float first = FLT_MAX, time;
    for (float end : {start.y - half, start.y + half})
    {
        if (PxcFirstRoot(lengthSq, (motion.y * end + along) * 2.0f, end * end + side - reach * reach, 0.0f, 1.0f, time))
            first = std::min(first, time);
    }
    if (PxcFirstRoot(acrossSq, along * 2.0f, side - reach * reach, 0.0f, 1.0f, time))
    {
        const float y = point.At(time).y;
        if (y >= -half && y <= half)
            first = std::min(first, time);
    }
    if (first >= 0.0f && first < 1.0f)
    {
        PxcVec3 normal = point.At(first);
        normal.y -= Clamp(normal.y, half);
        if (point.TryHit(first, Normalized(normal), shape))
            return true;
    }
    return distanceSq < (reach + Skin) * (reach + Skin) && point.TryNear(std::sqrt(distanceSq) - reach, touch, away, shape);
}

// 82a68340
bool PxcMovePointConvex(PxcMovingPoint& point, const PxcConvexMesh& mesh, const void* shape)
{
    const PxcVec3 start = point.Start;
    const PxcVec3 motion = PxcSub(point.End, start);
    float enter = -FLT_MAX, leave = FLT_MAX, nearest = -FLT_MAX, furthest = -FLT_MAX;
    PxcVec3 hitNormal = {}, normal = {}, touch = {}, nearNormal = {}, nearTouch = {};
    bool isNear = true;
    for (u32 i = 0; i < mesh.PolygonCount; ++i)
    {
        const PxcPolygon& polygon = mesh.Polygons[i];
        const float d = polygon.Distance - point.Radius;
        const float distance = PxcDot(start, polygon.Normal) + d;
        const float along = PxcDot(polygon.Normal, motion);
        if (along == 0.0f)
        {
            if (distance > 0.0f)
                return false;
        }
        else
        {
            const float time = -distance / along;
            if (along > 0.0f)
                leave = std::min(leave, time);
            else if (time > enter)
            {
                enter = time;
                hitNormal = polygon.Normal;
            }
        }
        if (distance <= 0.0f && distance > nearest)
        {
            nearest = distance;
            normal = polygon.Normal;
            touch = PxcAddScaled(start, normal, -distance);
        }
        if (distance > Skin)
            isNear = false;
        else if (distance > furthest)
        {
            furthest = distance;
            nearNormal = polygon.Normal;
            nearTouch = PxcAddScaled(start, nearNormal, -distance);
        }
    }
    bool found = isNear && point.TryNear(furthest, nearTouch, nearNormal, shape);
    if (enter <= leave && enter < 1.0f && leave >= 0.0f)
    {
        if (enter < 0.0f)
        {
            point.PushOut(touch, normal, shape);
            return true;
        }
        if (point.Time < 1.0f && point.TryHit(enter, hitNormal, shape))
            found = true;
    }
    return found;
}

// one triangle against the point. shared by the meshes and the height fields.
static bool MovePointTriangle(PxcMovingPoint& point, const PxcVec3 (&corners)[3], const void* shape)
{
    const PxcVec3 face = Normalized(PxcCross(PxcSub(corners[1], corners[0]), PxcSub(corners[2], corners[0])));
    const float radius = point.Radius;
    const PxcVec3 closest = PxcClosestOnTriangle(corners[0], corners[1], corners[2], point.Start);
    const PxcVec3 offset = PxcSub(point.Start, closest);
    const float distanceSq = PxcDot(offset, offset);
    const PxcVec3 away = Normalized(offset);
    const bool inFront = PxcDot(away, face) > 0.0f;
    if (distanceSq < radius * radius && inFront)
    {
        point.PushOut(PxcAddScaled(closest, away, radius), away, shape);
        return true;
    }
    bool found = false;
    if (point.Time < 0.0f && distanceSq < (radius + Skin) * (radius + Skin) && inFront)
        found = point.TryNear(std::sqrt(distanceSq) - radius, PxcAddScaled(closest, away, radius), away, shape);
    if (!(point.Time < 1.0f))
        return found;
    const PxcVec3 motion = PxcSub(point.End, point.Start);
    float time;
    const float along = PxcDot(face, motion);
    if (along < 0.0f)
    {
        time = (PxcDot(PxcSub(corners[0], point.Start), face) + radius) / along;
        if (time >= 0.0f && time < 1.0f && PxcIsOverTriangle(corners[0], corners[1], corners[2], point.At(time)) && point.TryHit(time, face, shape))
            found = true;
    }
    for (int i = 0; i < 3; ++i)
    {
        PxcVec3 onEdge;
        if (PxcSweepSphereEdge(point.Start, point.End, radius, corners[i], corners[(i + 1) % 3], time, onEdge) && time > 0.0f && time < 1.0f
            && point.TryHit(time, Normalized(PxcSub(point.At(time), onEdge)), shape))
            found = true;
    }
    for (const PxcVec3& corner : corners)
    {
        const PxcVec3 from = PxcSub(point.Start, corner);
        if (PxcFirstRoot(PxcDot(motion, motion), PxcDot(from, motion) * 2.0f, PxcDot(from, from) - radius * radius, 0.0f, 1.0f, time) && time > 0.0f
            && time < 1.0f && point.TryHit(time, Normalized(PxcSub(point.At(time), corner)), shape))
            found = true;
    }
    return found;
}

static bool FindTriangles(const PxcMovingPoint& point, const PxcTriangleSource& source, const u32*& triangles, u32& count)
{
    const PxcVec3 radius = {point.Radius, point.Radius, point.Radius};
    const PxcVec3 &a = point.Start, &b = point.End;
    return source.FindTriangles(PxcSub({std::min(a.x, b.x), std::min(a.y, b.y), std::min(a.z, b.z)}, radius),
                                PxcAdd({std::max(a.x, b.x), std::max(a.y, b.y), std::max(a.z, b.z)}, radius), triangles, count);
}

// 82a6ac88
bool PxcMovePointMesh(PxcMovingPoint& point, const PxcVec3* vertices, const u32* indices, const PxcTriangleSource& source, const void* shape)
{
    const u32* triangles = nullptr;
    u32 count = 0;
    bool found = false;
    if (!FindTriangles(point, source, triangles, count))
        return false;
    for (u32 i = 0; i < count; ++i)
    {
        const u32* corner = indices + triangles[i] * 3;
        found |= MovePointTriangle(point, {vertices[corner[0]], vertices[corner[1]], vertices[corner[2]]}, shape);
    }
    return found;
}

// 82a6b460
bool PxcMovePointHeightField(PxcMovingPoint& point, const PxcTriangleSource& source, const void* shape)
{
    const u32* triangles = nullptr;
    u32 count = 0;
    bool found = false;
    if (!FindTriangles(point, source, triangles, count))
        return false;
    for (u32 i = 0; i < count; ++i)
    {
        PxcVec3 corners[3];
        source.GetTriangle(triangles[i], corners);
        found |= MovePointTriangle(point, corners, shape);
    }
    return found;
}

// 82a67d50
bool PxcPushOutOfPlane(const PxcVec3& point, float radius, const PxcVec3& normal, float d, PxcVec3& position, PxcVec3& away)
{
    const float distance = PxcDot(point, normal) + d;
    if (radius < distance)
        return false;
    position = PxcAddScaled(PxcAddScaled(point, normal, -distance), normal, radius);
    away = normal;
    return true;
}

// 82a68e30
bool PxcPushOutOfSphere(const PxcVec3& point, float radius, float sphereRadius, PxcVec3& position, PxcVec3& away)
{
    const float reach = sphereRadius + radius;
    if (!(PxcDot(point, point) <= reach * reach))
        return false;
    away = Normalized(point);
    position = PxcScale(away, reach);
    return true;
}

// 82a67df8
bool PxcPushOutOfBox(const PxcVec3& point, float radius, const PxcVec3& extents, PxcVec3& position, PxcVec3& away)
{
    const float at[3] = {point.x, point.y, point.z};
    const float reach[3] = {extents.x + radius, extents.y + radius, extents.z + radius};
    float least = FLT_MAX, sign = 0.0f;
    int axis = 0;
    for (int i = 0; i < 3; ++i)
    {
        if (!(-reach[i] <= at[i] && at[i] <= reach[i]))
            return false;
        for (float side : {-1.0f, 1.0f})
        {
            const float depth = reach[i] - side * at[i];
            // of equal sides the last one counts.
            if (depth <= least)
            {
                least = depth;
                axis = i;
                sign = side;
            }
        }
    }
    const float side = sign * reach[axis];
    position = {axis == 0 ? side : point.x, axis == 1 ? side : point.y, axis == 2 ? side : point.z};
    away = {axis == 0 ? sign : 0.0f, axis == 1 ? sign : 0.0f, axis == 2 ? sign : 0.0f};
    return true;
}

// 82a68f30
bool PxcPushOutOfCapsule(const PxcVec3& point, float radius, float capsuleRadius, float height, PxcVec3& position, PxcVec3& away)
{
    const float reach = capsuleRadius + radius;
    const float middle = Clamp(point.y, height * 0.5f);
    const PxcVec3 offset = {point.x, point.y - middle, point.z};
    if (!(PxcDot(offset, offset) <= reach * reach))
        return false;
    away = Normalized(offset);
    position = {away.x * reach, away.y * reach + middle, away.z * reach};
    return true;
}

// 82a67ff8
bool PxcPushOutOfConvex(const PxcVec3& point, float radius, const PxcConvexMesh& mesh, PxcVec3& position, PxcVec3& away)
{
    float nearest = 0.0f;
    for (u32 i = 0; i < mesh.PolygonCount; ++i)
    {
        const PxcPolygon& polygon = mesh.Polygons[i];
        const float distance = PxcDot(point, polygon.Normal) + (polygon.Distance - radius);
        if (distance > 0.0f)
            return false;
        if (i == 0 || nearest < distance)
        {
            nearest = distance;
            away = polygon.Normal;
            position = PxcAddScaled(point, away, -distance);
        }
    }
    return true;
}

// 82a6a0e8
bool PxcPushOutOfMesh(const PxcVec3& point, float radius, const PxcVec3* vertices, const u32* indices, const PxcTriangleSource& source, PxcVec3& position, PxcVec3& away)
{
    const PxcVec3 reach = {radius, radius, radius};
    const u32* triangles = nullptr;
    u32 count = 0;
    if (!source.FindTriangles(PxcSub(point, reach), PxcAdd(point, reach), triangles, count))
        return false;
    // the triangles by how the point lies to their faces. only the first of these groups that has any gives the push.
    enum { InFront, Behind, BesideFront, GroupCount };
    PxcVec3 push[GroupCount] = {};
    float weight[GroupCount] = {};
    for (u32 i = 0; i < count; ++i)
    {
        const u32* corner = indices + triangles[i] * 3;
        const PxcVec3 &a = vertices[corner[0]], &b = vertices[corner[1]], &c = vertices[corner[2]];
        const PxcVec3 face = Normalized(PxcCross(PxcSub(b, a), PxcSub(c, a)));
        const PxcVec3 offset = PxcSub(point, PxcClosestOnTriangle(a, b, c, point));
        const float distance = std::sqrt(PxcDot(offset, offset));
        if (!(distance <= radius))
            continue;
        const PxcVec3 direction = Normalized(offset);
        const float facing = PxcDot(direction, face);
        float depth;
        int group;
        if (facing < 0.0f)
        {
            // straight behind it has to go through the face. behind an edge there is no push.
            if (facing > -0.9999f || distance >= radius)
                continue;
            group = Behind;
            depth = -(distance + radius);
        }
        else
        {
            group = facing < 0.9999f ? BesideFront : InFront;
            depth = radius - distance;
        }
        push[group] = PxcAddScaled(push[group], direction, depth * (depth * depth));
        weight[group] += depth * depth;
    }
    for (int group = 0; group < GroupCount; ++group)
    {
        if (!(weight[group] > 0.0f))
            continue;
        const PxcVec3 offset = PxcScale(push[group], 1.0f / weight[group]);
        position = PxcAdd(point, offset);
        away = Normalized(offset);
        return true;
    }
    position = point;
    away = {};
    return false;
}

// 82a6bbf0
bool PxcMovePoint(PxcMovingPoint& point, const PxcPointShape& shape)
{
    const bool isPlane = shape.Type == PXC_POINT_PLANE;
    const PxcMat34 world = isPlane ? PxcMat34::Identity() : shape.World;
    const PxcMat34 previous = isPlane ? PxcMat34::Identity() : shape.Previous;
    // the start is where it was on the shape before the step, so the motion is the one relative to the shape.
    PxcMovingPoint local = point;
    local.Start = previous.TransformInverse(point.Start);
    local.End = world.TransformInverse(point.End);
    local.Position = world.TransformInverse(point.Position);
    local.Normal = world.RotateInverse(point.Normal);
    const float reach = point.Radius + Skin;
    const auto apart = [reach](float start, float end, float min, float max) { return max < std::min(start, end) - reach || std::max(start, end) + reach < min; };
    if (apart(local.Start.x, local.End.x, shape.Min.x, shape.Max.x) || apart(local.Start.y, local.End.y, shape.Min.y, shape.Max.y)
        || apart(local.Start.z, local.End.z, shape.Min.z, shape.Max.z))
        return false;
    bool found = false;
    switch (shape.Type)
    {
    case PXC_POINT_PLANE:
        found = PxcMovePointPlane(local, shape.Normal, shape.Distance, shape.Shape);
        break;
    case PXC_POINT_SPHERE:
        found = PxcMovePointSphere(local, shape.Radius, shape.Shape);
        break;
    case PXC_POINT_BOX:
        found = PxcMovePointBox(local, shape.Extents, shape.Shape);
        break;
    case PXC_POINT_CAPSULE:
        found = PxcMovePointCapsule(local, shape.Radius, shape.Height, shape.Shape);
        break;
    case PXC_POINT_CONVEX:
        found = PxcMovePointConvex(local, *shape.Convex, shape.Shape);
        break;
    case PXC_POINT_MESH:
        found = PxcMovePointMesh(local, shape.Vertices, shape.Indices, *shape.Triangles, shape.Shape);
        break;
    case PXC_POINT_HEIGHTFIELD:
        found = PxcMovePointHeightField(local, *shape.Triangles, shape.Shape);
        break;
    default:
        break;
    }
    if (!found)
        return false;
    point.Start = previous.Transform(local.Start);
    point.Position = world.Transform(local.Position);
    point.Normal = world.Rotate(local.Normal);
    point.Time = local.Time;
    point.Shape = local.Shape;
    return true;
}

// 82a6a678
bool PxcPushPointOut(const PxcVec3& point, float radius, const PxcPointShape& shape, PxcVec3& position, PxcVec3& away)
{
    const auto apart = [radius](float at, float min, float max) { return at < min - radius || max + radius < at; };
    if (shape.Type != PXC_POINT_PLANE && shape.Type != PXC_POINT_MESH
        && (apart(point.x, shape.WorldMin.x, shape.WorldMax.x) || apart(point.y, shape.WorldMin.y, shape.WorldMax.y)
            || apart(point.z, shape.WorldMin.z, shape.WorldMax.z)))
        return false;
    const PxcMat34 world = shape.Type == PXC_POINT_PLANE ? PxcMat34::Identity() : shape.World;
    const PxcVec3 local = world.TransformInverse(point);
    bool found = false;
    switch (shape.Type)
    {
    case PXC_POINT_PLANE:
        found = PxcPushOutOfPlane(local, radius, shape.Normal, shape.Distance, position, away);
        break;
    case PXC_POINT_SPHERE:
        found = PxcPushOutOfSphere(local, radius, shape.Radius, position, away);
        break;
    case PXC_POINT_BOX:
        found = PxcPushOutOfBox(local, radius, shape.Extents, position, away);
        break;
    case PXC_POINT_CAPSULE:
        found = PxcPushOutOfCapsule(local, radius, shape.Radius, shape.Height, position, away);
        break;
    case PXC_POINT_CONVEX:
        found = PxcPushOutOfConvex(local, radius, *shape.Convex, position, away);
        break;
    case PXC_POINT_MESH:
        found = PxcPushOutOfMesh(local, radius, shape.Vertices, shape.Indices, *shape.Triangles, position, away);
        break;
    default:
        break;
    }
    if (!found)
        return false;
    position = world.Transform(position);
    away = world.Rotate(away);
    return true;
}
