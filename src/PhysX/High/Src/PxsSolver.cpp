#include "PxsSolver.h"
#include "PxsContext.h"

static PxcVec3 Vec(const PxcQuat& q)
{
    return {q.x, q.y, q.z};
}

// the inverse inertia is symmetric, its rows are used as columns.
static PxcVec3 Turn(const PxsSolverBody& body, const PxcVec3& v)
{
    const auto& m = body.InvInertia;
    return {m[0][0] * v.x + m[1][0] * v.y + m[2][0] * v.z, m[0][1] * v.x + m[1][1] * v.y + m[2][1] * v.z,
            m[0][2] * v.x + m[1][2] * v.y + m[2][2] * v.z};
}

static float InverseOrZero(float value)
{
    return value == 0.0f ? 0.0f : 1.0f / value;
}

// a nan becomes 0 too.
static float PositivePart(float value)
{
    return value >= 0.0f ? value : 0.0f;
}

static float AxisVelocity(const PxsSolverRow& row, const PxsSolverBody& a, const PxsSolverBody& b)
{
    return PxcDot(row.LinearA, a.LinearVelocity) + PxcDot(row.AngularA, a.AngularVelocity) - PxcDot(row.LinearB, b.LinearVelocity) -
           PxcDot(Vec(row.AngularB), b.AngularVelocity);
}

static void ApplyAxis(const PxsSolverRow& row, PxsSolverBody& a, PxsSolverBody& b, float impulse)
{
    a.LinearVelocity = PxcAddScaled(a.LinearVelocity, PxcScale(row.LinearA, impulse), a.InvMass);
    a.AngularVelocity = PxcAddScaled(a.AngularVelocity, row.ResponseA, impulse);
    b.LinearVelocity = PxcSub(b.LinearVelocity, PxcScale(PxcScale(row.LinearB, impulse), b.InvMass));
    b.AngularVelocity = PxcSub(b.AngularVelocity, PxcScale(row.ResponseB, impulse));
}

// adds to the impulse of a row within its limits and returns the change.
static float AddLimited(PxsSolverRow& row, float change)
{
    const float before = row.Impulse2;
    const float impulse = before + change;
    if (row.MinForce > impulse)
    {
        row.Impulse2 = row.MinForce;
        return row.MinForce - before;
    }
    if (impulse > row.MaxForce)
    {
        row.Impulse2 = row.MaxForce;
        return row.MaxForce - before;
    }
    row.Impulse2 = impulse;
    return change;
}

// 82a7e6d0
static u32 SolveContact(PxsSolverRow* rows, PxsSolverState& state)
{
    PxsSolverBody& a = *rows->BodyA;
    PxsSolverBody& b = *rows->BodyB;
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
    {
        PxsSolverRow& row = rows[i];
        const float push = (row.BounceVelocity - AxisVelocity(row, a, b)) * row.Response;
        row.Impulse += push;
        const float before = row.Impulse2;
        float change = push - row.Bias * row.Friction;
        float impulse = before + change;
        if (0.0f > impulse)
        {
            impulse = 0.0f;
            change = 0.0f - before;
        }
        row.Impulse2 = impulse;
        ApplyAxis(row, a, b, change);
        if (row.Patch != state.Patch)
        {
            state.Patch = row.Patch;
            state.PatchForce = 0.0f;
        }
        state.PatchForce += impulse;
    }
    return remaining;
}

// 82a7e8b8
static u32 SolveAxis(PxsSolverRow* rows, PxsSolverState&)
{
    PxsSolverBody& a = *rows->BodyA;
    PxsSolverBody& b = *rows->BodyB;
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
    {
        PxsSolverRow& row = rows[i];
        const float push = (row.BounceVelocity - AxisVelocity(row, a, b)) * row.Response;
        row.Impulse += push;
        ApplyAxis(row, a, b, AddLimited(row, push - row.Bias * row.Friction));
    }
    return remaining;
}

// 82a7f5b0
static u32 SolveAngular(PxsSolverRow* rows, PxsSolverState&)
{
    PxsSolverBody& a = *rows->BodyA;
    PxsSolverBody& b = *rows->BodyB;
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
    {
        PxsSolverRow& row = rows[i];
        const float velocity = PxcDot(row.LinearA, a.AngularVelocity) - PxcDot(row.LinearB, b.AngularVelocity);
        const float push = (row.BounceVelocity - velocity) * row.Response;
        row.Impulse += push;
        const float change = AddLimited(row, push - row.Bias * row.Friction);
        a.AngularVelocity = PxcAdd(a.AngularVelocity, Turn(a, PxcScale(row.LinearA, change)));
        b.AngularVelocity = PxcSub(b.AngularVelocity, Turn(b, PxcScale(row.LinearB, change)));
    }
    return remaining;
}

