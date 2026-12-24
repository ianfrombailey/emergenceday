#include "NpJoint.h"

#include <algorithm>

#define NP_JOINT_FILE NX_SOURCE_FILE("Physics\\src\\NpJoint.cpp")

NxParameterSource* GNxParameters;

namespace
{
constexpr u32 ColorRed = 0xffff0000;
constexpr u32 ColorGreen = 0x0000ff00;
constexpr u32 ColorBlue = 0x000000ff;

// the joint frame as a rotation: normal, axis x normal, axis.
NxQuat MakeJointFrame(const NxVec3& normal, const NxVec3& axis)
{
    NxMat33 frame;
    frame.SetColumn(0, normal);
    frame.SetColumn(1, axis.Cross(normal));
    frame.SetColumn(2, axis);
    return frame.ToQuat();
}
}

// 829a7a80
NpJoint::NpJoint(NxScene* scene) : Scene(scene)
{
    const u32 mask = NX_DBG_EVENTMASK_JOINTS;
    GNxRemoteDebugger->createObject(this, NX_DBG_OBJECTTYPE_GENERIC, "NxJoint", mask);
    const NxVec3 zero;
    for (const char* name : {"Anchor 1", "Anchor 2", "Axis 1", "Axis 2", "Normal 1", "Normal 2"})
        NpWriteJoint(this, name, zero, true, mask);
    const void* none = nullptr;
    GNxRemoteDebugger->writeParameter(none, this, true, "Actor 1", mask);
    GNxRemoteDebugger->writeParameter(none, this, true, "Actor 2", mask);
    NpWriteJoint(this, "Limit point", zero, true, mask);
    NpWriteJoint(this, "Limit actor", NxU32(1), true, mask);
    GNxRemoteDebugger->writeParameter("", this, true, "Name", mask);
}

// 829a7e68 829a81d0
NpJoint::~NpJoint()
{
    for (u32 i = 0; i < LimitPlaneCount; ++i)
        GNxRemoteDebugger->removeObject(PlaneHandle(i), NX_DBG_EVENTMASK_JOINT_DETAILS);
    GNxRemoteDebugger->removeObject(this, NX_DBG_EVENTMASK_JOINTS);
}

// 829a7fa0
void NpJoint::WakeActors() const
{
    for (NxActor* actor : Actor)
        if (actor && actor->GetBody())
            actor->WakeUp();
}

// 829a7f50
NxScene* NpJoint::GetScene() const
{
    for (NxActor* actor : Actor)
        if (actor)
            return actor->getScene();
    return nullptr;
}

void NpJoint::SetActor(int index, NxActor* actor)
{
    if (Actor[index])
        GNxRemoteDebugger->removeChild(Actor[index], this, NX_DBG_EVENTMASK_JOINTS);
    Actor[index] = actor;
    if (actor)
        GNxRemoteDebugger->addChild(actor, this, NX_DBG_EVENTMASK_JOINTS);
}

void NpJoint::WriteDesc(const NxJointDesc& desc)
{
    const u32 mask = NX_DBG_EVENTMASK_JOINTS;
    NpWriteJoint(this, "Anchor 1", desc.localAnchor[0], false, mask);
    NpWriteJoint(this, "Anchor 2", desc.localAnchor[1], false, mask);
    NpWriteJoint(this, "Axis 1", desc.localAxis[0], false, mask);
    NpWriteJoint(this, "Axis 2", desc.localAxis[1], false, mask);
    NpWriteJoint(this, "Normal 1", desc.localNormal[0], false, mask);
    NpWriteJoint(this, "Normal 2", desc.localNormal[1], false, mask);
    GNxRemoteDebugger->writeParameter(static_cast<const void*>(Actor[0]), this, false, "Actor 1", mask);
    GNxRemoteDebugger->writeParameter(static_cast<const void*>(Actor[1]), this, false, "Actor 2", mask);
    NpWriteJoint(this, "Limit point", NxVec3(), false, mask);
    NpWriteJoint(this, "Limit actor", NxU32(1), false, mask);
    GNxRemoteDebugger->writeParameter(desc.name, this, false, "Name", mask);
}

