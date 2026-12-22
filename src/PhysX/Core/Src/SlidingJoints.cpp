#include "JointRows.h"

// 829f7830, 829f52a8
template<int Count>
void SlidingJoint<Count>::InvalidateConstraints()
{
    JointSim::InvalidateConstraints();
    for (PxdHandle& row : Rows)
        ReleaseRow(row);
}

template<int Count>
void SlidingJoint<Count>::UpdateLine()
{
    const Body* body0 = Bodies[0];
    const Body* body1 = Bodies[1];
    const NxVec3 anchor0 = ToWorld(body0, Anchor[0]);
    const NxVec3 anchor1 = ToWorld(body1, Anchor[1]);
    const NxVec3 axis0 = ToWorldAxis(body0, Axis[0]);
    const NxVec3 axis1 = ToWorldAxis(body1, Axis[1]);
    const auto onLine0 = [&](const NxVec3& point) { return anchor0 + axis0 * (point - anchor0).Dot(axis0); };
    const auto onLine1 = [&](const NxVec3& point) { return anchor1 + axis1 * (point - anchor1).Dot(axis1); };

    // two points of each axis, the points of a pair have to meet.
    NxVec3 point0[2];
    NxVec3 point1[2];
    NxVec3 axis;
    if (!body0)
    {
        axis = axis0;
        point1[0] = anchor1;
        point1[1] = anchor1 + axis1;
        point0[0] = onLine0(point1[0]);
        point0[1] = onLine0(point1[1]);
    }
    else if (!body1)
    {
        axis = axis1;
        point0[0] = anchor0;
        point0[1] = anchor0 + axis0;
        point1[0] = onLine1(point0[0]);
        point1[1] = onLine1(point0[1]);
    }
    else
    {
        axis = axis0 + axis1;
        axis.Normalize();
        const NxVec3 middle = (anchor1 + anchor0) * 0.5f;
        const NxReal along0 = axis.Dot(anchor0 - middle);
        NxReal along1 = axis.Dot(anchor1 - middle);
        // the points stay at least one unit apart.
        const NxReal distance = along0 - along1;
        if (distance > -1.0f && distance < 1.0f)
            along1 = along0 + 1.0f;
        const NxVec3 target[2] = {middle + axis * along0, middle + axis * along1};
        for (int i = 0; i < 2; ++i)
        {
            point0[i] = onLine0(target[i]);
            point1[i] = onLine1(target[i]);
        }
    }
    NxVec3 tangent[2];
    NxNormalToTangents(axis, tangent[0], tangent[1]);

    for (int i = 0; i < 2; ++i)
    {
        const NxVec3 delta = point0[i] - point1[i];
        const NxVec3 local0 = ToLocal(body0, point0[i]);
        const NxVec3 local1 = ToLocal(body1, point1[i]);
        PxdHandle* rows = Rows + i * 2;
        const bool create = !rows[0];
        PxdConstraintDesc desc = MakeRowDesc(PXD_CONSTRAINT_PLANE_POINT, body0, body1, MaxForce);
        desc.anchor[0] = local0;
        desc.anchor[1] = local1;
        for (int j = 0; j < 2; ++j)
        {
            const NxReal offset = tangent[j].Dot(delta);
            const NxVec3 tangent0 = ToLocalAxis(body0, tangent[j]);
            const NxVec3 tangent1 = ToLocalAxis(body1, tangent[j]);
            if (create)
            {
                rows[j] = CreateRow(OwnerScene, desc, offset, tangent0, tangent1);
                continue;
            }
            SetRow(rows[j], offset, tangent0, tangent1);
            PxdConstraintSetVec3(rows[j], PXD_CONSTRAINT_ANCHOR_0, local0);
            PxdConstraintSetVec3(rows[j], PXD_CONSTRAINT_ANCHOR_1, local1);
        }
    }
}

template class SlidingJoint<4>;
template class SlidingJoint<7>;

// 829f9c00
void CylindricalJoint::LoadFromDesc(const JointCoreDesc& desc, const CylindricalCoreDesc&)
{
    LoadBase(desc);
    InvalidateConstraints();
}

// 829f5920
PrismaticJoint::PrismaticJoint(const JointCoreDesc& desc) : SlidingJoint(desc)
{
    StoreRelativeRotation();
}

// 829f5a30
void PrismaticJoint::LoadFromDesc(const JointCoreDesc& desc, const PrismaticCoreDesc&)
{
    LoadBase(desc);
    StoreRelativeRotation();
    InvalidateConstraints();
}

// 829f5378
void PrismaticJoint::StoreRelativeRotation()
{
    InvalidateConstraints();
    RelativeRotation = Conjugate(GetRelativeRotation(Bodies[0], Bodies[1]));
}

// 829f5a78
void PrismaticJoint::UpdateConstraints(NxReal)
{
    UpdateLine();
    const NxVec3 offset = GetRotationError(Bodies[0], Bodies[1], RelativeRotation) * -2.0f;
    const NxReal offsets[3] = {offset.x, offset.y, offset.z};
    PxdHandle* rows = Rows + 4;
    const bool create = !rows[0];
    PxdConstraintDesc desc = MakeRowDesc(PXD_CONSTRAINT_ANGULAR, Bodies[0], Bodies[1], MaxTorque);
    for (int i = 0; i < 3; ++i)
    {
        const NxVec3 axis0 = ToLocalAxis(Bodies[0], GWorldAxes[i]);
        const NxVec3 axis1 = ToLocalAxis(Bodies[1], GWorldAxes[i]);
        if (create)
            rows[i] = CreateRow(OwnerScene, desc, offsets[i], axis0, axis1);
        else
            SetRow(rows[i], offsets[i], axis0, axis1);
    }
}
