#include "CompoundShapeSim.h"

#include "Body.h"
#include "ContactCore.h"
#include "NxBoxUtil.h"
#include "RaycastHit.h"
#include "Scene.h"

#include <cmath>

namespace
{
struct ShapeCouple
{
    ShapeSim* Shapes[2];
};

// 82911fb8: the smallest sphere around two.
NxSphere MergeSpheres(const NxSphere& a, const NxSphere& b)
{
    const NxVec3 offset = b.center - a.center;
    const NxReal growth = b.radius - a.radius;
    const NxReal squared = offset.Dot(offset);
    if (!(growth * growth < squared))
        return growth >= 0.0f ? b : a;
    const NxReal distance = std::sqrt(squared);
    NxSphere result = a;
    if (distance > 1.19e-07f)
        result.center = a.center + offset * ((growth + distance) / (distance * 2.0f));
    result.radius = (a.radius + distance + b.radius) * 0.5f;
    return result;
}

// deletes the contact pairs of the actor and keeps their shapes, so that they can be made again with new parts.
void TakePairs(PxActor& actor, Scene& scene, CoreArray<ShapeCouple>& couples)
{
    for (u32 i = actor.Interactions.Size(); i-- > 0;)
    {
        Interaction* interaction = actor.Interactions[i];
        if (interaction->Type != INTERACTION_CONTACT && interaction->Type != INTERACTION_TRIGGER)
            continue;
        auto* pair = static_cast<ContactPair*>(interaction);
        couples.PushBack({{pair->Shapes[0], pair->Shapes[1]}});
        scene.Contacts->DeletePair(pair);
        scene.ForgetPair(pair);
    }
}

void MakePairs(Scene& scene, const CoreArray<ShapeCouple>& couples)
{
    for (u32 i = 0; i < couples.Size(); ++i)
        scene.Contacts->CreatePair(couples[i].Shapes[0], couples[i].Shapes[1]);
}
}

// 829c75c0
CompoundShapeSim::CompoundShapeSim(const ShapeCoreDesc& desc, u32 capacity, Scene* scene, u32 broadPhaseGroup)
    : ShapeOf<CompoundShape>(desc, scene, broadPhaseGroup)
{
    Type = NX_SHAPE_COMPOUND;
    Children.Reserve(capacity);
    Shapes.Reserve(capacity);
    Group = 0xffff;
}

// 829c7898
void CompoundShapeSim::AddChild(ShapeSim* shape)
{
    CoreArray<ShapeCouple> couples;
    TakePairs(*GetActor(), *OwnerScene, couples);
    Children.PushBack(shape);
    Shapes.PushBack(shape->GetShape());
    shape->State |= SHAPE_IN_COMPOUND;
    OnBodyMoved();
    MakePairs(*OwnerScene, couples);
}

// 829c7bc0
void CompoundShapeSim::AddShape(Shape* added)
{
    auto* shape = dynamic_cast<ShapeSim*>(added);
    CoreArray<ShapeCouple> couples;
    TakePairs(*shape->GetActor(), *OwnerScene, couples);
    // the compound stands for the shape in its old pairs.
    for (u32 i = 0; i < couples.Size(); ++i)
        for (ShapeSim*& side : couples[i].Shapes)
            if (side == shape)
                side = this;
    shape->Compound = this;
    OwnerScene->RemoveShape(shape);
    AddChild(shape);
    OwnerScene->AddShape(shape, OwnerBody != nullptr);
    MakePairs(*OwnerScene, couples);
}

// 829c7398
bool CompoundShapeSim::RemoveChild(ShapeSim* shape)
{
    shape->RemoveContactParts();
    u32 index = 0;
    while (index < Children.Size() && Children[index] != shape)
        ++index;
    if (index == Children.Size())
        return false;
    OwnerScene->RemoveCompoundChild(shape);
    Children.ReplaceWithLast(index);
    Shapes.ReplaceWithLast(index);
    shape->State &= ~SHAPE_IN_COMPOUND;
    UpdateBodyBounds();
    OnBodyMoved();
    return true;
}