// 82a766a0
void PxsPrepareJointRow(PxsSolverRow& row)
{
    if (!(row.Enabled & 1))
        return;
    row.Enabled &= 0xfe;
    const PxsSolverBody& a = *row.BodyA;
    const PxsSolverBody& b = *row.BodyB;
    const auto response = [&](const PxcVec3& axis) {
        const PxcVec3 turnA = PxcCross(Turn(a, PxcCross(row.LinearA, axis)), row.LinearA);
        const PxcVec3 turnB = PxcCross(Turn(b, PxcCross(row.LinearB, axis)), row.LinearB);
        return InverseOrZero(PxcDot(turnA, axis) + a.InvMass + PxcDot(turnB, axis) + b.InvMass);
    };
    row.ResponseA = {response(PxcAxisX(row.AngularB)), response(PxcAxisY(row.AngularB)), response(PxcAxisZ(row.AngularB))};
    row.ResponseB.y *= row.ResponseA.y;
    row.ResponseB.z *= row.ResponseA.z;
    row.ResponseB.x = row.ResponseA.x * row.ResponseB.x * 0.8f;
}

// a joint row works in the frame AngularB: a limited impulse along x and friction in the plane of y and z.
struct JointStep
{
    PxcVec3 X, Y, Z;
    PxcVec3 Velocity;
    PxcVec3 Impulse;

    // moves the impulse along x. false when there is no friction to solve.
    bool Push(PxsSolverRow& row)
    {
        PxsPrepareJointRow(row);
        const PxsSolverBody& a = *row.BodyA;
        const PxsSolverBody& b = *row.BodyB;
        X = PxcAxisX(row.AngularB);
        Y = PxcAxisY(row.AngularB);
        Z = PxcAxisZ(row.AngularB);
        Velocity = PxcSub(PxcAdd(a.LinearVelocity, PxcCross(a.AngularVelocity, row.LinearA)),
                          PxcAdd(b.LinearVelocity, PxcCross(b.AngularVelocity, row.LinearB)));
        const float before = row.Impulse;
        float change = (row.BounceVelocity - PxcDot(Velocity, X)) * row.ResponseA.x - row.ResponseB.x;
        const float impulse = before + change;
        if (impulse > row.MaxForce)
        {
            row.Impulse = row.MaxForce;
            change = row.MaxForce - before;
        }
        else if (impulse < row.MinForce)
        {
            row.Impulse = row.MinForce;
            change = row.MinForce - before;
        }
        else
            row.Impulse = impulse;
        Impulse = PxcScale(X, change);
        return row.Impulse > 0.0f && (row.Bias != 0.0f || row.Friction != 0.0f);
    }
    float ChangeY(const PxsSolverRow& row) const { return -(PxcDot(Velocity, Y) * row.ResponseA.y) - row.ResponseB.y; }
    float ChangeZ(const PxsSolverRow& row) const { return -(PxcDot(Velocity, Z) * row.ResponseA.z) - row.ResponseB.z; }

    void Apply(const PxsSolverRow& row) const
    {
        if (PxcDot(Impulse, Impulse) == 0.0f)
            return;
        PxsSolverBody& a = *row.BodyA;
        PxsSolverBody& b = *row.BodyB;
        a.LinearVelocity = PxcAddScaled(a.LinearVelocity, Impulse, a.InvMass);
        a.AngularVelocity = PxcAdd(a.AngularVelocity, Turn(a, PxcCross(row.LinearA, Impulse)));
        b.LinearVelocity = PxcSub(b.LinearVelocity, PxcScale(Impulse, b.InvMass));
        b.AngularVelocity = PxcSub(b.AngularVelocity, Turn(b, PxcCross(row.LinearB, Impulse)));
    }
};

