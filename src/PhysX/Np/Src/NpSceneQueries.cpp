// the rays, overlaps and sweeps of the api. they run without the scene lock.
#include "NpSceneImpl.h"

#include "NpSceneFile.h"
#include "Scene.h"
#include "SceneQueries.h"

namespace
{
bool HasLength(NxReal maxDistance, int line, const char* message)
{
    if (maxDistance > 0.0f)
        return true;
    NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, line, nullptr, message);
    return false;
}
}

// 8295a168
void NpSceneImpl::CollectMeshTriangles(const NxBounds3& bounds, CoreArray<NxVec3>& corners) { ::CollectMeshTriangles(*Core, bounds, corners); }

// 82959e48
bool NpSceneImpl::raycastAnyBounds(const NxRay& ray, NxShapesType type, u32 groups, NxReal maxDist, const NxGroupsMask* mask) const
{
    return HasLength(maxDist, 0x658, "Scene::raycastAnyBounds: The maximum distance must be greater than zero!")
        && RaycastAnyBounds(*Core, ray, {type, groups, mask}, maxDist);
}

// 82959ed0
bool NpSceneImpl::raycastAnyShape(const NxRay& ray, NxShapesType type, u32 groups, NxReal maxDist, const NxGroupsMask* mask,
                                  NxShape** cache) const
{
    return HasLength(maxDist, 0x664, "Scene::raycastAnyShape: The maximum distance must be greater than zero!")
        && RaycastAnyShape(*Core, ray, {type, groups, mask}, maxDist, cache);
}

// 82959f58
u32 NpSceneImpl::raycastAllBounds(const NxRay& ray, NxUserRaycastReport& report, NxShapesType type, u32 groups, NxReal maxDist,
                                  u32 hintFlags, const NxGroupsMask* mask) const
{
    if (!HasLength(maxDist, 0x670, "Scene::raycastAllBounds: The maximum distance must be greater than zero!"))
        return 0;
    return RaycastAllBounds(*Core, ray, report, {type, groups, mask}, maxDist, hintFlags);
}

// 82959fd0
u32 NpSceneImpl::raycastAllShapes(const NxRay& ray, NxUserRaycastReport& report, NxShapesType type, u32 groups, NxReal maxDist,
                                  u32 hintFlags, const NxGroupsMask* mask) const
{
    if (!HasLength(maxDist, 0x67d, "Scene::raycastAllShapes: The maximum distance must be greater than zero!"))
        return 0;
    return RaycastAllShapes(*Core, ray, report, {type, groups, mask}, maxDist, hintFlags);
}

// 8295a048
NxShape* NpSceneImpl::raycastClosestBounds(const NxRay& ray, NxShapesType type, NxRaycastHit& hit, u32 groups, NxReal maxDist,
                                           u32 hintFlags, const NxGroupsMask* mask) const
{
    if (!HasLength(maxDist, 0x68a, "Scene::raycastClosestBounds: The maximum distance must be greater than zero!"))
        return nullptr;
    return RaycastClosestBounds(*Core, ray, {type, groups, mask}, hit, maxDist, hintFlags);
}

// 8295a0d8
NxShape* NpSceneImpl::raycastClosestShape(const NxRay& ray, NxShapesType type, NxRaycastHit& hit, u32 groups, NxReal maxDist,
                                          u32 hintFlags, const NxGroupsMask* mask, NxShape** cache) const
{
    if (!HasLength(maxDist, 0x697, "Scene::raycastClosestShape: The maximum distance must be greater than zero!"))
        return nullptr;
    return RaycastClosestShape(*Core, ray, {type, groups, mask}, hit, maxDist, hintFlags, cache);
}

// 8295a180
u32 NpSceneImpl::overlapSphereShapes(const NxSphere& sphere, NxShapesType type, u32 count, NxShape** shapes,
                                     NxUserEntityReport<NxShape*>* callback, u32 groups, const NxGroupsMask* mask, bool accurate)
{
    return OverlapSphere(*Core, sphere, {type, groups, mask}, {count, shapes, callback}, accurate);
}

