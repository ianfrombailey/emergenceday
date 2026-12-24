// boxes and capsules that move through a scene, and the cache that remembers the shapes on their way.
#include "SceneQueries.h"

#include "SceneQueryScope.h"
#include "ShapeQueries.h"
#include "ShapeSim.h"
#include "ShapeSweeps.h"

#include <algorithm>
#include <cstring>
#include <vector>

namespace
{
constexpr u32 DEFAULT_CAPACITY = 64;
// 82bd2ddc
constexpr NxReal CACHE_MARGIN = 0.0f;

enum SweepOption : u32
{
    SWEEP_NEAREST_FIRST = 0x20,                         // the motion gets shorter with each hit
    SWEEP_TEST_BOUNDS = 0x40,                           // the box of a shape is tested before the shape
};

NxReal LengthOf(const NxVec3& vector) { return std::sqrt(vector.Dot(vector)); }

struct Sweep
{
    Scene& OwnerScene;
    SweptVolume Volume;
    NxBox Box;                                          // around the volume
    NxVec3 Motion;
    u32 Flags;
    const NxGroupsMask* Mask;
    const NxActor* IgnoredActor;

    NxBox GetSweptBox(const NxVec3& motion) const
    {
        const NxReal length = LengthOf(motion);
        return NxSweptBox(Box, motion * (1.0f / length), length);
    }

    bool IsWanted(const ShapeSim& shape) const
    {
        return !(shape.ActorFlags & ACTOR_DISABLE_COLLISION) && shape.ApiActor != IgnoredActor
            && (!Mask || OwnerScene.PassesMask(*Mask, shape.GroupsMask)) && !shape.IsTrigger()
            && Flags & (shape.OwnerBody ? NX_SF_DYNAMICS : NX_SF_STATICS);
    }

    bool MeetsBounds(ShapeSim& shape, const NxBox& swept) const
    {
        if (!(Flags & SWEEP_TEST_BOUNDS))
            return true;
        NxBounds3 bounds;
        shape.GetShape()->GetWorldBounds(bounds);
        const NxBox box = BoundsToBox(bounds);
        return NxBoxBoxOverlap(swept.extents, swept.center, swept.rot, box.extents, box.center, box.rot, true);
    }
};

NxSweepQueryHit NoTriangle()
{
    NxSweepQueryHit hit;
    hit.internalFaceID = 0xffffffff;
    hit.faceID = 0xffffffff;
    return hit;
}

// 829f34e8: by the position along the motion. equal negative places are turned around, like in every radix sort of the console.
void SortAlong(std::vector<ShapeSim*>& shapes, const NxVec3& motion)
{
    struct Entry
    {
        NxReal key;
        ShapeSim* shape;
    };
    std::vector<Entry> entries;
    entries.reserve(shapes.size());
    for (ShapeSim* shape : shapes)
        entries.push_back({shape->GetWorldPose().t.Dot(motion), shape});
    const auto byKey = [](const Entry& a, const Entry& b) { return a.key < b.key; };
    if (std::is_sorted(entries.begin(), entries.end(), byKey))
        return;
    std::stable_sort(entries.begin(), entries.end(), byKey);
    for (auto first = entries.begin(); first != entries.end() && std::signbit(first->key);)
    {
        const auto last = std::find_if(first, entries.end(), [&](const Entry& entry) { return std::memcmp(&entry.key, &first->key, sizeof(NxReal)) != 0; });
        std::reverse(first, last);
        first = last;
    }
    std::transform(entries.begin(), entries.end(), shapes.begin(), [](const Entry& entry) { return entry.shape; });
}

// the hits go through the array in blocks. without a report only the first block of shapes is looked at.
u32 SweepAll(const Sweep& sweep, const PrunedObjects& objects, const SweepCollector& out)
{
    const NxBox swept = sweep.Flags & SWEEP_TEST_BOUNDS ? sweep.GetSweptBox(sweep.Motion) : NxBox{};
    const u32 capacity = out.count ? out.count : DEFAULT_CAPACITY;
    std::vector<NxSweepQueryHit> own(out.hits ? 0 : capacity);
    NxSweepQueryHit* const hits = out.hits ? out.hits : own.data();
    for (u32 next = 0; next < objects.Size();)
    {
        const u32 end = next + std::min(objects.Size() - next, capacity);
        u32 count = 0;
        for (; next < end; ++next)
        {
            ShapeSim& shape = *objects[next]->Owner;
            if (!sweep.IsWanted(shape) || !sweep.MeetsBounds(shape, swept))
                continue;
            NxSweepQueryHit& hit = hits[count];
            hit.internalFaceID = 0xffffffff;
            hit.faceID = 0xffffffff;
            if (!SweepAgainstShape(shape, sweep.Volume, sweep.Motion, hit))
                continue;
            hit.hitShape = shape.ApiShape;
            hit.sweepShape = out.sweepShape;
            hit.userData = out.userData;
            ++count;
        }
        if (!out.report || !out.report->onEvent(count, hits))
            return count;
    }
    return 0;
}

u32 SweepClosest(const Sweep& sweep, const PrunedObjects& objects, const SweepCollector& out)
{
    const bool shortens = sweep.Flags & SWEEP_NEAREST_FIRST;
    std::vector<ShapeSim*> shapes;
    shapes.reserve(objects.Size());
    for (u32 i = 0; i < objects.Size(); ++i)
        shapes.push_back(objects[i]->Owner);
    if (shortens)
        SortAlong(shapes, sweep.Motion);

    NxVec3 motion = sweep.Motion;
    NxBox swept = sweep.Flags & SWEEP_TEST_BOUNDS ? sweep.GetSweptBox(motion) : NxBox{};
    NxSweepQueryHit closest;
    closest.t = NX_MAX_REAL;
    for (ShapeSim* shape : shapes)
    {
        if (!sweep.IsWanted(*shape) || !sweep.MeetsBounds(*shape, swept))
            continue;
        NxSweepQueryHit hit = NoTriangle();
        if (!SweepAgainstShape(*shape, sweep.Volume, motion, hit))
            continue;
        if (shortens)
        {
            // t is a length here, the motion is not the same for every shape.
            hit.t *= LengthOf(motion);
            if (sweep.Flags & SWEEP_TEST_BOUNDS)
                swept = sweep.GetSweptBox(motion);
        }
        if (!(hit.t < closest.t))
            continue;
        closest = hit;
        closest.hitShape = shape->ApiShape;
        const NxReal length = LengthOf(motion);
        if (shortens && length != 0.0f)
            motion = motion * (closest.t / length);
    }
    if (closest.t == NX_MAX_REAL)
        return 0;

    if (shortens)
        closest.t /= LengthOf(sweep.Motion);
    closest.sweepShape = out.sweepShape;
    closest.userData = out.userData;
    if (out.report)
        out.report->onEvent(1, &closest);
    else if (out.hits)
        *out.hits = closest;
    return 1;
}

// 829f3820
u32 RunSweep(const Sweep& sweep, const QueryFilter& filter, const SweepCollector& out, const SweepCache* cache)
{
    const SceneQueryScope scope(sweep.OwnerScene);
    const PrunedObjects* objects = cache ? &cache->Objects : &scope.Context.Found;
    if (!cache)
    {
        scope.Context.Found.Truncate(0);
        sweep.OwnerScene.Pruning.OverlapBox(scope.Context.Pruning, {&scope.Context.Found, false, filter.groups}, ToOrientedBox(sweep.GetSweptBox(sweep.Motion)),
                                            PruningTypes(sweep.Flags));
    }
    return sweep.Flags & NX_SF_ALL_HITS ? SweepAll(sweep, *objects, out) : SweepClosest(sweep, *objects, out);
}
}

