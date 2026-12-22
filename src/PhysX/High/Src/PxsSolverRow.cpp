#include "PxsSolverRow.h"
#include "PxsContext.h"

// 82a765a0
void PxsSolverRows::Begin(u32 capacity, PxsSolverBody* world)
{
    if (capacity > Capacity)
    {
        PxcAlignedFree(Rows);
        Rows = static_cast<PxsSolverRow*>(PxcAlignedAlloc(capacity * sizeof(PxsSolverRow), 0x80));
        Capacity = capacity;
    }
    World = world;
    Size = 0;
}

// 82a76610
void PxsSolverRows::Grow()
{
    Capacity = Capacity * 2 + 3;
    auto* rows = static_cast<PxsSolverRow*>(PxcAlignedAlloc(Capacity * sizeof(PxsSolverRow), 0x80));
    if (Size)
        std::memcpy(rows, Rows, Size * sizeof(PxsSolverRow));
    PxcAlignedFree(Rows);
    Rows = rows;
}

PxsSolverRow& PxsSolverRows::Add(PxsRowType type, PxsSolverBody* bodyA, PxsSolverBody* bodyB)
{
    if (Size >= Capacity)
        Grow();
    PxsSolverRow& row = Rows[Size++];
    row = {};
    row.Type = type;
    row.Enabled = 1;
    row.BodyA = bodyA ? bodyA : World;
    row.BodyB = bodyB ? bodyB : World;
    const u32 iterations = row.BodyA->SolverIterations < row.BodyB->SolverIterations ? row.BodyA->SolverIterations : row.BodyB->SolverIterations;
    row.Iterations = static_cast<u8>(iterations);
    row.MaxForce = 3.40282347e+38f;
    return row;
}

// 82a761a8: how fast the bodies part along the row.
float PxsSolverRow::GetRelativeVelocity() const
{
    const PxsSolverBody& a = *BodyA;
    const PxsSolverBody& b = *BodyB;
    switch (Type)
    {
    case PXS_ROW_CONTACT:
    case PXS_ROW_AXIS:
        return PxcDot(AngularA, a.AngularVelocity) + PxcDot(LinearA, a.LinearVelocity) -
               (PxcDot({AngularB.x, AngularB.y, AngularB.z}, b.AngularVelocity) + PxcDot(LinearB, b.LinearVelocity));
    case PXS_ROW_JOINT:
    case PXS_ROW_JOINT_ANISOTROPIC:
    {
        const PxcVec3 velocityA = PxcAdd(a.LinearVelocity, PxcCross(a.AngularVelocity, LinearA));
        const PxcVec3 velocityB = PxcAdd(b.LinearVelocity, PxcCross(b.AngularVelocity, LinearB));
        return PxcDot(PxcAxisX(AngularB), PxcSub(velocityA, velocityB));
    }
    case PXS_ROW_ANGULAR:
        return PxcDot(a.AngularVelocity, LinearA) - PxcDot(LinearB, b.AngularVelocity);
    default:
        return 0.0f;
    }
}
