#include "JointRows.h"

// 82a02bd8
D6Joint::D6Joint(const JointCoreDesc& desc, const D6CoreDesc& d6) : JointSim(desc), D6(d6)
{
    Constraints = &AxesConstraint;
    ConstraintCount = 1;
    CompoundCount = 1;
    ProjectionMode = d6.projectionMode;
    D6Joint::OnFramesChanged();
}

// 82a013d8
void D6Joint::LoadFromDesc(const JointCoreDesc& desc, const D6CoreDesc& d6)
{
    LoadBase(desc);
    D6 = d6;
    ProjectionMode = d6.projectionMode;
    OnFramesChanged();
    InvalidateConstraints();
}

// 82a01fe8
void D6Joint::InvalidateConstraints()
{
    if (AxesConstraint)
        PxdJointAxesRelease(AxesConstraint);
    AxesConstraint = 0;
    JointSim::InvalidateConstraints();
}

// 82a030a0
void D6Joint::SetLinearMotion(int axis, NxD6JointMotion motion)
{
    D6.linearMotion[axis] = motion;
    InvalidateConstraints();
}

// 82a030c0
void D6Joint::SetAngularMotion(int axis, NxD6JointMotion motion)
{
    D6.angularMotion[axis] = motion;
    InvalidateConstraints();
}

// 82a030e0
void D6Joint::SetLinearLimit(const NxJointLimitSoftDesc& limit)
{
    D6.linearLimit = limit;
    InvalidateConstraints();
}

// 82a03118
void D6Joint::SetSwing1Limit(const NxJointLimitSoftDesc& limit)
{
    D6.swing1Limit = limit;
    InvalidateConstraints();
}

// 82a03150
void D6Joint::SetSwing2Limit(const NxJointLimitSoftDesc& limit)
{
    D6.swing2Limit = limit;
    InvalidateConstraints();
}

// 82a03188
void D6Joint::SetTwistLimit(const NxJointLimitSoftPairDesc& limit)
{
    D6.twistLimit = limit;
    InvalidateConstraints();
}

// 82a031c0
void D6Joint::SetLinearDrive(int axis, const NxJointDriveDesc& drive)
{
    D6.linearDrive[axis] = drive;
    InvalidateConstraints();
}

// 82a03200
void D6Joint::SetSwingDrive(const NxJointDriveDesc& drive)
{
    D6.swingDrive = drive;
    InvalidateConstraints();
}

// 82a03230
void D6Joint::SetTwistDrive(const NxJointDriveDesc& drive)
{
    D6.twistDrive = drive;
    InvalidateConstraints();
}

// 82a03260
void D6Joint::SetSlerpDrive(const NxJointDriveDesc& drive)
{
    D6.slerpDrive = drive;
    InvalidateConstraints();
}

// 82a03290
void D6Joint::SetFlags(u32 flags)
{
    D6.flags = flags;
    InvalidateConstraints();
}

void D6Joint::UpdateDrivePose()
{
    if (AxesConstraint)
        PxdJointAxesSetPose(AxesConstraint, PXD_JOINT_DRIVE_POSE, {D6.drivePosition, D6.driveOrientation});
}

void D6Joint::UpdateDriveVelocity()
{
    if (AxesConstraint)
        PxdJointAxesSetVelocity(AxesConstraint, PXD_JOINT_DRIVE_VELOCITY, {D6.driveLinearVelocity, D6.driveAngularVelocity});
}

// 82a01758
void D6Joint::SetDrivePosition(const NxVec3& position)
{
    D6.drivePosition = position;
    UpdateDrivePose();
}

// 82a017f8
void D6Joint::SetDriveOrientation(const NxQuat& orientation)
{
    D6.driveOrientation = orientation;
    UpdateDrivePose();
}

// 82a032a8
void D6Joint::SetDrivePose(const NxVec3& position, const NxQuat& orientation)
{
    D6.drivePosition = position;
    D6.driveOrientation = orientation;
    UpdateDrivePose();
}

// 82a016d0
void D6Joint::SetDriveLinearVelocity(const NxVec3& velocity)
{
    D6.driveLinearVelocity = velocity;
    UpdateDriveVelocity();
}