// 829c6c30
bool CompoundShapeSim::HasSkeletonInside() const
{
    for (u32 i = 0; i < Children.Size(); ++i)
        if (Children[i]->Skeleton)
            return true;
    return false;
}

// 829c6b60
void CompoundShapeSim::SetActorFlags(u32 flags)
{
    for (ShapeSim* child : Children)
        child->SetActorFlags(flags);
    ShapeSim::SetActorFlags(flags);
}

// 829c6bc8
void CompoundShapeSim::SetActorGroup(u16 group)
{
    for (ShapeSim* child : Children)
        child->SetActorGroup(group);
    ShapeSim::SetActorGroup(group);
}

// 829c6cb0
void CompoundShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const auto smaller = [](NxReal a, NxReal b) { return a - b >= 0.0f ? b : a; };
    const auto larger = [](NxReal a, NxReal b) { return a - b >= 0.0f ? a : b; };
    bounds.min = {NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL};
    bounds.max = {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL};
    for (ShapeSim* child : Children)
    {
        const NxBounds3& part = child->GetBounds();
        bounds.min = {smaller(bounds.min.x, part.min.x), smaller(bounds.min.y, part.min.y), smaller(bounds.min.z, part.min.z)};
        bounds.max = {larger(bounds.max.x, part.max.x), larger(bounds.max.y, part.max.y), larger(bounds.max.z, part.max.z)};
    }
}

// 829be960
void CompoundShapeSim::GetWorldBounds(NxBounds3&) const { NOT_DECOMPILED(0x829be960); }

// 829c6e08
void CompoundShapeSim::GetWorldSphere(NxSphere& sphere) const
{
    sphere = {{0.0f, 0.0f, 0.0f}, 1.0f};
    for (u32 i = 0; i < Shapes.Size(); ++i)
    {
        NxSphere part;
        Shapes[i]->GetWorldSphere(part);
        sphere = i ? MergeSpheres(sphere, part) : part;
    }
}

// 829c6ee0
NxSphere CompoundShapeSim::GetLocalSphere() const
{
    NxSphere sphere;
    for (u32 i = 0; i < Children.Size(); ++i)
    {
        NxSphere part = Children[i]->GetLocalSphere();
        part.center = Children[i]->Local.Transform(part.center);
        sphere = i ? MergeSpheres(sphere, part) : part;
    }
    return sphere;
}

// 829c7230: the nearest of the hits.
bool CompoundShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const
{
    NxReal nearest = NX_MAX_REAL;
    bool found = false;
    for (u32 i = 0; i < Shapes.Size(); ++i)
    {
        NxRaycastHit candidate;
        if (!Shapes[i]->Raycast(ray, maxDistance, hintFlags, candidate, firstHit))
            continue;
        const NxVec3 offset = candidate.worldImpact - ray.orig;
        const NxReal squared = offset.Dot(offset);
        if (squared >= nearest)
            continue;
        hit = candidate;
        nearest = squared;
        found = true;
    }
    return found;
}

// 829c7058
bool CompoundShapeSim::IsInLowLevel() const
{
    for (u32 i = 0; i < Children.Size(); ++i)
        if (!Children[i]->IsInLowLevel())
            return false;
    return true;
}

// 829c70e8
void CompoundShapeSim::OnMassFrameChanged()
{
    for (ShapeSim* child : Children)
        child->OnMassFrameChanged();
}

// 829c7160
void CompoundShapeSim::OnBodyMoved()
{
    for (ShapeSim* child : Children)
        child->OnBodyMoved();
    ShapeSim::OnBodyMoved();
}

// 829c71c8
void CompoundShapeSim::VisualizeCCDSkeleton(NxDebugRenderable& renderable)
{
    for (ShapeSim* child : Children)
        child->VisualizeCCDSkeleton(renderable);
}
