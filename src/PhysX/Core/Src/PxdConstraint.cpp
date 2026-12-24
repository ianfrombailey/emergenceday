#include "PxdObjects.h"

namespace
{
PxdConstraint* GetConstraint(PxdHandle constraint) { return PxdGetContextOf(constraint)->GetConstraint(constraint); }
PxdJointAxes* GetJointAxes(PxdHandle constraint) { return PxdGetContextOf(constraint)->GetJointAxes(constraint); }
}

// 829abe00
PxdHandle PxdConstraintCreate(PxdHandle context, const PxdConstraintDesc& desc)
{
    const PxdConstraint* constraint = PxdGetContext(context)->CreateConstraint(desc);
    return constraint ? constraint->GetHandle() : 0;
}

// 829abe70
void PxdConstraintRelease(PxdHandle constraint) { GetConstraint(constraint)->Release(); }

// 829abec0
int PxdConstraintGetForceKind(PxdHandle constraint) { return GetConstraint(constraint)->GetForceKind(); }

// 829abf10
void PxdConstraintSetFloat(PxdHandle constraint, int parameter, NxReal value)
{
    PxdConstraint* object = GetConstraint(constraint);
    switch (parameter)
    {
    case PXD_CONSTRAINT_LINEAR_OFFSET: object->SetOffset(value); break;
    case PXD_CONSTRAINT_VELOCITY: object->SetVelocity(value); break;
    case PXD_CONSTRAINT_MIN_FORCE: object->SetMinForce(value); break;
    case PXD_CONSTRAINT_MAX_FORCE: object->SetMaxForce(value); break;
    case PXD_CONSTRAINT_SPRING: object->SetSpring(value); break;
    case PXD_CONSTRAINT_DAMPING: object->SetDamping(value); break;
    }
}

// 829abff8
NxReal PxdConstraintGetFloat(PxdHandle constraint, int parameter)
{
    const PxdConstraint* object = GetConstraint(constraint);
    switch (parameter)
    {
    case PXD_CONSTRAINT_LINEAR_OFFSET: return object->GetOffset();
    case PXD_CONSTRAINT_VELOCITY: return object->GetVelocity();
    case PXD_CONSTRAINT_MIN_FORCE: return object->GetMinForce();
    case PXD_CONSTRAINT_MAX_FORCE: return object->GetMaxForce();
    case PXD_CONSTRAINT_APPLIED_FORCE: return object->GetAppliedForce();
    case PXD_CONSTRAINT_SPRING: return object->GetSpring();
    case PXD_CONSTRAINT_DAMPING: return object->GetDamping();
    }
    return 0.0f;
}

// 829ac118
void PxdConstraintSetVec3(PxdHandle constraint, int parameter, const NxVec3& value)
{
    PxdConstraint* object = GetConstraint(constraint);
    switch (parameter)
    {
    case PXD_CONSTRAINT_ANCHOR_0: object->SetAnchor0(value); break;
    case PXD_CONSTRAINT_ANCHOR_1: object->SetAnchor1(value); break;
    case PXD_CONSTRAINT_AXIS_0: object->SetAxis0(value); break;
    case PXD_CONSTRAINT_AXIS_1: object->SetAxis1(value); break;
    }
}

// 829ac9e8
PxdHandle PxdJointAxesCreate(PxdHandle context, const PxdJointDesc& desc)
{
    const PxdJointAxes* axes = PxdGetContext(context)->CreateJointAxes(desc);
    return axes ? axes->GetHandle() : 0;
}

// 829aca58
void PxdJointAxesRelease(PxdHandle constraint) { GetJointAxes(constraint)->Release(); }

// 829acaa8
void PxdJointAxesSetFloat(PxdHandle constraint, int parameter, NxReal value)
{
    PxdJointAxes* axes = GetJointAxes(constraint);
    switch (parameter)
    {
    case PXD_JOINT_GEAR_RATIO: axes->SetGearRatio(value); break;
    case PXD_JOINT_MAX_FORCE: axes->SetMaxForce(value); break;
    case PXD_JOINT_MAX_TORQUE: axes->SetMaxTorque(value); break;
    }
}

// 829acb48
int PxdConstraintGetInt(PxdHandle constraint, int parameter)
{
    const PxdJointAxes* axes = GetJointAxes(constraint);
    switch (parameter)
    {
    case PXD_JOINT_MOTION: return static_cast<int>(axes->GetMotion());
    case PXD_JOINT_DRIVES: return static_cast<int>(axes->GetDrives());
    case PXD_JOINT_REPORTS_FORCES: return axes->ReportsForces();
    case PXD_CONSTRAINT_BROKEN: return axes->IsBroken();
    }
    return 0;
}

// 829acc58
void PxdJointAxesSetVelocity(PxdHandle constraint, int parameter, const PxdJointDriveVelocity& value)
{
    PxdJointAxes* axes = GetJointAxes(constraint);
    if (parameter == PXD_JOINT_DRIVE_VELOCITY)
        axes->SetDriveVelocity(value.linear, value.angular);
}

// 829accb0
void PxdConstraintGetForceTorque(PxdHandle constraint, int parameter, PxdForceTorque& out)
{
    const PxdJointAxes* axes = GetJointAxes(constraint);
    if (parameter == PXD_JOINT_DRIVE_VELOCITY)
        axes->GetDriveVelocity(out.force, out.torque);
    else if (parameter == PXD_JOINT_FORCE_TORQUE)
        axes->GetForceTorque(out.force, out.torque);
}

// 829acd20
void PxdJointAxesSetPose(PxdHandle constraint, int parameter, const PxdJointDrivePose& value)
{
    PxdJointAxes* axes = GetJointAxes(constraint);
    switch (parameter)
    {
    case PXD_JOINT_FRAME_0: axes->SetFrame0(value); break;
    case PXD_JOINT_FRAME_1: axes->SetFrame1(value); break;
    case PXD_JOINT_DRIVE_POSE: axes->SetDrivePose(value); break;
    }
}
