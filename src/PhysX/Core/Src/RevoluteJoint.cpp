#include "JointRows.h"

namespace
{
constexpr NxReal Pi = 3.141592741f;
}

// 829fcfc8
RevoluteJoint::RevoluteJoint(const JointCoreDesc& desc, const RevoluteCoreDesc& revolute) : JointSim(desc)
{
    Constraints = Rows;
    ConstraintCount = 2;
    CompoundCount = 1;
    SetParameters(revolute);
}

void RevoluteJoint::SetParameters(const RevoluteCoreDesc& revolute)
{
    Limits = revolute.limit;
    Motor = revolute.motor;
    Spring = revolute.spring;
    SetRevoluteProjection(revolute.projectionDistance, revolute.projectionAngle);
    RevoluteFlags = revolute.flags;
    ProjectionMode = revolute.projectionMode;
}

// 829fb6a8
void RevoluteJoint::LoadFromDesc(const JointCoreDesc& desc, const RevoluteCoreDesc& revolute)
{
    LoadBase(desc);
    SetParameters(revolute);
    InvalidateConstraints();
}

// 829fb7a8: the limits are read every step, the constraints stay.
void RevoluteJoint::SetLimits(const NxJointLimitPairDesc& limits)
{
    Limits = limits;
    RevoluteFlags |= NX_RJF_LIMIT_ENABLED;
}

// 829fb7e0
bool RevoluteJoint::GetLimits(NxJointLimitPairDesc& limits) const
{
    limits = Limits;
    return RevoluteFlags & NX_RJF_LIMIT_ENABLED;
}

// 829fb810
void RevoluteJoint::SetMotor(const NxMotorDesc& motor)
{
    Motor = motor;
    RevoluteFlags |= NX_RJF_MOTOR_ENABLED;
    InvalidateConstraints();
}

// 829fb848
bool RevoluteJoint::GetMotor(NxMotorDesc& motor) const
{
    motor = Motor;
    return RevoluteFlags & NX_RJF_MOTOR_ENABLED;
}

// 829fb870
void RevoluteJoint::SetSpring(const NxSpringDesc& spring)
{
    Spring = spring;
    RevoluteFlags |= NX_RJF_SPRING_ENABLED;
    InvalidateConstraints();
}

// 829fb8a8
bool RevoluteJoint::GetSpring(NxSpringDesc& spring) const
{
    spring = Spring;
    return RevoluteFlags & NX_RJF_SPRING_ENABLED;
}

// 829fb648
void RevoluteJoint::SetRevoluteProjection(NxReal distance, NxReal angle)
{
    ProjectionDistance = distance;
    ProjectionCos = std::cos(angle);
    ProjectionSin = std::sin(angle);
}

// 829fd108
void RevoluteJoint::GetRevoluteProjection(NxReal& distance, NxReal& angle) const
{
    distance = ProjectionDistance;
    if (!(ProjectionCos < 1.0f))
        angle = 0.0f;
    else if (ProjectionCos > -1.0f)
        angle = std::acos(ProjectionCos);
    else
        angle = 3.141592741f;
}

// 829fc540
void RevoluteJoint::InvalidateConstraints()
{
    if (Rows[0])
        PxdJointAxesRelease(Rows[0]);
    Rows[0] = 0;
    ReleaseRow(Rows[1]);
    JointSim::InvalidateConstraints();
}

NxReal RevoluteJoint::GetAngleBetween(const NxQuat& rotation0, const NxQuat& rotation1) const
{
    const NxVec3 normal0 = Bodies[0] ? Rotate(rotation0, Normal[0]) : Normal[0];
    const NxVec3 binormal0 = Bodies[0] ? Rotate(rotation0, Binormal[0]) : Binormal[0];
    const NxVec3 normal1 = Bodies[1] ? Rotate(rotation1, Normal[1]) : Normal[1];
    const NxReal cosine = normal1.Dot(normal0);
    NxReal angle;
    if (!(cosine < 1.0f))
        angle = 0.0f;
    else if (cosine > -1.0f)
        angle = std::acos(cosine);
    else
        angle = Pi;
    return normal1.Dot(binormal0) < 0.0f ? -angle : angle;
}

