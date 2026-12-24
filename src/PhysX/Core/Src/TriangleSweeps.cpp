#include "TriangleSweeps.h"

#include "PxcDistance.h"

#include <algorithm>
#include <memory>

namespace
{
struct Point2
{
    NxReal x = 0.0f;
    NxReal y = 0.0f;

    Point2 operator-(const Point2& other) const { return {x - other.x, y - other.y}; }          // 82a471e0
    Point2 operator+(const Point2& other) const { return {x + other.x, y + other.y}; }          // 82a471b8
    Point2 operator*(NxReal scale) const { return {x * scale, y * scale}; }                     // 82a47208
    NxReal Dot(const Point2& other) const { return x * other.x + y * other.y; }
};

// a plane with two axes in it.
struct PlaneFrame
{
    // 829358b0 82a46378
    explicit PlaneFrame(const SweptTriangle& triangle)
    {
        Normal = triangle.GetCross();
        Normal.Normalize();
        d = -Normal.Dot(triangle.Corners[0]);
        if (std::fabs(Normal.x) > std::fabs(Normal.y))
        {
            const NxReal length = std::sqrt(Normal.z * Normal.z + Normal.x * Normal.x);
            U = {Normal.z / length, 0.0f, (-1.0f / length) * Normal.x};
        }
        else
        {
            const NxReal length = std::sqrt(Normal.z * Normal.z + Normal.y * Normal.y);
            U = {0.0f, Normal.z / length, (-1.0f / length) * Normal.y};
        }
        V = Normal.Cross(U);
    }
    Point2 Project(const NxVec3& point) const { return {U.Dot(point), V.Dot(point)}; }          // 82a47228
    NxVec3 ToWorld(const Point2& point) const { return U * point.x + V * point.y - Normal * d; }

