#include "JointRows.h"
#include "WheelShapeSim.h"

namespace
{
constexpr NxReal HALF_PI = 1.5707963705062866f;
constexpr double MIN_TANGENT = 1e-6;
constexpr NxReal MIN_SPEED = 1e-5f;
constexpr NxReal MIN_SLIP_SPEED = 1.0f;
constexpr NxReal FRICTION_RATE = 62.499996185302734f;

enum WheelRow
{
    ROW_SPRING,
    ROW_STOP,
    ROW_LONGITUDINAL,
    ROW_LATERAL,
};

// a cubic from zero to the extremum, a second one to the asymptote, then flat.
NxReal EvaluateTire(const NxTireFunctionDesc& tire, NxReal slip)
{
    const NxReal sign = slip >= 0.0f ? 1.0f : -1.0f;
    slip = std::fabs(slip);
    if (slip < tire.extremumSlip)
    {
        const NxReal t = slip / tire.extremumSlip;
        const NxReal square = t * t, cube = square * t;
        return (cube - square * 2.0f + t + (square * 3.0f - cube * 2.0f)) * (tire.extremumValue * sign);
    }
    if (!(slip <= tire.asymptoteSlip))
        return tire.asymptoteValue * sign;
    // the extremum is taken off after the division, as on the console.
    const NxReal t = slip / (tire.asymptoteSlip - tire.extremumSlip) - tire.extremumSlip;
    const NxReal square = t * t;
    const NxReal rise = square * 3.0f, fall = square * t * 2.0f;
    return ((fall - rise + 1.0f) * tire.extremumValue + (rise - fall) * tire.asymptoteValue) * sign;
}

NxReal GetSlipAngle(NxReal lateral, NxReal speed)
{
    if (std::fabs(speed) <= MIN_SPEED)
        return HALF_PI;
    const NxReal ratio = lateral / speed;
    if (!(ratio < 1.0f))
        return HALF_PI;
    return ratio > -1.0f ? std::asin(ratio) : -HALF_PI;
}
}

PxdConstraintDesc WheelShapeSim::MakeContactRow(const NxVec3& axis) const
{
    PxdConstraintDesc desc;
    desc.type = PXD_CONSTRAINT_PLANE_POINT;
    for (int i = 0; i < 2; ++i)
    {
        const Body* body = ContactBodies[i];
        desc.body[i] = body ? body->LowLevelBody : 0;
        desc.anchor[i] = ToLocal(body, Next.Point);
        desc.axis[i] = ToLocalAxis(body, axis);
    }
    desc.maxForce = NX_MAX_REAL;
    return desc;
}

namespace
{
void MoveRow(PxdHandle row, const PxdConstraintDesc& desc)
{
    PxdConstraintSetVec3(row, PXD_CONSTRAINT_AXIS_0, desc.axis[0]);
    PxdConstraintSetVec3(row, PXD_CONSTRAINT_AXIS_1, desc.axis[1]);
    PxdConstraintSetVec3(row, PXD_CONSTRAINT_ANCHOR_0, desc.anchor[0]);
    PxdConstraintSetVec3(row, PXD_CONSTRAINT_ANCHOR_1, desc.anchor[1]);
}

void UpdateRow(const Scene* scene, PxdHandle& row, PxdConstraintDesc& desc, NxReal offset)
{
    desc.offset = offset;
    if (row)
    {
        PxdConstraintSetFloat(row, PXD_CONSTRAINT_LINEAR_OFFSET, offset);
        MoveRow(row, desc);
        return;
    }
    desc.forceLimited = 1;
    desc.contact = 1;
    row = PxdConstraintCreate(scene->LowLevel, desc);
}
}

void WheelShapeSim::UpdateSuspension()
{
    if (Settings.suspensionTravel > 0.0f)
    {
        const bool alongAxis = Settings.wheelFlags & NX_WF_WHEEL_AXIS_CONTACT_NORMAL;
        PxdConstraintDesc desc = MakeContactRow(alongAxis ? GetWorldPose().M.GetColumn(1) : Next.Normal);
        // the spring stays as it was when the row was made.
        desc.spring = Settings.suspension.spring;
        desc.damping = Settings.suspension.damper;
        UpdateRow(OwnerScene, Constraints[ROW_SPRING], desc,
                  ContactDistance - (Settings.suspensionTravel + Settings.radius) + Next.Other->SkinWidth + SkinWidth
                      - Settings.suspension.targetValue);
    }
    else
        ReleaseRow(Constraints[ROW_SPRING]);

    // the wheel itself is in the ground: a stiff row.
    if (ContactDistance < Settings.radius)
    {
        PxdConstraintDesc desc = MakeContactRow(Next.Normal);
        UpdateRow(OwnerScene, Constraints[ROW_STOP], desc,
                  ContactDistance - Settings.radius + Next.Other->SkinWidth + SkinWidth);
    }
    else
        ReleaseRow(Constraints[ROW_STOP]);
}

