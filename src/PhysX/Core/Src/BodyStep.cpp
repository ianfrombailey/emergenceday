// what the scene does with a body in every step: forces, fast motion, frozen axes and falling asleep.
#include <cmath>

#include "Body.h"
#include "PxdAtom.h"
#include "Scene.h"

namespace
{
constexpr int CONTINUOUS_CD = 0x08;
constexpr int ADAPTIVE_FORCE = 0x41;

constexpr NxReal MaxTurnOfStep = 1.5393804f;    // almost a quarter turn, in radians
constexpr NxReal SleepyCounter = 0.19999999f;   // below this the body is about to fall asleep
constexpr NxReal MovingWakeCounter = 0.39999998f;

NxReal LengthSquared(const NxVec3& v) { return v.Dot(v); }
NxReal GetRate(NxReal timeStep, NxReal inverseTimeStep) { return timeStep > 0.0f ? inverseTimeStep : 0.0f; }

// 829ad2c8: false when there is no turn.
bool TurnBy(NxQuat& orientation, const NxVec3& angularVelocity, NxReal timeStep)
{
    const NxReal squared = LengthSquared(angularVelocity);
    if (squared == 0.0f)
        return false;
    const NxReal speed = std::sqrt(squared);
    const NxReal halfAngle = speed * timeStep * 0.5f;
    const NxVec3 axis = angularVelocity * (std::sin(halfAngle) / speed);
    orientation = MultiplyQuat({axis.x, axis.y, axis.z, std::cos(halfAngle)}, orientation);
    orientation.Normalize();
    return true;
}

// a slow average of the velocity. returns the square of the mean of the old and the new value.
NxReal Filter(NxVec3& average, const NxVec3& velocity)
{
    const NxVec3 old = average;
    average = average * 0.9f + velocity * 0.100000024f;
    return LengthSquared(old + average) * 0.25f;
}
}

NxVec3 Body::GetStepTurn(NxReal rate) const
{
    const NxQuat turn = MultiplyQuat(MassPose.q, Conjugate(PreviousRotation));
    const NxVec3 axis = NxVec3(turn.x, turn.y, turn.z) * rate * 2.0f;
    return turn.w >= 0.0f ? axis : axis * -1.0f;
}

void Body::MovedByStep(const Pose& pose)
{
    MarkChanged();
    MassPose = pose;
    PoseChanged = true;
}

// 829ad038
void Body::SendForces(NxReal, NxReal inverseTimeStep, bool always, bool share)
{
    const bool adaptive = GNxSdkParameters[ADAPTIVE_FORCE] != 0.0f;
    const bool wasShared = State & BODY_FORCES_WERE_SHARED;
    const bool sharesChanged = adaptive && (ContactCount != PreviousContactCount || wasShared != share);
    if (!(Flags & BODY_KINEMATIC) && (ForcesChanged || (!(Flags & BODY_NO_GRAVITY) && (sharesChanged || always))))
    {
        State = share ? State | BODY_FORCES_WERE_SHARED : State & ~BODY_FORCES_WERE_SHARED;
        const NxReal part = share && ContactCount > 1 && adaptive ? 1.0f / static_cast<NxReal>(ContactCount) : 1.0f;
        const NxReal spread = OwnerSimulation->InverseStepCount;
        NxVec3 values[2] = {(SmoothForce * spread * inverseTimeStep + Force) * part,
                            Torque + SmoothTorque * spread * inverseTimeStep};
        if (!(Flags & BODY_NO_GRAVITY))
            values[0] = OwnerSimulation->Gravity * part + values[0];
        PxdAtomSetVector(LowLevelBody, PXD_ATOM_ACCELERATION, &values[0].x);
        if (ForcesChanged == 1)
            ForcesChanged = 0;
    }
    // the low level keeps them for the other steps of this simulate call.
    if (OwnerSimulation->StepCount == OwnerSimulation->StepsLeft + 1)
    {
        Force = Torque = SmoothForce = SmoothTorque = {};
        if (ForcesChanged)
            --ForcesChanged;
    }
    PreviousContactCount = ContactCount;
}

