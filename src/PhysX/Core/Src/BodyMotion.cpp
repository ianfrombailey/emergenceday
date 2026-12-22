// moves of the mass frame and the wake counter during a step.
#include "Body.h"
#include "PxdAtom.h"
#include "Scene.h"

namespace
{
constexpr NxReal Pi = 3.1415927f;
constexpr int CONTINUOUS_CD = 8;

// the turn as axis times angle times rate. the shorter way round is taken.
NxVec3 GetTurnVelocity(NxQuat turn, NxReal rate)
{
    if (turn.w < 0.0f)
        turn = {-turn.x, -turn.y, -turn.z, -turn.w};
    turn.Normalize();
    if (std::fabs(turn.w - 1.0f) <= 1e-6f)
        return {};
    NxReal halfAngle = 0.0f;
    if (turn.w < 1.0f)
        halfAngle = turn.w > -1.0f ? std::acos(turn.w) : Pi;
    const NxReal scale = rate * halfAngle * 2.0f / std::sqrt(1.0f - turn.w * turn.w);
    return NxVec3(turn.x, turn.y, turn.z) * scale;
}
}

// 829adcf8
void Body::KeepAwake(NxReal wakeCounter)
{
    if (SleepStamp != -1)
    {
        const u32 steps = (OwnerSimulation->StepStamp - static_cast<u32>(SleepStamp)) & 0x7fffffff;
        if (OwnerSimulation->StepCount >= steps)
            return;
    }
    if (!(WakeCounter < wakeCounter))
        return;
    if (wakeCounter > 0.0f)
        SetActive(true);
    if (LowLevelBody)
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_SLEEPING, !(wakeCounter > 0.0f));
    WakeCounter = wakeCounter;
}

// 829ae0c8: a negative counter puts the body to sleep.
void Body::WakeUp(NxReal wakeCounter)
{
    const bool sleep = wakeCounter < 0.0f;
    if (LowLevelBody)
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_SLEEPING, sleep);
    SetActive(!sleep);
    WakeCounter = sleep ? 0.0f : wakeCounter;
    SleepStamp = sleep ? static_cast<int>(OwnerSimulation->StepStamp) : -1;
}

// 829ae178
void Body::SetMassPosition(const NxVec3& position)
{
    MarkChanged();
    MassPose.p = position;
    PoseChanged = true;
    OnMassPoseChanged();
}

// 829ae218
void Body::SetMassPose(const NxVec3& position, const NxQuat& rotation)
{
    if (GNxSdkParameters[CONTINUOUS_CD] != 0.0f)
        StepAngularVelocity =
            GetTurnVelocity(MultiplyQuat(rotation, Conjugate(PreviousRotation)), OwnerSimulation->InverseTimeStep);
    MarkChanged();
    MassPose.q = rotation;
    PoseChanged = true;
    SetMassPosition(position);
}

// 829af0a0: moves a kinematic body to its target within one simulate call.
void Body::UpdateKinematicVelocity(NxReal, NxReal inverseTimeStep)
{
    if (!(Flags & BODY_KINEMATIC))
        return;
    NxVec3 linear = LinearVelocity;
    NxVec3 angular = AngularVelocity;
    if (OwnerSimulation->StepsLeft == 0)
    {
        const NxReal spread = OwnerSimulation->InverseStepCount;
        linear = angular = {};
        if (Target->set & BODY_TARGET_ORIENTATION)
        {
            const NxVec3& actor = Target->set & BODY_TARGET_POSITION ? Target->position : SetPoseValue.p;
            const NxVec3 position = actor + Rotate(Target->orientation, LocalMassPose.p);
            linear = (position - MassPose.p) * spread * inverseTimeStep;
            const NxQuat turn = MultiplyQuat(Target->orientation, Conjugate(SetPoseValue.q));
            angular = GetTurnVelocity(turn, inverseTimeStep) * spread;
        }
        else if (Target->set & BODY_TARGET_POSITION)
        {
            // the console turns the offset with the rotation of the mass frame, not with that of the actor. kept.
            const NxVec3 actor = MassPose.p + Rotate(MassPose.q, LocalMassPose.p * -1.0f);
            linear = (Target->position - actor) * spread * inverseTimeStep;
        }
        Target->set = 0;
    }
    VelocityChanged = true;
    LinearVelocity = Active ? linear : NxVec3();
    AngularVelocity = Active ? angular : NxVec3();
}