void WheelShapeSim::UpdateTire(const NxVec3& velocity, NxReal slope)
{
    const NxReal dt = OwnerScene->TimeStep;
    const NxReal lateralSpeed = velocity.Dot(Next.LateralDirection);
    const NxReal slipAngle = GetSlipAngle(lateralSpeed, Length(velocity));
    ContactSpeed = velocity.Dot(Next.LongitudalDirection);

    if (!(Settings.wheelFlags & NX_WF_AXLE_SPEED_OVERRIDE))
    {
        if (Settings.longitudalTireForceFunction.stiffnessFactor != 0.0f)
            Next.AxleSpeed = ContactSpeed / Settings.radius;
        Next.AxleSpeed = ApplyTorques(Next.AxleSpeed, dt);
    }

    const NxReal wheelSpeed = -(Next.AxleSpeed * Settings.radius);
    const NxReal slipSpeed = wheelSpeed + ContactSpeed;
    const NxReal slip = std::fabs(wheelSpeed) <= MIN_SLIP_SPEED ? slipSpeed : slipSpeed / std::fabs(wheelSpeed);
    Next.LateralSlip = Settings.wheelFlags & NX_WF_INPUT_LAT_SLIPVELOCITY ? lateralSpeed : slipAngle;
    Next.LongitudalSlip = Settings.wheelFlags & NX_WF_INPUT_LNG_SLIPVELOCITY ? slipSpeed : slip;

    const NxTireFunctionDesc& lateralTire = Settings.lateralTireForceFunction;
    const NxTireFunctionDesc& longitudalTire = Settings.longitudalTireForceFunction;
    NxReal lateral = -EvaluateTire(lateralTire, Next.LateralSlip);
    NxReal longitudal = -EvaluateTire(longitudalTire, Next.LongitudalSlip);
    // both together stay inside the friction ellipse.
    const NxReal x = lateral / lateralTire.extremumValue, y = longitudal / longitudalTire.extremumValue;
    const NxReal used = y * y + x * x;
    if (!(used <= 1.0f))
    {
        const NxReal scale = 1.0f / std::sqrt(used);
        longitudal = longitudal * scale;
        lateral = scale * lateral;
    }
    const NxReal load = Next.Force * slope * dt;
    Next.LongitudalImpulse = longitudal * load;
    Next.LateralImpulse = load * lateral;
}

void WheelShapeSim::UpdateFriction()
{
    // the softness of the rows depends on the step.
    NxReal scale = 1.0f;
    if (!(OwnerScene->TimeStep <= 0.0f))
    {
        const NxReal steps = OwnerScene->TimeStep * FRICTION_RATE;
        scale = 1.0f / (steps * steps * (steps * steps));
    }

    PxdHandle& longitudalRow = Constraints[ROW_LONGITUDINAL];
    const NxReal longitudalStiffness = Settings.longitudalTireForceFunction.stiffnessFactor;
    if (longitudalStiffness != 0.0f)
    {
        const NxReal wheelSpeed = Next.AxleSpeed * Settings.radius;
        PxdConstraintDesc desc = MakeContactRow(Next.LongitudalDirection);
        desc.minForce = -NX_MAX_REAL;
        desc.spring = std::fabs(Next.LongitudalImpulse * longitudalStiffness) * scale;
        desc.velocity = wheelSpeed;
        if (longitudalRow)
        {
            PxdConstraintSetFloat(longitudalRow, PXD_CONSTRAINT_SPRING, desc.spring);
            PxdConstraintSetFloat(longitudalRow, PXD_CONSTRAINT_VELOCITY, wheelSpeed);
            MoveRow(longitudalRow, desc);
        }
        else
            longitudalRow = PxdConstraintCreate(OwnerScene->LowLevel, desc);
    }
    else
        ReleaseRow(longitudalRow);

    PxdHandle& lateralRow = Constraints[ROW_LATERAL];
    const NxReal lateralStiffness = Settings.lateralTireForceFunction.stiffnessFactor;
    if (lateralStiffness != 0.0f)
    {
        PxdConstraintDesc desc = MakeContactRow(Next.LateralDirection);
        desc.minForce = -NX_MAX_REAL;
        desc.spring = std::fabs(lateralStiffness * Next.LateralImpulse) * scale;
        if (lateralRow)
        {
            PxdConstraintSetFloat(lateralRow, PXD_CONSTRAINT_SPRING, desc.spring);
            MoveRow(lateralRow, desc);
        }
        else
            lateralRow = PxdConstraintCreate(OwnerScene->LowLevel, desc);
    }
    else
        ReleaseRow(lateralRow);
}

// 829dfa70
void WheelShapeSim::UpdateConstraints()
{
    NxVec3 velocity;
    if (ContactBodies[0])
        velocity = ContactBodies[0]->GetVelocityAt(Next.Point);
    if (ContactBodies[1])
        velocity = velocity - ContactBodies[1]->GetVelocityAt(Next.Point);

    const NxMat33& axes = GetWorldPose().M;
    const NxReal cosine = axes.GetColumn(1).Dot(Next.Normal);
    const NxReal slope = cosine >= 0.0f ? cosine : 0.0f;
    UpdateSuspension();

    const NxVec3 side = axes.GetColumn(0);
    NxVec3 lateral = side - Next.Normal * side.Dot(Next.Normal);
    const NxReal length = Length(lateral);
    if (length != 0.0f)
        lateral = lateral * (1.0f / length);
    // the axle stands on the ground, the tire has no direction.
    if (length <= MIN_TANGENT)
        return;
    const NxVec3 longitudal = lateral.Cross(Next.Normal);
    Next.LateralDirection = lateral;
    Next.LongitudalDirection = longitudal;
    if (Settings.steerAngle != 0.0f)
    {
        const NxReal c = std::cos(Settings.steerAngle), s = std::sin(Settings.steerAngle);
        Next.LateralDirection = lateral * c - longitudal * s;
        Next.LongitudalDirection = lateral * s + longitudal * c;
    }
    UpdateTire(velocity, slope);
    UpdateFriction();
}