// 829ad440: a body that is fast for its size takes part in the continuous collision.
void Body::UpdateFastMotion(NxReal timeStep, NxReal inverseTimeStep)
{
    bool continuous = false;
    if ((State & BODY_HAS_CCD_SHAPES) && GNxSdkParameters[CONTINUOUS_CD] != 0.0f)
    {
        const bool atImpact = ImpactTime < 0.01f || (ImpactTime >= 1.0f && ImpactTime < 1.01f);
        State = atImpact ? State | BODY_AT_IMPACT : State & ~(BODY_AT_IMPACT | BODY_NO_STEP_TURN);
        ImpactTime = NX_MAX_REAL;
        const NxReal rate = GetRate(timeStep, inverseTimeStep);
        StepLinearVelocity = (MassPose.p - PreviousMassPosition) * rate;
        StepAngularVelocity = GetStepTurn(rate);
        if (Flags & BODY_KINEMATIC)
        {
            State &= ~(BODY_MOVES_FAST | BODY_TURNS_FAST);
        }
        else
        {
            const NxReal spin = Length(StepAngularVelocity);
            if (spin * timeStep > MaxTurnOfStep)
                StepAngularVelocity *= MaxTurnOfStep / (spin * timeStep);
            const NxReal threshold = GetCCDMotionThreshold();
            State &= ~(BODY_MOVES_FAST | BODY_TURNS_FAST);
            if (LengthSquared(StepLinearVelocity) > threshold * threshold)
                State |= BODY_MOVES_FAST;
            if (BoundingRadius * spin > threshold)
                State |= BODY_TURNS_FAST;
            continuous = true;
        }
    }
    PxdAtomSetInt(LowLevelBody, PXD_ATOM_CCD_MOTION, continuous);
}

// 829ad730
bool Body::GetSweptBounds(NxBounds3& bounds) const
{
    if (BoundingRadius == 0.0f || GNxSdkParameters[CONTINUOUS_CD] == 0.0f)
        return false;
    const auto sweep = [this](NxReal from, NxReal to, NxReal& low, NxReal& high) {
        low = (to > from ? from : to) - BoundingRadius;
        high = (to > from ? to : from) + BoundingRadius;
    };
    sweep(PreviousMassPosition.x, MassPose.p.x, bounds.min.x, bounds.max.x);
    sweep(PreviousMassPosition.y, MassPose.p.y, bounds.min.y, bounds.max.y);
    sweep(PreviousMassPosition.z, MassPose.p.z, bounds.min.z, bounds.max.z);
    return true;
}

// 829af630: the position and the rotation take turns: the first one puts the other back, the second one counts from one.
bool Body::AdvancePosition(NxReal fraction)
{
    const bool first = !(OwnerSimulation->StepStamp & 1);
    const NxReal time = first ? fraction : fraction + 1.0f;
    if ((Flags & BODY_KINEMATIC) || time >= ImpactTime)
        return false;
    ImpactTime = time;
    const NxReal elapsed = OwnerSimulation->TimeStep * fraction;
    MovedByStep({MassPose.q, PreviousMassPosition + StepLinearVelocity * elapsed});
    if (first)
    {
        MassPose.q = PreviousRotation;
        State |= BODY_INERTIA_OUTDATED;
    }
    OnMassPoseChanged();
    return true;
}

// 82a1fdb8
void Body::LeaveAlong(const NxVec3& normal)
{
    const NxReal speed = LinearVelocity.Dot(normal);
    NxVec3 velocity = LinearVelocity;
    if (speed < 0.0f)
        velocity = velocity - normal * speed;
    if (!PoseChanged && !VelocityChanged)
        OwnerSimulation->QueueChangedBody(this);
    VelocityChanged = true;
    LinearVelocity = velocity + normal;
}

// 829af778
bool Body::AdvanceRotation(NxReal fraction)
{
    const bool first = OwnerSimulation->StepStamp & 1;
    const NxReal time = first ? fraction : fraction + 1.0f;
    if ((Flags & BODY_KINEMATIC) || time >= ImpactTime)
        return false;
    ImpactTime = time;
    MovedByStep({PreviousRotation, MassPose.p});
    Turn(OwnerSimulation->TimeStep * fraction);
    if (first)
        MassPose.p = PreviousMassPosition;
    OnMassPoseChanged();
    return true;
}

// 829af588
void Body::Turn(NxReal timeStep)
{
    Pose pose = MassPose;
    TurnBy(pose.q, StepAngularVelocity, timeStep);
    MovedByStep(pose);
    State |= BODY_INERTIA_OUTDATED;
}