    NxVec3 Normal;
    NxReal d;
    NxVec3 U;
    NxVec3 V;
};

// 82a4b050: when the sphere first touches the plane, false when it does not on its way.
bool SpherePlaneTime(const PlaneFrame& plane, const NxVec3& center, const NxVec3& motion, NxReal radius, NxReal& t)
{
    const NxReal distance = plane.Normal.Dot(center) + plane.d;
    const NxReal speed = plane.Normal.Dot(motion);
    if (speed == 0.0f)
    {
        t = 0.0f;
        return !(std::fabs(distance) > radius);
    }
    const NxReal scale = 1.0f / speed;
    NxReal first = (radius - distance) * scale;
    NxReal last = (-radius - distance) * scale;
    if (first > last)
        std::swap(first, last);
    if (first > 1.0f || last < 0.0f)
        return false;
    t = first < 0.0f ? 0.0f : first;
    return true;
}

// 82a47270: false when the polygon is farther away than the distance. nearest is on its edge or the point itself.
bool FindNearestInPolygon(const Point2* corners, u32 count, const Point2& point, NxReal distanceSquared, Point2& nearest)
{
    const auto isInside = [&] {
        for (u32 i = 0, previous = count - 1; i < count; previous = i++)
        {
            const Point2 edge = corners[previous] - corners[i];
            const Point2 offset = point - corners[i];
            if (offset.y * edge.x - edge.y * offset.x > 0.0f)
                return false;
        }
        return true;
    };
    if (isInside())
    {
        nearest = point;
        return true;
    }

    bool found = false;
    for (u32 i = 0, previous = count - 1; i < count; previous = i++)
    {
        const Point2 edge = corners[previous] - corners[i];
        const Point2 offset = point - corners[i];
        const NxReal along = edge.Dot(offset);
        Point2 candidate = corners[i];
        NxReal candidateSquared;
        if (along < 0.0f)
            candidateSquared = offset.Dot(offset);
        else
        {
            const NxReal lengthSquared = edge.Dot(edge);
            if (along > lengthSquared)
                continue;
            candidate = corners[i] + edge * (along / lengthSquared);
            const Point2 rest = candidate - point;
            candidateSquared = rest.Dot(rest);
        }
        if (candidateSquared > distanceSquared)
            continue;
        nearest = candidate;
        distanceSquared = candidateSquared;
        found = true;
    }
    return found;
}

// 82a4b148: the smaller root of a * t * t + b * t + c, when it is from zero to below the limit.
bool SmallerRoot(NxReal a, NxReal b, NxReal c, NxReal limit, NxReal& root)
{
    NxReal t;
    if (a == 0.0f)
    {
        if (b == 0.0f)
            return false;
        t = -(c / b);
    }
    else
    {
        const NxReal discriminant = b * b - a * c * 4.0f;
        if (discriminant < 0.0f)
            return false;
        if (discriminant == 0.0f)
            t = -(b / (a * 2.0f));
        else
        {
            const NxReal scale = 0.5f / a;
            const NxReal middle = -b * scale;
            const NxReal half = std::sqrt(discriminant) * scale;
            t = std::min(middle - half, middle + half);
        }
    }
    if (t < 0.0f || t >= limit)
        return false;
    root = t;
    return true;
}

// 82a4b200: a circle whose squared radius is a * t * t + b * t + c moves until it meets a corner or an edge.
bool SweepCircleOutline(const Point2* corners, u32 count, const Point2& center, const Point2& motion, NxReal a, NxReal b, NxReal c,
                        Point2& point, NxReal& time)
{
    NxReal best = 1.0f;
    bool found = false;
    for (u32 i = 0, previous = count - 1; i < count; previous = i++)
    {
        const Point2 offset = corners[i] - center;
        const NxReal cornerA = a - motion.Dot(motion);
        const NxReal cornerB = motion.Dot(offset) * 2.0f + b;
        const NxReal cornerC = c - offset.Dot(offset);
        NxReal t;
        if (SmallerRoot(cornerA, cornerB, cornerC, best, t))
        {
            best = t;
            found = true;
            point = corners[i];
        }
        const Point2 edge = corners[previous] - corners[i];
        const NxReal toCenter = edge.Dot(offset);
        const NxReal speed = motion.Dot(edge);
        const NxReal lengthSquared = edge.Dot(edge);
        if (!SmallerRoot(speed * speed + lengthSquared * cornerA, lengthSquared * cornerB - toCenter * speed * 2.0f,
                         toCenter * toCenter + lengthSquared * cornerC, best, t))
            continue;
        const NxReal along = speed * t - toCenter;
        if (along < 0.0f || along > lengthSquared)
            continue;
        best = t;
        found = true;
        point = corners[i] + edge * (along / lengthSquared);
    }
    if (found)
        time = best;
    return found;
}

// 82a4b6f8 82a4b400: first the place where the sphere meets the plane, then the outline against the circle it cuts out.
bool SweepSphereTriangle(const SweptTriangle& triangle, const NxVec3& center, const NxVec3& motion, NxReal radius, NxVec3& point, NxReal& t)
{
    const PlaneFrame plane(triangle);
    Point2 corners[3];
    for (int i = 0; i < 3; ++i)
        corners[i] = plane.Project(triangle.Corners[i]);

    NxReal planeTime;
    if (!SpherePlaneTime(plane, center, motion, radius, planeTime))
        return false;
    const NxReal speed = plane.Normal.Dot(motion);
    const NxReal distance = plane.Normal.Dot(center) + plane.d;
    const NxReal a = -(speed * speed);
    const NxReal b = (distance * speed) * -2.0f;
    const NxReal c = radius * radius - distance * distance;
    const Point2 center2 = plane.Project(center);
    const Point2 motion2 = plane.Project(motion);
    Point2 nearest;
    if (FindNearestInPolygon(corners, 3, center2 + motion2 * planeTime, (a * planeTime + b) * planeTime + c, nearest))
        t = planeTime;
    else if (!SweepCircleOutline(corners, 3, center2, motion2, a, b, c, nearest, t))
        return false;
    point = plane.ToWorld(nearest);
    return true;
}

// 829384f8
NxReal GetArea(const SweptTriangle& triangle)
{
    const NxVec3 cross = triangle.GetCross();
    return std::sqrt(cross.Dot(cross)) * 0.5f;
}

const PxcVec3& Pxc(const NxVec3& vector) { return reinterpret_cast<const PxcVec3&>(vector); }

constexpr NxReal CORNER = 0.577350259f;
const NxVec3 CORNER_NORMALS[8] = {{-CORNER, -CORNER, -CORNER}, {CORNER, -CORNER, -CORNER}, {CORNER, CORNER, -CORNER}, {-CORNER, CORNER, -CORNER},
                                  {-CORNER, -CORNER, CORNER},  {CORNER, -CORNER, CORNER},  {CORNER, CORNER, CORNER},  {-CORNER, CORNER, CORNER}};
}

