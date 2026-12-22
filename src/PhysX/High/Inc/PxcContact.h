// contact generation for the simple shape pairs. the lower shape type is always the first one.
#pragma once

#include "PxcFoundation.h"

class PxcHeightField;
class PxcContactCache;

// size of a shape as the contact code gets it: radius, half height along x, or the half extents of a box.
struct PxcGeometry
{
    PxcVec3 Extents;                            // 8, one storage with the two pointers below on the console
    const void* Mesh = nullptr;                 // 8, mesh and convex
    const PxcHeightField* HeightField = nullptr;  // 8
    u8 MeshFlag = 0;                            // 4
};

// what the last test of a pair found, kept in its contact manager. 0..1b is not known yet.
struct PxcPairCache
{
    PxcVec3 Axis = {};  // 1c
    s16 Feature = -1;   // 28
    u8 LastAxis = 0;    // 30, box against box: the face of the last contact plus one

    void Reset() { *this = PxcPairCache(); }  // 82a75c40
};

struct PxcContactParams
{
    PxcContactCache* Cache = nullptr;    // 0, scratch memory of the thread
    PxcPairCache* PairCache = nullptr;   // 4
};

class PxcContactBuffer
{
public:
    virtual void Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 featureA, u32 featureB) = 0;

protected:
    ~PxcContactBuffer() = default;
};

bool PxcContactSphereSphere(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSpherePlane(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactSphereBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactPlaneCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactPlaneBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleCapsule(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactCapsuleBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});
bool PxcContactBoxBox(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params = {});

// squared distance of a point to origin + t * direction with t in 0..1.
float PxcDistancePointSegmentSquared(const PxcVec3& origin, const PxcVec3& direction, const PxcVec3& point, float* t);

using PxcContactMethod = bool (*)(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                                  const PxcContactParams& params);
// the test for two shape types, low is the smaller one. null when the pair can not touch.
PxcContactMethod PxcGetContactMethod(s32 low, s32 high);
