// tests between the simple volumes for the queries of the game.
#pragma once

#include "NxBoxUtil.h"

// the direction has unit length. distance is zero when the ray starts inside.
bool NxRaySphereIntersect(const NxVec3& origin, const NxVec3& direction, const NxSphere& sphere, NxReal maxDistance, NxReal& distance,
                          NxVec3& point);
// false for a ray along the plane. the distance is negative when the plane lies behind.
bool NxRayPlaneIntersect(const NxRay& ray, const NxPlane& plane, NxReal& distance, NxVec3& point);
// the line and the capsule: the number of crossings, up to two distances.
u32 NxRayCapsuleIntersect(const NxVec3& origin, const NxVec3& direction, const NxCapsule& capsule, NxReal distances[2]);

bool NxSphereSphereOverlap(const NxSphere& a, const NxSphere& b);
bool NxSphereBoxOverlap(const NxSphere& sphere, const NxBox& box);
bool NxSphereCapsuleOverlap(const NxSphere& sphere, const NxCapsule& capsule);
bool NxPlaneBoxOverlap(const NxPlane& plane, const NxBox& box);
bool NxPlaneCapsuleOverlap(const NxPlane& plane, const NxCapsule& capsule);
// without the full test the axes between two edges are skipped, boxes that only pass near can overlap then.
bool NxBoxBoxOverlap(const NxVec3& extentsA, const NxVec3& centerA, const NxMat33& rotationA, const NxVec3& extentsB,
                     const NxVec3& centerB, const NxMat33& rotationB, bool fullTest);

// squared distances. the results may be null: t runs along the segment, the box point is in the frame of the box.
NxReal NxSegmentBoxDistanceSquared(const NxSegment& segment, const NxBox& box, NxReal* t, NxVec3* boxPoint);
NxReal NxSegmentSegmentDistanceSquared(const NxSegment& a, const NxSegment& b, NxReal* s, NxReal* t);
NxReal NxPointBoxDistanceSquared(const NxVec3& point, const NxBox& box, NxVec3* boxPoint);

// 829a7418, 82938080: around the box on its way along the direction. the first axis is the direction.
NxBox NxSweptBox(const NxBox& box, const NxVec3& direction, NxReal distance);

inline NxBox BoundsToBox(const NxBounds3& bounds)
{
    return {(bounds.max + bounds.min) * 0.5f, (bounds.max - bounds.min) * 0.5f, {}};
}
inline const NxSegment& SegmentOf(const NxCapsule& capsule) { return reinterpret_cast<const NxSegment&>(capsule); }
