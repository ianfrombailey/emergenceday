#include "PxsContext.h"

#include <atomic>
#include <cmath>
#include <cstdio>

constexpr float Unlimited = 3.40282347e+38f;

float PxsHoldError(float error, float most, const char* of, u32 bodyA, u32 bodyB)
{
    if (std::fabs(error) <= most)
        return error;
    static std::atomic<unsigned> times;
    if (const unsigned time = ++times; (time & (time - 1)) == 0)
        std::fprintf(stderr, "physics: %s of %g m between bodies %d and %d held to %g, time %u\n", of, double(error), int(bodyA), int(bodyB), double(most), time);
    return error > 0.0f ? most : error < 0.0f ? -most : 0.0f;
}

static PxcVec3 InertiaResponse(const PxsSolverBody& body, const PxcVec3& v)
{
    const auto& i = body.InvInertia;
    return {i[0][0] * v.x + i[1][0] * v.y + i[2][0] * v.z, i[0][1] * v.x + i[1][1] * v.y + i[2][1] * v.z,
            i[0][2] * v.x + i[1][2] * v.y + i[2][2] * v.z};
}

static void SetResponse(PxsSolverRow& row, float inverse)
{
    row.Response = inverse == 0.0f ? 0.0f : 1.0f / inverse;
    row.Friction = row.Response * 0.7f;
}

void PxsSetLinearRow(PxsSolverRow& row, const PxcVec3& armA, const PxcVec3& axisA, const PxcVec3& armB, const PxcVec3& axisB)
{
    const PxcVec3 angularB = PxcCross(armB, axisB);
    row.LinearA = axisA;
    row.LinearB = axisB;
    row.AngularA = PxcCross(armA, axisA);
    row.AngularB.x = angularB.x;
    row.AngularB.y = angularB.y;
    row.AngularB.z = angularB.z;
    row.ResponseA = InertiaResponse(*row.BodyA, row.AngularA);
    row.ResponseB = InertiaResponse(*row.BodyB, angularB);
    SetResponse(row, PxcDot(row.ResponseB, angularB) + PxcDot(axisB, axisB) * row.BodyB->InvMass +
                         (PxcDot(row.ResponseA, row.AngularA) + PxcDot(axisA, axisA) * row.BodyA->InvMass));
}

void PxsSetAngularRow(PxsSolverRow& row, const PxcVec3& axisA, const PxcVec3& axisB)
{
    row.LinearA = axisA;
    row.LinearB = axisB;
    SetResponse(row, PxcDot(InertiaResponse(*row.BodyA, axisA), axisA) + PxcDot(InertiaResponse(*row.BodyB, axisB), axisB));
}

void PxsSetRowSpring(PxsSolverRow& row, float spring, float damping, float dt)
{
    const float stiffness = spring * dt;
    const float total = (damping >= 1e-05f ? damping : 1e-05f) + stiffness;
    PxsScaleRow(row, 1.0f / (total * dt), stiffness / total);
}

void PxsConstraint::SetBodies(PxdHandle a, PxdHandle b)
{
    BodyA = a ? Dynamics->FindBody(a) : nullptr;
    BodyB = b ? Dynamics->FindBody(b) : nullptr;
    PxsBody* owner = BodyA;
    if (!owner || (BodyB && owner->GetIndex() >= BodyB->GetIndex()))
        owner = BodyB;
    Link.InsertBefore(owner->GetConstraints());
}

// 82a6fa10
PxsRowConstraint* PxsDynamicsContext::CreateConstraint(const PxsRowConstraintDesc& desc)
{
    PxsRowConstraint* constraint = RowConstraints.Get();
    if (constraint)
        constraint->Initialize(desc);
    return constraint;
}

// 82a6fa60
PxsPointConstraint* PxsDynamicsContext::CreateConstraint(const PxsPointConstraintDesc& desc)
{
    PxsPointConstraint* constraint = PointConstraints.Get();
    if (constraint)
        constraint->Initialize(desc);
    return constraint;
}

// 82a784c8
PxdHandle PxsRowConstraint::GetHandle() const
{
    return PxdMakeHandle(Dynamics->GetContext()->GetIndex(), PXD_HANDLE_ROW_CONSTRAINT, Index);
}

// 82a786f8
void PxsRowConstraint::Release()
{
    Link.Unlink();
    Dynamics->ReleaseConstraint(this);
}

// 82a78728
void PxsRowConstraint::Initialize(const PxsRowConstraintDesc& desc)
{
    Type = desc.Type;
    PointA = desc.PointA;
    PointB = desc.PointB;
    AxisA = desc.AxisA;
    AxisB = desc.AxisB;
    BounceVelocity = desc.BounceVelocity;
    MinForce = desc.MinForce;
    MaxForce = desc.MaxForce;
    Error = desc.Error;
    Spring = desc.Spring;
    Damping = desc.Damping;
    ReportForce = desc.ReportForce != 0;
    Force.UseFirst = desc.ReportRelaxed == 0;
    SetBodies(desc.BodyA, desc.BodyB);
}