// 829a8220
void NpJoint::MirrorDesc(const NxJointDesc& desc)
{
    NpSetObjectName(this, desc.name);
    SetActor(0, desc.actor[0]);
    SetActor(1, desc.actor[1]);
    WriteDesc(desc);
    WakeActors();
}

// inline in 829a8610 and 8295da70.
JointCoreDesc NpJoint::MakeCoreDesc(const NxJointDesc& desc)
{
    JointCoreDesc core;
    core.type = desc.type;
    for (int i = 0; i < 2; ++i)
    {
        BodyCore* body = desc.actor[i] ? desc.actor[i]->GetBody() : nullptr;
        core.body[i] = body ? body->GetSimulationBody() : nullptr;
        core.localAnchor[i] = desc.localAnchor[i];
        core.localFrame[i] = MakeJointFrame(desc.localNormal[i], desc.localAxis[i]);
    }
    core.maxForce = desc.maxForce;
    core.maxTorque = desc.maxTorque;
    core.jointFlags = desc.jointFlags;
    return core;
}

// 829a8610
void NpJoint::LoadBase(const NxJointDesc& desc, JointCoreDesc& core)
{
    NpSetObjectName(this, desc.name);
    WakeActors();
    for (int i = 0; i < 2; ++i)
        SetActor(i, desc.actor[i]);
    WakeActors();
    core = MakeCoreDesc(desc);
    core.apiJoint = this;
    WriteDesc(desc);
}

// 829a8f08
void NpJoint::SaveBase(NxJointDesc& desc, void* userData) const
{
    desc.userData = userData;
    desc.name = NpGetObjectName(this);
    for (int i = 0; i < 2; ++i)
    {
        desc.actor[i] = Actor[i];
        desc.localAnchor[i] = Core->GetLocalAnchor(i);
        NxMat33 frame;
        frame.FromQuat(Core->GetLocalFrame(i));
        desc.localNormal[i] = frame.GetColumn(0);
        desc.localAxis[i] = frame.GetColumn(2);
        desc.localNormal[i].Normalize();
        desc.localAxis[i].Normalize();
    }
    Core->GetBreakable(desc.maxForce, desc.maxTorque);
    desc.jointFlags = Core->GetJointFlags();
}

// 829a9118
NxVec3 NpJoint::GetGlobalAxis() const
{
    NxMat33 frame;
    frame.FromQuat(Core->GetLocalFrame(0));
    const NxVec3 axis = frame.GetColumn(2);
    return Actor[0] ? Actor[0]->getGlobalPose().M.Multiply(axis) : axis;
}

NxVec3 NpJoint::GetWorldAnchor(int index) const
{
    const NxVec3 anchor = Core->GetLocalAnchor(index);
    return Actor[index] ? Actor[index]->getGlobalPose().Multiply(anchor) : anchor;
}

// 829a9270: the middle between the two anchors, which drift apart a little.
NxVec3 NpJoint::GetGlobalAnchor() const
{
    return (GetWorldAnchor(0) + GetWorldAnchor(1)) * 0.5f;
}

// 829a9498
void NpJoint::SetGlobalAnchor(const NxVec3& anchor)
{
    if (Core->GetState() == NX_JS_BROKEN)
    {
        NxReportError(NXE_INVALID_PARAMETER, NP_JOINT_FILE, 0x102, 0,
                      "Joint::setGlobalAnchor: Joint is broken. Broken joints can't be manipulated!");
        return;
    }
    for (int i = 0; i < 2; ++i)
    {
        Core->SetLocalAnchor(i, Actor[i] ? Actor[i]->getGlobalPose().MultiplyByInverse(anchor) : anchor);
        if (Actor[i] && Actor[i]->GetBody())
            Actor[i]->WakeUp();
        NpWriteJoint(this, i == 0 ? "Anchor 1" : "Anchor 2", Core->GetLocalAnchor(i), false, NX_DBG_EVENTMASK_JOINTS);
    }
}

