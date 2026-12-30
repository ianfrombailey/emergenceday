#include "PxsContext.h"

constexpr float Unlimited = 3.40282347e+38f;
constexpr float HalfMargin = 0.05001f;      // how close to a limit its row starts, for tangents of half the angle
constexpr float QuarterMargin = 0.025005f;  // the same for a quarter of the angle
constexpr float LinearMargin = 0.01f;

static float SignOf(float v)
{
    return v >= 0.0f ? 1.0f : -1.0f;
}

static PxcVec3 Negate(const PxcVec3& v)
{
    return {-v.x, -v.y, -v.z};
}

static PxcQuat Negate(const PxcQuat& q)
{
    return {-q.x, -q.y, -q.z, -q.w};
}

static float At(const PxcVec3& v, u32 i)
{
    return (&v.x)[i];
}

// 82a7a478: how the vector part of conj(a) * b changes when b turns around each axis of the world, times two.
static void RotationJacobian(const PxcQuat& a, const PxcQuat& b, PxcVec3 (&axes)[3])
{
    const float s = b.w * a.w - (a.z * b.z + b.y * a.y + a.x * b.x);
    axes[0] = {a.x * b.x * 2.0f + s, b.y * a.x + (b.z * a.w + (a.z * b.w + a.y * b.x)), b.z * a.x + a.z * b.x - b.y * a.w - a.y * b.w};
    axes[1] = {a.y * b.x + b.y * a.x - b.z * a.w - a.z * b.w, b.y * a.y * 2.0f + s, b.x * a.w + (b.y * a.z + (b.z * a.y + a.x * b.w))};
    axes[2] = {a.z * b.x + (a.y * b.w + (b.y * a.w + b.z * a.x)), b.z * a.y + b.y * a.z - b.x * a.w - a.x * b.w, a.z * b.z * 2.0f + s};
}

// 82a7a668: the first axis of the above.
static PxcVec3 RotationJacobianX(const PxcQuat& a, const PxcQuat& b)
{
    PxcVec3 axes[3];
    RotationJacobian(a, b, axes);
    return axes[0];
}

// 82a7a6d8: q is a turn around x followed by one around an axis at right angles to x.
static void SplitSwingTwist(const PxcQuat& q, PxcQuat& swing, PxcQuat& twist)
{
    const float length = std::sqrt(q.x * q.x + q.w * q.w);
    if (length == 0.0f)
    {
        swing = q;
        twist = {0.0f, 0.0f, 0.0f, 1.0f};
        return;
    }
    const float inverse = 1.0f / length;
    swing = {0.0f, (q.w * q.y - q.z * q.x) * inverse, (q.z * q.w + q.x * q.y) * inverse, length};
    twist = {q.x * inverse, 0.0f, 0.0f, inverse * q.w};
}

// 82a7a7a8: the shortest rotation from one direction to another.
static PxcQuat RotationBetween(const PxcVec3& from, const PxcVec3& to)
{
    const float dot = to.y * from.y + (from.x * to.x + from.z * to.z);
    if (!(dot > -1.0f))
        return {0.0f, 0.0f, 0.0f, 1.0f};
    const PxcVec3 axis = PxcCross(from, to);
    const float s = std::sqrt((dot + 1.0f) * 2.0f);
    const float inverse = 1.0f / s;
    return {axis.x * inverse, axis.y * inverse, axis.z * inverse, s * 0.5f};
}

// 82a6fab0
PxsJoint* PxsDynamicsContext::CreateConstraint(const PxsJointDesc& desc)
{
    PxsJoint* joint = Joints.Get();
    if (joint)
        joint->Initialize(desc);
    return joint;
}

// 82a79d00
void PxsJoint::JointForce::Update(const PxsSolverRow& row)
{
    if (row.Type == PXS_ROW_AXIS)
        Linear = PxcAddScaled(Linear, row.LinearA, row.Impulse);
    else if (row.Type == PXS_ROW_ANGULAR)
        Angular = PxcAddScaled(Angular, row.LinearA, row.Impulse);
    if (row.Enabled & 8)
        return;
    if ((row.Type == PXS_ROW_AXIS && std::fabs(row.Impulse) >= Joint.MaxLinearForce) ||
        (row.Type == PXS_ROW_ANGULAR && std::fabs(row.Impulse) >= Joint.MaxAngularForce))
        Joint.Broken = 1;
}

