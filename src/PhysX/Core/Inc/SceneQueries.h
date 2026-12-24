// rays, volumes and sweeps against the shapes of a scene. the arguments are those of the api calls.
#pragma once

#include "CoreArray.h"
#include "NxBoxUtil.h"
#include "NxScene.h"
#include "PruningEngine.h"

class Scene;

struct QueryFilter
{
    NxShapesType type;
    u32 groups;
    const NxGroupsMask* mask;
};

// where the shapes of an overlap query go. with a report the array is filled again for each call of it.
struct ShapeCollector
{
    u32 count;
    NxShape** shapes;
    NxUserEntityReport<NxShape*>* report;
};

struct SweepCollector
{
    void* userData;
    u32 count;
    NxSweepQueryHit* hits;
    NxUserEntityReport<NxSweepQueryHit>* report;
    const NxActor* ignoredActor = nullptr;
    NxShape* sweepShape = nullptr;                      // the hits name it
};

bool RaycastAnyBounds(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxReal maxDistance);
bool RaycastAnyShape(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxReal maxDistance, NxShape** cache);
u32 RaycastAllBounds(Scene& scene, const NxRay& ray, NxUserRaycastReport& report, const QueryFilter& filter, NxReal maxDistance, u32 hintFlags);
u32 RaycastAllShapes(Scene& scene, const NxRay& ray, NxUserRaycastReport& report, const QueryFilter& filter, NxReal maxDistance, u32 hintFlags);
// null without a hit.
NxShape* RaycastClosestBounds(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxRaycastHit& hit, NxReal maxDistance, u32 hintFlags);
NxShape* RaycastClosestShape(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxRaycastHit& hit, NxReal maxDistance, u32 hintFlags,
                             NxShape** cache);

// accurate tests the shapes and not only their boxes.
u32 OverlapSphere(Scene& scene, const NxSphere& sphere, const QueryFilter& filter, const ShapeCollector& out, bool accurate);
u32 OverlapBounds(Scene& scene, const NxBounds3& bounds, const QueryFilter& filter, const ShapeCollector& out, bool accurate);
u32 OverlapBox(Scene& scene, const NxBox& box, const QueryFilter& filter, const ShapeCollector& out, bool accurate);
u32 OverlapCapsule(Scene& scene, const NxCapsule& capsule, const QueryFilter& filter, const ShapeCollector& out, bool accurate);
u32 CullShapes(Scene& scene, u32 planeCount, const NxPlane* planes, const QueryFilter& filter, const ShapeCollector& out);
bool CheckOverlapSphere(Scene& scene, const NxSphere& sphere, const QueryFilter& filter);
bool CheckOverlapBounds(Scene& scene, const NxBounds3& bounds, const QueryFilter& filter);
bool CheckOverlapBox(Scene& scene, const NxBox& box, const QueryFilter& filter);
bool CheckOverlapCapsule(Scene& scene, const NxCapsule& capsule, const QueryFilter& filter);

// the shapes near a box. it is filled again when a pruner has changed since.
class SweepCache : public NxSweepCache, public CoreObject
{
public:
    explicit SweepCache(Scene& scene) : OwnerScene(scene) {}

    void setVolume(const NxBox& box) override;
    // nothing to do when the box is still inside. without a larger box the margin is added to the box.
    void Update(const NxBox& box, const NxBox* larger);

    Scene& OwnerScene;                                  // 04
    PrunedObjects Objects;                              // 08: the static ones come first
    bool FollowsSweeps = true;                          // 68: a sweep of an actor updates it, until a volume is set

private:
    void Fill(const NxBox& larger, const NxBox& box, bool statics, bool dynamics);

    u32 StaticCount = 0;                                // 18
    NxBox Volume{{}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}, {}};  // 1c
    u32 StaticStamp = 0xffffffff;                       // 58
    u32 DynamicStamp = 0xffffffff;                      // 60
};

// the world corners of every mesh triangle that touches the bounds, three for each. they are added to what is there.
void CollectMeshTriangles(Scene& scene, const NxBounds3& bounds, CoreArray<NxVec3>& corners);

NxSweepCache* CreateSweepCache(Scene& scene);
void ReleaseSweepCache(Scene& scene, NxSweepCache* cache);
// flags are a NxSweepFlags and a SweepOption. with a cache its shapes are tested and the pruners are not asked.
u32 SweepBox(Scene& scene, const NxBox& box, const NxVec3& motion, u32 flags, const QueryFilter& filter, const SweepCollector& out,
             const SweepCache* cache = nullptr);
u32 SweepCapsule(Scene& scene, const NxCapsule& capsule, const NxVec3& motion, u32 flags, const QueryFilter& filter, const SweepCollector& out,
                 const SweepCache* cache = nullptr);
