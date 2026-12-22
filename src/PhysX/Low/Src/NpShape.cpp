#include "NpShape.h"

#include "NpJoint.h"

namespace
{
constexpr NxParameter NX_VISUALIZE_COLLISION_AXES = static_cast<NxParameter>(0x28);
constexpr NxParameter NX_VISUALIZE_COLLISION_SPHERES = static_cast<NxParameter>(0x2d);
}

// 829a3430
NpShape::NpShape()
{
    NxRemoteDebugger* debugger = GNxRemoteDebugger;
    debugger->createObject(this, NX_DBG_OBJECTTYPE_GENERIC, "NxShape", NX_DBG_EVENTMASK_OBJECTS);
    debugger->createObject(BoundsHandle(), NX_DBG_OBJECTTYPE_BOUNDS, "BoundingBox", NX_DBG_EVENTMASK_BOUNDS);
    debugger->writeParameter(NxVec3(), BoundsHandle(), true, "Center", NX_DBG_EVENTMASK_BOUNDS);
    debugger->writeParameter(NxVec3(), BoundsHandle(), true, "Extent", NX_DBG_EVENTMASK_BOUNDS);
    debugger->addChild(this, BoundsHandle(), NX_DBG_EVENTMASK_OBJECTS);
    Write("Frame", NxMat34(), true);
    Write("Name", "", true);
    Write("Mass", 0.0f, true, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Density", 0.0f, true, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Material", NxU32(0), true, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Collision Group", NxU32(0), true, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Shape Flags", NxU32(0), true, NX_DBG_EVENTMASK_OBJECT_DETAILS);
}

// 829a37f8, deleting 829a3c10
NpShape::~NpShape()
{
    if (Core)
    {
        if (CCDSkeleton* skeleton = Core->GetCCDSkeleton())
            --skeleton->GetNpSkeleton()->RefCount;
        if (Core->GetFlags() & NX_TRIGGER_ENABLE)
            GNxRemoteDebugger->removeObject(TriggerHandle(), NX_DBG_EVENTMASK_TRIGGERS);
    }
    GNxRemoteDebugger->removeObject(BoundsHandle(), NX_DBG_EVENTMASK_BOUNDS);
    GNxRemoteDebugger->removeObject(this, NX_DBG_EVENTMASK_OBJECTS);
    NpSetObjectName(this, nullptr);
}

// 829a3958
void NpShape::SetActor(NxActor* actor)
{
    if (Actor)
        GNxRemoteDebugger->removeChild(Actor, this, NX_DBG_EVENTMASK_OBJECTS);
    Actor = actor;
    GNxRemoteDebugger->addChild(Actor, this, NX_DBG_EVENTMASK_OBJECTS);
}

// 829a39f0
void NpShape::SetName(const char* name)
{
    NpSetObjectName(this, name);
    Write("Name", name);
}

// the shared body of the ten setGroup copies.
void NpShape::SetGroup(u16 group)
{
    Core->SetGroup(group);
    Write("Collision Group", NxU32(group), false, NX_DBG_EVENTMASK_OBJECT_DETAILS);
}

// a trigger is a child object of its own in the debugger. this one is keyed by the api object, not by the shared part,
// so the destructor above removes an other handle. kept as the console has it.
void NpShape::SetFlag(NxShapeFlag flag, bool value, void* apiObject)
{
    if (flag & NX_TRIGGER_ENABLE)
    {
        void* handle = static_cast<u8*>(apiObject) + 1;
        const bool isTrigger = (Core->GetFlags() & NX_TRIGGER_ENABLE) != 0;
        if (value && !isTrigger)
        {
            GNxRemoteDebugger->createObject(handle, NX_DBG_OBJECTTYPE_GENERIC, "Triggers", NX_DBG_EVENTMASK_TRIGGERS);
            GNxRemoteDebugger->addChild(apiObject, handle, NX_DBG_EVENTMASK_TRIGGERS);
        }
        else if (!value && isTrigger)
        {
            GNxRemoteDebugger->removeObject(handle, NX_DBG_EVENTMASK_TRIGGERS);
        }
    }
    const u32 flags = Core->GetFlags();
    Core->SetFlags(value ? flags | flag : flags & ~static_cast<u32>(flag));
}