// 82a7a008
PxdHandle PxsJoint::GetHandle() const
{
    return PxdMakeHandle(Dynamics->GetContext()->GetIndex(), PXD_HANDLE_JOINT, Index);
}

// 82a7ae68
void PxsJoint::Release()
{
    Link.Unlink();
    Dynamics->ReleaseConstraint(this);
}

// 82a7a0c8: the motions are not shifted to their places, the same for the drives.
u32 PxsJoint::GetMotions() const
{
    u32 motions = 0;
    for (u32 i = 0; i < 6; ++i)
        motions |= Motions[i] & (3u << i);
    return motions;
}

// 82a7a110
void PxsJoint::SetMotions(u32 motions)
{
    for (u32 i = 0; i < 6; ++i)
        Motions[i] = motions >> (i * 2) & 3;
    Changed = 1;
}

// 82a7a160
u32 PxsJoint::GetDrives() const
{
    u32 drives = 0;
    for (u32 i = 0; i < 6; ++i)
        drives |= Drives[i].Flags & (3u << i);
    return drives;
}

// 82a7a1b0
void PxsJoint::SetDrives(u32 drives)
{
    for (u32 i = 0; i < 6; ++i)
        Drives[i].Flags = drives >> (i * 2) & 3;
    Changed = 1;
}

// 82a7aac8
void PxsJoint::Initialize(const PxsJointDesc& desc)
{
    FrameA = desc.FrameA;
    FrameB = desc.FrameB;
    SetMotions(desc.Motions);
    SetDrives(desc.Drives);
    for (u32 i = 0; i < 5; ++i)
        Limits[i] = {desc.LimitValue[i], desc.LimitRestitution[i], desc.LimitSpring[i], desc.LimitDamping[i]};
    for (u32 i = 0; i < 6; ++i)
    {
        Drives[i].Spring = desc.DriveSpring[i];
        Drives[i].Damping = desc.DriveDamping[i];
        Drives[i].MaxForce = desc.DriveMaxForce[i];
    }
    GearRatio = desc.GearRatio;
    DrivePose = desc.DrivePose;
    DriveLinearVelocity = desc.DriveLinearVelocity;
    DriveAngularVelocity = desc.DriveAngularVelocity;
    MaxLinearForce = desc.MaxLinearForce;
    MaxAngularForce = desc.MaxAngularForce;
    ReportForce = desc.ReportForce != 0;
    Broken = 0;
    UpdateModes();
    SetBodies(desc.BodyA, desc.BodyB);
}

// 82a79dc0
void PxsJoint::UpdateModes()
{
    if (!Changed)
        return;
    if (Motions[3] == PXS_JOINT_LIMITED)
    {
        TwistLow = std::tan(Limits[PXS_JOINT_LIMIT_TWIST_LOW].Value * 0.25f);
        TwistHigh = std::tan(Limits[PXS_JOINT_LIMIT_TWIST_HIGH].Value * 0.25f);
    }
    for (u32 i = 0; i < 2; ++i)
    {
        if (Motions[4 + i] != PXS_JOINT_LIMITED)
            continue;
        SwingHalf[i] = std::tan(Limits[PXS_JOINT_LIMIT_SWING1 + i].Value * 0.5f);
        SwingQuarter[i] = std::tan(Limits[PXS_JOINT_LIMIT_SWING1 + i].Value * 0.25f);
    }
    const auto count = [this](u32 first, u32 motion)
    { return static_cast<u8>((Motions[first] == motion) + (Motions[first + 1] == motion) + (Motions[first + 2] == motion)); };
    LockedLinear = count(0, PXS_JOINT_LOCKED);
    LockedAngular = count(3, PXS_JOINT_LOCKED);
    HasLinearLimit = count(0, PXS_JOINT_LIMITED) != 0;
    HasAngularLimit = count(3, PXS_JOINT_LIMITED) != 0;
    HasLinearDrive = Drives[0].Flags || Drives[1].Flags || Drives[2].Flags;
    HasAngularDrive = Drives[3].Flags || Drives[4].Flags || Drives[5].Flags;
    Changed = 0;
}