// 82a01648
void D6Joint::SetDriveAngularVelocity(const NxVec3& velocity)
{
    D6.driveAngularVelocity = velocity;
    UpdateDriveVelocity();
}

// 82a03368
void D6Joint::SetDriveVelocity(const NxVec3& linear, const NxVec3& angular)
{
    D6.driveLinearVelocity = linear;
    D6.driveAngularVelocity = angular;
    UpdateDriveVelocity();
}

// 82a03070
void D6Joint::SetD6Projection(NxReal distance, NxReal angle)
{
    D6.projectionDistance = distance;
    D6.projectionAngle = angle;
}

// 82a03408
void D6Joint::SetGearRatio(NxReal ratio)
{
    D6.gearRatio = ratio;
    if (AxesConstraint)
        PxdJointAxesSetFloat(AxesConstraint, PXD_JOINT_GEAR_RATIO, ratio);
}

// 82a02ff8
void D6Joint::GetDrivePose(NxVec3& position, NxQuat& orientation) const
{
    position = D6.drivePosition;
    orientation = D6.driveOrientation;
}

// 82a03038
void D6Joint::GetDriveVelocity(NxVec3& linear, NxVec3& angular) const
{
    linear = D6.driveLinearVelocity;
    angular = D6.driveAngularVelocity;
}

// 82a03080
void D6Joint::GetD6Projection(NxReal& distance, NxReal& angle) const
{
    distance = D6.projectionDistance;
    angle = D6.projectionAngle;
}

// 82a018a0
void D6Joint::OnFramesChanged()
{
    NxD6JointMotion& twist = D6.angularMotion[0];
    NxD6JointMotion& swing1 = D6.angularMotion[1];
    NxD6JointMotion& swing2 = D6.angularMotion[2];
    // a hard limit without any room is a locked axis.
    const auto lockIfClosed = [](NxD6JointMotion& motion, const NxJointLimitSoftDesc& limit) {
        if (motion == NX_D6JOINT_MOTION_LIMITED && limit.value == 0.0f && limit.spring == 0.0f)
            motion = NX_D6JOINT_MOTION_LOCKED;
    };
    if (D6.twistLimit.high.value == 0.0f && D6.twistLimit.high.spring == 0.0f)
        lockIfClosed(twist, D6.twistLimit.low);
    lockIfClosed(swing1, D6.swing1Limit);
    lockIfClosed(swing2, D6.swing2Limit);

    ProjectionTanQuarter = std::tan(D6.projectionAngle * 0.25f);
    if (twist == NX_D6JOINT_MOTION_LIMITED)
    {
        TwistLowTanQuarter = std::tan(D6.twistLimit.low.value * 0.25f);
        TwistHighTanQuarter = std::tan(D6.twistLimit.high.value * 0.25f);
    }
    if (swing1 == NX_D6JOINT_MOTION_LIMITED)
    {
        Swing1TanHalf = std::tan(D6.swing1Limit.value * 0.5f);
        Swing1TanQuarter = std::tan(D6.swing1Limit.value * 0.25f);
    }
    if (swing2 == NX_D6JOINT_MOTION_LIMITED)
    {
        Swing2TanHalf = std::tan(D6.swing2Limit.value * 0.5f);
        Swing2TanQuarter = std::tan(D6.swing2Limit.value * 0.25f);
    }
    HasAngularLimit = HasLinearLimit = false;
    bool isLocked = true;
    for (int i = 0; i < 3; ++i)
    {
        HasAngularLimit |= D6.angularMotion[i] == NX_D6JOINT_MOTION_LIMITED;
        HasLinearLimit |= D6.linearMotion[i] == NX_D6JOINT_MOTION_LIMITED;
        isLocked &= D6.angularMotion[i] == NX_D6JOINT_MOTION_LOCKED && D6.linearMotion[i] == NX_D6JOINT_MOTION_LOCKED;
    }
    AllLocked = isLocked && Bodies[0] && Bodies[1];
    if (AllLocked)
    {
        const NxQuat turn = MultiplyQuat(GetAxesRotation(Axis[0], Normal[0]), Conjugate(GetAxesRotation(Axis[1], Normal[1])));
        LockedAnchor = Anchor[0] + Rotate(turn, Anchor[1] * -1.0f);
    }
    InvalidateConstraints();
}