// 8295a1b8
u32 NpSceneImpl::overlapAABBShapes(const NxBounds3& bounds, NxShapesType type, u32 count, NxShape** shapes,
                                   NxUserEntityReport<NxShape*>* callback, u32 groups, const NxGroupsMask* mask, bool accurate)
{
    return OverlapBounds(*Core, bounds, {type, groups, mask}, {count, shapes, callback}, accurate);
}

// 8295a1f0
u32 NpSceneImpl::overlapOBBShapes(const NxBox& box, NxShapesType type, u32 count, NxShape** shapes,
                                  NxUserEntityReport<NxShape*>* callback, u32 groups, const NxGroupsMask* mask, bool accurate)
{
    return OverlapBox(*Core, box, {type, groups, mask}, {count, shapes, callback}, accurate);
}

// 8295a228
u32 NpSceneImpl::overlapCapsuleShapes(const NxCapsule& capsule, NxShapesType type, u32 count, NxShape** shapes,
                                      NxUserEntityReport<NxShape*>* callback, u32 groups, const NxGroupsMask* mask, bool accurate)
{
    return OverlapCapsule(*Core, capsule, {type, groups, mask}, {count, shapes, callback}, accurate);
}

// 8295a398
NxSweepCache* NpSceneImpl::createSweepCache() { return CreateSweepCache(*Core); }
// 8295a3b0
void NpSceneImpl::releaseSweepCache(NxSweepCache* cache) { ReleaseSweepCache(*Core, cache); }

// 8295a3c8
u32 NpSceneImpl::linearOBBSweep(const NxBox& box, const NxVec3& motion, u32 flags, void* userData, u32 count, NxSweepQueryHit* hits,
                                NxUserEntityReport<NxSweepQueryHit>* callback, u32 groups, const NxGroupsMask* mask)
{
    return SweepBox(*Core, box, motion, flags, {NX_ALL_SHAPES, groups, mask}, {userData, count, hits, callback});
}

// 8295a420
u32 NpSceneImpl::linearCapsuleSweep(const NxCapsule& capsule, const NxVec3& motion, u32 flags, void* userData, u32 count,
                                    NxSweepQueryHit* hits, NxUserEntityReport<NxSweepQueryHit>* callback, u32 groups,
                                    const NxGroupsMask* mask)
{
    return SweepCapsule(*Core, capsule, motion, flags, {NX_ALL_SHAPES, groups, mask}, {userData, count, hits, callback});
}

// 8295a260
u32 NpSceneImpl::cullShapes(u32 planeCount, const NxPlane* planes, NxShapesType type, u32 count, NxShape** shapes,
                            NxUserEntityReport<NxShape*>* callback, u32 groups, const NxGroupsMask* mask)
{
    return CullShapes(*Core, planeCount, planes, {type, groups, mask}, {count, shapes, callback});
}

// 8295a298
bool NpSceneImpl::checkOverlapSphere(const NxSphere& sphere, NxShapesType type, u32 groups, const NxGroupsMask* mask)
{
    return CheckOverlapSphere(*Core, sphere, {type, groups, mask});
}

// 8295a2d8
bool NpSceneImpl::checkOverlapAABB(const NxBounds3& bounds, NxShapesType type, u32 groups, const NxGroupsMask* mask)
{
    return CheckOverlapBounds(*Core, bounds, {type, groups, mask});
}

// 8295a318
bool NpSceneImpl::checkOverlapOBB(const NxBox& box, NxShapesType type, u32 groups, const NxGroupsMask* mask)
{
    return CheckOverlapBox(*Core, box, {type, groups, mask});
}

// 8295a358
bool NpSceneImpl::checkOverlapCapsule(const NxCapsule& capsule, NxShapesType type, u32 groups, const NxGroupsMask* mask)
{
    return CheckOverlapCapsule(*Core, capsule, {type, groups, mask});
}