// 829f4120
u32 SweepBox(Scene& scene, const NxBox& box, const NxVec3& motion, u32 flags, const QueryFilter& filter, const SweepCollector& out,
             const SweepCache* cache)
{
    return RunSweep({scene, {&box, nullptr}, box, motion, flags, filter.mask, out.ignoredActor}, filter, out, cache);
}

// 829f4420
u32 SweepCapsule(Scene& scene, const NxCapsule& capsule, const NxVec3& motion, u32 flags, const QueryFilter& filter, const SweepCollector& out,
                 const SweepCache* cache)
{
    NxBox box;
    NxComputeBoxAroundCapsule(capsule, box);
    return RunSweep({scene, {nullptr, &capsule}, box, motion, flags, filter.mask, out.ignoredActor}, filter, out, cache);
}

// 829a6e08
void SweepCache::setVolume(const NxBox& box)
{
    FollowsSweeps = false;
    Fill(box, box, true, true);
}

// 829a7810 829a6e40
void SweepCache::Update(const NxBox& box, const NxBox* larger)
{
    const bool moved = !ToOrientedBox(Volume).Contains(ToOrientedBox(box));
    bool statics = moved;
    bool dynamics = moved;
    const PruningEngine& pruning = OwnerScene.Pruning;
    // changed static shapes are at the front of the array, the others have to be found again too.
    if (const Pruner* pruner = pruning.Pruners[PRUNING_STATIC]; pruner && pruner->ChangeCount != StaticStamp)
    {
        StaticStamp = pruner->ChangeCount;
        statics = dynamics = true;
    }
    if (const Pruner* pruner = pruning.Pruners[OwnerScene.DynamicPruningType]; pruner && pruner->ChangeCount != DynamicStamp)
    {
        DynamicStamp = pruner->ChangeCount;
        dynamics = true;
    }
    if (!statics && !dynamics)
        return;
    NxBox volume = larger ? *larger : box;
    if (!larger)
        volume.extents += {CACHE_MARGIN, CACHE_MARGIN, CACHE_MARGIN};
    Fill(volume, box, statics, dynamics);
}

// 829a7020: the shapes that do not touch the box are left out, also when they touch the larger one.
void SweepCache::Fill(const NxBox& larger, const NxBox& box, bool statics, bool dynamics)
{
    const SceneQueryScope scope(OwnerScene);
    PruningEngine& pruning = OwnerScene.Pruning;
    if (statics)
        Objects.Truncate(0);
    else if (dynamics)
        Objects.Truncate(StaticCount);
    if (statics)
        pruning.OverlapBox(scope.Context.Pruning, {&Objects}, ToOrientedBox(larger), STATIC_PRUNING_TYPES);
    const u32 staticEnd = Objects.Size();
    if (dynamics)
        pruning.OverlapBox(scope.Context.Pruning, {&Objects}, ToOrientedBox(box), DYNAMIC_PRUNING_TYPES);

    u32 kept = 0;
    u32 keptStatics = 0;
    for (u32 i = 0; i < Objects.Size(); ++i)
    {
        ShapePrunable* prunable = Objects[i];
        if (prunable->Owner->IsTrigger() || !prunable->Owner->GetShape()->CheckOverlapOBB(box))
            continue;
        keptStatics += i < staticEnd;
        Objects[kept++] = prunable;
    }
    Objects.Truncate(kept);
    Volume = larger;
    StaticCount = keptStatics;
}

// 829f3418
NxSweepCache* CreateSweepCache(Scene& scene) { return new SweepCache(scene); }

// 829f34b8
void ReleaseSweepCache(Scene&, NxSweepCache* cache) { delete cache; }
