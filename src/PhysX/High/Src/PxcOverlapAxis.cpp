#include "PxcContactCache.h"
#include "PxcPolyhedron.h"

#include <cfloat>
#include <cmath>

// 82a9da18: keeps one direction of those that are nearly parallel.
void AddDirection(std::vector<PxcVec3>& directions, PxcVec3 direction)
{
    if (direction.x < 0.0f)
        direction = PxcScale(direction, -1.0f);
    for (const PxcVec3& known : directions)
    {
        if (std::fabs(PxcDot(known, direction)) > 0.9999f)
            return;
    }
    directions.push_back(direction);
}

namespace
{
struct Plane
{
    PxcVec3 Normal;
    float Distance;
    float At(const PxcVec3& point) const { return PxcDot(Normal, point) + Distance; }
};

PxcVec3 NormalizeOrZero(const PxcVec3& v)
{
    const float lengthSq = PxcDot(v, v);
    return lengthSq > 0.0f ? PxcScale(v, 1.0f / std::sqrt(lengthSq)) : PxcVec3{0.0f, 0.0f, 0.0f};
}

// 82a8d9a0
Plane MovePlane(const PxcPolygon& polygon, const PxcMat34& m)
{
    const PxcVec3 normal = m.Rotate(polygon.Normal);
    return {normal, polygon.Distance - PxcDot(m.p, normal)};
}

bool Overlap(float minA, float maxA, float minB, float maxB, float& depth)
{
    if (maxA < minB || maxB < minA)
        return false;
    depth = std::fmin(maxA - minB, maxB - minA);
    return true;
}

struct FaceSearch
{
    float Depth = FLT_MAX;
    PxcVec3 Axis = {};
    s32 Best = -1;
    std::vector<u32> Facing;  // the faces that look at the other solid
};

// 82a90cb0, 82a096c8. toOther is the direction to the other solid, in the space of this one.
bool TestFaces(const PxcPolyhedron& solid, const PxcPolyhedron& other, const PxcMat34& world, const PxcMat34& otherToSolid, const PxcVec3& toOther, const PxcContactParams& params, FaceSearch& search)
{
    for (u32 i = 0; i < solid.GetPolygonCount(); ++i)
    {
        const PxcPolygon& polygon = solid.GetPolygon(i);
        if (PxcDot(toOther, polygon.Normal) < 0.0f)
            continue;
        search.Facing.push_back(i);
        float min, max, depth;
        other.Project(polygon.Normal, otherToSolid, params, min, max);
        if (!Overlap(polygon.Min, polygon.Max, min, max, depth))
        {
            search.Axis = world.Rotate(polygon.Normal);
            return false;
        }
        if (depth < search.Depth)
        {
            search.Axis = world.Rotate(polygon.Normal);
            search.Depth = depth;
            search.Best = s32(i);
        }
    }
    return true;
}

// 82a09558: for a solid without a face that looks at the other one.
bool TestAllFaces(const PxcPolyhedron& solid, const PxcPolyhedron& other, const PxcMat34& world, const PxcMat34& otherWorld, const PxcContactParams& params, FaceSearch& search)
{
    for (u32 i = 0; i < solid.GetPolygonCount(); ++i)
    {
        const PxcVec3 axis = world.Rotate(solid.GetPolygon(i).Normal);
        float min, max, otherMin, otherMax, depth;
        solid.Project(axis, world, params, min, max);
        other.Project(axis, otherWorld, params, otherMin, otherMax);
        if (!Overlap(min, max, otherMin, otherMax, depth))
            return false;
        search.Facing.push_back(i);
        if (depth < search.Depth)
        {
            search.Axis = axis;
            search.Depth = depth;
            search.Best = s32(i);
        }
    }
    return true;
}

// 82a90aa0, 82a09940: a segment against bounds in the space toBounds leads to.
bool SegmentTouchesBounds(const PxcVec3& start, const PxcVec3& end, const PxcSolidBounds& bounds, const PxcMat34& toBounds)
{
    // everything at twice the size
    const PxcVec3 size = PxcSub(bounds.Max, bounds.Min);
    const PxcVec3 d = toBounds.Rotate(PxcSub(end, start));
    const PxcVec3 c = PxcSub(PxcAdd(toBounds.Rotate(PxcAdd(start, end)), PxcScale(toBounds.p, 2.0f)), PxcAdd(bounds.Min, bounds.Max));
    const PxcVec3 reach = {std::fabs(d.x), std::fabs(d.y), std::fabs(d.z)};
    if (std::fabs(c.x) > reach.x + size.x || std::fabs(c.y) > reach.y + size.y || std::fabs(c.z) > reach.z + size.z)
        return false;
    return std::fabs(c.z * d.y - d.z * c.y) <= size.z * reach.y + reach.z * size.y && std::fabs(d.z * c.x - c.z * d.x) <= size.z * reach.x + reach.z * size.x &&
           std::fabs(c.y * d.x - d.y * c.x) <= size.y * reach.x + reach.y * size.x;
}

// 82a90f30, 82a09b50: the edges that are not beyond the best face of the other solid and touch its bounds.
void CollectEdges(std::vector<PxcVec3>& directions, const FaceSearch& search, const PxcPolyhedron& solid, const PxcMat34& world, const Plane& otherFace, const PxcMat34& toOther, const PxcSolidBounds& otherBounds)
{
    std::vector<bool> seen(solid.GetEdgeCount());
    const PxcVec3* const vertices = solid.GetVertices();
    for (const u32 index : search.Facing)
    {
        const PxcPolygon& polygon = solid.GetPolygon(index);
        for (u32 i = 0; i < polygon.VertexCount; ++i)
        {
            if (seen[polygon.Edges[i]])
                continue;
            seen[polygon.Edges[i]] = true;
            const u8 first = polygon.Vertices[i];
            const u8 second = polygon.Vertices[i + 1 < polygon.VertexCount ? i + 1 : 0];
            const PxcVec3& low = vertices[first < second ? first : second];
            const PxcVec3& high = vertices[first < second ? second : first];
            if (otherFace.At(low) > 0.0f && otherFace.At(high) > 0.0f)
                continue;
            if (SegmentTouchesBounds(low, high, otherBounds, toOther))
                AddDirection(directions, NormalizeOrZero(world.Rotate(PxcSub(low, high))));
        }
    }
}
}

