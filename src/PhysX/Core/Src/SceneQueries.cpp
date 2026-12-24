// the rays and overlaps of a scene. the pruners give the shapes whose boxes are met, the shapes are tested here.
#include "SceneQueries.h"

#include "ContactCore.h"
#include "NxFoundation.h"
#include "RaycastHit.h"
#include "Scene.h"
#include "SceneQueryScope.h"
#include "ShapeSim.h"

#include <vector>

namespace
{
constexpr const char* FILE_NAME = "\\Projects\\EpicPhysX\\Epic\\2.5.1_57844\\novodex\\SDKs\\Core\\Common\\src\\SceneRaycast.cpp";
constexpr u32 DEFAULT_CAPACITY = 64;

bool HasUnitLength(const NxVec3& direction, int line)
{
    if (std::fabs(direction.Dot(direction) - 1.0f) < 1e-4)
        return true;
    NxReportError(NXE_INVALID_PARAMETER, FILE_NAME, line, nullptr, "NxRay direction not valid: must be unit vector.");
    return false;
}

struct RayQuery
{
    const NxRay& Ray;
    NxReal MaxDistance;                                 // 18
    const NxGroupsMask* Mask;
    Scene& OwnerScene;
    u32 HintFlags = 0;
    NxUserRaycastReport* Report = nullptr;
    NxRaycastHit* Closest = nullptr;                    // has the squared distance during the query
    u32 Count = 0;
};

bool PassesMask(const Scene& scene, const NxGroupsMask* mask, const ShapeSim& shape)
{
    return !mask || scene.PassesMask(*mask, shape.GroupsMask);
}

bool IsHittable(const RayQuery& query, const ShapeSim& shape)
{
    return !shape.HasFlags(NX_SF_DISABLE_RAYCASTING) && PassesMask(query.OwnerScene, query.Mask, shape);
}

NxReal SquaredDistance(const RayQuery& query, const NxVec3& point)
{
    const NxVec3 offset = point - query.Ray.orig;
    return offset.Dot(offset);
}

// the length test takes the distance between the point and the ray, only the pruners look at the length of the ray.
bool HitsBounds(const RayQuery& query, ShapeSim& shape, NxVec3& point)
{
    NxBounds3 bounds;
    shape.GetShape()->GetWorldBounds(bounds);
    return NxRayAABBIntersect(bounds.min, bounds.max, query.Ray.orig, query.Ray.dir, point)
        && std::sqrt(NxComputeDistanceSquared(query.Ray, point, nullptr)) <= query.MaxDistance;
}

// 829f03e8
bool FindAnyShape(ShapePrunable& prunable, void* userData)
{
    RayQuery& query = *static_cast<RayQuery*>(userData);
    NxRaycastHit hit;
    if (!IsHittable(query, *prunable.Owner) || !prunable.Owner->GetShape()->Raycast(query.Ray, query.MaxDistance, 0, hit, true))
        return true;
    query.Count = 1;
    return false;
}

// 829f0ce8
bool FindAnyBounds(ShapePrunable& prunable, void* userData)
{
    RayQuery& query = *static_cast<RayQuery*>(userData);
    NxVec3 point;
    if (!IsHittable(query, *prunable.Owner) || !HitsBounds(query, *prunable.Owner, point))
        return true;
    query.Count = 1;
    return false;
}

// 829f0240
bool ReportShape(ShapePrunable& prunable, void* userData)
{
    RayQuery& query = *static_cast<RayQuery*>(userData);
    ShapeSim& shape = *prunable.Owner;
    NxRaycastHit hit;
    if (!IsHittable(query, shape) || !shape.GetShape()->Raycast(query.Ray, query.MaxDistance, query.HintFlags, hit, false))
        return true;
    ++query.Count;
    hit.shape = shape.ApiShape;
    hit.flags |= NX_RAYCAST_SHAPE | NX_RAYCAST_DISTANCE;
    hit.distance = std::sqrt(SquaredDistance(query, hit.worldImpact));
    return query.Report->onHit(hit);
}

// 829f0e38
bool ReportBounds(ShapePrunable& prunable, void* userData)
{
    RayQuery& query = *static_cast<RayQuery*>(userData);
    ShapeSim& shape = *prunable.Owner;
    NxRaycastHit hit;
    if (!IsHittable(query, shape) || !HitsBounds(query, shape, hit.worldImpact))
        return true;
    ++query.Count;
    hit.shape = shape.ApiShape;
    hit.flags = NX_RAYCAST_SHAPE | NX_RAYCAST_IMPACT | NX_RAYCAST_DISTANCE;
    hit.distance = std::sqrt(SquaredDistance(query, hit.worldImpact));
    return query.Report->onHit(hit);
}

// 829f0520
bool FindClosestShape(ShapePrunable& prunable, void* userData)
{
    RayQuery& query = *static_cast<RayQuery*>(userData);
    ShapeSim& shape = *prunable.Owner;
    NxRaycastHit hit;
    if (!IsHittable(query, shape) || !shape.GetShape()->Raycast(query.Ray, query.MaxDistance, query.HintFlags, hit, false))
        return true;
    // a hit without a point is measured by its distance, which is not squared.
    NxReal distance = NX_MAX_REAL;
    if (hit.flags & NX_RAYCAST_IMPACT)
        distance = SquaredDistance(query, hit.worldImpact);
    else if (hit.flags & NX_RAYCAST_DISTANCE)
        distance = hit.distance;
    if (distance < query.Closest->distance)
    {
        *query.Closest = hit;
        query.Closest->distance = distance;
        query.Closest->shape = shape.ApiShape;
        query.Closest->flags |= NX_RAYCAST_SHAPE | NX_RAYCAST_DISTANCE;
    }
    return true;
}

// 829f1038
bool FindClosestBounds(ShapePrunable& prunable, void* userData)
{
    RayQuery& query = *static_cast<RayQuery*>(userData);
    ShapeSim& shape = *prunable.Owner;
    NxVec3 point;
    if (!IsHittable(query, shape) || !HitsBounds(query, shape, point))
        return true;
    const NxReal distance = SquaredDistance(query, point);
    if (distance < query.Closest->distance)
    {
        query.Closest->distance = distance;
        query.Closest->shape = shape.ApiShape;
        query.Closest->worldImpact = point;
        query.Closest->flags = NX_RAYCAST_SHAPE | NX_RAYCAST_IMPACT | NX_RAYCAST_DISTANCE;
    }
    return true;
}

u32 RunRay(RayQuery& query, const QueryFilter& filter, PruningCallback callback)
{
    const SceneQueryScope scope(query.OwnerScene);
    query.OwnerScene.Pruning.Raycast(scope.Context.Pruning, callback, &query, query.Ray, PruningTypes(filter.type), query.MaxDistance, filter.groups);
    return query.Count;
}

NxShape* RunClosestRay(RayQuery& query, const QueryFilter& filter, PruningCallback callback)
{
    NxRaycastHit& hit = *query.Closest;
    hit.distance = NX_MAX_REAL;
    hit.shape = nullptr;
    hit.flags = NX_RAYCAST_SHAPE;
    RunRay(query, filter, callback);
    if (hit.shape)
        hit.distance = std::sqrt(hit.distance);
    return hit.shape;
}

// one of these for each volume: the question to the pruners and the one to a shape.
struct SphereVolume
{
    const NxSphere& Sphere;

