#include "JointRows.h"

// 82a005a0
PulleyJoint::PulleyJoint(const JointCoreDesc& desc, const PulleyCoreDesc& pulley) : JointSim(desc), Pulley(pulley)
{
    Constraints = Rows;
    ConstraintCount = 3;
}

// 82a00378
void PulleyJoint::LoadFromDesc(const JointCoreDesc& desc, const PulleyCoreDesc& pulley)
{
    LoadBase(desc);
    Pulley = pulley;
    InvalidateConstraints();
}

// 82a00438
void PulleyJoint::InvalidateConstraints()
{
    JointSim::InvalidateConstraints();
    for (PxdHandle& row : Rows)
        ReleaseRow(row);
}

// 82a00690
void PulleyJoint::SetPulley(int index, const NxVec3& position)
{
    Pulley.pulley[index] = position;
    InvalidateConstraints();
}

// 82a006c8
void PulleyJoint::SetPulleyDistance(NxReal distance)
{
    Pulley.distance = distance;
    InvalidateConstraints();
}

// 82a006e0
void PulleyJoint::SetPulleyStiffness(NxReal stiffness)
{
    Pulley.stiffness = stiffness;
    InvalidateConstraints();
}

// 82a006f8
void PulleyJoint::SetPulleyRatio(NxReal ratio)
{
    Pulley.ratio = ratio;
    InvalidateConstraints();
}

// 82a00488
void PulleyJoint::SetFlags(u32 flags)
{
    Pulley.flags = flags;
    InvalidateConstraints();
}

// 82a004a0
void PulleyJoint::SetMotor(const NxMotorDesc& motor)
{
    Pulley.motor = motor;
    Pulley.flags |= NX_PJF_MOTOR_ENABLED;
    InvalidateConstraints();
}

// 82a004d8
bool PulleyJoint::GetMotor(NxMotorDesc& motor) const
{
    motor = Pulley.motor;
    return Pulley.flags & NX_PJF_MOTOR_ENABLED;
}

// inlined in 82a007d8. the motor pulls the first body to its pulley and lets the second one go, or the other way.
void PulleyJoint::UpdateMotor(const NxVec3 (&direction)[2], NxReal length0, NxReal slack)
{
    const NxMotorDesc& motor = Pulley.motor;
    const NxReal sign = motor.velTarget >= 0.0f ? 1.0f : -1.0f;
    NxReal speed = std::fabs(motor.velTarget);
    // it slows down over the last tenth of the rope.
    const NxReal margin = Pulley.distance * 0.1f;
    const auto slowDown = [&speed](NxReal scale) { speed *= scale >= 0.0f ? scale : 0.0f; };
    if (sign > 0.0f && length0 < margin)
        slowDown(length0 / margin);
    if (sign < 0.0f && length0 > Pulley.distance - margin)
        slowDown((Pulley.distance - length0) / margin);

    const NxVec3 axis0 = ToLocalAxis(Bodies[0], direction[0]) * sign;
    const NxVec3 axis1 = ToLocalAxis(Bodies[1], direction[1]) * sign * Pulley.ratio;
    // a motor that spins freely never brakes and does not correct the length.
    const NxReal offset = motor.freeSpin ? 0.0f : slack * sign * 0.5f;
    const NxReal maxForce = motor.freeSpin && sign < 0.0f ? 0.0f : motor.maxForce;
    const NxReal minForce = motor.freeSpin && sign > 0.0f ? 0.0f : -motor.maxForce;
    if (Rows[1] && Rows[2])
    {
        PxdConstraintSetVec3(Rows[1], PXD_CONSTRAINT_AXIS_0, axis0);
        PxdConstraintSetVec3(Rows[2], PXD_CONSTRAINT_AXIS_1, axis1);
        for (int i = 1; i < 3; ++i)
        {
            PxdConstraintSetFloat(Rows[i], PXD_CONSTRAINT_VELOCITY, speed);
            PxdConstraintSetFloat(Rows[i], PXD_CONSTRAINT_LINEAR_OFFSET, i == 1 ? offset : -offset);
            PxdConstraintSetFloat(Rows[i], PXD_CONSTRAINT_MAX_FORCE, maxForce);
            PxdConstraintSetFloat(Rows[i], PXD_CONSTRAINT_MIN_FORCE, minForce);
        }
        return;
    }
    // each row holds one body against the world.
    for (int i = 0; i < 2; ++i)
    {
        if (!Bodies[i] || Rows[1 + i])
            continue;
        PxdConstraintDesc desc;
        desc.type = PXD_CONSTRAINT_PLANE_POINT;
        desc.body[i] = Bodies[i]->LowLevelBody;
        desc.anchor[i] = Anchor[i];
        desc.axis[i] = i ? axis1 : axis0;
        desc.offset = i ? -offset : offset;
        desc.velocity = speed;
        desc.minForce = minForce;
        desc.maxForce = maxForce;
        Rows[1 + i] = PxdConstraintCreate(OwnerScene->LowLevel, desc);
    }
}

// 82a007d8
void PulleyJoint::UpdateConstraints(NxReal)
{
    NxVec3 direction[2];
    NxReal length[2];
    for (int i = 0; i < 2; ++i)
    {
        direction[i] = Pulley.pulley[i] - ToWorld(Bodies[i], Anchor[i]);
        length[i] = Length(direction[i]);
        direction[i].Normalize();
    }
    const NxReal slack = Pulley.distance - (length[0] + length[1]);
    Error = Pulley.stiffness * slack;

    if ((Pulley.flags & NX_PJF_MOTOR_ENABLED) && Pulley.motor.velTarget != 0.0f)
        UpdateMotor(direction, length[0], slack);
    else
    {
        ReleaseRow(Rows[1]);
        ReleaseRow(Rows[2]);
    }

    // a rope only pulls, a rigid one pushes as well.
    const bool tooLong = Error < 0.0f;
    if (!tooLong && (Error <= 0.0f || !(Pulley.flags & NX_PJF_IS_RIGID)))
    {
        ReleaseRow(Rows[0]);
        return;
    }
    const NxVec3 axis0 = ToLocalAxis(Bodies[0], direction[0]);
    const NxVec3 axis1 = ToLocalAxis(Bodies[1], direction[1] * -1.0f) * Pulley.ratio;
    const NxReal maxForce = tooLong ? MaxForce : 0.0f;
    const NxReal minForce = tooLong ? 0.0f : -MaxForce;
    if (Rows[0])
    {
        SetRow(Rows[0], Error, axis0, axis1);
        PxdConstraintSetFloat(Rows[0], PXD_CONSTRAINT_MAX_FORCE, maxForce);
        PxdConstraintSetFloat(Rows[0], PXD_CONSTRAINT_MIN_FORCE, minForce);
        return;
    }
    PxdConstraintDesc desc = MakeRowDesc(PXD_CONSTRAINT_PLANE_POINT, Bodies[0], Bodies[1], MaxForce);
    desc.anchor[0] = Anchor[0];
    desc.anchor[1] = Anchor[1];
    desc.minForce = minForce;
    desc.maxForce = maxForce;
    Rows[0] = CreateRow(OwnerScene, desc, Error, axis0, axis1);
}