// 82a02030
void D6Joint::UpdateConstraints(NxReal)
{
    if (AxesConstraint)
        return;
    PxdJointDesc desc;
    desc.body[0] = Bodies[0] ? Bodies[0]->LowLevelBody : 0;
    desc.body[1] = Bodies[1] ? Bodies[1]->LowLevelBody : 0;
    desc.anchor0 = AllLocked ? LockedAnchor : Anchor[0];
    desc.anchor1 = AllLocked ? NxVec3(0.0f, 0.0f, 0.0f) : Anchor[1];
    desc.frame0 = GetAxesRotation(Axis[0], Normal[0]);
    desc.frame1 = GetAxesRotation(Axis[1], Normal[1]);
    const auto toLowLevel = [](NxD6JointMotion motion) -> u32 {
        return motion == NX_D6JOINT_MOTION_LOCKED ? PXD_MOTION_LOCKED : motion == NX_D6JOINT_MOTION_LIMITED ? PXD_MOTION_LIMITED : PXD_MOTION_FREE;
    };
    for (int i = 0; i < 3; ++i)
        desc.motion |= PxdAxisBits(toLowLevel(D6.linearMotion[i]), i) | PxdAxisBits(toLowLevel(D6.angularMotion[i]), 3 + i);

    const auto setLimits = [this](PxdJointLimits& limits, NxReal NxJointLimitSoftDesc::* member) {
        limits = {D6.linearLimit.*member, D6.swing1Limit.*member, D6.swing2Limit.*member, D6.twistLimit.high.*member, D6.twistLimit.low.*member};
    };
    setLimits(desc.value, &NxJointLimitSoftDesc::value);
    setLimits(desc.spring, &NxJointLimitSoftDesc::spring);
    setLimits(desc.damping, &NxJointLimitSoftDesc::damping);
    setLimits(desc.restitution, &NxJointLimitSoftDesc::restitution);

    const NxJointDriveDesc* const drives[6] = {&D6.linearDrive[0], &D6.linearDrive[1], &D6.linearDrive[2],
                                               &D6.twistDrive, &D6.swingDrive, &D6.slerpDrive};
    for (int i = 0; i < 6; ++i)
    {
        if (i != 5 || (D6.flags & NX_D6JOINT_SLERP_DRIVE))
            desc.drives |= PxdAxisBits(drives[i]->driveType, i);
        desc.driveSpring[i] = drives[i]->spring;
        desc.driveDamping[i] = drives[i]->damping;
        desc.driveForceLimit[i] = drives[i]->forceLimit;
    }
    desc.gearRatio = D6.flags & NX_D6JOINT_GEAR_ENABLED ? D6.gearRatio : 0.0f;
    desc.drivePosition = D6.drivePosition;
    desc.driveOrientation = D6.driveOrientation;
    desc.driveLinearVelocity = D6.driveLinearVelocity;
    desc.driveAngularVelocity = D6.driveAngularVelocity;
    desc.maxForce = MaxForce;
    desc.maxTorque = MaxTorque;
    desc.forceLimited = MaxForce < NX_MAX_REAL || MaxTorque < NX_MAX_REAL;
    AxesConstraint = PxdJointAxesCreate(OwnerScene->LowLevel, desc);
}

// 82a01f28
void SplitSwingTwist(const NxQuat& rotation, NxQuat& swing, NxQuat& twist)
{
    const NxReal length = std::sqrt(rotation.x * rotation.x + rotation.w * rotation.w);
    twist.x = twist.y = twist.z = 0.0f;
    twist.w = 1.0f;
    swing = rotation;
    if (length == 0.0f)
        return;
    const NxReal inverse = 1.0f / length;
    swing.x = 0.0f;
    swing.y = (rotation.y * rotation.w - rotation.z * rotation.x) * inverse;
    swing.z = (rotation.z * rotation.w + rotation.y * rotation.x) * inverse;
    swing.w = length;
    twist.x = rotation.x * inverse;
    twist.w = rotation.w * inverse;
}