// 82a4cdd8
bool SweepSphereTriangles(const SweptTriangle* triangles, u32 count, const NxSphere& sphere, const NxVec3& direction, NxReal distance,
                          TriangleSweepHit& hit)
{
    const NxVec3 motion = direction * distance;
    NxReal best = distance;
    bool found = false;
    for (u32 i = 0; i < count; ++i)
    {
        const SweptTriangle& triangle = triangles[i];
        if (GetArea(triangle) == 0.0f)
            continue;
        const NxReal nearest = std::min({direction.Dot(triangle.Corners[0]), direction.Dot(triangle.Corners[1]), direction.Dot(triangle.Corners[2])});
        if (nearest - sphere.radius > best + direction.Dot(sphere.center))
            continue;
        if (direction.Dot(triangle.GetCross()) > 0.0f)
            continue;
        NxVec3 point;
        NxReal t;
        if (!SweepSphereTriangle(triangle, sphere.center, motion, sphere.radius, point, t) || t * distance >= best)
            continue;
        best = t * distance;
        found = true;
        hit.Point = point;
        hit.Triangle = i;
    }
    if (!found)
        return false;
    hit.Normal = sphere.center + direction * best - hit.Point;
    hit.Normal.Normalize();
    hit.t = best / distance;
    return true;
}

// 82a4a8f8
u32 ExtrudeTriangles(const SweptTriangle* triangles, u32 count, const NxVec3& axis, const NxVec3& direction, SweptTriangle* extruded,
                     u32* sources)
{
    u32 made = 0;
    for (u32 i = 0; i < count; ++i)
    {
        const NxVec3 cross = triangles[i].GetCross();
        if (direction.Dot(cross) > 0.0f)
            continue;
        NxVec3 start[3];
        NxVec3 end[3];
        for (int corner = 0; corner < 3; ++corner)
        {
            start[corner] = triangles[i].Corners[corner] - axis;
            end[corner] = triangles[i].Corners[corner] + axis;
        }
        const NxVec3* cap = axis.Dot(cross) >= 0.0f ? end : start;
        const auto add = [&](const NxVec3& a, const NxVec3& b, const NxVec3& c) {
            extruded[made].Corners[0] = a;
            extruded[made].Corners[1] = b;
            extruded[made].Corners[2] = c;
            sources[made++] = i;
        };
        // the sides are turned to face the direction.
        const auto addSide = [&](const NxVec3& a, const NxVec3& b, const NxVec3& c) {
            add(a, b, c);
            if (direction.Dot(extruded[made - 1].GetCross()) > 0.0f)
                std::swap(extruded[made - 1].Corners[1], extruded[made - 1].Corners[2]);        // 829384c0
        };
        add(cap[0], cap[1], cap[2]);
        addSide(start[1], end[1], end[2]);
        addSide(start[1], end[2], start[2]);
        addSide(start[0], start[2], end[2]);
        addSide(start[0], end[2], end[0]);
        addSide(end[0], end[1], start[1]);
        addSide(end[0], start[1], start[0]);
    }
    return made;
}