// 829b0620
void Body::ApplyFrozenAxes(NxReal timeStep, NxReal inverseTimeStep)
{
    if (Flags & BODY_FROZEN)
    {
        NxVec3 position = MassPose.p;
        NxVec3 linear = LinearVelocity;
        NxVec3 angular = AngularVelocity;
        const auto freeze = [this](u32 flag, NxReal& value, NxReal& velocity, NxReal frozenValue) {
            if (!(Flags & flag))
                return;
            value = frozenValue;
            velocity = 0.0f;
        };
        freeze(BODY_FROZEN_POSITION_X, position.x, linear.x, PreviousMassPosition.x);
        freeze(BODY_FROZEN_POSITION_Y, position.y, linear.y, PreviousMassPosition.y);
        freeze(BODY_FROZEN_POSITION_Z, position.z, linear.z, PreviousMassPosition.z);
        if (Flags & BODY_FROZEN_ROTATION)
        {
            StepAngularVelocity = GetStepTurn(GetRate(timeStep, inverseTimeStep));
            freeze(BODY_FROZEN_ROTATION_X, StepAngularVelocity.x, angular.x, 0.0f);
            freeze(BODY_FROZEN_ROTATION_Y, StepAngularVelocity.y, angular.y, 0.0f);
            freeze(BODY_FROZEN_ROTATION_Z, StepAngularVelocity.z, angular.z, 0.0f);
        }
        if ((State & BODY_NO_STEP_TURN) && GNxSdkParameters[CONTINUOUS_CD] != 0.0f)
            StepAngularVelocity = angular = {};
        if (Flags & BODY_FROZEN_ROTATION)
        {
            SetVelocities(LinearVelocity, angular);
            MovedByStep({PreviousRotation, MassPose.p});
            Turn(timeStep);
        }
        if (Flags & (BODY_FROZEN & ~BODY_FROZEN_ROTATION))
        {
            SetVelocities(linear, AngularVelocity);
            MovedByStep({MassPose.q, position});
        }
        OnMassPoseChanged();
    }
    UpdateSleep(timeStep);
    State &= ~BODY_STATE_20;
    if ((Flags & BODY_KINEMATIC) && !PoseChanged && !VelocityChanged)
        SetVelocities(LinearVelocity, AngularVelocity);
}

void Body::FallAsleep()
{
    PxdAtomSetInt(LowLevelBody, PXD_ATOM_SLEEPING, 1);
    WakeCounter = 0.0f;
}

// the kinetic energy per mass of the average motion decides.
void Body::UpdateSleepByEnergy(NxReal timeStep)
{
    if (WakeCounter < SleepyCounter)
    {
        const NxReal rate = timeStep > 0.0f ? 1.0f / timeStep : 0.0f;
        const NxReal weight = static_cast<NxReal>(InteractionCounts[0] + InteractionCounts[1] + InteractionCounts[2]) + 1.0f;
        const NxVec3 inverseInertia = GetInverseInertia();
        SleepLinearSum += (MassPose.p - PreviousMassPosition) * rate;
        SleepAngularSum += RotateInverse(MassPose.q, GetStepTurn(rate));
        const NxVec3 spin = SleepAngularSum;
        const NxReal angular = spin.x * spin.x * (1.0f / inverseInertia.x) + spin.y * spin.y * (1.0f / inverseInertia.y) +
                               spin.z * spin.z * (1.0f / inverseInertia.z);
        const NxReal energy = (GetInverseMass() * angular + LengthSquared(SleepLinearSum)) * 0.5f;
        const NxReal threshold = SleepEnergyThreshold * weight;
        if (energy > threshold)
        {
            const NxReal ratio = energy / threshold;
            KeepAwake(weight * timeStep + (ratio >= 2.0f ? 2.0f : ratio) * SleepyCounter);
            SleepLinearSum = SleepAngularSum = {};
        }
    }
    if (WakeCounter != 0.0f)
        WakeCounter -= timeStep;
    if (WakeCounter > 0.0f)
        return;
    FallAsleep();
    SleepLinearSum = SleepAngularSum = {};
}

void Body::UpdateSleepByVelocity(NxReal timeStep)
{
    const bool filter = Flags & BODY_FILTER_SLEEP_VELOCITY;
    const NxReal linear = filter ? Filter(FilteredLinear, LinearVelocity) : LengthSquared(LinearVelocity);
    const NxReal angular = filter ? Filter(FilteredAngular, AngularVelocity) : LengthSquared(AngularVelocity);
    if (linear >= GetSleepLinearVelocitySquared() || angular >= GetSleepAngularVelocitySquared())
    {
        KeepAwake(MovingWakeCounter);
        return;
    }
    WakeCounter -= timeStep;
    if (!(WakeCounter > 0.0f))
        FallAsleep();
}

// 829ae938
void Body::UpdateSleep(NxReal timeStep)
{
    if (Flags & BODY_ENERGY_SLEEP_TEST)
        UpdateSleepByEnergy(timeStep);
    else
        UpdateSleepByVelocity(timeStep);
    if (!(SleepDamping > 0.0f) || WakeCounter >= SleepyCounter)
        return;
    const NxReal left = WakeCounter * 5.0000005f;
    const NxReal scale = static_cast<NxReal>(std::pow(left >= 0.05f ? left : 0.05f, SleepDamping * timeStep));
    SetVelocities(LinearVelocity * scale, AngularVelocity * scale);
}