    void Prune(Scene& scene, PruningTemps& temps, const PruningQuery& query, u32 types) const { scene.Pruning.OverlapSphere(temps, query, Sphere, types); }
    bool Overlaps(const Shape& shape) const { return shape.CheckOverlapSphere(Sphere); }
};

struct BoundsVolume
{
    const NxBounds3& Bounds;

    void Prune(Scene& scene, PruningTemps& temps, const PruningQuery& query, u32 types) const { scene.Pruning.OverlapBounds(temps, query, Bounds, types); }
    bool Overlaps(const Shape& shape) const { return shape.CheckOverlapAABB(Bounds); }
};

struct BoxVolume
{
    const NxBox& Box;

    void Prune(Scene& scene, PruningTemps& temps, const PruningQuery& query, u32 types) const
    {
        scene.Pruning.OverlapBox(temps, query, ToOrientedBox(Box), types);
    }
    bool Overlaps(const Shape& shape) const { return shape.CheckOverlapOBB(Box); }
};

struct CapsuleVolume
{
    const NxCapsule& Capsule;

    void Prune(Scene& scene, PruningTemps& temps, const PruningQuery& query, u32 types) const
    {
        scene.Pruning.OverlapCapsule(temps, query, reinterpret_cast<const Opcode::Capsule&>(Capsule), types);
    }
    bool Overlaps(const Shape& shape) const { return shape.CheckOverlapCapsule(Capsule); }
};

// 829f17d8 829f1990 829f1b60 829f1d30 829f1f00
// the objects go through the array in blocks. without a report only the first block is looked at.
template<class Test>
u32 CollectShapes(Scene& scene, PrunedObjects& objects, const NxGroupsMask* mask, const ShapeCollector& out, Test test)
{
    const u32 capacity = out.count ? out.count : DEFAULT_CAPACITY;
    std::vector<NxShape*> own(out.shapes ? 0 : capacity);
    NxShape** const shapes = out.shapes ? out.shapes : own.data();
    // the report may ask again, the array of the context is used for that too.
    ShapePrunable** next = objects.begin();
    for (u32 left = objects.Size(); left;)
    {
        const u32 block = std::min(left, capacity);
        left -= block;
        u32 count = 0;
        for (u32 i = 0; i < block; ++i)
        {
            ShapeSim& shape = *(*next++)->Owner;
            if (test(shape) && PassesMask(scene, mask, shape))
                shapes[count++] = shape.ApiShape;
        }
        if (!out.report || !out.report->onEvent(count, shapes))
            return count;
    }
    // every object went to the report: the count is that of the boxes.
    return objects.Size();
}

template<class Volume>
PrunedObjects& Prune(Scene& scene, ContactContext& context, const Volume& volume, const QueryFilter& filter)
{
    context.Found.Truncate(0);
    volume.Prune(scene, context.Pruning, {&context.Found, false, filter.groups}, PruningTypes(filter.type));
    return context.Found;
}

template<class Volume>
u32 Overlap(Scene& scene, const Volume& volume, const QueryFilter& filter, const ShapeCollector& out, bool accurate)
{
    const SceneQueryScope scope(scene);
    PrunedObjects& found = Prune(scene, scope.Context, volume, filter);
    return CollectShapes(scene, found, filter.mask, out, [&](ShapeSim& shape) {
        return !(shape.ActorFlags & ACTOR_DISABLE_COLLISION) && (!accurate || volume.Overlaps(*shape.GetShape()));
    });
}

template<class Volume>
bool CheckOverlap(Scene& scene, const Volume& volume, const QueryFilter& filter)
{
    const SceneQueryScope scope(scene);
    for (const ShapePrunable* prunable : Prune(scene, scope.Context, volume, filter))
    {
        ShapeSim& shape = *prunable->Owner;
        if (!(shape.ActorFlags & ACTOR_DISABLE_COLLISION) && PassesMask(scene, filter.mask, shape) && volume.Overlaps(*shape.GetShape()))
            return true;
    }
    return false;
}
}