// 82a91210, 82a09e38
bool PxcFindOverlapAxis(const PxcPolyhedron& a, const PxcPolyhedron& b, const PxcMat34& worldA, const PxcMat34& worldB, const PxcMat34& aToB, const PxcMat34& bToA,
                        const PxcVec3& centerDelta, const PxcContactParams& params, PxcOverlapAxis& result, const PxcSolidBounds* worldBounds)
{
    FaceSearch facesA, facesB;
    const bool touchingA = TestFaces(a, b, worldA, bToA, worldA.RotateInverse(centerDelta), params, facesA)
        && (facesA.Best != -1 || TestAllFaces(a, b, worldA, worldB, params, facesA));
    result.PolygonA = facesA.Best;
    result.Axis = facesA.Axis;
    if (!touchingA)
        return false;
    const bool touchingB = TestFaces(b, a, worldB, aToB, worldB.RotateInverse(PxcScale(centerDelta, -1.0f)), params, facesB)
        && (facesB.Best != -1 || TestAllFaces(b, a, worldB, worldA, params, facesB));
    result.PolygonB = facesB.Best;
    if (!touchingB)
    {
        result.Axis = facesB.Axis;
        return false;
    }
    result.From = PxcOverlapAxis::PolygonOfA;
    float best = facesA.Depth;
    if (facesB.Depth < best)
    {
        best = facesB.Depth;
        result.Axis = facesB.Axis;
        result.From = PxcOverlapAxis::PolygonOfB;
    }

    PxcSolidBounds boundsA, boundsB;
    a.GetBounds(boundsA.Min, boundsA.Max);
    b.GetBounds(boundsB.Min, boundsB.Max);
    std::vector<PxcVec3>& edgesA = params.Cache->EdgesA;
    std::vector<PxcVec3>& edgesB = params.Cache->EdgesB;
    edgesA.clear();
    edgesB.clear();
    CollectEdges(edgesA, facesA, a, worldA, MovePlane(b.GetPolygon(u32(facesB.Best)), bToA), worldBounds ? worldA : aToB,
                 worldBounds ? worldBounds[1] : boundsB);
    CollectEdges(edgesB, facesB, b, worldB, MovePlane(a.GetPolygon(u32(facesA.Best)), aToB), worldBounds ? worldB : bToA,
                 worldBounds ? worldBounds[0] : boundsA);
    for (const PxcVec3& edgeA : edgesA)
    {
        for (const PxcVec3& edgeB : edgesB)
        {
            PxcVec3 axis = PxcCross(edgeA, edgeB);
            if (std::fabs(axis.x) <= 1e-6 && std::fabs(axis.y) <= 1e-6 && std::fabs(axis.z) <= 1e-6)
                continue;
            axis = NormalizeOrZero(axis);
            float minA, maxA, minB, maxB, depth;
            a.Project(axis, worldA, params, minA, maxA);
            b.Project(axis, worldB, params, minB, maxB);
            if (!Overlap(minA, maxA, minB, maxB, depth))
            {
                result.Axis = axis;
                return false;
            }
            if (depth < best)
            {
                best = depth;
                result.Axis = axis;
                result.From = PxcOverlapAxis::Edges;
            }
        }
    }
    result.Depth = best;
    return true;
}