// 82a4d318: a capsule is a sphere against the triangles drawn out along its axis.
bool SweepCapsuleTriangles(const SweptTriangle* triangles, u32 count, const NxCapsule& capsule, const NxVec3& motion, TriangleSweepHit& hit)
{
    const NxVec3 half = (capsule.p0 - capsule.p1) * 0.5f;
    const NxSphere sphere{(capsule.p1 + capsule.p0) * 0.5f, capsule.radius};
    const NxReal distance = std::sqrt(motion.Dot(motion));
    const NxVec3 direction = motion * (1.0f / distance);
    if (half.x == 0.0f && half.y == 0.0f && half.z == 0.0f)
        return SweepSphereTriangles(triangles, count, sphere, direction, distance, hit);

    const auto extruded = std::make_unique<SweptTriangle[]>(count * EXTRUDED_TRIANGLES);
    const auto sources = std::make_unique<u32[]>(count * EXTRUDED_TRIANGLES);
    const u32 made = ExtrudeTriangles(triangles, count, half, motion, extruded.get(), sources.get());
    if (!SweepSphereTriangles(extruded.get(), made, sphere, direction, distance, hit))
        return false;

    hit.Triangle = sources[hit.Triangle];
    const NxVec3(&corners)[3] = triangles[hit.Triangle].Corners;
    NxReal s;
    NxReal u;
    NxReal v;
    PxcDistanceSegmentTriangleSquared(Pxc(capsule.p0 + motion * hit.t), Pxc(capsule.p1 - capsule.p0), Pxc(corners[0]), Pxc(corners[1] - corners[0]),
                                      Pxc(corners[2] - corners[0]), &s, &u, &v);
    hit.Point = corners[1] * u + (corners[2] * v + corners[0] * (1.0f - u - v));
    return true;
}

// 82a4afa0 82a4a1d0: the corners of the box against a slightly larger triangle, the other way round, then the edges.
bool SweepBoxTriangle(const SweptTriangle& triangle, const NxVec3& extents, const NxVec3 (&corners)[8], const NxVec3& motion, TriangleSweepHit& hit)
{
    NxVec3 face = triangle.GetCross();
    face.Normalize();
    if (motion.Dot(face) >= 0.0f)
        return false;

    // 82938588
    NxVec3 larger[3];
    const NxVec3 center = (triangle.Corners[0] + triangle.Corners[1] + triangle.Corners[2]) * 0.333333343f;
    for (int i = 0; i < 3; ++i)
        larger[i] = triangle.Corners[i] + (triangle.Corners[i] - center) * 0.02f;

    NxReal best = NX_MAX_REAL;
    bool found = false;
    for (int i = 0; i < 8; ++i)
    {
        if (CORNER_NORMALS[i].Dot(face) >= 0.0f)
            continue;
        NxReal t, u, v;
        if (!NxRayTriIntersect(corners[i], motion, larger[0], larger[1], larger[2], t, u, v, true) || t < 0.0f || t >= best)
            continue;
        hit.Point = corners[i] + motion * t;
        hit.Normal = face;
        best = t;
        found = true;
    }

    const NxVec3 back = -motion;
    for (const NxVec3& corner : triangle.Corners)
    {
        NxReal enter, leave;
        const s32 side = PxcRayBounds(Pxc(-extents), Pxc(extents), Pxc(corner), Pxc(back), enter, leave);
        if (side == -1 || enter < 0.0f || enter >= best)
            continue;
        hit.Normal = {0.0f, 0.0f, 0.0f};
        (&hit.Normal.x)[side % 3] = side < 3 ? 1.0f : -1.0f;
        hit.Point = corner;
        best = enter;
        found = true;
    }

    const NxU32* edges = NxGetBoxEdges();
    const NxVec3* edgeNormals = NxGetBoxLocalEdgeNormals();
    for (int edge = 0; edge < 12; ++edge)
    {
        if (!(edgeNormals[edge].Dot(motion) >= 0.0f))
            continue;
        NxVec3 start = corners[edges[edge * 2]];
        NxVec3 end = corners[edges[edge * 2 + 1]];
        NxVec3 more = end - start;
        more *= 0.01f / std::sqrt(more.Dot(more));
        start = start - more;
        end += more;
        for (int i = 0; i < 3; ++i)
        {
            const NxVec3& a = triangle.Corners[i];
            const NxVec3& b = triangle.Corners[(i + 1) % 3];
            NxReal t;
            PxcVec3 point;
            if (!PxcSweepEdgeSegment(Pxc(a), Pxc(b), Pxc(back), Pxc(start), Pxc(end), t, point) || t >= best)
                continue;
            hit.Normal = (start - end).Cross(a - b);
            hit.Normal.Normalize();
            if (motion.Dot(hit.Normal) > 0.0f)
                hit.Normal = -hit.Normal;
            hit.Point = {point.x, point.y, point.z};
            best = t;
            found = true;
        }
    }
    if (found)
        hit.t = best;
    return found;
}
