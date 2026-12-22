#include "Joints.h"

#include "Body.h"
#include "Scene.h"

// 829ffa50
DistanceJoint::DistanceJoint(const JointCoreDesc& desc, const DistanceCoreDesc& distance) : JointSim(desc), Distance(distance)
{
    Constraints = &Constraint;
    ConstraintCount = 1;
}

// 829ff980
void DistanceJoint::LoadFromDesc(const JointCoreDesc& desc, const DistanceCoreDesc& distance)
{
    LoadBase(desc);
    Distance = distance;
    InvalidateConstraints();
}

// 829ffb40
bool DistanceJoint::GetSpring(NxSpringDesc& spring) const
{
    spring = Distance.spring;
    return true;
}

// 829ffa08
void DistanceJoint::InvalidateConstraints()
{
    if (Constraint)
    {
        PxdConstraintRelease(Constraint);
        Constraint = 0;
    }
    JointSim::InvalidateConstraints();
}

bool DistanceJoint::ComputeDrive(NxReal distance, Drive& drive) const
{
    constexpr u32 BothLimits = NX_DJF_MAX_DISTANCE_ENABLED | NX_DJF_MIN_DISTANCE_ENABLED;
    if (Distance.minDistance == Distance.maxDistance && (Distance.flags & BothLimits) == BothLimits)
    {
        const NxReal error = distance - Distance.maxDistance;
        drive = {error > 0.0f || error < 0.0f ? error : 0.0f, -MaxForce, MaxForce};
        return true;
    }
    if ((Distance.flags & NX_DJF_MAX_DISTANCE_ENABLED) && distance > Distance.maxDistance)
    {
        drive = {-(Distance.maxDistance - distance), -MaxForce, 0.0f};
        return true;
    }
    if ((Distance.flags & NX_DJF_MIN_DISTANCE_ENABLED) && distance < Distance.minDistance)
    {
        drive = {distance - Distance.minDistance, 0.0f, MaxForce};
        return true;
    }
    return false;
}

// 829ffc10
void DistanceJoint::UpdateConstraints(NxReal)
{
    const Body* body0 = Bodies[0];
    const Body* body1 = Bodies[1];
    const NxVec3 anchor0 = body0 ? body0->MassPose.Transform(Anchor[0]) : Anchor[0];
    const NxVec3 anchor1 = body1 ? body1->MassPose.Transform(Anchor[1]) : Anchor[1];
    NxVec3 direction = anchor0 - anchor1;
    const NxReal distance = Length(direction);
    direction.Normalize();

    const bool tooLong = (Distance.flags & NX_DJF_MAX_DISTANCE_ENABLED) && distance > Distance.maxDistance;
    const bool tooShort = (Distance.flags & NX_DJF_MIN_DISTANCE_ENABLED) && distance < Distance.minDistance;
    if (!tooLong && !tooShort)
    {
        if (Constraint)
        {
            PxdConstraintRelease(Constraint);
            Constraint = 0;
        }
        return;
    }
    const NxVec3 axis0 = body0 ? RotateInverse(body0->MassPose.q, direction) : direction;
    const NxVec3 axis1 = body1 ? RotateInverse(body1->MassPose.q, direction) : direction;
    Drive drive;
    ComputeDrive(distance, drive);
    if (Constraint)
    {
        PxdConstraintSetVec3(Constraint, PXD_CONSTRAINT_AXIS_0, axis0);
        PxdConstraintSetVec3(Constraint, PXD_CONSTRAINT_AXIS_1, axis1);
        PxdConstraintSetFloat(Constraint, PXD_CONSTRAINT_LINEAR_OFFSET, drive.offset);
        PxdConstraintSetFloat(Constraint, PXD_CONSTRAINT_MAX_FORCE, drive.maxForce);
        PxdConstraintSetFloat(Constraint, PXD_CONSTRAINT_MIN_FORCE, drive.minForce);
        return;
    }
    PxdConstraintDesc desc;
    desc.type = PXD_CONSTRAINT_PLANE_POINT;
    desc.body[0] = body0 ? body0->LowLevelBody : 0;
    desc.body[1] = body1 ? body1->LowLevelBody : 0;
    desc.anchor[0] = Anchor[0];
    desc.anchor[1] = Anchor[1];
    desc.axis[0] = axis0;
    desc.axis[1] = axis1;
    if (Distance.flags & NX_DJF_SPRING_ENABLED)
    {
        desc.spring = Distance.spring.spring;
        desc.damping = Distance.spring.damper;
    }
    if (!(MaxForce >= NX_MAX_REAL))
        desc.forceLimited = 1;
    desc.offset = drive.offset;
    desc.minForce = drive.minForce;
    desc.maxForce = drive.maxForce;
    Constraint = PxdConstraintCreate(OwnerScene->LowLevel, desc);
}