// 829a3b70
void NpShape::SetCCDSkeleton(NpCCDSkeleton* skeleton)
{
    if (CCDSkeleton* old = Core->GetCCDSkeleton())
        --old->GetNpSkeleton()->RefCount;
    if (skeleton)
        ++skeleton->RefCount;
    Core->SetCCDSkeleton(skeleton ? skeleton->Core : nullptr);
}

NpCCDSkeleton* NpShape::GetCCDSkeleton() const
{
    CCDSkeleton* skeleton = Core->GetCCDSkeleton();
    return skeleton ? skeleton->GetNpSkeleton() : nullptr;
}

// 829a47f8
void NpShape::SaveBase(NxShapeDesc& desc, void* userData) const
{
    desc.userData = userData;
    desc.name = NpGetObjectName(this);
    desc.localPose = GetLocalPose();
    desc.shapeFlags = Core->GetFlags();
    desc.group = Core->GetGroup();
    desc.materialIndex = Core->GetMaterial();
    desc.skinWidth = Core->GetSkinWidth();
    desc.density = Density;
    desc.mass = Mass;
    desc.groupsMask = Core->GetGroupsMask();
    desc.ccdSkeleton = GetCCDSkeleton();
}

// 829a4970
void NpShape::LoadBase(const NxShapeDesc& desc, void*& userData)
{
    SetName(desc.name);
    userData = desc.userData;
    Density = desc.density;
    Mass = desc.mass;
    if (!GNxRemoteDebugger->isConnected())
        return;
    Write("Frame", GetLocalPose());
    Write("Name", desc.name);
    Write("Mass", desc.mass, false, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Density", desc.density, false, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Material", NxU32(desc.materialIndex), false, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Collision Group", NxU32(desc.group), false, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    Write("Shape Flags", desc.shapeFlags, false, NX_DBG_EVENTMASK_OBJECT_DETAILS);
    if (desc.shapeFlags & NX_TRIGGER_ENABLE)
    {
        GNxRemoteDebugger->createObject(TriggerHandle(), NX_DBG_OBJECTTYPE_GENERIC, "Triggers",
                                        NX_DBG_EVENTMASK_TRIGGERS);
        GNxRemoteDebugger->addChild(this, TriggerHandle(), NX_DBG_EVENTMASK_TRIGGERS);
    }
}

NxMat33 NpShape::CoreRotation() const
{
    NxMat33 rotation;
    rotation.FromQuat(Core->GetLocalOrientation());
    return rotation;
}

NxMat34 NpShape::CorePose() const
{
    return {CoreRotation(), Core->GetLocalPosition()};
}

// 829a3c60
NxMat34 NpShape::GetLocalPose() const
{
    return OwnerMoves() ? CorePose() : Actor->GetStaticPose().InverseTimes(CorePose());
}

// 829a3fc0
NxVec3 NpShape::GetLocalPosition() const
{
    const NxVec3 position = Core->GetLocalPosition();
    return OwnerMoves() ? position : Actor->GetStaticPose().MultiplyByInverse(position);
}

// 829a40b8
NxMat33 NpShape::GetLocalOrientation() const
{
    return OwnerMoves() ? CoreRotation() : Actor->GetStaticPose().M.Transposed() * CoreRotation();
}

// 829a4380
NxMat34 NpShape::GetGlobalPose() const
{
    return OwnerMoves() ? Actor->getGlobalPose() * CorePose() : CorePose();
}

// 829a3a70
NxVec3 NpShape::GetGlobalPosition() const
{
    const NxVec3 position = Core->GetLocalPosition();
    return OwnerMoves() ? Actor->getGlobalPose().Multiply(position) : position;
}

// 829a4600
NxMat33 NpShape::GetGlobalOrientation() const
{
    return OwnerMoves() ? Actor->getGlobalPose().M * CoreRotation() : CoreRotation();
}

void NpShape::MirrorFrame()
{
    if (GNxRemoteDebugger->isConnected())
        Write("Frame", GetLocalPose());
}

// 829a4f18
void NpShape::SetLocalPose(const NxMat34& pose)
{
    const NxMat34 core = OwnerMoves() ? pose : Actor->GetStaticPose() * pose;
    Core->SetLocalPose(core.t, core.M.ToQuat());
    MirrorFrame();
}

// 829a5428
void NpShape::SetLocalPosition(const NxVec3& position)
{
    Core->SetLocalPosition(OwnerMoves() ? position : Actor->GetStaticPose().Multiply(position));
    MirrorFrame();
}

// 829a5588
void NpShape::SetLocalOrientation(const NxMat33& orientation)
{
    const NxMat33 core = OwnerMoves() ? orientation : Actor->GetStaticPose().M * orientation;
    Core->SetLocalOrientation(core.ToQuat());
    MirrorFrame();
}

// 829a5a80
void NpShape::SetGlobalPose(const NxMat34& pose)
{
    const NxMat34 core = OwnerMoves() ? Actor->getGlobalPose().InverseTimes(pose) : pose;
    Core->SetLocalPose(core.t, core.M.ToQuat());
    MirrorFrame();
}

// 829a6090: the orientation takes the way over the world and back.
void NpShape::SetGlobalPosition(const NxVec3& position)
{
    if (OwnerMoves())
    {
        const NxMat34 world{Actor->getGlobalPose().M * CoreRotation(), position};
        const NxMat34 core = Actor->getGlobalPose().InverseTimes(world);
        Core->SetLocalPose(core.t, core.M.ToQuat());
    }
    else
    {
        Core->SetLocalPosition(position);
    }
    MirrorFrame();
}

// 829a65c8
void NpShape::SetGlobalOrientation(const NxMat33& orientation)
{
    if (OwnerMoves())
    {
        const NxMat34 actorPose = Actor->getGlobalPose();
        const NxMat34 core = actorPose.InverseTimes({orientation, actorPose.Multiply(Core->GetLocalPosition())});
        Core->SetLocalPose(core.t, core.M.ToQuat());
    }
    else
    {
        Core->SetLocalOrientation(orientation.ToQuat());
    }
    MirrorFrame();
}

// 829a4c60
void NpShape::Visualize(NxDebugRenderable& renderable) const
{
    if (GNxParameters->getParameter(NX_VISUALIZE_COLLISION_AXES) != 0.0f)
    {
        const NxReal scale = GNxParameters->getParameter(NX_VISUALIZATION_SCALE) *
                             GNxParameters->getParameter(NX_VISUALIZE_COLLISION_AXES);
        const NxMat34 pose = GetGlobalPose();
        renderable.AddLine(pose.t, pose.t + pose.M.GetColumn(0) * scale, 0x00cf0000);
        renderable.AddLine(pose.t, pose.t + pose.M.GetColumn(1) * scale, 0x0000cf00);
        renderable.AddLine(pose.t, pose.t + pose.M.GetColumn(2) * scale, 0x000000cf);
    }
    if (GNxParameters->getParameter(NX_VISUALIZE_COLLISION_SPHERES) != 0.0f)
    {
        NxSphere sphere;
        Core->GetWorldSphere(sphere);
        const NxMat34 pose = GetGlobalPose();
        const NxMat33& m = pose.M;
        // three circles, one across each axis.
        NxMat34 frame{m, sphere.center};
        renderable.AddCircle(20, frame, 0xffff00ff, sphere.radius, false);
        frame.M.SetColumn(0, m.GetColumn(1));
        frame.M.SetColumn(1, m.GetColumn(2));
        frame.M.SetColumn(2, m.GetColumn(0));
        renderable.AddCircle(20, frame, 0xffff00ff, sphere.radius, false);
        frame.M.SetColumn(0, m.GetColumn(2));
        frame.M.SetColumn(1, m.GetColumn(0));
        frame.M.SetColumn(2, m.GetColumn(1));
        renderable.AddCircle(20, frame, 0xffff00ff, sphere.radius, false);
    }
}
