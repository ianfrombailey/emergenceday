#include "JointSim.h"

#include "Body.h"
#include "JointInteraction.h"
#include "Scene.h"

#include <algorithm>

namespace
{
constexpr const char* JointFile = NX_SOURCE_FILE("Core\\Common\\src\\Joint.cpp");
constexpr NxReal WakeInterval = 20.0f * 0.02f;

// the walk over limit planes is shared by all joints, as in the public interface. 82bd316c
JointSim::LimitPlane* GLimitPlaneIterator;
}

// 829b7998
JointSim::JointSim(const JointCoreDesc& desc)
    : LimitPointBody(desc.body[1]), LimitPlaneBody(desc.body[0]), MaxForce(desc.maxForce), MaxTorque(desc.maxTorque),
      ApiJoint(desc.apiJoint), LocalAnchor{desc.localAnchor[0], desc.localAnchor[1]},
      LocalFrame{desc.localFrame[0], desc.localFrame[1]}, FrameStamp{0xffffffff, 0xffffffff}, Type(desc.type),
      Bodies{desc.body[0], desc.body[1]}
{
    UpdateFrame(0);
    UpdateFrame(1);
    JointSim::SetJointFlags(desc.jointFlags);
}

// 829b68d0
JointSim::~JointSim()
{
    if (OwnerScene)
        OwnerScene->RemoveJoint(this);
    JointSim::PurgeLimitPlanes();
    delete Interaction;
}

// 829b7ba8
void JointSim::LoadBase(const JointCoreDesc& desc)
{
    MaxForce = desc.maxForce;
    MaxTorque = desc.maxTorque;
    SetBodies(desc.body[0], desc.body[1]);
    for (int i = 0; i < 2; ++i)
    {
        LocalAnchor[i] = desc.localAnchor[i];
        LocalFrame[i] = desc.localFrame[i];
    }
    UpdateFrame(0);
    UpdateFrame(1);
    SetJointFlags(desc.jointFlags);
}

// 829b6ab8
void JointSim::SetScene(Scene* scene)
{
    delete Interaction;
    Interaction = nullptr;
    OwnerScene = scene;
    if (scene)
        Interaction = new JointInteraction(this);
    else
        Flags &= ~JOINT_IN_SCENE;
}

// 829b7220
void JointSim::SetBodies(Body* body0, Body* body1)
{
    if (body0 == Bodies[0] && body1 == Bodies[1])
        return;
    Scene* scene = OwnerScene;
    const bool wasRemoved = !Bodies[0] && !Bodies[1];
    if (!wasRemoved)
    {
        scene->RemoveJoint(this);
        Bodies[0] = Bodies[1] = nullptr;
        SetState(NX_JS_BROKEN);
    }
    Bodies[0] = body0;
    Bodies[1] = body1;
    FrameStamp[0] = FrameStamp[1] = 0xffffffff;
    const bool onBody0 = Flags & JOINT_LIMIT_POINT_ON_BODY0;
    LimitPointBody = onBody0 ? body0 : body1;
    LimitPlaneBody = onBody0 ? body1 : body0;
    if (!wasRemoved)
        scene->AddJoint(this);
}

// 829b7098: the bodies go first here, so the scene leaves the island alone.
void JointSim::OnBodyRemoved(Body* body)
{
    if (body != Bodies[0] && body != Bodies[1])
        return;
    delete Interaction;
    Interaction = nullptr;
    ReleaseBodies();
    Scene* scene = OwnerScene;
    scene->RemoveJoint(this);
    SetState(NX_JS_BROKEN);
    scene->AddBrokenJoint(this);
}

// 829b7168
void JointSim::Break()
{
    delete Interaction;
    Interaction = nullptr;
    Scene* scene = OwnerScene;
    scene->RemoveJoint(this);
    SetState(NX_JS_BROKEN);
    ReleaseBodies();
    scene->AddBrokenJoint(this);
}

void JointSim::ReleaseBodies()
{
    for (Body*& body : Bodies)
    {
        if (body)
            body->KeepAwake(WakeInterval);
        body = nullptr;
    }
}

// 829b63d0
void JointSim::SetLocalAnchor(int index, const NxVec3& anchor)
{
    LocalAnchor[index] = anchor;
    const Body* body = Bodies[index];
    Anchor[index] = body ? body->LocalMassPose.TransformInverse(anchor) : anchor;
}

// 829b7910
void JointSim::SetLocalFrame(int index, const NxQuat& frame)
{
    LocalFrame[index] = frame;
    UpdateFrame(index);
}

// 829b7940
void JointSim::SetLocalPose(int index, const NxVec3& anchor, const NxQuat& frame)
{
    LocalAnchor[index] = anchor;
    LocalFrame[index] = frame;
    UpdateFrame(index);
}

