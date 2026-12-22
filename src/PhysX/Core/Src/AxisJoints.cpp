#include "Joints.h"

#include "Body.h"
#include "Scene.h"

template<int Count>
void AxisJoint<Count>::UpdateAxes(const NxVec3* const (&axes)[Count])
{
    const Body* body0 = Bodies[0];
    const Body* body1 = Bodies[1];
    const NxVec3 anchor0 = body0 ? body0->MassPose.Transform(Anchor[0]) : Anchor[0];
    const NxVec3 anchor1 = body1 ? body1->MassPose.Transform(Anchor[1]) : Anchor[1];
    const NxVec3 delta = anchor1 - anchor0;

    // the anchor of the second body without its error along the axes.
    NxVec3 target = anchor1;
    NxVec3 axis1[Count];
    NxReal error[Count];
    for (int i = 0; i < Count; ++i)
    {
        const NxVec3 axis = body0 ? Rotate(body0->MassPose.q, *axes[i]) : *axes[i];
        error[i] = axis.Dot(delta);
        target = target - axis * error[i];
        axis1[i] = body1 ? RotateInverse(body1->MassPose.q, axis) : axis;
    }
    if (body0)
        target = body0->MassPose.TransformInverse(target);

    if (AxisConstraints[0])
    {
        for (int i = 0; i < Count; ++i)
        {
            PxdConstraintSetVec3(AxisConstraints[i], PXD_CONSTRAINT_ANCHOR_0, target);
            PxdConstraintSetVec3(AxisConstraints[i], PXD_CONSTRAINT_AXIS_1, axis1[i]);
            PxdConstraintSetFloat(AxisConstraints[i], PXD_CONSTRAINT_LINEAR_OFFSET, -error[i]);
        }
        return;
    }
    PxdConstraintDesc desc;
    desc.type = PXD_CONSTRAINT_PLANE_POINT;
    desc.body[0] = body0 ? body0->LowLevelBody : 0;
    desc.body[1] = body1 ? body1->LowLevelBody : 0;
    desc.anchor[0] = target;
    desc.anchor[1] = Anchor[1];
    desc.minForce = -MaxForce;
    desc.maxForce = MaxForce;
    if (!(MaxForce >= NX_MAX_REAL))
        desc.forceLimited = 1;
    for (int i = 0; i < Count; ++i)
    {
        desc.axis[0] = *axes[i];
        desc.axis[1] = axis1[i];
        desc.offset = -error[i];
        AxisConstraints[i] = PxdConstraintCreate(OwnerScene->LowLevel, desc);
    }
}

// 829f9c00: one function for the joint types without parameters.
void PointInPlaneJoint::LoadFromDesc(const JointCoreDesc& desc, const PointInPlaneCoreDesc&)
{
    LoadBase(desc);
    InvalidateConstraints();
}

void PointOnLineJoint::LoadFromDesc(const JointCoreDesc& desc, const PointOnLineCoreDesc&)
{
    LoadBase(desc);
    InvalidateConstraints();
}

// 829f9c60
void PointInPlaneJoint::UpdateConstraints(NxReal)
{
    UpdateAxes({&Axis[0]});
}

// 829f8fc8
void PointOnLineJoint::UpdateConstraints(NxReal)
{
    UpdateAxes({&Normal[0], &Binormal[0]});
}