// 829f1208
bool RaycastAnyBounds(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxReal maxDistance)
{
    RayQuery query{ray, maxDistance, filter.mask, scene};
    return HasUnitLength(ray.dir, 0x135) && RunRay(query, filter, FindAnyBounds);
}

// 829f0750: the cache is not used.
bool RaycastAnyShape(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxReal maxDistance, NxShape**)
{
    RayQuery query{ray, maxDistance, filter.mask, scene};
    return HasUnitLength(ray.dir, 0x148) && RunRay(query, filter, FindAnyShape);
}

// 829f13c8
u32 RaycastAllBounds(Scene& scene, const NxRay& ray, NxUserRaycastReport& report, const QueryFilter& filter, NxReal maxDistance, u32 hintFlags)
{
    RayQuery query{ray, maxDistance, filter.mask, scene, hintFlags, &report};
    return HasUnitLength(ray.dir, 0x15b) ? RunRay(query, filter, ReportBounds) : 0;
}

// 829f0910
u32 RaycastAllShapes(Scene& scene, const NxRay& ray, NxUserRaycastReport& report, const QueryFilter& filter, NxReal maxDistance, u32 hintFlags)
{
    RayQuery query{ray, maxDistance, filter.mask, scene, hintFlags, &report};
    return HasUnitLength(ray.dir, 0x170) ? RunRay(query, filter, ReportShape) : 0;
}