// 829b6138
void JointSim::GetBreakable(NxReal& maxForce, NxReal& maxTorque) const
{
    maxForce = MaxForce;
    maxTorque = MaxTorque;
}

// 829b6120
void JointSim::SetBreakable(NxReal maxForce, NxReal maxTorque)
{
    MaxForce = maxForce;
    MaxTorque = maxTorque;
    InvalidateConstraints();
}

// 829b6738
void JointSim::SetJointFlags(u32 flags)
{
    Flags = (Flags & ~(JOINT_COLLISION_ENABLED | JOINT_VISUALIZATION)) | (flags & 1 ? JOINT_COLLISION_ENABLED : 0) |
            (flags & 2 ? JOINT_VISUALIZATION : 0);
}

// 829b69c8
u32 JointSim::GetJointFlags() const
{
    return (Flags & JOINT_COLLISION_ENABLED ? 1 : 0) | (Flags & JOINT_VISUALIZATION ? 2 : 0);
}

// 829b6b88
void JointSim::UpdateFrame(int index)
{
    const NxQuat& q = LocalFrame[index];
    const NxReal xx = q.x * q.x * 2.0f;
    const NxReal yy = q.y * q.y * 2.0f;
    const NxReal zz = q.z * q.z * 2.0f;
    const NxReal xy = q.y * q.x * 2.0f;
    const NxReal xz = q.z * q.x * 2.0f;
    const NxReal yz = q.z * q.y * 2.0f;
    const NxReal xw = q.x * q.w * 2.0f;
    const NxReal yw = q.y * q.w * 2.0f;
    const NxReal zw = q.z * q.w * 2.0f;
    const NxVec3 normal(1.0f - yy - zz, zw + xy, xz - yw);
    const NxVec3 binormal(-(xy - zw), -(1.0f - xx - zz), -(xw + yz));
    const NxVec3 axis(yw + xz, yz - xw, 1.0f - xx - yy);
    const Body* body = Bodies[index];
    if (!body)
    {
        Normal[index] = normal;
        Binormal[index] = binormal;
        Axis[index] = axis;
        Anchor[index] = LocalAnchor[index];
        Frame[index] = q;
        return;
    }
    const Pose& pose = body->LocalMassPose;
    Normal[index] = RotateInverse(pose.q, normal);
    Binormal[index] = RotateInverse(pose.q, binormal);
    Axis[index] = RotateInverse(pose.q, axis);
    Anchor[index] = pose.TransformInverse(LocalAnchor[index]);
    Frame[index] = MultiplyQuat(Conjugate(pose.q), q);
    FrameStamp[index] = body->FrameStamp;
}

// inlined on the console wherever the frames are read.
void JointSim::UpdateFrames()
{
    bool changed = false;
    for (int i = 0; i < 2; ++i)
    {
        if (Bodies[i] && Bodies[i]->FrameStamp != FrameStamp[i])
        {
            UpdateFrame(i);
            changed = true;
        }
    }
    if (changed)
        OnFramesChanged();
}

// 829b7c90
void JointSim::GetWorldAnchor(NxVec3& anchor)
{
    UpdateFrames();
    anchor = Bodies[0] ? Bodies[0]->MassPose.Transform(Anchor[0]) : Anchor[0];
    anchor += Bodies[1] ? Bodies[1]->MassPose.Transform(Anchor[1]) : Anchor[1];
    anchor *= 0.5f;
}

// 829b7f38
void JointSim::GetWorldAxis(NxVec3& axis)
{
    UpdateFrames();
    axis = Bodies[0] ? Rotate(Bodies[0]->MassPose.q, Axis[0]) : Axis[0];
}

// 829b6510
void JointSim::GetWorldDelta(const NxVec3& point0, const NxVec3& point1, NxVec3& delta) const
{
    const NxVec3 world0 = Bodies[0] ? Bodies[0]->MassPose.Transform(point0) : point0;
    const NxVec3 world1 = Bodies[1] ? Bodies[1]->MassPose.Transform(point1) : point1;
    delta = world0 - world1;
}

// 829b72f8
void JointSim::SetLimitPoint(const NxVec3& point, bool pointIsOnActor2)
{
    if (GetState() == NX_JS_BROKEN)
        NxReportError(NXE_INVALID_PARAMETER, JointFile, 0x1d0, 0,
                      "Joint::setLimitPoint: Joint is broken. Broken joints can't be manipulated!");
    Flags = pointIsOnActor2 ? Flags & ~JOINT_LIMIT_POINT_ON_BODY0 : Flags | JOINT_LIMIT_POINT_ON_BODY0;
    LimitPointBody = pointIsOnActor2 ? Bodies[1] : Bodies[0];
    LimitPlaneBody = pointIsOnActor2 ? Bodies[0] : Bodies[1];
    LimitPoint = LimitPointBody ? LimitPointBody->MassPose.TransformInverse(point) : point;
    JointSim::PurgeLimitPlanes();
}

