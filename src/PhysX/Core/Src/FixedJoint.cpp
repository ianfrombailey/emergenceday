#include "JointRows.h"

// 829fb498
FixedJoint::FixedJoint(const JointCoreDesc& desc) : JointSim(desc)
{
    Constraints = Rows;
    ConstraintCount = 6;
    SelectBodies();
    FixedJoint::OnFramesChanged();
}

void FixedJoint::SelectBodies()
{
    First = Bodies[1] ? Bodies[0] : nullptr;
    Second = Bodies[1] ? Bodies[1] : Bodies[0];
}

// 829fa698
void FixedJoint::LoadFromDesc(const JointCoreDesc& desc, const FixedCoreDesc&)
{
    LoadBase(desc);
    SelectBodies();
    OnFramesChanged();
    InvalidateConstraints();
}

// 829fa710
void FixedJoint::InvalidateConstraints()
{
    JointSim::InvalidateConstraints();
    for (PxdHandle& row : Rows)
        ReleaseRow(row);
}

// 829fa760
void FixedJoint::OnFramesChanged()
{
    const NxVec3 position0 = First ? First->MassPose.p : NxVec3();
    const NxVec3 position1 = Second ? Second->MassPose.p : NxVec3();
    RelativePosition = ToLocalAxis(First, position1 - position0);
    RelativeRotation = Conjugate(GetRelativeRotation(First, Second));
    InvalidateConstraints();
}

// 829fa9a0
void FixedJoint::UpdateConstraints(NxReal)
{
    // the largest turn that one step corrects.
    constexpr NxReal MaxTurn = 0.2f;
    const NxVec3 target = ToWorld(First, RelativePosition);
    const NxVec3 delta = Second ? target - Second->MassPose.p : target;
    const NxVec3 turn = GetRotationError(First, Second, RelativeRotation);
    const auto clampTurn = [](NxReal value) {
        const NxReal upper = value - MaxTurn >= 0.0f ? MaxTurn : value;
        return (upper + MaxTurn >= 0.0f ? upper : -MaxTurn) * -2.0f;
    };
    const NxReal linear[3] = {delta.x, delta.y, delta.z};
    const NxReal angular[3] = {clampTurn(turn.x), clampTurn(turn.y), clampTurn(turn.z)};
    NxVec3 axis0[3];
    NxVec3 axis1[3];
    for (int i = 0; i < 3; ++i)
    {
        axis0[i] = ToLocalAxis(First, GWorldAxes[i]);
        axis1[i] = ToLocalAxis(Second, GWorldAxes[i]);
    }
    if (Rows[0])
    {
        for (int i = 0; i < 3; ++i)
            SetRow(Rows[i], linear[i], axis0[i], axis1[i]);
        for (int i = 0; i < 3; ++i)
            SetRow(Rows[3 + i], angular[i], axis0[i], axis1[i]);
        return;
    }
    PxdConstraintDesc desc = MakeRowDesc(PXD_CONSTRAINT_ANGULAR, First, Second, MaxTorque);
    desc.anchor[0] = RelativePosition;
    for (int i = 0; i < 3; ++i)
        Rows[3 + i] = CreateRow(OwnerScene, desc, angular[i], axis0[i], axis1[i]);
    desc.type = PXD_CONSTRAINT_PLANE_POINT;
    desc.minForce = -MaxForce;
    desc.maxForce = MaxForce;
    desc.forceLimited = MaxForce < NX_MAX_REAL;
    for (int i = 0; i < 3; ++i)
        Rows[i] = CreateRow(OwnerScene, desc, linear[i], axis0[i], axis1[i]);
}