// 829f1598
NxShape* RaycastClosestBounds(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxRaycastHit& hit, NxReal maxDistance, u32 hintFlags)
{
    RayQuery query{ray, maxDistance, filter.mask, scene, hintFlags, nullptr, &hit};
    return HasUnitLength(ray.dir, 0x185) ? RunClosestRay(query, filter, FindClosestBounds) : nullptr;
}

// 829f0ae0: the cache is not used.
NxShape* RaycastClosestShape(Scene& scene, const NxRay& ray, const QueryFilter& filter, NxRaycastHit& hit, NxReal maxDistance, u32 hintFlags, NxShape**)
{
    RayQuery query{ray, maxDistance, filter.mask, scene, hintFlags, nullptr, &hit};
    return HasUnitLength(ray.dir, 0x1a6) ? RunClosestRay(query, filter, FindClosestShape) : nullptr;
}

// 829f20d8
u32 OverlapSphere(Scene& scene, const NxSphere& sphere, const QueryFilter& filter, const ShapeCollector& out, bool accurate)
{
    return Overlap(scene, SphereVolume{sphere}, filter, out, accurate);
}

// 829f2290
u32 OverlapBounds(Scene& scene, const NxBounds3& bounds, const QueryFilter& filter, const ShapeCollector& out, bool accurate)
{
    return Overlap(scene, BoundsVolume{bounds}, filter, out, accurate);
}

// 829f2448
u32 OverlapBox(Scene& scene, const NxBox& box, const QueryFilter& filter, const ShapeCollector& out, bool accurate)
{
    return Overlap(scene, BoxVolume{box}, filter, out, accurate);
}

// 829f26c8
u32 OverlapCapsule(Scene& scene, const NxCapsule& capsule, const QueryFilter& filter, const ShapeCollector& out, bool accurate)
{
    return Overlap(scene, CapsuleVolume{capsule}, filter, out, accurate);
}

// 829f2880: the groups are not looked at, and shapes of actors without collisions are found too.
u32 CullShapes(Scene& scene, u32 planeCount, const NxPlane* planes, const QueryFilter& filter, const ShapeCollector& out)
{
    const SceneQueryScope scope(scene);
    PrunedObjects& culled = scope.Context.Culled;
    culled.Truncate(0);
    scene.Pruning.Cull(scope.Context.Pruning, culled, planes, planeCount, true, false, PruningTypes(filter.type));
    return CollectShapes(scene, culled, filter.mask, out, [](const ShapeSim&) { return true; });
}

// 829f2a10
bool CheckOverlapSphere(Scene& scene, const NxSphere& sphere, const QueryFilter& filter) { return CheckOverlap(scene, SphereVolume{sphere}, filter); }
// 829f2c60
bool CheckOverlapBounds(Scene& scene, const NxBounds3& bounds, const QueryFilter& filter) { return CheckOverlap(scene, BoundsVolume{bounds}, filter); }
// 829f2eb0
bool CheckOverlapBox(Scene& scene, const NxBox& box, const QueryFilter& filter) { return CheckOverlap(scene, BoxVolume{box}, filter); }
// 829f31c8
bool CheckOverlapCapsule(Scene& scene, const NxCapsule& capsule, const QueryFilter& filter) { return CheckOverlap(scene, CapsuleVolume{capsule}, filter); }