PxsSolverRow& PxsJoint::AddRow(PxsSolverRows& rows, PxsRowType type)
{
    PxsSolverRow& row = rows.Add(type, SolverA, SolverB);
    row.MinForce = -Unlimited;
    row.Feedback = &Force;
    return row;
}

// the soft side of a limit and its bounce.
void PxsJoint::FinishRow(PxsSolverRow& row, const Limit* limit, float dt)
{
    if (!limit)
        return;
    if (limit->Spring != 0.0f)
        PxsSetRowSpring(row, limit->Spring, limit->Damping, dt);
    if (limit->Restitution > 0.0f)
    {
        const float velocity = row.GetRelativeVelocity();
        if (velocity < Dynamics->GetBounceThreshold())
            row.BounceVelocity = -(limit->Restitution * velocity);
    }
}

// 82a7ae98
void PxsJoint::AddLinear(PxsSolverRows& rows, bool oneSided, const Pose& pose, const PxcVec3& axis, float bias, const Limit* limit, u32 remaining)
{
    PxsSolverRow& row = AddRow(rows, PXS_ROW_AXIS);
    row.Bias = bias;
    row.MaxForce = MaxLinearForce;
    row.MinForce = oneSided ? 0.0f : -MaxLinearForce;
    PxsSetLinearRow(row, pose.ArmA, axis, pose.ArmB, axis);
    row.Remaining = static_cast<u8>(remaining);
    if (oneSided)
        row.Enabled |= 2;
    FinishRow(row, limit, pose.Dt);
}

// 82a7b288
void PxsJoint::AddAngular(PxsSolverRows& rows, bool oneSided, const Pose& pose, const PxcVec3& axis, float bias, const Limit* limit, u32 remaining)
{
    PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
    row.Bias = bias;
    row.MaxForce = MaxAngularForce;
    row.MinForce = oneSided ? 0.0f : -MaxAngularForce;
    PxsSetAngularRow(row, axis, axis);
    row.Remaining = static_cast<u8>(remaining);
    if (oneSided)
        row.Enabled |= 2;
    FinishRow(row, limit, pose.Dt);
}

void PxsJoint::AddAngularRange(PxsSolverRows& rows, const Pose& pose, const PxcVec3& axis, float angle, float low, float high, const Limit& limitLow,
                               const Limit& limitHigh, float margin)
{
    if (angle < low + margin)
        AddAngular(rows, true, pose, Negate(axis), -((low - angle) * pose.InvDt), &limitLow);
    if (angle > high - margin)
        AddAngular(rows, true, pose, axis, (high - angle) * pose.InvDt, &limitHigh);
}

void PxsJoint::AddLinearDrives(PxsSolverRows& rows, const Pose& pose)
{
    for (u32 i = 0; i < 3; ++i)
    {
        const Drive& drive = Drives[i];
        if (Motions[i] == PXS_JOINT_LOCKED || !drive.Flags)
            continue;
        const float velocity = At(DriveLinearVelocity, i);
        const float offset = At(pose.Offset, i);
        const float limit = Limits[PXS_JOINT_LIMIT_LINEAR].Value;
        // a drive does not push on past the limit.
        if (Motions[i] == PXS_JOINT_LIMITED && ((velocity < 0.0f && offset < -limit) || (velocity > 0.0f && offset > limit)))
            continue;
        const float sign = -SignOf(velocity);
        const PxcVec3 axis = PxcScale(pose.AxesA[i], sign);
        PxsSolverRow& row = AddRow(rows, PXS_ROW_AXIS);
        PxsSetLinearRow(row, pose.ArmA, axis, pose.ArmB, axis);
        const bool position = (drive.Flags & PXS_JOINT_DRIVE_POSITION) != 0;
        row.MaxForce = position ? MaxLinearForce : drive.MaxForce;
        row.MinForce = -row.MaxForce;
        if (position)
        {
            row.Bias = (At(DrivePose.p, i) - offset) * sign * pose.InvDt;
            PxsSetRowSpring(row, drive.Spring, drive.Damping, pose.Dt);
        }
        if (drive.Flags & PXS_JOINT_DRIVE_VELOCITY)
        {
            row.BounceVelocity = std::fabs(velocity);
            row.Enabled |= 8;
        }
    }
}

