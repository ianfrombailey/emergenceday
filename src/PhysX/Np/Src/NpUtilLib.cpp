#include "NxUtilLib.h"

#include "Actor.h"
#include "BoundingSphere.h"
#include "InternalTriangleMesh.h"
#include "NxJointDescs.h"
#include "ShapeQueries.h"

namespace
{
// this host always computes with whole floats, so nothing of the processor has to be set.
class NpUtilLib final : public NxUtilLib
{
public:
    // 82951630
    bool NxBoxContainsPoint(const NxBox& box, const NxVec3& point) override
    {
        return ::NxBoxContainsPoint(box, point);
    }
    // 82951640
    void NxCreateBox(NxBox& box, const NxBounds3& bounds, const NxMat34& pose) override
    {
        ::NxCreateBox(box, bounds, pose);
    }
    // 82951650
    bool NxComputeBoxPlanes(const NxBox& box, NxPlane* planes) override
    {
        return ::NxComputeBoxPlanes(box, planes);
    }
    // 82951660
    bool NxComputeBoxPoints(const NxBox& box, NxVec3* points) override
    {
        return ::NxComputeBoxPoints(box, points);
    }
    // 82951670
    bool NxComputeBoxVertexNormals(const NxBox& box, NxVec3* normals) override
    {
        return ::NxComputeBoxVertexNormals(box, normals);
    }
    // 82951680
    const NxU32*NxGetBoxEdges() override
    {
        return ::NxGetBoxEdges();
    }
    // 82951688
    const s32*NxGetBoxEdgesAxes() override
    {
        return ::NxGetBoxEdgesAxes();
    }
    // 82951690
    const NxU32*NxGetBoxTriangles() override
    {
        return ::NxGetBoxTriangles();
    }
    // 82951698
    const NxVec3*NxGetBoxLocalEdgeNormals() override
    {
        return ::NxGetBoxLocalEdgeNormals();
    }
    // 829516a0
    void NxComputeBoxWorldEdgeNormal(const NxBox& box, u32 edge, NxVec3& normal) override
    {
        ::NxComputeBoxWorldEdgeNormal(box, edge, normal);
    }
    // 829516b0
    void NxComputeCapsuleAroundBox(const NxBox& box, NxCapsule& capsule) override
    {
        ::NxComputeCapsuleAroundBox(box, capsule);
    }
    // 829516c0
    bool NxIsBoxAInsideBoxB(const NxBox& a, const NxBox& b) override
    {
        return ::NxIsBoxAInsideBoxB(a, b);
    }
    // 829516d0
    const NxU32*NxGetBoxQuads() override
    {
        return ::NxGetBoxQuads();
    }
    // 829516d8
    const NxU32*NxBoxVertexToQuad(u32 vertex) override
    {
        return ::NxBoxVertexToQuad(vertex);
    }
    // 829516e0
    void NxComputeBoxAroundCapsule(const NxCapsule& capsule, NxBox& box) override
    {
        ::NxComputeBoxAroundCapsule(capsule, box);
    }
    void NxSetFPUPrecision24() override {}    // 829516f0
    void NxSetFPUPrecision53() override {}    // 829516f0
    void NxSetFPUPrecision64() override {}    // 829516f0
    void NxSetFPURoundingChop() override {}    // 829516f0
    void NxSetFPURoundingUp() override {}    // 829516f0
    void NxSetFPURoundingDown() override {}    // 829516f0
    void NxSetFPURoundingNear() override {}    // 829516f0
    void NxSetFPUExceptions(bool) override {}    // 829516f8
    // 82951700
    s32 NxIntChop(NxReal value) override
    {
        return ::NxIntChop(value);
    }
    // 82951708
    s32 NxIntFloor(NxReal value) override
    {
        return ::NxIntFloor(value);
    }
    // 82951710
    s32 NxIntCeil(NxReal value) override
    {
        return ::NxIntCeil(value);
    }
    // 82951718
    NxReal NxComputeDistanceSquared(const NxRay& ray, const NxVec3& point, NxReal* t) override
    {
        return ::NxComputeDistanceSquared(ray, point, t);
    }
    // 82951728
    NxReal NxComputeSquareDistance(const NxSegment& segment, const NxVec3& point, NxReal* t) override
    {
        return ::NxComputeSquareDistance(segment, point, t);
    }
    // 82951738
    bool NxComputeSphere(const NxVec3* points, u32 count, NxSphere& sphere) override
    {
        return ComputeBoundingSphere(points, count, sphere);
    }
    // 82951748
    bool NxFastComputeSphere(const NxVec3* points, u32 count, NxSphere& sphere) override
    {
        return ComputeFastBoundingSphere(points, count, sphere);
    }
    // 82951758
    NxSphere NxMergeSpheres(const NxSphere& a, const NxSphere& b) override
    {
        return ::NxMergeSpheres(a, b);
    }
    // 82951768
    void NxNormalToTangents(const NxVec3& normal, NxVec3& tangent1, NxVec3& tangent2) override
    {
        ::NxNormalToTangents(normal, tangent1, tangent2);
    }
    // 82951778
    bool NxDiagonalizeInertiaTensor(const NxMat33& tensor, NxVec3& diagonal, NxMat33& rotation) override
    {
        return ::NxDiagonalizeInertiaTensor(tensor, diagonal, rotation);
    }
    // 82951788
    void NxFindRotationMatrix(const NxVec3& from, const NxVec3& to, NxMat33& rotation) override
    {
        ::NxFindRotationMatrix(from, to, rotation);
    }
    // 82951798
    void NxComputeBounds(NxVec3& min, NxVec3& max, u32 count, const NxVec3* points) override
    {
        ::NxComputeBounds(min, max, count, points);
    }
    // 829517b0
    u32 NxCrc32(const void* buffer, u32 size) override
    {
        return ::NxCrc32(buffer, size);
    }
    // 829517c0
    NxReal NxComputeSphereMass(NxReal radius, NxReal density) override
    {
        return ::NxComputeSphereMass(radius, density);
    }
    // 829517c8
    NxReal NxComputeSphereDensity(NxReal radius, NxReal mass) override
    {
        return ::NxComputeSphereDensity(radius, mass);
    }
    // 829517d0
    NxReal NxComputeBoxMass(const NxVec3& size, NxReal density) override
    {
        return ::NxComputeBoxMass(size, density);
    }
    // 829517d8
    NxReal NxComputeBoxDensity(const NxVec3& size, NxReal mass) override
    {
        return ::NxComputeBoxDensity(size, mass);
    }
    // 829517e0
    NxReal NxComputeEllipsoidMass(const NxVec3& size, NxReal density) override
    {
        return ::NxComputeEllipsoidMass(size, density);
    }
    // 829517e8
    NxReal NxComputeEllipsoidDensity(const NxVec3& size, NxReal mass) override
    {
        return ::NxComputeEllipsoidDensity(size, mass);
    }
    // 829517f0
    NxReal NxComputeCylinderMass(NxReal radius, NxReal length, NxReal density) override
    {
        return ::NxComputeCylinderMass(radius, length, density);
    }
    // 829517f8
    NxReal NxComputeCylinderDensity(NxReal radius, NxReal length, NxReal mass) override
    {
        return ::NxComputeCylinderDensity(radius, length, mass);
    }
    // 82951800
    NxReal NxComputeConeMass(NxReal radius, NxReal length, NxReal density) override
    {
        return ::NxComputeConeMass(radius, length, density);
    }
    // 82951808
    NxReal NxComputeConeDensity(NxReal radius, NxReal length, NxReal mass) override
    {
        return ::NxComputeConeDensity(radius, length, mass);
    }
    // 82951810
    void NxComputeBoxInertiaTensor(NxVec3& inertia, NxReal mass, NxReal x, NxReal y, NxReal z) override
    {
        ::NxComputeBoxInertiaTensor(inertia, mass, x, y, z);
    }
    // 82951818
    void NxComputeSphereInertiaTensor(NxVec3& inertia, NxReal mass, NxReal radius, bool hollow) override
    {
        ::NxComputeSphereInertiaTensor(inertia, mass, radius, hollow);
    }
    // 82951828
    void NxJointDesc_SetGlobalAnchor(NxJointDesc& desc, const NxVec3& anchor) override
    {
        desc.setGlobalAnchor(anchor);
    }
    // 82951838
    void NxJointDesc_SetGlobalAxis(NxJointDesc& desc, const NxVec3& axis) override
    {
        desc.setGlobalAxis(axis);
    }
    // 82951848
    bool NxBoxBoxIntersect(const NxVec3& extentsA, const NxVec3& centerA, const NxMat33& rotationA, const NxVec3& extentsB,
            const NxVec3& centerB, const NxMat33& rotationB, bool fullTest) override
    {
        return ::NxBoxBoxOverlap(extentsA, centerA, rotationA, extentsB, centerB, rotationB, fullTest);
    }
    // 82951868
    bool NxTriBoxIntersect(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2, const NxVec3& center, const NxVec3& extents) override
    {
        return ::NxTriBoxIntersect(v0, v1, v2, center, extents);
    }
    // 82951880
    u32 NxSeparatingAxis(const NxVec3& extents0, const NxVec3& center0, const NxMat33& rotation0, const NxVec3& extents1,
            const NxVec3& center1, const NxMat33& rotation1, bool fullTest) override
    {
        return ::NxSeparatingAxis(extents0, center0, rotation0, extents1, center1, rotation1, fullTest);
    }
    // 829518a0
    void NxSegmentPlaneIntersect(const NxVec3& v1, const NxVec3& v2, const NxPlane& plane, NxReal& distance, NxVec3& point) override
    {
        ::NxSegmentPlaneIntersect(v1, v2, plane, distance, point);
    }
    // 829518b8
    bool NxRayPlaneIntersect(const NxRay& ray, const NxPlane& plane, NxReal& distance, NxVec3& point) override
    {
        return ::NxRayPlaneIntersect(ray, plane, distance, point);
    }
    // 829518d0
    bool NxRaySphereIntersect(const NxVec3& origin, const NxVec3& direction, const NxSphere& sphere, NxReal maxDistance,
            NxReal& distance, NxVec3& point) override
    {
        return ::NxRaySphereIntersect(origin, direction, sphere, maxDistance, distance, point);
    }
    // 829518e8
    bool NxSegmentBoxIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& min, const NxVec3& max, NxVec3& intercept) override
    {
        return ::NxSegmentBoxIntersect(p0, p1, min, max, intercept);
    }
    // 82951900
    bool NxRayAABBIntersect(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord) override
    {
        return ::NxRayAABBIntersect(min, max, origin, dir, coord);
    }
    // 82951918
    u32 NxRayAABBIntersect2(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord,
            NxReal& t) override
    {
        return ::NxRayAABBIntersect2(min, max, origin, dir, coord, t);
    }
    // 82951938
    bool NxSegmentOBBIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& center, const NxVec3& extents, const NxMat33& rot) override
    {
        return ::NxSegmentOBBIntersect(p0, p1, center, extents, rot);
    }
    // 82951950
    bool NxSegmentAABBIntersect(const NxVec3& start, const NxVec3& end, const NxVec3& min, const NxVec3& max) override
    {
        return ::NxSegmentBoundsOverlap(start, end, min, max);
    }
    // 82951968
    bool NxRayOBBIntersect(const NxRay& ray, const NxVec3& center, const NxVec3& extents, const NxMat33& rot) override
    {
        return ::NxRayOBBIntersect(ray, center, extents, rot);
    }
    // 82951980
    u32 NxRayCapsuleIntersect(const NxVec3& origin, const NxVec3& direction, const NxCapsule& capsule, NxReal distances[2]) override
    {
        return ::NxRayCapsuleIntersect(origin, direction, capsule, distances);
    }
    // 829519e0
    bool NxSweptSpheresIntersect(const NxSphere& sphere0, const NxVec3& velocity0, const NxSphere& sphere1,
            const NxVec3& velocity1) override
    {
        return ::NxSweptSpheresIntersect(sphere0, velocity0, sphere1, velocity1);
    }
    // 82951998
    bool NxRayTriIntersect(const NxVec3& orig, const NxVec3& dir, const NxVec3& v0, const NxVec3& v1, const NxVec3& v2, NxReal& t,
            NxReal& u, NxReal& v, bool cull) override
    {
        return ::NxRayTriIntersect(orig, dir, v0, v1, v2, t, u, v, cull);
    }
    // 829519f8
    bool NxBuildSmoothNormals(u32 triangleCount, u32 vertexCount, const NxVec3* vertices, const u32* triangles, const u16* triangles16,
                                      NxVec3* normals, bool flip) override
    {
        return ComputeVertexNormals(triangleCount, vertexCount, vertices, triangles, triangles16, normals, flip);
    }
};

NpUtilLib GUtilLib;     // 82bb5a88
}

NxUtilLib* NxGetUtilLib() { return &GUtilLib; }

// 8293c5f8
NxUtilLib* NxLoadUtilLib()
{
    static NxUtilLib* loaded = nullptr;                 // 82bd2824
    if (!loaded)
        loaded = NxGetUtilLib();
    return loaded;
}
