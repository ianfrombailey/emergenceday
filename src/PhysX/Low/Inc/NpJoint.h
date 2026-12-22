// the part all api joints share: actors, limit plane count, debugger mirror and the simulation joint.
#pragma once

#include "Joint.h"
#include "NpActor.h"
#include "NpSceneLock.h"
#include "NxDebugRenderable.h"
#include "NxJoints.h"

enum NxParameter : u32
{
    NX_SKIN_WIDTH = 1,
    NX_DEFAULT_SLEEP_LIN_VEL_SQUARED = 2,
    NX_DEFAULT_SLEEP_ANG_VEL_SQUARED = 3,
    NX_MAX_ANGULAR_VELOCITY = 7,
    NX_VISUALIZATION_SCALE = 0x09,
    NX_VISUALIZE_JOINT_LOCAL_AXES = 0x1b,
    NX_VISUALIZE_JOINT_WORLD_AXES = 0x1c,
    NX_VISUALIZE_JOINT_LIMITS = 0x1d,
};

// 82bd291c: the parameter store of the sdk object.
class NxParameterSource
{
public:
    virtual NxReal getParameter(NxParameter parameter) const = 0;   // 0c

protected:
    ~NxParameterSource() = default;
};
extern NxParameterSource* GNxParameters;

class NpJoint
{
public:
    explicit NpJoint(NxScene* scene);
    virtual ~NpJoint();
    // writes the descriptor to the debugger and moves the joint to the descriptor's actors.
    virtual void MirrorDesc(const NxJointDesc& desc);
    virtual void Visualize(NxDebugRenderable& renderable) const;

    void WakeActors() const;
    NxScene* GetScene() const;
    void SetGlobalAnchor(const NxVec3& anchor);
    void SetGlobalAxis(const NxVec3& axis);
    NxVec3 GetGlobalAnchor() const;
    NxVec3 GetGlobalAxis() const;
    void SetBreakable(NxReal maxForce, NxReal maxTorque);
    void SetLimitPoint(const NxVec3& point, bool pointIsOnActor2);
    bool AddLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane);
    void PurgeLimitPlanes();
    void SetName(const char* name);
    void SaveBase(NxJointDesc& desc, void* userData) const;

    // 829a8c88 829a8cc8 829a8d08 829a8d48 829a8d88 829a8dc8 829a8e08 829a8e48 829a8e88 829a8ec8
    template<class CoreDesc>
    void LoadFromDesc(const NxJointDesc& desc, const CoreDesc& typeDesc)
    {
        JointCoreDesc base;
        LoadBase(desc, base);
        Core->LoadFromDesc(base, typeDesc);
    }

    NpSceneLock* Lock = nullptr;    // 04
    NxScene* Scene;                 // 0c
    NxActor* Actor[2] = {};         // 10
    Joint* Core = nullptr;          // 18
    u32 LimitPlaneCount = 0;        // 1c

protected:
    void LoadBase(const NxJointDesc& desc, JointCoreDesc& core);
    void WriteDesc(const NxJointDesc& desc);
    void SetActor(int index, NxActor* actor);
    NxVec3 GetWorldAnchor(int index) const;
    void DrawAxes(NxDebugRenderable& renderable, const NxVec3& anchor, NxReal scale) const;
    // limit planes have no object of their own, the debugger knows them by an address inside the joint.
    void* PlaneHandle(u32 index) { return reinterpret_cast<u8*>(this) + 1 + index; }
};

// writes a parameter of a joint to the remote debugger.
template<class T>
void NpWriteJoint(NpJoint* joint, const char* name, const T& value, bool create = false,
                  u32 mask = NX_DBG_EVENTMASK_JOINT_DETAILS)
{
    GNxRemoteDebugger->writeParameter(value, joint, create, name, mask);
}