// 829a96a0
void NpJoint::SetGlobalAxis(const NxVec3& axis)
{
    if (Core->GetState() == NX_JS_BROKEN)
    {
        NxReportError(NXE_INVALID_PARAMETER, NP_JOINT_FILE, 0x115, 0,
                      "Joint::setGlobalAxis: Joint is broken. Broken joints can't be manipulated!");
        return;
    }
    NxVec3 unitAxis = axis;
    unitAxis.Normalize();
    NxVec3 binormal;
    NxVec3 normal;
    NxNormalToTangents(unitAxis, binormal, normal);
    for (int i = 0; i < 2; ++i)
    {
        NxVec3 localAxis = unitAxis;
        NxVec3 localNormal = normal;
        if (Actor[i])
        {
            const NxMat33 rotation = Actor[i]->getGlobalPose().M;
            localAxis = rotation.MultiplyByTranspose(unitAxis);
            localNormal = rotation.MultiplyByTranspose(normal);
        }
        Core->SetLocalFrame(i, MakeJointFrame(localNormal, localAxis));
        if (Actor[i] && Actor[i]->GetBody())
            Actor[i]->WakeUp();
        NpWriteJoint(this, i == 0 ? "Axis 1" : "Axis 2", localAxis, false, NX_DBG_EVENTMASK_JOINTS);
        NpWriteJoint(this, i == 0 ? "Normal 1" : "Normal 2", localNormal, false, NX_DBG_EVENTMASK_JOINTS);
    }
}

// 829a9ba0
void NpJoint::SetBreakable(NxReal maxForce, NxReal maxTorque)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        NxReportError(NXE_INVALID_OPERATION, NP_JOINT_FILE, 0x147, 0, NX_WRITE_LOCK_MESSAGE, "NpJoint::setBreakable");
    else if (Core->GetState() == NX_JS_BROKEN)
        NxReportError(NXE_INVALID_PARAMETER, NP_JOINT_FILE, 0x148, 0,
                      "Joint::setBreakable: Joint is broken. Broken joints can't be manipulated!");
    else if (maxForce < 0.0f || maxTorque < 0.0f)
        NxReportError(NXE_INVALID_PARAMETER, NP_JOINT_FILE, 0x149, 0,
                      "Joint::setBreakable: maxForce should be nonnegative!");
    else
    {
        Core->SetBreakable(maxForce, maxTorque);
        WakeActors();
    }
}

// the shared part of the setLimitPoint functions, see NpJointT.
void NpJoint::SetLimitPoint(const NxVec3& point, bool pointIsOnActor2)
{
    Core->SetLimitPoint(point, pointIsOnActor2);
    if (GNxRemoteDebugger->isConnected())
    {
        // the count stays, only purgeLimitPlanes clears it.
        for (u32 i = 0; i < LimitPlaneCount; ++i)
            GNxRemoteDebugger->removeObject(PlaneHandle(i), NX_DBG_EVENTMASK_JOINT_DETAILS);
        NxMat34 pose;
        if (const NxActor* actor = Actor[pointIsOnActor2 ? 1 : 0])
            pose = actor->getGlobalPose();
        NpWriteJoint(this, "Limit point", pose.MultiplyByInverse(point), true, NX_DBG_EVENTMASK_JOINTS);
        NpWriteJoint(this, "Limit actor", NxU32(pointIsOnActor2 ? 2 : 1), true, NX_DBG_EVENTMASK_JOINTS);
    }
    WakeActors();
}

