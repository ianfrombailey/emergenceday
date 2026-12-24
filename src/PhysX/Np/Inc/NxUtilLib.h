// the geometry library that comes with the sdk, behind one interface.
#pragma once

#include "NxBoxUtil.h"
#include "NxInertia.h"

class NxJointDesc;

// a class of the public interface: the order is the one of the console.
class NxUtilLib
{
public:
    virtual bool NxBoxContainsPoint(const NxBox& box, const NxVec3& point) = 0;
    virtual void NxCreateBox(NxBox& box, const NxBounds3& bounds, const NxMat34& pose) = 0;
    virtual bool NxComputeBoxPlanes(const NxBox& box, NxPlane* planes) = 0;
    virtual bool NxComputeBoxPoints(const NxBox& box, NxVec3* points) = 0;
    virtual bool NxComputeBoxVertexNormals(const NxBox& box, NxVec3* normals) = 0;
    virtual const NxU32*NxGetBoxEdges() = 0;
    virtual const s32*NxGetBoxEdgesAxes() = 0;
    virtual const NxU32*NxGetBoxTriangles() = 0;
    virtual const NxVec3*NxGetBoxLocalEdgeNormals() = 0;
    virtual void NxComputeBoxWorldEdgeNormal(const NxBox& box, u32 edge, NxVec3& normal) = 0;
    virtual void NxComputeCapsuleAroundBox(const NxBox& box, NxCapsule& capsule) = 0;
    virtual bool NxIsBoxAInsideBoxB(const NxBox& a, const NxBox& b) = 0;
    virtual const NxU32*NxGetBoxQuads() = 0;
    virtual const NxU32*NxBoxVertexToQuad(u32 vertex) = 0;
    virtual void NxComputeBoxAroundCapsule(const NxCapsule& capsule, NxBox& box) = 0;
    virtual void NxSetFPUPrecision24() = 0;
    virtual void NxSetFPUPrecision53() = 0;
    virtual void NxSetFPUPrecision64() = 0;
    virtual void NxSetFPURoundingChop() = 0;
    virtual void NxSetFPURoundingUp() = 0;
    virtual void NxSetFPURoundingDown() = 0;
    virtual void NxSetFPURoundingNear() = 0;
    virtual void NxSetFPUExceptions(bool enable) = 0;
    virtual s32 NxIntChop(NxReal value) = 0;
    virtual s32 NxIntFloor(NxReal value) = 0;
    virtual s32 NxIntCeil(NxReal value) = 0;
    virtual NxReal NxComputeDistanceSquared(const NxRay& ray, const NxVec3& point, NxReal* t) = 0;
    virtual NxReal NxComputeSquareDistance(const NxSegment& segment, const NxVec3& point, NxReal* t) = 0;
    virtual bool NxComputeSphere(const NxVec3* points, u32 count, NxSphere& sphere) = 0;
    virtual bool NxFastComputeSphere(const NxVec3* points, u32 count, NxSphere& sphere) = 0;
    virtual NxSphere NxMergeSpheres(const NxSphere& a, const NxSphere& b) = 0;
    virtual void NxNormalToTangents(const NxVec3& normal, NxVec3& tangent1, NxVec3& tangent2) = 0;
    virtual bool NxDiagonalizeInertiaTensor(const NxMat33& tensor, NxVec3& diagonal, NxMat33& rotation) = 0;
    virtual void NxFindRotationMatrix(const NxVec3& from, const NxVec3& to, NxMat33& rotation) = 0;
    virtual void NxComputeBounds(NxVec3& min, NxVec3& max, u32 count, const NxVec3* points) = 0;
    virtual u32 NxCrc32(const void* buffer, u32 size) = 0;
    virtual NxReal NxComputeSphereMass(NxReal radius, NxReal density) = 0;
    virtual NxReal NxComputeSphereDensity(NxReal radius, NxReal mass) = 0;
    virtual NxReal NxComputeBoxMass(const NxVec3& size, NxReal density) = 0;
    virtual NxReal NxComputeBoxDensity(const NxVec3& size, NxReal mass) = 0;
    virtual NxReal NxComputeEllipsoidMass(const NxVec3& size, NxReal density) = 0;
    virtual NxReal NxComputeEllipsoidDensity(const NxVec3& size, NxReal mass) = 0;
    virtual NxReal NxComputeCylinderMass(NxReal radius, NxReal length, NxReal density) = 0;
    virtual NxReal NxComputeCylinderDensity(NxReal radius, NxReal length, NxReal mass) = 0;
    virtual NxReal NxComputeConeMass(NxReal radius, NxReal length, NxReal density) = 0;
    virtual NxReal NxComputeConeDensity(NxReal radius, NxReal length, NxReal mass) = 0;
    virtual void NxComputeBoxInertiaTensor(NxVec3& inertia, NxReal mass, NxReal x, NxReal y, NxReal z) = 0;
    virtual void NxComputeSphereInertiaTensor(NxVec3& inertia, NxReal mass, NxReal radius, bool hollow) = 0;
    virtual void NxJointDesc_SetGlobalAnchor(NxJointDesc& desc, const NxVec3& anchor) = 0;
    virtual void NxJointDesc_SetGlobalAxis(NxJointDesc& desc, const NxVec3& axis) = 0;
    virtual bool NxBoxBoxIntersect(const NxVec3& extentsA, const NxVec3& centerA, const NxMat33& rotationA, const NxVec3& extentsB,
            const NxVec3& centerB, const NxMat33& rotationB, bool fullTest) = 0;
    virtual bool NxTriBoxIntersect(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2, const NxVec3& center, const NxVec3& extents) = 0;
    virtual u32 NxSeparatingAxis(const NxVec3& extents0, const NxVec3& center0, const NxMat33& rotation0, const NxVec3& extents1,
            const NxVec3& center1, const NxMat33& rotation1, bool fullTest) = 0;
    virtual void NxSegmentPlaneIntersect(const NxVec3& v1, const NxVec3& v2, const NxPlane& plane, NxReal& distance, NxVec3& point) = 0;
    virtual bool NxRayPlaneIntersect(const NxRay& ray, const NxPlane& plane, NxReal& distance, NxVec3& point) = 0;
    virtual bool NxRaySphereIntersect(const NxVec3& origin, const NxVec3& direction, const NxSphere& sphere, NxReal maxDistance,
            NxReal& distance, NxVec3& point) = 0;
    virtual bool NxSegmentBoxIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& min, const NxVec3& max, NxVec3& intercept) = 0;
    virtual bool NxRayAABBIntersect(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord) = 0;
    virtual u32 NxRayAABBIntersect2(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord,
            NxReal& t) = 0;
    virtual bool NxSegmentOBBIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& center, const NxVec3& extents,
            const NxMat33& rot) = 0;
    virtual bool NxSegmentAABBIntersect(const NxVec3& start, const NxVec3& end, const NxVec3& min, const NxVec3& max) = 0;
    virtual bool NxRayOBBIntersect(const NxRay& ray, const NxVec3& center, const NxVec3& extents, const NxMat33& rot) = 0;
    virtual u32 NxRayCapsuleIntersect(const NxVec3& origin, const NxVec3& direction, const NxCapsule& capsule, NxReal distances[2]) = 0;
    virtual bool NxSweptSpheresIntersect(const NxSphere& sphere0, const NxVec3& velocity0, const NxSphere& sphere1,
            const NxVec3& velocity1) = 0;
    virtual bool NxRayTriIntersect(const NxVec3& orig, const NxVec3& dir, const NxVec3& v0, const NxVec3& v1, const NxVec3& v2,
            NxReal& t, NxReal& u, NxReal& v, bool cull) = 0;
    virtual bool NxBuildSmoothNormals(u32 triangleCount, u32 vertexCount, const NxVec3* vertices, const u32* triangles, const u16* triangles16,
                                      NxVec3* normals, bool flip) = 0;

protected:
    ~NxUtilLib() = default;
};

// 829515e8
NxUtilLib* NxGetUtilLib();
// 8293c5f8: the library of the quick loader, looked up once.
NxUtilLib* NxLoadUtilLib();
