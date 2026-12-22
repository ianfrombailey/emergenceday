// box, capsule, ray and segment helpers behind the sdk's utility library.
#pragma once

#include "NxMath.h"

struct NxRay
{
    NxVec3 orig;
    NxVec3 dir;
};

struct NxSegment
{
    NxVec3 p0;
    NxVec3 p1;
};

// box corners: 0 to 3 go around the face at -z, 4 to 7 around the one at +z.
bool NxBoxContainsPoint(const NxBox& box, const NxVec3& point);
void NxCreateBox(NxBox& box, const NxBounds3& bounds, const NxMat34& pose);
// these return false for a null result.
bool NxComputeBoxPlanes(const NxBox& box, NxPlane* planes);
bool NxComputeBoxPoints(const NxBox& box, NxVec3* points);
bool NxComputeBoxVertexNormals(const NxBox& box, NxVec3* normals);
const NxU32* NxGetBoxEdges();               // 12 pairs of corners
const s32* NxGetBoxEdgesAxes();             // per edge its axis from 1, negative when it runs backwards
const NxU32* NxGetBoxTriangles();           // 12 triples of corners
const NxVec3* NxGetBoxLocalEdgeNormals();
void NxComputeBoxWorldEdgeNormal(const NxBox& box, u32 edge, NxVec3& normal);
void NxComputeCapsuleAroundBox(const NxBox& box, NxCapsule& capsule);
bool NxIsBoxAInsideBoxB(const NxBox& a, const NxBox& b);
const NxU32* NxGetBoxQuads();               // 6 times four corners
const NxU32* NxBoxVertexToQuad(u32 vertex); // the three faces at a corner
void NxComputeBoxAroundCapsule(const NxCapsule& capsule, NxBox& box);

s32 NxIntChop(NxReal value);
s32 NxIntFloor(NxReal value);
s32 NxIntCeil(NxReal value);

// squared distances. t gets the parameter of the nearest point and may be null.
NxReal NxComputeDistanceSquared(const NxRay& ray, const NxVec3& point, NxReal* t);
NxReal NxComputeSquareDistance(const NxSegment& segment, const NxVec3& point, NxReal* t);

bool NxSegmentBoxIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& min, const NxVec3& max, NxVec3& intercept);
bool NxSegmentOBBIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& center, const NxVec3& extents, const NxMat33& rot);
bool NxRayOBBIntersect(const NxRay& ray, const NxVec3& center, const NxVec3& extents, const NxMat33& rot);
bool NxRayAABBIntersect(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord);
// returns the axis of the face that was hit, from 1. an origin inside the box is no hit.
u32 NxRayAABBIntersect2(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord,
                        NxReal& t);
bool NxRayTriIntersect(const NxVec3& orig, const NxVec3& dir, const NxVec3& v0, const NxVec3& v1, const NxVec3& v2,
                       NxReal& t, NxReal& u, NxReal& v, bool cull);
