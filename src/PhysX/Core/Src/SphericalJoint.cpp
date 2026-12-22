#include "JointRows.h"

// 829fd6d8
SphericalJoint::SphericalJoint(const JointCoreDesc& desc, const SphericalCoreDesc& spherical) : JointSim(desc), Spherical(spherical)
{
    Constraints = Rows;
    ConstraintCount = 4;
    CompoundCount = 1;
    ProjectionMode = spherical.projectionMode;
    UpdateSwing();
}

void SphericalJoint::UpdateSwing()
{
    const NxVec3& axis = Spherical.swingAxis;
    SwingCos = std::cos(Spherical.swingLimit.value);
    MassSwingAxis = Normal[0] * axis.x + Binormal[0] * axis.y + Axis[0] * axis.z;
}

// 829fd370
void SphericalJoint::LoadFromDesc(const JointCoreDesc& desc, const SphericalCoreDesc& spherical)
{
    LoadBase(desc);
    Spherical = spherical;
    ProjectionMode = spherical.projectionMode;
    UpdateSwing();
    InvalidateConstraints();
}

// 829fd520
void SphericalJoint::InvalidateConstraints()
{
    JointSim::InvalidateConstraints();
    if (Rows[0])
        PxdJointAxesRelease(Rows[0]);
    Rows[0] = 0;
    for (int i = 1; i < 4; ++i)
        ReleaseRow(Rows[i]);
}

// 829fd280
void SphericalJoint::SetSwingLimit(const NxJointLimitDesc& limit)
{
    Spherical.swingLimit = limit;
    SwingCos = std::cos(limit.value);
    InvalidateConstraints();
}

// 829fd938
void SphericalJoint::SetTwistLimit(const NxJointLimitPairDesc& limit)
{
    Spherical.twistLimit = limit;
    InvalidateConstraints();
}

// 829fd9b8
void SphericalJoint::SetTwistSpring(const NxSpringDesc& spring)
{
    Spherical.twistSpring = spring;
    InvalidateConstraints();
}

// 829fd9e8
void SphericalJoint::SetSwingSpring(const NxSpringDesc& spring)
{
    Spherical.swingSpring = spring;
    InvalidateConstraints();
}

// 829fda18
void SphericalJoint::SetJointSpring(const NxSpringDesc& spring)
{
    Spherical.jointSpring = spring;
    InvalidateConstraints();
}

// 829fd2e8
void SphericalJoint::SetSwingAxis(const NxVec3& axis)
{
    Spherical.swingAxis = axis;
    UpdateSwing();
    InvalidateConstraints();
}

// 829fdac8
void SphericalJoint::SetSphericalProjectionDistance(NxReal distance)
{
    Spherical.projectionDistance = distance;
    InvalidateConstraints();
}

// 829fd918
void SphericalJoint::SetFlags(u32 flags)
{
    Spherical.flags = flags;
    InvalidateConstraints();
}