namespace
{
// tan(a + b) from tan(a) and tan(b), zero at the pole.
NxReal AddTangents(NxReal a, NxReal b)
{
    const NxReal divisor = 1.0f - a * b;
    return divisor == 0.0f ? 0.0f : (a + b) / divisor;
}

// the sine and cosine of half an angle from the tangent of a quarter of it.
struct HalfAngle
{
    explicit HalfAngle(NxReal tanQuarter)
    {
        const NxReal square = tanQuarter * tanQuarter;
        const NxReal scale = 1.0f / (square + 1.0f);
        sine = scale * tanQuarter * 2.0f;
        cosine = (1.0f - square) * scale;
    }

    NxReal sine;
    NxReal cosine;
};

// keeps a turn about one axis inside the limits. the angles are tangents of a quarter.
bool ClampTurn(NxReal& component, NxReal& w, NxReal low, NxReal high)
{
    const NxReal current = component / (w + 1.0f);
    if (current >= low && current <= high)
        return false;
    // the upper limit wins when they cross.
    const HalfAngle half(current > high ? high : low);
    component = half.sine;
    w = half.cosine;
    return true;
}
}

// what the locked and limited axes allow, and then the part the projection leaves.
void D6Joint::ProjectPosition(NxVec3& position) const
{
    NxReal* const current[3] = {&position.x, &position.y, &position.z};
    NxReal allowed[3];
    for (int i = 0; i < 3; ++i)
        allowed[i] = D6.linearMotion[i] == NX_D6JOINT_MOTION_LIMITED ? *current[i] : 0.0f;
    if (D6.linearLimit.spring == 0.0f)
    {
        const NxReal limit = D6.linearLimit.value;
        const NxReal square = allowed[0] * allowed[0] + allowed[1] * allowed[1] + allowed[2] * allowed[2];
        if (square > limit * limit)
        {
            const NxReal scale = limit / std::sqrt(square);
            for (NxReal& value : allowed)
                value *= scale;
        }
    }
    for (int i = 0; i < 3; ++i)
        if (D6.linearMotion[i] == NX_D6JOINT_MOTION_FREE)
            allowed[i] = *current[i];
    const NxVec3 delta = NxVec3(allowed[0], allowed[1], allowed[2]) - position;
    const NxReal square = delta.Dot(delta);
    if (square > D6.projectionDistance * D6.projectionDistance)
    {
        const NxReal distance = std::sqrt(square);
        position += delta * ((distance - D6.projectionDistance) / distance);
    }
}

void D6Joint::ProjectTwist(NxQuat& twist) const
{
    if (D6.angularMotion[0] == NX_D6JOINT_MOTION_FREE)
        return;
    const NxReal slack = ProjectionTanQuarter;
    NxReal low = -slack;
    NxReal high = slack;
    if (D6.angularMotion[0] == NX_D6JOINT_MOTION_LIMITED)
    {
        // a soft limit is not projected, only half a turn is.
        low = D6.twistLimit.low.spring == 0.0f ? AddTangents(TwistLowTanQuarter, -slack) : -1.0f;
        high = D6.twistLimit.high.spring == 0.0f ? AddTangents(TwistHighTanQuarter, slack) : 1.0f;
    }
    // the split already gives a unit turn about x.
    if (ClampTurn(twist.x, twist.w, low, high))
        twist.y = twist.z = 0.0f;
}