void PxsJoint::AddSlerpDrive(PxsSolverRows& rows, const Pose& pose, const PxcQuat& target, const PxcQuat& goal)
{
    const Drive& drive = Drives[PXS_JOINT_DRIVE_SLERP];
    if (!(drive.Flags & PXS_JOINT_DRIVE_POSITION))
    {
        if (!(drive.Flags & PXS_JOINT_DRIVE_VELOCITY))
            return;
        for (u32 i = 0; i < 3; ++i)
        {
            const float velocity = At(DriveAngularVelocity, i);
            const PxcVec3 axis = PxcScale(pose.AxesA[i], SignOf(velocity));
            PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
            PxsSetAngularRow(row, axis, axis);
            row.MaxForce = drive.MaxForce;
            row.MinForce = 0.0f;
            row.BounceVelocity = std::fabs(velocity);
            row.Enabled |= 8;
        }
        return;
    }
    PxcVec3 axes[3];
    RotationJacobian(goal, pose.RotationB, axes);
    const PxcQuat error = PxcMultiply(PxcConjugate(goal), pose.RotationB);
    const PxcQuat turn = {DriveAngularVelocity.x, DriveAngularVelocity.y, DriveAngularVelocity.z, 0.0f};
    const PxcQuat velocity = PxcMultiply(PxcConjugate(target), PxcMultiply(turn, pose.Rotation));
    for (u32 i = 0; i < 3; ++i)
    {
        PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
        PxsSetAngularRow(row, axes[i], axes[i]);
        row.Bias = (&error.x)[i] * pose.InvDt * -2.0f;
        if (drive.Flags & PXS_JOINT_DRIVE_VELOCITY)
        {
            row.BounceVelocity = (&velocity.x)[i];
            row.Enabled |= 8;
        }
        PxsSetRowSpring(row, drive.Spring, drive.Damping, pose.Dt);
    }
}

void PxsJoint::AddTwistDrive(PxsSolverRows& rows, const Pose& pose, const PxcQuat& goal)
{
    const Drive& drive = Drives[PXS_JOINT_DRIVE_TWIST];
    if (drive.Flags & PXS_JOINT_DRIVE_POSITION)
    {
        // the goal swung to the axis of B, only the twist is left.
        const PxcQuat swung = PxcMultiply(RotationBetween(PxcAxisX(goal), pose.AxesB[0]), goal);
        const PxcQuat error = PxcMultiply(PxcConjugate(pose.RotationB), swung);
        PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
        PxsSetAngularRow(row, pose.AxesB[0], pose.AxesB[0]);
        row.Bias = (error.w >= 0.0f ? error.x : -error.x) * 2.0f * pose.InvDt;
        PxsSetRowSpring(row, drive.Spring, drive.Damping, pose.Dt);
    }
    if (drive.Flags & PXS_JOINT_DRIVE_VELOCITY)
    {
        const PxcVec3 axis = PxcScale(pose.AxesB[0], SignOf(DriveAngularVelocity.x));
        PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
        PxsSetAngularRow(row, axis, axis);
        row.MaxForce = drive.MaxForce;
        row.MinForce = -drive.MaxForce;
        row.BounceVelocity = std::fabs(DriveAngularVelocity.x);
        row.Enabled |= 8;
    }
}

