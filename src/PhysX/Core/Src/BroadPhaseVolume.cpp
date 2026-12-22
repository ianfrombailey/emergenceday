#include "BroadPhaseVolume.h"
#include "BodyShape.h"
#include "Body.h"
#include "Scene.h"
#include "ShapeSim.h"

// 829b9840
BroadPhaseVolume::BroadPhaseVolume(Scene* scene, const NxBounds3& bounds) : PxActor(&scene->Framework, false, PX_ACTOR_VOLUME)
{
    PxdBroadPhaseEntityDesc desc;
    desc.type = 1;
    desc.group = scene->VolumeGroup;
    desc.owner = static_cast<PxActor*>(this);
    BroadPhaseEntity = PxdBroadPhaseEntityCreate(scene->LowLevelScene, desc);
    if (!BroadPhaseEntity)
    {
        NxReportError(NXE_INTERNAL_ERROR, "\\SDKs\\Core\\Common\\src\\BroadPhase.cpp", 0x40, nullptr, "Unable to create broadphase entity.");
        return;
    }
    PxdBroadPhaseEntitySetVec3(BroadPhaseEntity, PXD_ENTITY_CENTER, (bounds.min + bounds.max) * 0.5f);
    PxdBroadPhaseEntitySetVec3(BroadPhaseEntity, PXD_ENTITY_EXTENTS, (bounds.max - bounds.min) * 0.5f);
}

// 829ba5b8
void BroadPhaseVolume::Destroy()
{
    if (BroadPhaseEntity)
        PxdBroadPhaseEntityRelease(BroadPhaseEntity);
    BroadPhaseEntity = 0;
    PxActor::Destroy();
}

// 829b99e0
VolumeInteraction::VolumeInteraction(BroadPhaseVolume* volume, PxActor* other, BroadPhaseVolumeEvents* events)
    : Interaction(volume, other, INTERACTION_VOLUME), Events(events)
{
    Register();
    Shape* shape = nullptr;
    if (other->Type == PX_ACTOR_BODY)
        shape = static_cast<Body*>(other)->RootShape ? static_cast<Body*>(other)->RootShape->GetShape() : nullptr;
    else if (other->Type == PX_ACTOR_SHAPE)
        shape = static_cast<ShapeActor*>(other)->OwnShape ? static_cast<ShapeActor*>(other)->OwnShape->GetShape() : nullptr;
    if (shape)
        Events->OnEnter(volume, shape);
}

// 829b9ac0: only bodies are reported when they leave.
VolumeInteraction::~VolumeInteraction()
{
    Unregister();
    if (Actors[1]->Type != PX_ACTOR_BODY)
        return;
    if (BodyShape* root = static_cast<Body*>(Actors[1])->RootShape)
        Events->OnLeave(static_cast<BroadPhaseVolume*>(Actors[0]), root->GetShape());
}

// 829b9c90
BroadPhaseVolumeHandle* BroadPhase::CreateVolume(Scene* scene, const NxBounds3& bounds) { return new BroadPhaseVolume(scene, bounds); }

// 829b9d30
void BroadPhase::ReleaseVolume(BroadPhaseVolumeHandle* volume)
{
    if (volume)
        static_cast<BroadPhaseVolume*>(volume)->Destroy();
}

// 829b9d58
void BroadPhase::ReserveOverlaps(u32 count, bool shrink)
{
    if (count <= OverlapCapacity && (!shrink || count >= OverlapCapacity >> 2))
        return;
    const u32 capacity = count * 2 < 100 ? 100 : count * 2;
    if (capacity == OverlapCapacity)
        return;
    if (Overlaps)
        GNxAllocator->free(Overlaps);
    Overlaps = static_cast<PxdOverlap*>(GNxAllocator->malloc(capacity * sizeof(PxdOverlap), 0));
    OverlapCapacity = capacity;
}
