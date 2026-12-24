// the entities of the actors in the low level broad phase.
#include "Body.h"
#include "ContactCore.h"
#include "MeshShapeSim.h"
#include "Scene.h"
#include "ShapeSim.h"

#include <utility>

namespace
{
constexpr int CONTINUOUS_CD = 8;

void SetCenterAndExtents(const NxBounds3& bounds, NxVec3& center, NxVec3& extents)
{
    center = (bounds.max + bounds.min) * 0.5f;
    extents = (bounds.max - bounds.min) * 0.5f;
}

u32 GetEntityGroup(const ShapeSim& shape)
{
    if (!shape.OwnerBody)
    {
        bool hasTrigger = shape.IsTrigger();
        if (shape.Type == NX_SHAPE_COMPOUND)
            for (u32 i = 0; i < shape.GetChildCount(); ++i)
                hasTrigger |= shape.GetChild(i)->IsTrigger();
        if (!hasTrigger)
            return shape.OwnerScene->StaticGroup;
    }
    return shape.Compound ? shape.Compound->BroadPhaseGroup : shape.BroadPhaseGroup;
}

PxActor* GetActorOf(const ShapeSim& shape) { return shape.OwnerBody ? static_cast<PxActor*>(shape.OwnerBody) : shape.StaticActor; }

// the shape that an actor of the broad phase stands for, null when it is no body and no shape.
ShapeSim* GetShapeOf(PxActor* actor)
{
    if (actor->Type == PX_ACTOR_BODY)
        return static_cast<ShapeSim*>(static_cast<Body*>(actor)->RootShape);
    return actor->Type == PX_ACTOR_SHAPE ? static_cast<ShapeActor*>(actor)->OwnShape : nullptr;
}

Interaction* FindInteraction(PxActor* a, PxActor* b, bool (*accepts)(int type))
{
    if (a->Interactions.Size() > b->Interactions.Size())
        std::swap(a, b);
    for (Interaction* interaction : a->Interactions)
    {
        const PxActor* const* actors = interaction->Actors;
        if (((actors[0] == a && actors[1] == b) || (actors[0] == b && actors[1] == a)) && accepts(interaction->Type))
            return interaction;
    }
    return nullptr;
}
}

// 829ba2d0
void BroadPhase::CreateEntity(ShapeSim* shape)
{
    shape->OwnerBroadPhase = this;
    PxActor* actor = shape->OwnerBody ? static_cast<PxActor*>(shape->OwnerBody) : shape->StaticActor;
    if (actor->BroadPhaseEntity)
        PxdBroadPhaseEntityRelease(actor->BroadPhaseEntity);
    PxdBroadPhaseEntityDesc desc;
    desc.group = GetEntityGroup(*shape);
    desc.owner = actor;
    const bool asBox = (shape->OwnerScene->BroadPhaseFlags & BROAD_PHASE_BOXES_ONLY) || shape->Type == NX_SHAPE_COMPOUND ||
                       shape->Type == NX_SHAPE_WHEEL || (shape->OwnerBody && (shape->OwnerBody->State & BODY_HAS_CCD_SHAPES));
    PxdHandle entity = 0;
    if (asBox)
    {
        desc.type = PXD_ENTITY_BOX;
        SetCenterAndExtents(shape->GetBounds(), desc.center, desc.extents);
        MovedShapes.PushBack(shape);
        entity = PxdBroadPhaseEntityCreate(shape->OwnerScene->LowLevelScene, desc);
    }
    else if (shape->CollisionShape)
    {
        desc.type = PXD_ENTITY_SHAPE;
        desc.shape = shape->CollisionShape;
        entity = PxdBroadPhaseEntityCreate(shape->OwnerScene->LowLevelScene, desc);
    }
    actor->BroadPhaseEntity = entity;
    if (!entity)
        NxReportError(NXE_INTERNAL_ERROR, "\\SDKs\\Core\\Common\\src\\BroadPhase.cpp", 0x166, nullptr, "Unable to create broadphase entity.");
}

