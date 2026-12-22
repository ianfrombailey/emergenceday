// contact generation for the simple shape pairs. the lower shape type is always the first one.
#pragma once

#include "PxcFoundation.h"

// size of a shape as the contact code gets it: radius, half height along x, or the half extents of a box.
struct PxcGeometry
{
    PxcVec3 Extents;  // 8
};

class PxcContactBuffer
{
public:
    virtual void Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 featureA, u32 featureB) = 0;

protected:
    ~PxcContactBuffer() = default;
};

bool PxcContactSphereSphere(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts);
bool PxcContactSpherePlane(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts);
bool PxcContactSphereCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts);
bool PxcContactPlaneCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts);
bool PxcContactPlaneBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts);

// squared distance of a point to origin + t * direction with t in 0..1.
float PxcDistancePointSegmentSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& point, float* t);