// 829fb8d0
NxReal RevoluteJoint::GetCurrentAngle()
{
    UpdateFrames();
    return GetAngleBetween(GetBodyRotation(Bodies[0]), GetBodyRotation(Bodies[1]));
}

// 829fbbd8: the rotations of the last finished step.
NxReal RevoluteJoint::GetAngle() const
{
    const_cast<RevoluteJoint*>(this)->UpdateFrames();
    return GetAngleBetween(Bodies[0] ? Bodies[0]->PreviousRotation : NxQuat(), Bodies[1] ? Bodies[1]->PreviousRotation : NxQuat());
}

// 829fc5a8
void RevoluteJoint::UpdateConstraints(NxReal)
{
    if (Rows[0])
        return;
    PxdJointDesc desc;
    desc.body[0] = Bodies[0] ? Bodies[0]->LowLevelBody : 0;
    desc.body[1] = Bodies[1] ? Bodies[1]->LowLevelBody : 0;
    desc.anchor0 = Anchor[0];
    desc.anchor1 = Anchor[1];
    desc.frame0 = GetAxesRotation(Axis[0], Normal[0]);
    desc.frame1 = GetAxesRotation(Axis[1], Normal[1]);
    desc.maxForce = MaxForce;
    desc.maxTorque = MaxTorque;
    desc.forceLimited = MaxForce < NX_MAX_REAL || MaxTorque < NX_MAX_REAL;
    // the turn about the axis is the twist.
    u32 twist = PXD_MOTION_FREE;
    if (RevoluteFlags & NX_RJF_LIMIT_ENABLED)
    {
        const NxReal low = Limits.low.value;
        if (low < Limits.high.value)
        {
            // the low level counts the angle the other way.
            twist = PXD_MOTION_LIMITED;
            desc.value.twistHigh = -low;
            desc.value.twistLow = -Limits.high.value;
            desc.restitution.twistHigh = Limits.low.restitution;
            desc.restitution.twistLow = Limits.high.restitution;
        }
        else
        {
            twist = PXD_MOTION_LOCKED;
            NxQuat turn;
            turn.x = std::sin(low * -0.5f);
            turn.w = std::cos(low * -0.5f);
            desc.frame0 = MultiplyQuat(desc.frame0, turn);
        }
    }
    for (int axis = 0; axis < 6; ++axis)
        desc.motion |= PxdAxisBits(axis == 3 ? twist : PXD_MOTION_LOCKED, axis);
    Rows[0] = PxdJointAxesCreate(OwnerScene->LowLevel, desc);
}

void RevoluteJoint::CreateDrive(PxdConstraintDesc& desc, const NxVec3& axis1)
{
    desc.type = PXD_CONSTRAINT_ANGULAR;
    desc.body[0] = Bodies[0] ? Bodies[0]->LowLevelBody : 0;
    desc.body[1] = Bodies[1] ? Bodies[1]->LowLevelBody : 0;
    desc.axis[0] = Axis[0];
    desc.axis[1] = axis1;
    Rows[1] = PxdConstraintCreate(OwnerScene->LowLevel, desc);
}