// 829ba7c0
void BroadPhase::UpdateEntity(ShapeSim* shape, bool continuous)
{
    shape->State &= ~SHAPE_ENTITY_QUEUED;
    const Body* body = shape->OwnerBody;
    NxBounds3 swept;
    // the console tests the flags here and not the state with BODY_HAS_CCD_SHAPES, the bit is the same. kept.
    const bool isSwept = continuous && body && (body->Flags & BODY_VISUALIZATION) && body->GetSweptBounds(swept);
    NxBounds3 bounds = shape->GetBounds();
    if (isSwept)
    {
        const auto smaller = [](NxReal a, NxReal b) { return a - b >= 0.0f ? b : a; };
        const auto larger = [](NxReal a, NxReal b) { return a - b >= 0.0f ? a : b; };
        bounds.min = {smaller(swept.min.x, bounds.min.x), smaller(swept.min.y, bounds.min.y), smaller(swept.min.z, bounds.min.z)};
        bounds.max = {larger(swept.max.x, bounds.max.x), larger(swept.max.y, bounds.max.y), larger(swept.max.z, bounds.max.z)};
    }
    const PxdHandle entity = body ? body->BroadPhaseEntity : shape->StaticActor->BroadPhaseEntity;
    if (!entity)
        return;
    NxVec3 center, extents;
    SetCenterAndExtents(bounds, center, extents);
    PxdBroadPhaseEntitySetVec3(entity, PXD_ENTITY_CENTER, center);
    PxdBroadPhaseEntitySetVec3(entity, PXD_ENTITY_EXTENTS, extents);
}

// 829baac0
void BroadPhase::UpdateMovedShapes()
{
    const bool continuous = GNxSdkParameters[CONTINUOUS_CD] != 0.0f;
    for (ShapeSim* shape : MovedShapes)
        UpdateEntity(shape, continuous);
    MovedShapes.Truncate(0);
}

// 829b9e08
void BroadPhase::AddOverlaps(Scene* scene)
{
    const u32 lost = PxdBroadPhaseGetOverlapCount(scene->LowLevelScene, PXD_LOST_OVERLAP_COUNT);
    const u32 added = PxdBroadPhaseGetOverlapCount(scene->LowLevelScene, PXD_NEW_OVERLAP_COUNT);
    ReserveOverlaps(added < lost ? lost : added, true);
    if (added)
    {
        PxdBroadPhaseGetOverlaps(scene->LowLevelScene, PXD_NEW_OVERLAPS, Overlaps);
        // the mesh pages come after all the contacts, their overlaps gather at the front.
        u32 pageCount = 0;
        for (u32 i = 0; i < added; ++i)
        {
            const PxdOverlap overlap = Overlaps[i];
            auto* a = static_cast<PxActor*>(overlap.owner[0]);
            auto* b = static_cast<PxActor*>(overlap.owner[1]);
            const bool isVolumeA = a->Type == PX_ACTOR_VOLUME && b->Type != PX_ACTOR_MESH_PAGE;
            const bool isVolumeB = b->Type == PX_ACTOR_VOLUME && a->Type != PX_ACTOR_MESH_PAGE;
            if (isVolumeA || isVolumeB)
            {
                if (Events)
                    new VolumeInteraction(static_cast<BroadPhaseVolume*>(isVolumeA ? a : b), isVolumeA ? b : a, Events);
                continue;
            }
            if (a->Type == PX_ACTOR_VOLUME || b->Type == PX_ACTOR_VOLUME)
                continue;
            // two pages do not meet.
            const bool withPage = (a->Type == PX_ACTOR_MESH_PAGE) != (b->Type == PX_ACTOR_MESH_PAGE);
            if (Contacts->ContinuousRequested)
            {
                if (a->Type != PX_ACTOR_SHAPE)
                    a->SetActive(true);
                if (b->Type != PX_ACTOR_SHAPE)
                    b->SetActive(true);
            }
            ShapeSim* shapeA = GetShapeOf(a);
            ShapeSim* shapeB = GetShapeOf(b);
            if (shapeA && shapeB && (shapeA->OwnerBody || shapeB->OwnerBody))
                Contacts->CreatePair(shapeA, shapeB);
            if (withPage)
                Overlaps[pageCount++] = overlap;
        }
        for (u32 i = 0; i < pageCount; ++i)
        {
            auto* page = static_cast<PxActor*>(Overlaps[i].owner[0]);
            auto* other = static_cast<PxActor*>(Overlaps[i].owner[1]);
            if (page->Type != PX_ACTOR_MESH_PAGE)
                std::swap(page, other);
            const ShapeSim* shape = GetShapeOf(other);
            const ShapeSim* attached = static_cast<MeshPage*>(page)->OwnerShape;
            if (shape->Type != NX_SHAPE_WHEEL && attached != shape && (attached->OwnerBody || shape->OwnerBody))
                new MeshPageInteraction(static_cast<MeshPage*>(page), other);
        }
    }
    if (lost)
        PxdBroadPhaseGetOverlaps(scene->LowLevelScene, PXD_LOST_OVERLAPS, Overlaps);
    LostOverlapCount = lost;
}

