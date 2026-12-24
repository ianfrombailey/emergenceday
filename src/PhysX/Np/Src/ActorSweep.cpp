// moves all shapes of an actor along a line and reports what they would hit.
#include <cmath>

#include "Actor.h"
#include "NpSceneImpl.h"
#include "NpShapes.h"
#include "Scene.h"
#include "SceneQueries.h"
#include "ShapeQueries.h"

namespace
{
constexpr u32 COLLISION_OFF = 0x4000;   // of the shape flags

// a sphere, a box or a capsule. the other shapes are not swept.
u32 SweepShape(Scene& scene, const NxShape& shape, const NxVec3& motion, u32 flags, const SweepCollector& out, const SweepCache* cache)
{
    const NxGroupsMask mask = shape.getGroupsMask();
    const QueryFilter filter = {NX_ALL_SHAPES, scene.GetGroupMask(shape.getGroup()), &mask};
    switch (shape.getType())
    {
    case NX_SHAPE_SPHERE:
    {
        NxSphere sphere;
        static_cast<const NpSphereShape&>(shape).getWorldSphere(sphere);
        NxCapsule capsule;
        capsule.p0 = capsule.p1 = sphere.center;
        capsule.radius = sphere.radius;
        return SweepCapsule(scene, capsule, motion, flags, filter, out, cache);
    }
    case NX_SHAPE_BOX:
    {
        NxBox box;
        static_cast<const NpBoxShape&>(shape).getWorldOBB(box);
        return SweepBox(scene, box, motion, flags, filter, out, cache);
    }
    case NX_SHAPE_CAPSULE:
    {
        NxCapsule capsule;
        static_cast<const NpCapsuleShape&>(shape).getWorldCapsule(capsule);
        return SweepCapsule(scene, capsule, motion, flags, filter, out, cache);
    }
    default:
        return 0;
    }
}
} // namespace

// 8296dff0
u32 SweepActor(Scene& scene, const Actor& actor, const NxVec3& motion, u32 flags, void* userData, u32 count, NxSweepQueryHit* hits,
               NxUserEntityReport<NxSweepQueryHit>* callback, SweepCache* cache)
{
    if (actor.RootShape->GetFlags() & COLLISION_OFF)
        return 0;
    if (cache)
    {
        NxBounds3 bounds;
        actor.RootShape->GetWorldBounds(bounds);
        const NxReal distance = std::sqrt(motion.x * motion.x + motion.y * motion.y + motion.z * motion.z);
        const NxBox swept = NxSweptBox(BoundsToBox(bounds), motion * (1.0f / distance), distance);
        if (cache->FollowsSweeps)
            cache->Update(swept, nullptr);
    }
    const u32 shapeCount = actor.GetShapeCount();
    NxShape* const* const shapes = actor.GetNxShapes();

    if (flags & NX_SF_ALL_HITS)
    {
        u32 found = 0;
        for (u32 i = 0; i < shapeCount; ++i)
        {
            const NxShape& shape = *shapes[i];
            if (shape.getFlag(NX_TRIGGER_ENABLE) || shape.getFlag(NxShapeFlag(COLLISION_OFF)))
                continue;
            const u32 hitCount = SweepShape(scene, shape, motion, flags, {userData, count - found, hits + found, callback, actor.Api}, cache);
            // with a report the console does not count, the result is 0.
            if (callback)
                continue;
            found += hitCount;
            if (found >= count)
                break;
        }
        return found;
    }

    // the nearest hit of all shapes
    NxSweepQueryHit nearest;
    nearest.t = NX_MAX_REAL;
    bool hasHit = false;
    for (u32 i = 0; i < shapeCount; ++i)
    {
        NxShape* const shape = shapes[i];
        if (shape->getFlag(NX_TRIGGER_ENABLE))
            continue;
        NxSweepQueryHit hit;
        if (!SweepShape(scene, *shape, motion, flags, {userData, 1, &hit, nullptr, actor.Api}, cache) || !(hit.t < nearest.t))
            continue;
        nearest = hit;
        nearest.sweepShape = shape;
        nearest.userData = userData;
        hasHit = true;
    }
    if (!hasHit)
        return 0;
    if (callback)
        callback->onEvent(1, &nearest);
    else if (hits)
        *hits = nearest;
    return 1;
}
