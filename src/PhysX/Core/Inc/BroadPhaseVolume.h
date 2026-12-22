// boxes that report the shapes that enter and leave them.
#pragma once

#include "InteractionScene.h"
#include "PxdBroadPhase.h"

class Scene;
class Shape;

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
class ShapeActor : public PxActor
{
public:
    using PxActor::PxActor;

    Shape* OwnShape = nullptr;                                  // 58
};

// the overlaps of the last step. the lock at 8 is not here yet.
class BroadPhase
{
public:
    BroadPhaseVolumeHandle* CreateVolume(Scene* scene, const NxBounds3& bounds);
    void ReleaseVolume(BroadPhaseVolumeHandle* volume);
    // the old overlaps are lost. a buffer four times too large is only given back when asked for.
    void ReserveOverlaps(u32 count, bool shrink);

    BroadPhaseVolumeEvents* Events = nullptr;                   // 18
    PxdOverlap* Overlaps = nullptr;                             // 1c
    u32 OverlapCapacity = 0;                                    // 20
    u32 LostOverlapCount = 0;                                   // 24
};