void D6Joint::ProjectSwing(NxQuat& swing) const
{
    const NxD6JointMotion motion1 = D6.angularMotion[1];
    const NxD6JointMotion motion2 = D6.angularMotion[2];
    const NxReal slack = ProjectionTanQuarter;
    const bool hard1 = D6.swing1Limit.spring == 0.0f;
    const bool hard2 = D6.swing2Limit.spring == 0.0f;
    // the swing about the axis between y and z stays below a limit.
    const auto clampCone = [&](NxReal limit) {
        const NxReal length = std::sqrt(swing.y * swing.y + swing.z * swing.z);
        if (length / (swing.w + 1.0f) <= limit)
            return;
        const HalfAngle half(limit);
        const NxReal scale = half.sine / length;
        swing.x = 0.0f;
        swing.y *= scale;
        swing.z *= scale;
        swing.w = half.cosine;
    };
    // one axis is locked: only the turn about the other one stays.
    const auto keepTurn = [&](NxReal& kept, NxReal& dropped, bool limited, NxReal tanQuarter) {
        const NxReal length = std::sqrt(swing.w * swing.w + kept * kept);
        if (length == 0.0f)
            return;
        const NxReal scale = 1.0f / length;
        kept *= scale;
        swing.w *= scale;
        dropped = 0.0f;
        swing.x = 0.0f;
        if (limited)
        {
            const NxReal limit = AddTangents(tanQuarter, slack);
            ClampTurn(kept, swing.w, -limit, limit);
        }
    };

    if (motion1 == NX_D6JOINT_MOTION_LOCKED && motion2 == NX_D6JOINT_MOTION_LOCKED)
        clampCone(slack);
    else if (motion1 == NX_D6JOINT_MOTION_LOCKED)
        keepTurn(swing.z, swing.y, motion2 == NX_D6JOINT_MOTION_LIMITED && hard2, Swing2TanQuarter);
    else if (motion2 == NX_D6JOINT_MOTION_LOCKED)
        keepTurn(swing.y, swing.z, motion1 == NX_D6JOINT_MOTION_LIMITED && hard1, Swing1TanQuarter);
    else if (motion1 == NX_D6JOINT_MOTION_LIMITED && motion2 == NX_D6JOINT_MOTION_LIMITED && hard1 && hard2)
    {
        const NxReal y2 = swing.y * swing.y;
        const NxReal z2 = swing.z * swing.z;
        const NxReal sum = y2 + z2;
        if (sum == 0.0f)
            return;
        // the limit of the ellipse in the direction of the swing.
        const NxReal limit = Swing1TanQuarter * Swing2TanQuarter / ((Swing1TanQuarter * z2 + Swing2TanQuarter * y2) * (1.0f / sum));
        clampCone(AddTangents(limit, slack));
    }
}

// 82a03570: moves one body so that the joint is only wrong by what the projection allows.
void D6Joint::ProjectBody(Body* body)
{
    UpdateFrames();
    if (ProjectionMode == NX_JPM_NONE)
        return;
    const Pose local[2] = {{GetAxesRotation(Axis[0], Normal[0]), AllLocked ? LockedAnchor : Anchor[0]},
        {GetAxesRotation(Axis[1], Normal[1]), AllLocked ? NxVec3(0.0f, 0.0f, 0.0f) : Anchor[1]}};
    Pose frame[2];
    for (int i = 0; i < 2; ++i)
        frame[i] = {MultiplyQuat(GetBodyRotation(Bodies[i]), local[i].q), ToWorld(Bodies[i], local[i].p)};

    Pose relative = Multiply(Inverse(frame[0]), frame[1]);
    if (!(relative.q.w >= 0.0f))
    {
        relative.q.x *= -1.0f;
        relative.q.y *= -1.0f;
        relative.q.z *= -1.0f;
        relative.q.w *= -1.0f;
    }
    ProjectPosition(relative.p);
    NxQuat swing;
    NxQuat twist;
    SplitSwingTwist(relative.q, swing, twist);
    ProjectTwist(twist);
    ProjectSwing(swing);
    relative.q = MultiplyQuat(swing, twist);

    Pose projected = body == Bodies[1] ? Multiply(Multiply(frame[0], relative), Inverse(local[1]))
                                       : Multiply(Multiply(frame[1], Inverse(relative)), Inverse(local[0]));
    NxQuat& q = projected.q;
    const NxReal length = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (length != 0.0f)
    {
        const NxReal inverse = 1.0f / length;
        q.x *= inverse;
        q.y *= inverse;
        q.z *= inverse;
        q.w *= inverse;
    }
    body->SetMassPose(projected.p, projected.q);
}