// 82a78580
float PxsRowConstraint::GetForce() const
{
    const float force = Force.Force >= MinForce ? Force.Force : MinForce;
    return force >= MaxForce ? MaxForce : force;
}

// 82a78898
void PxsRowConstraint::PrepareRows(PxsSolverRows& rows, float dt)
{
    Force.Force = 0.0f;
    if (Type != 1 && Type != 2)
        return;
    PxsSolverRow& row = rows.Add(Type == 1 ? PXS_ROW_AXIS : PXS_ROW_ANGULAR, BodyA ? BodyA->GetSolverBody() : nullptr,
                                 BodyB ? BodyB->GetSolverBody() : nullptr);
    const PxcVec3 axisA = BodyA ? PxcRotate(BodyA->GetPose().q, AxisA) : AxisA;
    const PxcVec3 axisB = BodyB ? PxcRotate(BodyB->GetPose().q, AxisB) : AxisB;
    row.Bias = Dynamics->GetInvTimeStep() * Error;
    row.BounceVelocity = BounceVelocity;
    row.MinForce = MinForce;
    row.MaxForce = MaxForce;
    if (Type == 1)
    {
        const PxcVec3 armA = BodyA ? PxcRotate(BodyA->GetPose().q, PointA) : PointA;
        const PxcVec3 armB = BodyB ? PxcRotate(BodyB->GetPose().q, PointB) : PointB;
        PxsSetLinearRow(row, armA, axisA, armB, axisB);
    }
    else
    {
        PxsSetAngularRow(row, axisA, axisB);
    }
    if (Spring != Unlimited || Damping > 0.0f)
        PxsSetRowSpring(row, Spring, Damping, dt);
    if (ReportForce)
        row.Feedback = &Force;
}

// 82a79380
PxdHandle PxsPointConstraint::GetHandle() const
{
    return PxdMakeHandle(Dynamics->GetContext()->GetIndex(), PXD_HANDLE_POINT_CONSTRAINT, Index);
}

// 82a79618
void PxsPointConstraint::Release()
{
    Link.Unlink();
    Dynamics->ReleaseConstraint(this);
}

// 82a79648
void PxsPointConstraint::Initialize(const PxsPointConstraintDesc& desc)
{
    FrameA = desc.FrameA;
    FrameB = desc.FrameB;
    Error = desc.Error;
    Velocity = desc.Velocity;
    MinForce = desc.MinForce;
    MaxForce = desc.MaxForce;
    StaticFriction = desc.StaticFriction;
    StaticFriction2 = desc.StaticFriction2;
    DynamicFriction = desc.DynamicFriction;
    DynamicFriction2 = desc.DynamicFriction2;
    Restitution = desc.Restitution;
    Anisotropic = desc.Anisotropic != 0;
    ReportForce = desc.ReportForce != 0;
    SetBodies(desc.BodyA, desc.BodyB);
}

// 82a79810
void PxsPointConstraint::PrepareRows(PxsSolverRows& rows, float)
{
    PxsSolverRow& row = rows.Add(Anisotropic ? PXS_ROW_JOINT_ANISOTROPIC : PXS_ROW_JOINT, BodyA ? BodyA->GetSolverBody() : nullptr,
                                 BodyB ? BodyB->GetSolverBody() : nullptr);
    row.LinearA = BodyA ? PxcRotate(BodyA->GetPose().q, FrameA.p) : FrameA.p;
    row.LinearB = BodyB ? PxcRotate(BodyB->GetPose().q, FrameB.p) : FrameB.p;
    row.AngularB = BodyA ? PxcMultiply(BodyA->GetPose().q, FrameA.q) : FrameA.q;
    row.Bias = StaticFriction;
    row.Friction = DynamicFriction;
    if (Anisotropic)
    {
        row.Response = StaticFriction2;
        row.Friction2 = DynamicFriction2;
        row.Impulse2 = StaticFriction / StaticFriction2;
    }
    row.ResponseB = PxcScale(Error, Dynamics->GetInvTimeStep());
    row.MaxForce = MaxForce;
    row.MinForce = MinForce;

    float target = Velocity.x;
    const float velocity = row.GetRelativeVelocity();
    if (velocity < Dynamics->GetBounceThreshold() && Restitution > 0.0f)
    {
        row.ResponseB.x = 0.0f;
        target = -(Restitution * velocity);
    }
    row.BounceVelocity = target;
    if (ReportForce)
    {
        Force.Force = {};
        row.Feedback = &Force;
    }
}