// 829b6160
bool JointSim::GetLimitPoint(NxVec3& worldLimitPoint) const
{
    worldLimitPoint = LimitPointBody ? LimitPointBody->MassPose.Transform(LimitPoint) : LimitPoint;
    return !(Flags & JOINT_LIMIT_POINT_ON_BODY0);
}

// 829b8090
bool JointSim::AddLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane)
{
    LimitPlane* plane = static_cast<LimitPlane*>(GNxAllocator->malloc(sizeof(LimitPlane), 0x17));
    UpdateFrames();
    const Body* body = LimitPlaneBody;
    NxVec3 local = body ? RotateInverse(body->MassPose.q, normal) : normal;
    local.Normalize();
    const NxVec3 point = body ? body->MassPose.TransformInverse(pointInPlane) : pointInPlane;
    *plane = {local, local.Dot(point) * -1.0f, 0, LimitPlanes};
    LimitPlanes = plane;
    return true;
}

// 829b6298
void JointSim::PurgeLimitPlanes()
{
    while (LimitPlane* plane = LimitPlanes)
    {
        LimitPlanes = plane->next;
        GNxAllocator->free(plane);
    }
    GLimitPlaneIterator = nullptr;
}

// 829b6268
void JointSim::ResetLimitPlaneIterator()
{
    GLimitPlaneIterator = LimitPlanes;
}

// 829b6278
bool JointSim::HasMoreLimitPlanes() const
{
    return GLimitPlaneIterator != nullptr;
}

// 829b8ae8: true when the limit point is on the allowed side.
bool JointSim::GetNextLimitPlane(NxVec3& planeNormal, NxReal& planeD)
{
    UpdateFrames();
    if (!GLimitPlaneIterator)
    {
        NxReportError(NXE_INVALID_OPERATION, JointFile, 0x24b, 0,
                      "Joint::getNextLimitPlane: you didn't call resetLimitPlaneIterator first!");
        return false;
    }
    NxVec3 point;
    GetLimitPoint(point);
    const NxReal distance = LimitPlaneToWorld(*GLimitPlaneIterator, point, planeNormal, planeD);
    GLimitPlaneIterator = GLimitPlaneIterator->next;
    return distance > 0.0f;
}

// 829b8360: returns the distance of the point from the plane.
NxReal JointSim::LimitPlaneToWorld(const LimitPlane& plane, const NxVec3& point, NxVec3& normal, NxReal& d)
{
    UpdateFrames();
    if (const Body* body = LimitPlaneBody)
    {
        normal = Rotate(body->MassPose.q, plane.normal);
        d = plane.d - body->MassPose.p.Dot(normal);
    }
    else
    {
        normal = plane.normal;
        d = plane.d;
    }
    return point.Dot(normal) + d;
}

// 829b6310: the constraints are made again in the next step.
void JointSim::InvalidateConstraints()
{
    for (LimitPlane* plane = LimitPlanes; plane; plane = plane->next)
    {
        if (plane->constraint)
        {
            PxdConstraintRelease(plane->constraint);
            plane->constraint = 0;
        }
    }
}

bool JointSim::HasDynamicBody() const
{
    return (Bodies[0] && !(Bodies[0]->Flags & BODY_KINEMATIC)) || (Bodies[1] && !(Bodies[1]->GetFlags() & BODY_KINEMATIC));
}

// 829b8518
void JointSim::PreSolve(NxReal timeStep)
{
    if (!HasDynamicBody() || GetState() == NX_JS_BROKEN)
        return;
    UpdateFrames();
    SetState(NX_JS_SIMULATING);
    UpdateLimitPlanes(timeStep);
    UpdateConstraints(timeStep);
}