// 829bab58
void BroadPhase::RemoveOverlaps(CoreArray<u32>& contactEvents)
{
    UpdateMovedShapes();
    // a mesh page finds its interactions in its own list, before the contacts go.
    for (u32 i = 0; i < LostOverlapCount; ++i)
    {
        auto* page = static_cast<PxActor*>(Overlaps[i].owner[0]);
        auto* other = static_cast<PxActor*>(Overlaps[i].owner[1]);
        if (page->Type != PX_ACTOR_MESH_PAGE)
            std::swap(page, other);
        if (page->Type != PX_ACTOR_MESH_PAGE)
            continue;
        for (Interaction* interaction : page->Interactions)
            if (interaction->Actors[1] == other)
            {
                delete interaction;
                break;
            }
    }
    for (u32 i = 0; i < LostOverlapCount; ++i)
    {
        Interaction* interaction = FindInteraction(static_cast<PxActor*>(Overlaps[i].owner[0]), static_cast<PxActor*>(Overlaps[i].owner[1]),
                                                   [](int type) { return type == INTERACTION_CONTACT || type == INTERACTION_TRIGGER || type == INTERACTION_VOLUME; });
        if (!interaction)
            continue;
        if (interaction->Type == INTERACTION_VOLUME)
        {
            delete interaction;
            continue;
        }
        auto* pair = static_cast<ContactPair*>(interaction);
        if (pair->Type != INTERACTION_TRIGGER && (pair->Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH)))
        {
            const Scene& scene = *pair->OwnerScene;
            const ShapeSim& a = *pair->Shapes[0];
            const ShapeSim& b = *pair->Shapes[1];
            u32 wanted = scene.GetActorGroupPairFlags(a.ActorGroup, b.ActorGroup);
            if (const PairFlagsEntry* entry = scene.ShapePairFlags.Find(u16(a.BroadPhaseGroup), u16(b.BroadPhaseGroup)))
                wanted |= entry->Flags;
            if (wanted & NX_NOTIFY_ON_END_TOUCH)
                ReportContact(nullptr, contactEvents, *pair, NX_NOTIFY_ON_END_TOUCH, true);
        }
        Contacts->DeletePair(pair);
    }
    Contacts->SortPool();
}

// 829ba630
void BroadPhase::RemoveShape(ShapeSim* shape)
{
    PxActor* actor = GetActorOf(*shape);
    // the mesh pages first, they look at the contacts.
    for (u32 i = actor->Interactions.Size(); i-- > 0;)
        if (actor->Interactions[i]->Type == INTERACTION_MESH_PAGE)
            delete actor->Interactions[i];
    for (u32 i = actor->Interactions.Size(); i-- > 0;)
    {
        Interaction* interaction = actor->Interactions[i];
        if (interaction->Type == INTERACTION_JOINT)
            continue;
        if (interaction->Type != INTERACTION_CONTACT && interaction->Type != INTERACTION_TRIGGER)
        {
            delete interaction;
            continue;
        }
        auto* pair = static_cast<ContactPair*>(interaction);
        Contacts->DeletePair(pair);
        shape->OwnerScene->ForgetPair(pair);
    }
    if (actor->BroadPhaseEntity && (!shape->OwnerBody || !shape->Compound))
    {
        PxdBroadPhaseEntityRelease(actor->BroadPhaseEntity);
        actor->BroadPhaseEntity = 0;
    }
    shape->OwnerBroadPhase = nullptr;
    for (u32 i = MovedShapes.Size(); i-- > 0;)
        if (MovedShapes[i] == shape)
            MovedShapes.ReplaceWithLast(i);
}