// 82a7ebe0
static u32 SolveJoint(PxsSolverRow* rows, PxsSolverState&)
{
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
    {
        PxsSolverRow& row = rows[i];
        JointStep step;
        if (step.Push(row))
        {
            const float limit = row.Bias * row.Impulse;
            const PxcVec3 before = row.AngularA;
            PxcVec3 change = PxcAdd(PxcScale(step.Y, step.ChangeY(row)), PxcScale(step.Z, step.ChangeZ(row)));
            PxcVec3 friction = PxcAdd(before, change);
            const float lengthSq = friction.y * friction.y + (friction.x * friction.x + friction.z * friction.z);
            if (lengthSq > limit * limit)
            {
                friction = PxcScale(friction, row.Friction * row.Impulse / std::sqrt(lengthSq));
                change = PxcSub(friction, before);
            }
            row.AngularA = friction;
            step.Impulse = PxcAdd(step.Impulse, change);
        }
        step.Apply(row);
    }
    return remaining;
}

// 82a7f0b8: the two directions of the plane have a dynamic friction of their own.
static u32 SolveJointAnisotropic(PxsSolverRow* rows, PxsSolverState&)
{
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
    {
        PxsSolverRow& row = rows[i];
        JointStep step;
        if (step.Push(row))
        {
            const float limit = row.Impulse * row.Bias;
            const float beforeY = PxcDot(row.AngularA, step.Y);
            const float beforeZ = PxcDot(row.AngularA, step.Z);
            float changeY = step.ChangeY(row);
            float changeZ = step.ChangeZ(row);
            const float frictionY = beforeY + changeY;
            const float frictionZ = beforeZ + changeZ;
            if (std::fabs(frictionY) > limit)
                changeY = row.Friction * row.Impulse / std::fabs(frictionY) * frictionY - beforeY;
            if (std::fabs(frictionZ) > limit)
                changeZ = row.Friction2 * row.Impulse / std::fabs(frictionZ) * frictionZ - beforeZ;
            const PxcVec3 change = PxcAdd(PxcScale(step.Y, changeY), PxcScale(step.Z, changeZ));
            row.AngularA = PxcAdd(row.AngularA, change);
            step.Impulse = PxcAdd(step.Impulse, change);
        }
        step.Apply(row);
    }
    return remaining;
}

// 82a7f828: turns the arms of a new friction row into its angular directions. the original returns the velocity too.
static void PrepareFrictionRow(PxsSolverRow& row, const PxsSolverBody& a, const PxsSolverBody& b)
{
    row.Enabled &= 0xfe;
    row.AngularA = PxcCross(row.AngularA, row.LinearA);
    const PxcVec3 angularB = PxcCross(Vec(row.AngularB), row.LinearB);
    row.AngularB.x = angularB.x;
    row.AngularB.y = angularB.y;
    row.AngularB.z = angularB.z;
    row.ResponseA = Turn(a, row.AngularA);
    row.ResponseB = Turn(b, angularB);
    row.Response = InverseOrZero(PxcDot(row.AngularA, row.ResponseA) + a.InvMass * PxcDot(row.LinearA, row.LinearA) + PxcDot(angularB, row.ResponseB) +
                                 PxcDot(row.LinearB, row.LinearB) * b.InvMass);
}

// 82a7fd08
static u32 SolveFriction(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    if (!state.Friction || state.PatchForce == 0.0f)
        return remaining;
    state.Patch = nullptr;
    PxsSolverBody& a = *rows->BodyA;
    PxsSolverBody& b = *rows->BodyB;
    for (u32 i = 0; i <= remaining; ++i)
    {
        PxsSolverRow& row = rows[i];
        if (row.Enabled & 1)
            PrepareFrictionRow(row, a, b);
        const float before = row.Impulse2;
        float change = 0.0f - (row.Bias + AxisVelocity(row, a, b)) * row.Response;
        float impulse = before + change;
        const float size = std::fabs(impulse);
        if (size > state.PatchForce * row.Friction)
        {
            row.Enabled |= 4;
            impulse = impulse * (state.PatchForce * row.AngularB.w * (1.0f / size));
            change = impulse - before;
        }
        row.Impulse2 = impulse;
        ApplyAxis(row, a, b, change);
    }
    return remaining;
}

static void ReportRows(PxsSolverRow* rows, u32 remaining)
{
    for (u32 i = 0; i <= remaining; ++i)
    {
        if (rows[i].Feedback)
            rows[i].Feedback->Update(rows[i]);
    }
}