void PxsJoint::AddSwingDrives(PxsSolverRows& rows, const Pose& pose, const PxcQuat& goal)
{
    const Drive& drive = Drives[PXS_JOINT_DRIVE_SWING];
    for (u32 i = 1; i < 3; ++i)
    {
        if (Motions[3 + i] == PXS_JOINT_LOCKED)
            continue;
        if (drive.Flags & PXS_JOINT_DRIVE_POSITION)
        {
            const float error = PxcDot(pose.AxesB[i == 1 ? 2 : 1], PxcAxisX(goal));
            PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
            PxsSetAngularRow(row, pose.AxesB[i], pose.AxesB[i]);
            row.Bias = (i == 1 ? -1.0f : 1.0f) * error * pose.InvDt;
            PxsSetRowSpring(row, drive.Spring, drive.Damping, pose.Dt);
        }
        if (drive.Flags & PXS_JOINT_DRIVE_VELOCITY)
        {
            const float velocity = At(DriveAngularVelocity, i);
            const PxcVec3 axis = PxcScale(pose.AxesA[i], SignOf(velocity));
            PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
            PxsSetAngularRow(row, axis, axis);
            row.MaxForce = drive.MaxForce;
            row.MinForce = -drive.MaxForce;
            row.BounceVelocity = std::fabs(velocity);
            row.Enabled |= 8;
        }
    }
}

void PxsJoint::AddAngularDrives(PxsSolverRows& rows, const Pose& pose)
{
    const PxcQuat target = DrivePose.q.w >= 0.0f ? DrivePose.q : Negate(DrivePose.q);
    PxcQuat goal = PxcMultiply(pose.RotationA, target);
    const PxcQuat& b = pose.RotationB;
    if (!(goal.x * b.x + (goal.y * b.y + (goal.w * b.w + goal.z * b.z)) >= 0.0f))
        goal = Negate(goal);
    if (Drives[PXS_JOINT_DRIVE_SLERP].Flags && !LockedAngular)
    {
        AddSlerpDrive(rows, pose, target, goal);
        return;
    }
    if (Motions[3] != PXS_JOINT_LOCKED)
        AddTwistDrive(rows, pose, goal);
    AddSwingDrives(rows, pose, goal);
}

void PxsJoint::AddAngularLocks(PxsSolverRows& rows, const Pose& pose, const PxcQuat& rotation, bool flipped)
{
    const PxcQuat b = flipped ? Negate(pose.RotationB) : pose.RotationB;
    if (LockedAngular >= 2)
    {
        PxcVec3 axes[3];
        RotationJacobian(pose.RotationA, b, axes);
        u32 remaining = LockedAngular;
        for (u32 i = 0; i < 3; ++i)
        {
            if (Motions[3 + i] == PXS_JOINT_LOCKED)
                AddAngular(rows, false, pose, axes[i], (&rotation.x)[i] * pose.InvDt * -2.0f, nullptr, --remaining);
        }
    }
    else if (LockedAngular == 1)
    {
        const PxcVec3 x = PxcAxisX(rotation);
        if (Motions[3] == PXS_JOINT_LOCKED)
            AddAngular(rows, false, pose, RotationJacobianX(pose.RotationA, b), rotation.x * pose.InvDt * -2.0f, nullptr);
        if (Motions[4] == PXS_JOINT_LOCKED)
            AddAngular(rows, false, pose, PxcCross(pose.AxesB[0], pose.AxesA[2]), -(x.z * pose.InvDt), nullptr);
        if (Motions[5] == PXS_JOINT_LOCKED)
            AddAngular(rows, false, pose, PxcCross(pose.AxesB[0], pose.AxesA[1]), -(x.y * pose.InvDt), nullptr);
    }
}