// 829b8650
void JointSim::UpdateLimitPlanes(NxReal)
{
    AccumulatedForce = {};
    NxVec3 worldPoint;
    GetLimitPoint(worldPoint);
    for (LimitPlane* plane = LimitPlanes; plane; plane = plane->next)
    {
        NxVec3 normal;
        NxReal d;
        const NxReal distance = LimitPlaneToWorld(*plane, worldPoint, normal, d);
        // a constraint exists only while the point is behind the plane.
        if (distance >= 0.0f)
        {
            if (plane->constraint)
            {
                PxdConstraintRelease(plane->constraint);
                plane->constraint = 0;
            }
            continue;
        }
        const NxVec3 pointAxis = LimitPointBody ? RotateInverse(LimitPointBody->MassPose.q, normal) : normal;
        const NxVec3 planePoint = LimitPlaneBody ? LimitPlaneBody->MassPose.TransformInverse(worldPoint) : worldPoint;
        const NxReal offset = GNxSdkParameters[SDK_SKIN_WIDTH] + distance;
        // the low level wants the bodies in the order of the joint.
        const bool pointFirst = Bodies[0] == LimitPointBody && Bodies[1] == LimitPlaneBody;
        if (!plane->constraint)
        {
            const int point = pointFirst ? 0 : 1;
            const int other = 1 - point;
            PxdConstraintDesc desc;
            desc.type = PXD_CONSTRAINT_PLANE_POINT;
            desc.body[point] = LimitPointBody ? LimitPointBody->LowLevelBody : 0;
            desc.body[other] = LimitPlaneBody ? LimitPlaneBody->LowLevelBody : 0;
            desc.anchor[point] = LimitPoint;
            desc.anchor[other] = planePoint;
            desc.axis[point] = pointAxis;
            desc.axis[other] = plane->normal;
            desc.offset = pointFirst ? offset : -offset;
            desc.minForce = pointFirst ? 0.0f : -MaxForce;
            desc.maxForce = pointFirst ? MaxForce : 0.0f;
            if (MaxForce != NX_MAX_REAL)
                desc.forceLimited = 1;
            plane->constraint = PxdConstraintCreate(OwnerScene->LowLevel, desc);
        }
        else if (pointFirst)
        {
            PxdConstraintSetVec3(plane->constraint, PXD_CONSTRAINT_AXIS_0, pointAxis);
            PxdConstraintSetVec3(plane->constraint, PXD_CONSTRAINT_ANCHOR_1, planePoint);
            PxdConstraintSetFloat(plane->constraint, PXD_CONSTRAINT_LINEAR_OFFSET, offset);
        }
        else
        {
            PxdConstraintSetVec3(plane->constraint, PXD_CONSTRAINT_AXIS_1, pointAxis);
            PxdConstraintSetVec3(plane->constraint, PXD_CONSTRAINT_ANCHOR_0, planePoint);
            PxdConstraintSetFloat(plane->constraint, PXD_CONSTRAINT_LINEAR_OFFSET, -offset);
        }
    }
}

// inlined four times in 829b7460.
void JointSim::BreakWithForce(NxReal force)
{
    SetState(NX_JS_BROKEN);
    InvalidateConstraints();
    // contacts between the bodies may be allowed now. the shorter list is walked.
    PxActor* const* actors = Interaction->Actors;
    PxActor* actor = actors[0]->Interactions.Size() >= actors[1]->Interactions.Size() ? actors[1] : actors[0];
    for (::Interaction* interaction : actor->Interactions)
    {
        if (interaction->Type == 0 || interaction->Type == 1)
            OwnerScene->QueueRefilter(interaction);
    }
    JointBreakEvent* event = new JointBreakEvent;
    event->joint = this;
    event->force = force;
    OwnerScene->QueueJointBreak(event);
}

// 829b7460
void JointSim::CheckBreaking()
{
    if (MaxForce == NX_MAX_REAL && MaxTorque == NX_MAX_REAL)
        return;
    // the console breaks on nan as well, so the comparisons are not turned around.
    const auto isTooStrong = [this](PxdHandle constraint, NxReal& force) {
        force = std::fabs(PxdConstraintGetFloat(constraint, PXD_CONSTRAINT_APPLIED_FORCE));
        const int kind = PxdConstraintGetForceKind(constraint);
        if (kind != PXD_FORCE_LINEAR && kind != PXD_FORCE_ANGULAR)
            return false;
        return !(force < (kind == PXD_FORCE_LINEAR ? MaxForce : MaxTorque));
    };
    NxReal force;
    for (const LimitPlane* plane = LimitPlanes; plane; plane = plane->next)
    {
        if (plane->constraint && isTooStrong(plane->constraint, force))
            return BreakWithForce(force);
    }
    for (int i = 0; i < CompoundCount; ++i)
    {
        const PxdHandle constraint = Constraints[i];
        if (!constraint || !PxdConstraintGetInt(constraint, PXD_CONSTRAINT_BROKEN))
            continue;
        PxdForceTorque applied;
        PxdConstraintGetForceTorque(constraint, 0xe, applied);
        force = Length(applied.force) < MaxForce ? 0.0f : MaxForce;
        if (!(Length(applied.torque) < MaxTorque))
            force = force - MaxTorque >= 0.0f ? force : MaxTorque;
        return BreakWithForce(force);
    }
    for (int i = CompoundCount; i < ConstraintCount; ++i)
    {
        if (Constraints[i] && isTooStrong(Constraints[i], force))
            return BreakWithForce(force);
    }
}