// 82a7ea90
static u32 FinishContact(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
        rows[i].Bias = PositivePart(rows[i].Bias);
    SolveContact(rows, state);
    ReportRows(rows, remaining);
    return remaining;
}

static void DropAxisBias(PxsSolverRow* rows, u32 remaining)
{
    for (u32 i = 0; i <= remaining; ++i)
        rows[i].Bias = rows[i].Enabled & 2 ? PositivePart(rows[i].Bias) : 0.0f;
}

// 82a7eb28
static u32 FinishAxis(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    DropAxisBias(rows, remaining);
    SolveAxis(rows, state);
    ReportRows(rows, remaining);
    return remaining;
}

// 82a7fc50
static u32 FinishAngular(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    DropAxisBias(rows, remaining);
    SolveAngular(rows, state);
    ReportRows(rows, remaining);
    return remaining;
}

static void DropJointBias(PxsSolverRow* rows, u32 remaining)
{
    for (u32 i = 0; i <= remaining; ++i)
        rows[i].ResponseB = {PositivePart(rows[i].ResponseB.x), 0.0f, 0.0f};
}

// 82a7fb00
static u32 FinishJoint(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    DropJointBias(rows, remaining);
    SolveJoint(rows, state);
    ReportRows(rows, remaining);
    return remaining;
}

// 82a7fba8
static u32 FinishJointAnisotropic(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    DropJointBias(rows, remaining);
    SolveJointAnisotropic(rows, state);
    ReportRows(rows, remaining);
    return remaining;
}

// 82a80020
static u32 FinishFriction(PxsSolverRow* rows, PxsSolverState& state)
{
    const u32 remaining = rows->Remaining;
    for (u32 i = 0; i <= remaining; ++i)
        rows[i].Bias = 0.0f;
    SolveFriction(rows, state);
    ReportRows(rows, remaining);
    return remaining;
}

// solves a block of rows and returns how many follow the first one.
using SolveBlock = u32 (*)(PxsSolverRow* rows, PxsSolverState& state);

// 82bb6360 and 82bb637c, by row type.
static const SolveBlock SolveTable[7] = {nullptr, SolveContact, SolveJoint, SolveJointAnisotropic, SolveAxis, SolveAngular, SolveFriction};
static const SolveBlock FinishTable[7] = {nullptr, FinishContact, FinishJoint, FinishJointAnisotropic, FinishAxis, FinishAngular, FinishFriction};

static void SolvePass(PxsSolverRow* rows, u32 rowCount, PxsSolverState& state, u32 pass)
{
    state.Patch = nullptr;
    for (u32 i = 0; i < rowCount; ++i)
    {
        // a row with fewer iterations joins later.
        if (rows[i].Iterations >= pass)
            i += SolveTable[rows[i].Type](&rows[i], state);
    }
    ++state.Pass;
}

// 82a7e4e0
void PxsSolverCore::Solve(u32 passCount, PxsSolverBody* bodies, u32 bodyCount, PxsSolverRow* rows, u32 rowCount, float dt)
{
    PxsSolverState state;
    state.TimeStep = dt;
    state.PassCount = passCount;
    // there are never less than two passes.
    SolvePass(rows, rowCount, state, passCount);
    for (u32 pass = passCount - 1; pass > 1; --pass)
        SolvePass(rows, rowCount, state, pass);
    state.Friction = 1;
    SolvePass(rows, rowCount, state, 1);

    // the bodies move with the velocity they have now, the one without position errors is kept for the next step.
    state.Patch = nullptr;
    for (u32 i = 0; i < bodyCount; ++i)
        bodies[i].SaveMotion();
    for (u32 i = 0; i < rowCount; ++i)
        i += FinishTable[rows[i].Type](&rows[i], state);
}

// 82a7fab8
PxsSolverCore* PxsCreateSolverCore()
{
    return new PxsSolverCore;
}

// 82a764f0
void PxsScaleRow(PxsSolverRow& row, float softness, float relaxation)
{
    if (row.Type != PXS_ROW_CONTACT && row.Type != PXS_ROW_AXIS && row.Type != PXS_ROW_ANGULAR)
        return;
    if (!(relaxation < 0.0f))
        row.Friction = relaxation * row.Friction;
    if (softness < 0.0f)
        return;
    const float scale = 1.0f / (row.Response * softness + 1.0f);
    row.Friction = scale * row.Friction;
    row.Response = row.Response * scale;
}