// the angles are tangents of a quarter of them, or of half when the other swing is free.
void PxsJoint::AddAngularLimits(PxsSolverRows& rows, const Pose& pose, const PxcQuat& rotation)
{
    PxcQuat swing;
    PxcQuat twist;
    SplitSwingTwist(rotation, swing, twist);
    const PxcVec3 x = PxcAxisX(rotation);
    const Limit& first = Limits[PXS_JOINT_LIMIT_SWING1];
    const Limit& second = Limits[PXS_JOINT_LIMIT_SWING2];
    if (Motions[4] == PXS_JOINT_LIMITED && Motions[5] == PXS_JOINT_LOCKED)
    {
        AddAngularRange(rows, pose, pose.AxesA[1], swing.y / (swing.w + 1.0f), -SwingQuarter[0], SwingQuarter[0], first, first, QuarterMargin);
    }
    else if (Motions[4] == PXS_JOINT_LIMITED && Motions[5] == PXS_JOINT_FREE)
    {
        AddAngularRange(rows, pose, PxcCross(pose.AxesA[2], pose.AxesB[0]), -x.z / (std::sqrt(x.x * x.x + x.y * x.y) + 1.0f), -SwingHalf[0],
                        SwingHalf[0], first, first, HalfMargin);
    }
    if (Motions[5] == PXS_JOINT_LIMITED && Motions[4] == PXS_JOINT_LOCKED)
    {
        AddAngularRange(rows, pose, pose.AxesA[2], swing.z / (swing.w + 1.0f), -SwingQuarter[1], SwingQuarter[1], second, second, QuarterMargin);
    }
    else if (Motions[5] == PXS_JOINT_LIMITED && Motions[4] == PXS_JOINT_FREE)
    {
        AddAngularRange(rows, pose, PxcCross(pose.AxesB[0], pose.AxesA[1]), x.y / (std::sqrt(x.x * x.x + x.z * x.z) + 1.0f), -SwingHalf[1],
                        SwingHalf[1], second, second, HalfMargin);
    }
    const float swingSq = swing.z * swing.z + swing.y * swing.y;
    if (Motions[4] == PXS_JOINT_LIMITED && Motions[5] == PXS_JOINT_LIMITED && swingSq != 0.0f)
    {
        // both swings: a cone with the shape of an ellipse.
        const float inverse = 1.0f / swingSq;
        const float y = inverse * (swing.y * swing.y);
        const float z = swing.z * swing.z * inverse;
        const float angle = std::sqrt(swingSq) / (swing.w + 1.0f);
        const float limit = SwingQuarter[0] * SwingQuarter[1] / (z * SwingQuarter[0] + SwingQuarter[1] * y);
        if (angle > limit - QuarterMargin)
        {
            const auto blend = [y, z](float a, float b)
            {
                const float sum = b * y + z * a;
                return sum == 0.0f ? sum : b / sum * a;
            };
            const Limit cone = {0.0f, blend(first.Restitution, second.Restitution), blend(first.Spring, second.Spring),
                                blend(first.Damping, second.Damping)};
            const PxcVec3 axis = PxcNormalizeOrZero(PxcAddScaled(PxcScale(pose.AxesA[1], swing.y), pose.AxesA[2], swing.z));
            AddAngular(rows, true, pose, axis, (limit - angle) * pose.InvDt, &cone);
        }
    }
    if (Motions[3] == PXS_JOINT_LIMITED)
        AddAngularRange(rows, pose, pose.AxesB[0], twist.x / (twist.w + 1.0f), TwistLow, TwistHigh, Limits[PXS_JOINT_LIMIT_TWIST_LOW],
                        Limits[PXS_JOINT_LIMIT_TWIST_HIGH], QuarterMargin);
}

void PxsJoint::AddLinearLimit(PxsSolverRows& rows, const Pose& pose)
{
    PxcVec3 offset = {};
    for (u32 i = 0; i < 3; ++i)
    {
        if (Motions[i] == PXS_JOINT_LIMITED)
            offset = PxcAddScaled(offset, pose.AxesA[i], At(pose.Offset, i));
    }
    const float length = std::sqrt(PxcDot(offset, offset));
    const Limit& limit = Limits[PXS_JOINT_LIMIT_LINEAR];
    const float distance = length - limit.Value;
    if (distance > -LinearMargin && length > 0.0f)
        AddLinear(rows, true, pose, PxcScale(offset, 1.0f / length), -(distance * pose.InvDt), &limit);
}

