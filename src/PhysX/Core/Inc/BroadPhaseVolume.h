// boxes that report the shapes that enter and leave them.
#pragma once

#include "InteractionScene.h"
#include "PxdBroadPhase.h"

class ContactCore;
class Scene;
class Shape;
class ShapeSim;

// what the api keeps of a volume, at 54 of the actor.
class BroadPhaseVolumeHandle
{
};

class BroadPhaseVolumeEvents
{
public:
    virtual void OnEnter(BroadPhaseVolumeHandle* volume, Shape* shape) = 0;     // 00
    virtual void OnLeave(BroadPhaseVolumeHandle* volume, Shape* shape) = 0;     // 04

protected:
    ~BroadPhaseVolumeEvents() = default;
};

class BroadPhaseVolume final : public PxActor, public BroadPhaseVolumeHandle
{
public:
    BroadPhaseVolume(Scene* scene, const NxBounds3& bounds);

    void Destroy() override;
    bool IsReadyForSleeping() override { return true; }
};

class VolumeInteraction final : public Interaction
{
public:
    VolumeInteraction(BroadPhaseVolume* volume, PxActor* other, BroadPhaseVolumeEvents* events);
    ~VolumeInteraction() override;

    bool IsActive() const override { return false; }

private:
    BroadPhaseVolumeEvents* Events;                             // 1c
};

// the actor of a shape that has no body of its own.
// 829dc160 makes one for a cloth and an actor that it can touch.
class ClothInteraction;
void CreateClothInteraction(PxActor* cloth, PxActor* other);
ShapeSim* GetAttachedShape(const PxActor* cloth);               // 5c

class ShapeActor : public PxActor
{
public:
    using PxActor::PxActor;

    bool IsReadyForSleeping() override { return true; }

    ShapeSim* OwnShape = nullptr;                               // 58
};

// the overlaps of the last step and the shapes whose boxes have moved.
class BroadPhase
{
public:
    BroadPhaseVolumeHandle* CreateVolume(Scene* scene, const NxBounds3& bounds);
    void ReleaseVolume(BroadPhaseVolumeHandle* volume);
    // the old overlaps are lost. a buffer four times too large is only given back when asked for.
    void ReserveOverlaps(u32 count, bool shrink);
    // puts the actor of the shape into the low level broad phase, again when it is in it already.
    void CreateEntity(ShapeSim* shape);
    void UpdateMovedShapes();
    // pairs for the new overlaps, after the contacts of the lost ones have gone.
    void AddOverlaps(Scene* scene);
    void RemoveOverlaps(CoreArray<u32>& contactEvents);
    // deletes the entity and every interaction of the shape's actor.
    void RemoveShape(ShapeSim* shape);

    ContactCore* Contacts = nullptr;                            // 00
    CoreArray<ShapeSim*> MovedShapes;                           // 08
    BroadPhaseVolumeEvents* Events = nullptr;                   // 18
    PxdOverlap* Overlaps = nullptr;                             // 1c
    u32 OverlapCapacity = 0;                                    // 20
    u32 LostOverlapCount = 0;                                   // 24

private:
    void UpdateEntity(ShapeSim* shape, bool continuous);
};
