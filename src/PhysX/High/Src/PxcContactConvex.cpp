#include "PxcMath.h"
#include "PxcPolygonContact.h"
#include "PxcPolyhedron.h"

#include <cmath>

static float LargestChange(const PxcTransform& a, const PxcTransform& b)
{
    float largest = 0.0f;
    const auto take = [&](float x, float y) {
        const float change = std::fabs(x - y);
        if (change > largest)
            largest = change;
    };
    take(a.p.x, b.p.x);
    take(a.p.y, b.p.y);
    take(a.p.z, b.p.z);
    take(a.q.x, b.q.x);
    take(a.q.y, b.q.y);
    take(a.q.z, b.q.z);
    take(a.q.w, b.q.w);
    return largest;
}

static PxcFace FaceOf(const PxcPolyhedron& solid, const PxcPolygon& polygon, const PxcMat34& world)
{
    return {polygon.VertexCount, solid.GetVertices(), polygon.Vertices, &world, &polygon.Normal, polygon.Distance};
}

// 82a91820
static bool CollideSolids(const PxcPolyhedron& a, const PxcPolyhedron& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                          const PxcContactParams& params)
{
    const PxcMat34 worldA = PxcMat34::From(poseA), worldB = PxcMat34::From(poseB);
    const PxcVec3 centerDelta = PxcSub(worldB.Transform(b.GetCenter()), worldA.Transform(a.GetCenter()));
    PxcPairCache& cache = *params.PairCache;
    if (cache.LastAxis == 0)
    {
        // most pairs that did not touch are still apart along the same axis.
        const bool known = cache.Axis.x != 0.0f || cache.Axis.y != 0.0f || cache.Axis.z != 0.0f;
        const PxcVec3 axis = known ? cache.Axis : centerDelta;
        float minA, maxA, minB, maxB;
        a.Project(axis, worldA, params, minA, maxA);
        b.Project(axis, worldB, params, minB, maxB);
        if (maxA < minB || !(maxB >= minA))
        {
            cache.Axis = {};
            cache.Feature = -1;
            return false;
        }
    }
    cache.LastAxis = 0;

    const PxcTransform aInB = PxcToLocal(poseB, poseA), bInA = PxcToLocal(poseA, poseB);
    const PxcMat34 aToB = PxcMat34::From(aInB), bToA = PxcMat34::From(bInA);
    bool still = false;
    s32 faceA = cache.Feature, faceB = -1;
    if (cache.Feature != -1)
    {
        if (LargestChange(cache.RelativePose, aInB) < 0.01f)
        {
            still = true;
            faceB = cache.FaceB;
        }
        else
            cache.RelativePose = aInB;
    }

    PxcVec3 axis = {};
    if (!still)
    {
        PxcOverlapAxis found;
        if (!PxcFindOverlapAxis(a, b, worldA, worldB, aToB, bToA, centerDelta, params, found))
        {
            cache.Axis = found.Axis;
            cache.Feature = -1;
            return false;
        }
        axis = found.Axis;
        if (!(PxcDot(axis, centerDelta) >= 0.0f))
            axis = {-axis.x, -axis.y, -axis.z};
        const PxcVec3 opposite = {-axis.x, -axis.y, -axis.z};
        faceA = found.PolygonA;
        faceB = found.PolygonB;
        u32 isEdge = 0;
        if (found.From != PxcOverlapAxis::PolygonOfA)
            faceA = s32(a.SelectPolygonOrEdge(axis, &worldA, &isEdge));
        if (found.From != PxcOverlapAxis::PolygonOfB)
            faceB = s32(b.SelectPolygonOrEdge(opposite, &worldB, &isEdge));
        cache.Feature = s16(faceA);
        cache.FaceB = s16(faceB);
    }

    const PxcPolygon& polygonA = a.GetPolygon(u32(faceA));
    const PxcPolygon& polygonB = b.GetPolygon(u32(faceB));
    const PxcVec3 normalA = worldA.Rotate(polygonA.Normal), normalB = worldB.Rotate(polygonB.Normal);
    if (!still)
        cache.ReferenceIsA = std::fabs(PxcDot(normalA, axis)) > std::fabs(PxcDot(normalB, axis));

    const PxcFace sideA = FaceOf(a, polygonA, worldA), sideB = FaceOf(b, polygonB, worldB);
    const bool touching = cache.ReferenceIsA ? PxcContactPolygonPolygon(sideA, sideB, normalA, aToB, bToA, 0, 0, true, contacts)
                                             : PxcContactPolygonPolygon(sideB, sideA, normalB, bToA, aToB, 0, 0, false, contacts);
    if (!touching)
    {
        cache.Axis = {};
        cache.Feature = -1;
        return false;
    }
    cache.LastAxis = 1;
    return true;
}

// 82a93808
bool PxcContactBoxConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                         const PxcContactParams& params)
{
    return CollideSolids(PxcBoxPolyhedron(a.Extents), PxcConvexPolyhedron(*static_cast<const PxcConvexMesh*>(b.Mesh)), poseA, poseB, contacts, params);
}

// 82a923a0
bool PxcContactConvexConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                            const PxcContactParams& params)
{
    return CollideSolids(PxcConvexPolyhedron(*static_cast<const PxcConvexMesh*>(a.Mesh)), PxcConvexPolyhedron(*static_cast<const PxcConvexMesh*>(b.Mesh)), poseA, poseB,
                         contacts, params);
}