// 829fcb28: the motor or the spring is updated together with the limit planes.
void RevoluteJoint::UpdateLimitPlanes(NxReal timeStep)
{
    JointSim::UpdateLimitPlanes(timeStep);
    const bool motor = (RevoluteFlags & NX_RJF_MOTOR_ENABLED) && Motor.maxForce != 0.0f;
    const bool spring = (RevoluteFlags & NX_RJF_SPRING_ENABLED) && (Spring.spring != 0.0f || Spring.damper != 0.0f);
    if (!motor && !spring)
    {
        ReleaseRow(Rows[1]);
        return;
    }
    NxVec3 axis;
    GetWorldAxis(axis);
    const NxVec3 axis1 = ToLocalAxis(Bodies[1], axis);
    if (motor)
    {
        if (Rows[1])
        {
            PxdConstraintSetVec3(Rows[1], PXD_CONSTRAINT_AXIS_1, axis1);
            return;
        }
        PxdConstraintDesc desc;
        desc.velocity = Motor.velTarget;
        // a motor that spins freely never brakes.
        desc.minForce = Motor.freeSpin && Motor.velTarget > 0.0f ? 0.0f : -Motor.maxForce;
        desc.maxForce = Motor.freeSpin && Motor.velTarget < 0.0f ? 0.0f : Motor.maxForce;
        CreateDrive(desc, axis1);
        return;
    }
    NxReal error = GetCurrentAngle() - Spring.targetValue;
    if (!(std::fabs(error) <= Pi))
    {
        const NxReal other = 2.0f * Pi - std::fabs(error);
        error = error < 0.0f ? other : -other;
    }
    if (Rows[1])
    {
        PxdConstraintSetVec3(Rows[1], PXD_CONSTRAINT_AXIS_1, axis1);
        PxdConstraintSetFloat(Rows[1], PXD_CONSTRAINT_LINEAR_OFFSET, error);
        return;
    }
    PxdConstraintDesc desc;
    desc.offset = error;
    desc.spring = Spring.spring;
    desc.damping = Spring.damper;
    desc.minForce = -NX_MAX_REAL;
    desc.maxForce = NX_MAX_REAL;
    desc.forceLimited = MaxTorque < NX_MAX_REAL;
    CreateDrive(desc, axis1);
}

// 829fbee0
void RevoluteJoint::ProjectBody(Body* body)
{
    UpdateFrames();
    const int index = body == Bodies[1] ? 1 : 0;
    const Pose pose = body->MassPose;
    Pose projected = pose;
    bool moved = false;

    NxVec3 delta;
    GetWorldDelta(Anchor[0], Anchor[1], delta);
    const NxReal distanceSquared = delta.Dot(delta);
    if (distanceSquared < ProjectionDistance * ProjectionDistance)
        delta = NxVec3(0.0f, 0.0f, 0.0f);
    else
    {
        if (body == Bodies[0])
            delta = delta * -1.0f;
        if (distanceSquared != 0.0f)
        {
            const NxReal distance = std::sqrt(distanceSquared);
            delta = delta * ((distance - ProjectionDistance) / distance);
        }
        projected.p = delta + projected.p;
        moved = true;
    }

    const NxVec3 axis[2] = {ToWorldAxis(Bodies[0], Axis[0]), ToWorldAxis(Bodies[1], Axis[1])};
    const NxReal cosine = axis[0].Dot(axis[1]);
    if (!(cosine >= ProjectionCos))
    {
        // turn the axis of the body to the edge of the allowed cone, about the anchor.
        const NxVec3 anchor = pose.Transform(Anchor[index]) + delta;
        const NxVec3& own = axis[body == Bodies[0] ? 0 : 1];
        const NxVec3& other = axis[body == Bodies[0] ? 1 : 0];
        const NxReal scale = 1.0f / std::sqrt(1.0f - cosine * cosine);
        const NxVec3 target = other * ProjectionCos + (own - other * cosine) * scale * ProjectionSin;
        const NxReal turnCosine = own.Dot(target);
        NxQuat turn;
        if (turnCosine > -1.0f)
        {
            const NxReal length = std::sqrt((turnCosine + 1.0f) * 2.0f);
            const NxVec3 vector = own.Cross(target) * (1.0f / length);
            turn.x = vector.x;
            turn.y = vector.y;
            turn.z = vector.z;
            turn.w = length * 0.5f;
        }
        NxQuat q = MultiplyQuat(turn, pose.q);
        const NxReal length = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
        if (length != 0.0f)
        {
            const NxReal inverse = 1.0f / length;
            q.x *= inverse;
            q.y *= inverse;
            q.z *= inverse;
            q.w *= inverse;
        }
        projected.q = q;
        projected.p = anchor - Rotate(q, Anchor[index]);
        moved = true;
    }
    if (moved)
        body->SetMassPose(projected.p, projected.q);
}
