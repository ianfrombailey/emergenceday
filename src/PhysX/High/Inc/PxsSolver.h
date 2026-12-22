// goes over the rows of an island and pushes the bodies apart, first with the position error in the bias and then without it.
#pragma once

#include "PxsSolverRow.h"

// what the rows of one pass share.
struct PxsSolverState
{
    PxsContactPatch* Patch = nullptr;  // 0, of the contact rows gone through last
    float PatchForce = 0.0f;           // 4, sum of their impulses. friction is limited by it
    float TimeStep = 0.0f;             // 8
    u32 Pass = 0;                      // c
    u32 PassCount = 0;                 // 10
    u8 Friction = 0;                   // 14, friction rows only run in the last passes
};

// 8207d544.
class PxsSolverCore
{
public:
    virtual ~PxsSolverCore() = default;  // 82a7e4d0
    virtual void Solve(u32 passCount, PxsSolverBody* bodies, u32 bodyCount, PxsSolverRow* rows, u32 rowCount, float dt);
};

PxsSolverCore* PxsCreateSolverCore();

// measures the inverse masses of a new joint row along the axes of its frame and scales its bias with them.
void PxsPrepareJointRow(PxsSolverRow& row);
// makes a row softer. negative values leave it as it is.
void PxsScaleRow(PxsSolverRow& row, float softness, float relaxation);