void PxsJoint::AddLinearLocks(PxsSolverRows& rows, const Pose& pose)
{
    u32 remaining = LockedLinear;
    if (remaining == 3 && PxcDot(pose.Offset, pose.Offset) > 1.19e-07f)
    {
        // one row along the error and two across it.
        PxcVec3 offset = PxcScale(pose.AxesA[0], pose.Offset.x);
        offset = PxcAddScaled(PxcAddScaled(offset, pose.AxesA[1], pose.Offset.y), pose.AxesA[2], pose.Offset.z);
        PxcVec3 axes[3] = {PxcNormalizeOrZero(offset)};
        PxcTangents(axes[0], axes[1], axes[2]);
        for (const PxcVec3& axis : axes)
            AddLinear(rows, false, pose, axis, -(PxcDot(axis, offset) * pose.InvDt), nullptr, --remaining);
        return;
    }
    for (u32 i = 0; i < 3; ++i)
    {
        if (Motions[i] == PXS_JOINT_LOCKED)
            AddLinear(rows, false, pose, pose.AxesA[i], -(At(pose.Offset, i) * pose.InvDt), nullptr, --remaining);
    }
}

// 82a7b5b8
void PxsJoint::PrepareRows(PxsSolverRows& rows, float dt)
{
    Broken = 0;
    UpdateModes();
    if (ReportForce)
    {
        Force.Linear = {};
        Force.Angular = {};
    }
    const PxcTransform identity = {{0, 0, 0}, {0, 0, 0, 1}};
    const PxcTransform& bodyA = BodyA ? BodyA->GetPose() : identity;
    const PxcTransform& bodyB = BodyB ? BodyB->GetPose() : identity;
    SolverA = BodyA ? BodyA->GetSolverBody() : nullptr;
    SolverB = BodyB ? BodyB->GetSolverBody() : nullptr;
    const PxcTransform a = PxcCompose(bodyA, FrameA);
    const PxcTransform b = PxcCompose(bodyB, FrameB);

    Pose pose;
    pose.RotationA = a.q;
    pose.RotationB = b.q;
    pose.ArmA = PxcSub(a.p, bodyA.p);
    pose.ArmB = PxcSub(b.p, bodyB.p);
    pose.AxesA[0] = PxcAxisX(a.q);
    pose.AxesA[1] = PxcAxisY(a.q);
    pose.AxesA[2] = PxcAxisZ(a.q);
    pose.AxesB[0] = PxcAxisX(b.q);
    pose.AxesB[1] = PxcAxisY(b.q);
    pose.AxesB[2] = PxcAxisZ(b.q);
    const PxcTransform local = PxcToLocal(a, b);
    pose.Offset = local.p;
    if (const float apart = std::sqrt(PxcDot(local.p, local.p)); !(apart <= 5.0f))
        pose.Offset = PxcScale(local.p, PxsHoldError(apart, 5.0f, "a joint", BodyA ? BodyA->GetIndex() : ~0u, BodyB ? BodyB->GetIndex() : ~0u) / apart);
    pose.Rotation = local.q;
    pose.Dt = dt;
    pose.InvDt = 1.0f / dt;

    if (HasLinearDrive)
        AddLinearDrives(rows, pose);
    if (HasAngularDrive)
        AddAngularDrives(rows, pose);
    if (GearRatio != 0.0f)
    {
        PxsSolverRow& row = AddRow(rows, PXS_ROW_ANGULAR);
        PxsSetAngularRow(row, PxcScale(pose.AxesA[0], GearRatio), pose.AxesB[0]);
        row.Feedback = nullptr;
    }

    PxcQuat rotation = pose.Rotation;
    for (float* part : {&rotation.x, &rotation.y, &rotation.z, &rotation.w})
    {
        if (!(std::fabs(*part) >= 0.0001f))
            *part = 0.0f;
    }
    const bool flipped = rotation.w < 0.0f;
    if (flipped)
        rotation = Negate(rotation);
    const float inverse =
        1.0f / std::sqrt(rotation.w * rotation.w + (rotation.x * rotation.x + (rotation.z * rotation.z + rotation.y * rotation.y)));
    rotation = {rotation.x * inverse, rotation.y * inverse, rotation.z * inverse, rotation.w * inverse};
    AddAngularLocks(rows, pose, rotation, flipped);
    if (HasAngularLimit)
        AddAngularLimits(rows, pose, rotation);
    if (HasLinearLimit)
        AddLinearLimit(rows, pose);
    AddLinearLocks(rows, pose);
}