// 829fdf90
void SphericalJoint::UpdateConstraints(NxReal)
{
    if (Rows[0])
        return;
    const u32 flags = Spherical.flags;
    PxdJointDesc desc;
    desc.body[0] = Bodies[0] ? Bodies[0]->LowLevelBody : 0;
    desc.body[1] = Bodies[1] ? Bodies[1]->LowLevelBody : 0;
    desc.anchor0 = Anchor[0];
    desc.anchor1 = Anchor[1];
    if (flags & (NX_SJF_TWIST_LIMIT_ENABLED | NX_SJF_SWING_LIMIT_ENABLED))
    {
        // the limits are measured from the swing axis.
        const NxVec3& axis = MassSwingAxis;
        const NxVec3& side = std::fabs(axis.Dot(Normal[0])) > 0.999f ? Axis[0] : Normal[0];
        NxVec3 binormal = axis.Cross(side);
        binormal.Normalize();
        NxVec3 normal = binormal.Cross(axis);
        normal.Normalize();
        desc.frame0 = GetAxesRotation(axis, normal, binormal);
    }
    else
        desc.frame0 = GetAxesRotation(Axis[0], Normal[0]);
    desc.frame1 = GetAxesRotation(Axis[1], Normal[1]);

    u32 linear = PXD_MOTION_LOCKED;
    if (flags & NX_SJF_JOINT_SPRING_ENABLED)
    {
        linear = PXD_MOTION_LIMITED;
        desc.spring.linear = Spherical.jointSpring.spring;
        desc.damping.linear = Spherical.jointSpring.damper;
        desc.value.linear = 0.0f;
    }
    u32 swing = PXD_MOTION_FREE;
    if (flags & NX_SJF_SWING_LIMIT_ENABLED)
    {
        const NxJointLimitDesc& limit = Spherical.swingLimit;
        swing = PXD_MOTION_LOCKED;
        if (limit.value > 0.0f)
        {
            swing = PXD_MOTION_LIMITED;
            desc.value.swing1 = desc.value.swing2 = limit.value;
            desc.restitution.swing1 = desc.restitution.swing2 = limit.restitution;
        }
    }
    u32 twist = PXD_MOTION_FREE;
    if (flags & NX_SJF_TWIST_LIMIT_ENABLED)
    {
        const NxJointLimitPairDesc& limit = Spherical.twistLimit;
        if (limit.low.value < limit.high.value)
        {
            // the low level counts the angle the other way.
            twist = PXD_MOTION_LIMITED;
            desc.value.twistHigh = -limit.low.value;
            desc.value.twistLow = -limit.high.value;
            desc.restitution.twistHigh = limit.low.restitution;
            desc.restitution.twistLow = limit.high.restitution;
        }
        else
        {
            twist = PXD_MOTION_LOCKED;
            NxQuat turn;
            turn.x = std::sin(limit.low.value * -0.5f);
            turn.w = std::cos(limit.low.value * -0.5f);
            desc.frame0 = MultiplyQuat(desc.frame0, turn);
        }
    }
    const u32 motion[6] = {linear, linear, linear, twist, swing, swing};
    for (int axis = 0; axis < 6; ++axis)
        desc.motion |= PxdAxisBits(motion[axis], axis);

    if (flags & NX_SJF_SWING_SPRING_ENABLED)
    {
        desc.driveSpring[4] = Spherical.swingSpring.spring;
        desc.driveDamping[4] = Spherical.swingSpring.damper;
        desc.drives |= PxdAxisBits(1, 4);
    }
    if (flags & NX_SJF_TWIST_SPRING_ENABLED)
    {
        const NxReal half = Spherical.twistSpring.targetValue * 0.5f;
        desc.driveSpring[3] = Spherical.twistSpring.spring;
        desc.driveDamping[3] = Spherical.twistSpring.damper;
        desc.driveOrientation.x = std::sin(half);
        desc.driveOrientation.w = std::cos(half);
        desc.drives |= PxdAxisBits(1, 3);
    }
    desc.maxForce = MaxForce;
    desc.maxTorque = MaxTorque;
    desc.forceLimited = MaxForce < NX_MAX_REAL || MaxTorque < NX_MAX_REAL;
    Rows[0] = PxdJointAxesCreate(OwnerScene->LowLevel, desc);
}

// 829fd580: only the distance of the anchors is projected.
void SphericalJoint::ProjectBody(Body* body)
{
    UpdateFrames();
    const NxReal allowed = Spherical.projectionDistance;
    NxVec3 delta;
    GetWorldDelta(Anchor[0], Anchor[1], delta);
    const NxReal distanceSquared = delta.Dot(delta);
    if (distanceSquared < allowed * allowed)
        return;
    if (body == Bodies[0])
        delta = delta * -1.0f;
    if (distanceSquared != 0.0f)
    {
        const NxReal distance = std::sqrt(distanceSquared);
        delta = delta * ((distance - allowed) / distance);
    }
    body->SetMassPosition(body->MassPose.p + delta);
}

// 829fdb68
NxReal SphericalJoint::GetTwistAngle(NxVec3& halfAxis, NxReal& scale)
{
    UpdateFrames();
    const NxVec3 axis0 = ToWorldAxis(Bodies[0], Axis[0]);
    const NxVec3 normal0 = ToWorldAxis(Bodies[0], Normal[0]);
    const NxVec3 axis1 = ToWorldAxis(Bodies[1], Axis[1]);
    const NxVec3 normal1 = ToWorldAxis(Bodies[1], Normal[1]);
    const NxReal cosine = axis0.Dot(axis1);
    scale = cosine >= 0.0f ? 1.0f : cosine + 1.0f;
    halfAxis = axis0 + axis1;
    halfAxis = halfAxis * (1.0f / std::sqrt(halfAxis.Dot(halfAxis)));
    NxVec3 side = halfAxis.Cross(normal0);
    side.Normalize();
    return -std::atan2(side.Dot(normal1), side.Cross(halfAxis).Dot(normal1));
}