// 829a9d28
bool NpJoint::AddLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane)
{
    const NpWriteScope scope(Lock);
    if (!scope)
    {
        NxReportError(NXE_INVALID_OPERATION, NP_JOINT_FILE, 0x150, 0, NX_WRITE_LOCK_MESSAGE, "NpJoint::addLimitPlane");
        return false;
    }
    if (Core->GetState() == NX_JS_BROKEN)
    {
        NxReportError(NXE_INVALID_PARAMETER, NP_JOINT_FILE, 0x151, 0,
                      "Joint::addLimitPlane: Joint is broken. Broken joints can't be manipulated!");
        return false;
    }
    WakeActors();
    if (GNxRemoteDebugger->isConnected() && (GNxRemoteDebugger->getMask() & NX_DBG_EVENTMASK_JOINT_DETAILS))
    {
        void* handle = PlaneHandle(LimitPlaneCount);
        GNxRemoteDebugger->createObject(handle, NX_DBG_OBJECTTYPE_GENERIC, "Limit", NX_DBG_EVENTMASK_JOINT_DETAILS);
        GNxRemoteDebugger->addChild(this, handle, NX_DBG_EVENTMASK_JOINT_DETAILS);

        // the planes belong to the actor that does not have the limit point.
        NxVec3 limitPoint;
        const NxActor* actor = Actor[Core->GetLimitPoint(limitPoint) ? 0 : 1];
        NxMat34 pose;
        NxVec3 position;
        if (actor)
        {
            pose = actor->getGlobalPose();
            position = actor->getGlobalPosition();
        }
        NxVec3 unitNormal = normal;
        unitNormal.Normalize();
        const NxPlane plane(pose.MultiplyByInverse(pointInPlane), pose.MultiplyByInverse(unitNormal + position));
        GNxRemoteDebugger->writeParameter(plane, handle, true, "Plane", NX_DBG_EVENTMASK_JOINT_DETAILS);
    }
    ++LimitPlaneCount;
    return Core->AddLimitPlane(normal, pointInPlane);
}

// the shared part of the purgeLimitPlanes functions, see NpJointT.
void NpJoint::PurgeLimitPlanes()
{
    if (GNxRemoteDebugger->isConnected())
        for (u32 i = 0; i < LimitPlaneCount; ++i)
            GNxRemoteDebugger->removeObject(PlaneHandle(i), NX_DBG_EVENTMASK_JOINT_DETAILS);
    LimitPlaneCount = 0;
    Core->PurgeLimitPlanes();
}

void NpJoint::SetName(const char* name)
{
    NpSetObjectName(this, name);
    GNxRemoteDebugger->writeParameter(name, this, false, "Name", NX_DBG_EVENTMASK_JOINTS);
}

// 829a8008: a line from the limit point to each limit plane, red when the point is behind it.
void NpJoint::Visualize(NxDebugRenderable& renderable) const
{
    if (GNxParameters->getParameter(NX_VISUALIZE_JOINT_LIMITS) == 0.0f)
        return;
    NxVec3 point;
    const bool onActor2 = Core->GetLimitPoint(point);
    Core->GetBody(onActor2 ? 1 : 0);
    Core->GetBody(onActor2 ? 0 : 1);

    const u32 colors[2] = {0xff00ffff, 0xffff00ff};
    u32 plane = 0;
    Core->ResetLimitPlaneIterator();
    while (Core->HasMoreLimitPlanes())
    {
        NxVec3 normal;
        NxReal d = 0.0f;
        Core->GetNextLimitPlane(normal, d);
        const NxReal distance = normal.Dot(point) + d;
        renderable.AddLine(point, point - normal * distance, distance < 0.0f ? ColorRed : colors[plane]);
        plane = 1 - plane;
    }
}

// three lines through the anchor along the world axes.
void NpJoint::DrawAxes(NxDebugRenderable& renderable, const NxVec3& anchor, NxReal scale) const
{
    const NxVec3 x(scale, 0.0f, 0.0f);
    const NxVec3 y(0.0f, scale, 0.0f);
    const NxVec3 z(0.0f, 0.0f, scale);
    renderable.AddLine(anchor - x, anchor + x, 0x00ff0000);
    renderable.AddLine(anchor - y, anchor + y, ColorGreen);
    renderable.AddLine(anchor - z, anchor + z, ColorBlue);
}
