// the part all api shapes share: the owning actor, the density the user asked for, poses and the debugger mirror.
#pragma once

#include "NpActor.h"
#include "NpCCDSkeleton.h"
#include "NpSceneLock.h"
#include "NxDebugRenderable.h"
#include "NxInertia.h"
#include "Shape.h"

class NpShape
{
public:
    NpShape();
    virtual ~NpShape();
    NpShape(const NpShape&) = delete;
    NpShape& operator=(const NpShape&) = delete;

    // adds the shape at unit density. planes have no volume and add nothing.
    virtual bool AddInertia(NxInertiaTensor& inertia) const { return false; }   // 04
    virtual void Visualize(NxDebugRenderable& renderable) const;                // 08

    void SetActor(NxActor* actor);
    NxActor* GetActor() const { return Actor; }
    void SetName(const char* name);
    void SetFlag(NxShapeFlag flag, bool value, void* apiObject);
    void SetGroup(u16 group);
    void SetCCDSkeleton(NpCCDSkeleton* skeleton);
    NpCCDSkeleton* GetCCDSkeleton() const;
    void SaveBase(NxShapeDesc& desc, void* userData) const;
    void LoadBase(const NxShapeDesc& desc, void*& userData);

    NxMat34 GetLocalPose() const;
    NxVec3 GetLocalPosition() const;
    NxMat33 GetLocalOrientation() const;
    NxMat34 GetGlobalPose() const;
    NxVec3 GetGlobalPosition() const;
    NxMat33 GetGlobalOrientation() const;
    void SetLocalPose(const NxMat34& pose);
    void SetLocalPosition(const NxVec3& position);
    void SetLocalOrientation(const NxMat33& orientation);
    void SetGlobalPose(const NxMat34& pose);
    void SetGlobalPosition(const NxVec3& position);
    void SetGlobalOrientation(const NxMat33& orientation);

    template<class T>
    void Write(const char* name, const T& value, bool create = false, u32 mask = NX_DBG_EVENTMASK_OBJECTS)
    {
        GNxRemoteDebugger->writeParameter(value, this, create, name, mask);
    }

    NpSceneLock* Lock = nullptr;    // 04
    NpSceneLock* SecondLock = nullptr;  // 08
    Shape* Core = nullptr;          // 0c
    NxActor* Actor = nullptr;       // 10
    NxReal Density = 0.0f;          // 14
    NxReal Mass = 0.0f;             // 18

    // the debugger knows the bounds and the trigger state by addresses inside the shape.
    void* BoundsHandle() { return reinterpret_cast<u8*>(this) + 2; }
    void* TriggerHandle() { return reinterpret_cast<u8*>(this) + 1; }

protected:
    void MirrorFrame();

private:
    bool OwnerMoves() const { return Actor->GetBody() != nullptr; }
    // the simulation shape's own pose: relative to the body, or to the world without one.
    NxMat34 CorePose() const;
    NxMat33 CoreRotation() const;
};
