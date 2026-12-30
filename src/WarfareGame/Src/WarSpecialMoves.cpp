// the native parts of the special moves: exact places to start from, and what each move does every frame.
#include <cmath>

#include "UnClass.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color);

namespace {

constexpr FLOAT PreciseDistance = 1.f;
constexpr FLOAT RoadieRunAbortTime = 0.3f;
constexpr FLOAT ImpactTraceDistance = 1024.f;
constexpr DWORD TRACE_Floor = 0x6286;
constexpr DWORD TRACE_Melee = 0x20bf;
constexpr INT WheelYaw = 0x4000;
constexpr INT WheelYawTolerance = 0x100;
constexpr INT ButtonPushSlot = 2;
constexpr INT RollVariation = 1;
constexpr FLOAT RollCameraHeight = 16.f;

void SendEvent(UObject* object, FName name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(name), parms); }

UBOOL IsInFreeCam(UObject* pawn)
{
    struct {
        BITFIELD ReturnValue : 1;
    } parms = {};
    SendEvent(pawn, FName(TEXT("InFreeCam")), &parms);
    return parms.ReturnValue;
}

FVector GroundDirection(const FVector& v)
{
    FVector direction = v;
    if (v.X * v.X + v.Y * v.Y != 1.f)
        return SafeNormal2D(v);
    direction.Z = 0.f;
    return direction;
}

void SetMovement(APawn* pawn, const FVector& velocity, const FVector& acceleration)
{
    pawn->Velocity = velocity;
    pawn->Acceleration = acceleration;
}

void StopPawn(APawn* pawn) { SetMovement(pawn, MakeVector(0.f, 0.f, 0.f), MakeVector(0.f, 0.f, 0.f)); }

void RotatePawn(APawn* pawn, const FRotator& rotation)
{
    FCheckResult hit;
    GWorld->MoveActor(pawn, MakeVector(0.f, 0.f, 0.f), rotation, 0, hit);
}

// the rotation a part of the way to the target, the shorter way round
FRotator RotateToward(const FRotator& current, const FRotator& target, FLOAT alpha)
{
    return Normalize(current + Normalize(Normalize(target) - Normalize(current)) * alpha);
}

FVector GetPelvisLocation(const UWarSpecialMove* move) { return move->PawnOwner->Mesh->GetBoneLocation(move->PawnOwner->PelvisBoneName); }

}

// 82209028: takes the pawn to the place and the direction the move has to start from
void UWarSpecialMove::PrePerformPhysics(FLOAT deltaTime)
{
    if (!PawnOwner || (!bForcePrecisePosition && !PawnOwner->IsLocallyControlled()))
        return;

    if (bReachPreciseDestination && !bReachedPreciseDestination) {
        const FLOAT distance = Size2D(PreciseDestination - PawnOwner->Location);
        if (distance <= PreciseDistance) {
            StopPawn(PawnOwner);
            bReachedPreciseDestination = 1;
        } else {
            const FLOAT perSecond = 1.f / deltaTime;
            const FLOAT maxSpeed = PawnOwner->GroundSpeed * PawnOwner->MaxSpeedModifier();
            const FLOAT speed = perSecond * distance - maxSpeed < 0.f ? perSecond * distance : maxSpeed;
            PawnOwner->Velocity = GroundDirection(PreciseDestination - PawnOwner->Location) * speed;
            PawnOwner->Acceleration = SafeNormal(PawnOwner->Velocity * perSecond);
        }
    }

    if (bReachPreciseRotation && !bReachedPreciseRotation) {
        FRotator rotation = PawnOwner->Rotation;
        if (PreciseRotationInterpolationTime <= deltaTime) {
            rotation.Yaw = PreciseRotation.Yaw;
            bReachedPreciseRotation = 1;
        } else {
            rotation.Yaw = RotateToward(PawnOwner->Rotation, PreciseRotation, deltaTime / PreciseRotationInterpolationTime).Yaw;
            PreciseRotationInterpolationTime -= deltaTime;
        }
        if (!(rotation == PawnOwner->Rotation)) {
            RotatePawn(PawnOwner, rotation);
            PawnOwner->DesiredRotation.Yaw = PawnOwner->Rotation.Yaw;
            AController* const controller = PawnOwner->Controller;
            if (controller && !(PawnOwner->IsHumanControlled() && IsInFreeCam(PawnOwner))) {
                controller->DesiredRotation.Yaw = PawnOwner->Rotation.Yaw;
                controller->SetRotation(MakeRotator(controller->Rotation.Pitch, PawnOwner->Rotation.Yaw, controller->Rotation.Roll));
            }
        }
    }

    const bool bWaits = (bReachPreciseDestination && !bReachedPreciseDestination) || (bReachPreciseRotation && !bReachedPreciseRotation);
    if ((bReachedPreciseRotation || bReachedPreciseDestination) && !bWaits) {
        bReachPreciseDestination = 0;
        bReachedPreciseDestination = 0;
        bReachPreciseRotation = 0;
        bReachedPreciseRotation = 0;
        SendEvent(this, WARFAREGAME_ReachedPrecisePosition);
    }
}

// 8220ac00
void UWarSpecialMove_BaseVariableFall::SendLanded(FLOAT distance)
{
    if (IsProbing(WARFAREGAME_Landed))
        SendEvent(this, WARFAREGAME_Landed, &distance);
}

// 822095b0: the landing animation starts a set time before the pawn touches the ground
void UWarSpecialMove_BaseVariableFall::TickSpecialMove(FLOAT deltaTime)
{
    if (MoveType == 1) {
        if (PawnOwner->Physics != PHYS_Falling && PawnOwner->Physics != PHYS_Flying && PawnOwner->Physics != PHYS_None) {
            SendLanded(0.f);
        } else if (PreImpactTime > 0.f && Size(PawnOwner->Velocity) > 0.f) {
            const FLOAT speed = Size(PawnOwner->Velocity);
            const FVector location = PawnOwner->CollisionComponent ? PawnOwner->CollisionComponent->Translation + PawnOwner->Location : PawnOwner->Location;
            const FVector start = location + PawnOwner->Velocity * deltaTime;
            const FVector end = SafeNormal(PawnOwner->Velocity) * ImpactTraceDistance + start;
            const UCylinderComponent* const cylinder = PawnOwner->CylinderComponent;
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, PawnOwner, end, start, TRACE_Floor,
                MakeVector(cylinder->CollisionRadius, cylinder->CollisionRadius, cylinder->CollisionHeight));
            if (hit.Time < 1.f && !(PreImpactTime < hit.Time * ImpactTraceDistance / speed))
                SendLanded(Size(hit.Location - location));
        }
    }
    PawnOwner->bSimulateGravity = MoveType != 0;
}

// 822098d0
void UWarSpecialMove_StdLvlSwatTurn::TickSpecialMove(FLOAT deltaTime)
{
    if (bPlayedEndAnim)
        return;
    FLOAT distance = Size2D(SWATTurnTargetCovInfo.Location - PawnOwner->Location);
    if (distance < EndTurnAnimDist) {
        bPlayedEndAnim = 1;
        SendEvent(this, WARFAREGAME_PlayEndAnimation, &distance);
    }
}

// 82209970: ends the run of a player who hangs on something
void UWarSpecialMove_RoadieRun::TickSpecialMove(FLOAT deltaTime)
{
    if (!PawnOwner || !PawnOwner->IsLocallyControlled())
        return;
    if (PawnOwner->GroundSpeed * 0.3f <= Size(PawnOwner->Velocity)) {
        RunAbortTimer = 0.f;
        return;
    }
    RunAbortTimer += deltaTime;
    if (RoadieRunAbortTime < RunAbortTimer) {
        struct {
            BYTE NewMove;
            UBOOL bForceMove; // (a bit field would share the byte's word, the script has it at 4)
        } parms = {};
        parms.NewMove = SM_None;
        parms.bForceMove = 1;
        SendEvent(PawnOwner, WARFAREGAME_DoSpecialMove, &parms);
    }
}

// 82209a58: turns the victim to its attacker and keeps the two at the distance the animations need
void UWarSpecialMove_SpecialMeleeAttack_Victim::TickSpecialMove(FLOAT deltaTime)
{
    if (!PawnOwner || !PawnOwner->KilledByPawn)
        return;
    AWarPawn* const attacker = PawnOwner->KilledByPawn;
    // (upright, also when the two stand at different heights)
    FRotator toAttacker = VectorRotation(attacker->Location - PawnOwner->Location);
    toAttacker.Pitch = 0;
    toAttacker = Normalize(toAttacker);
    const FRotator rotation = RInterpTo(Normalize(PawnOwner->Rotation), toAttacker, deltaTime, TurnTowardSpeed);
    PawnOwner->SetRotation(rotation);
    PawnOwner->DesiredRotation = rotation;
    if (AWarPC* const player = Cast<AWarPC>(PawnOwner->Controller))
        player->SetRotation(RInterpTo(Normalize(player->Rotation), toAttacker, deltaTime, TurnTowardSpeed));

    const FLOAT distance = Size2D(attacker->Location - PawnOwner->Location);
    const FLOAT push = (InBetweenDistance + PawnOwner->GetCylinderExtent().X + attacker->GetCylinderExtent().X - distance) * 0.5f;
    if (std::fabs(push) > PreciseDistance) {
        const FVector velocity = GroundDirection(attacker->Location - PawnOwner->Location) * (push / deltaTime);
        SetMovement(PawnOwner, -velocity, -velocity);
        SetMovement(attacker, velocity, velocity);
    } else {
        StopPawn(PawnOwner);
        StopPawn(attacker);
    }
}

// 82209ec0: lets go of the button before the push animation ends
void UWarSpecialMove_PushButton::TickSpecialMove(FLOAT deltaTime)
{
    USkelControlLimb* const hand = PawnOwner->IKCtrl_LeftHand;
    if (!hand || !(hand->BlendTimeToGo < KINDA_SMALL_NUMBER) || !(KINDA_SMALL_NUMBER < hand->StrengthTarget))
        return;
    FLOAT timeLeft = 0.f;
    if (UWarAnim_Slot* const slot = PawnOwner->BodyStanceNodes(ButtonPushSlot))
        if (UAnimNodeSequence* const sequence = slot->CustomChildIndex > 0 ? Cast<UAnimNodeSequence>(slot->Children(slot->CustomChildIndex).Anim) : nullptr)
            timeLeft = sequence->GetTimeLeft();
    hand->BlendOutTime = timeLeft * 0.4f;
    hand->SetSkelControlActive(0);
}

// 82209fc0: a player who holds the stick to one side long enough goes into the cover on that side
void UWarSpecialMove_Run2Cover::TickSpecialMove(FLOAT deltaTime)
{
    if (!bEnableJoystickMonitoring || !PCOwner)
        return;
    FVector viewLocation;
    FRotator viewRotation;
    PCOwner->eventGetPlayerViewPoint(viewLocation, viewRotation);
    PCOwner->ControlsRemapRotation = viewRotation;

    const FLOAT right = PCOwner->RemappedJoyRight;
    if (std::fabs(PCOwner->RemappedJoyUp) < std::fabs(right) && std::fabs(right) > PCOwner->DeadZoneThreshold) {
        FLOAT& held = right > 0.f ? HoldingRight : HoldingLeft;
        (right > 0.f ? HoldingLeft : HoldingRight) = 0.f;
        held += deltaTime;
        if (MinHoldTimeToSwitchMirroring < held) {
            AWarPC* player = PCOwner;
            SendEvent(this, WARFAREGAME_JoystickHeldLongEnough, &player);
        }
        return;
    }
    HoldingRight = 0.f;
    HoldingLeft = 0.f;
}

// 8220a160: holds the pawn at the wheel
void UWarSpecialMove_Valve::TickSpecialMove(FLOAT deltaTime)
{
    if (!PawnOwner || !PawnOwner->WheelTrigger || !PawnOwner->WheelTrigger->WheelActor)
        return;
    const AActor* const wheel = PawnOwner->WheelTrigger->WheelActor;
    const FRotator facing = Normalize(MakeRotator(wheel->Rotation.Pitch, wheel->Rotation.Yaw - WheelYaw, wheel->Rotation.Roll));
    const FRotator rotation = Normalize(RInterpTo(Normalize(PawnOwner->Rotation), facing, deltaTime, TurnTowardSpeed));
    PawnOwner->SetRotation(rotation);
    PawnOwner->DesiredRotation = rotation;

    const FVector away = wheel->Location + TransformNormal(MakeRotationMatrix(wheel->Rotation), OffsetFromWheel) - PawnOwner->Location;
    const FLOAT distance = Size2D(away);
    if (distance <= PreciseDistance) {
        StopPawn(PawnOwner);
        return;
    }
    const FLOAT needed = distance / deltaTime;
    const FVector velocity = GroundDirection(away) * (needed - PawnOwner->GroundSpeed < 0.f ? needed : PawnOwner->GroundSpeed);
    SetMovement(PawnOwner, velocity, velocity);
}

// 8220a4c0
void UWarSpecialMove_ValveGrab::TickSpecialMove(FLOAT deltaTime)
{
    UWarSpecialMove_Valve::TickSpecialMove(deltaTime);
    if (bHasReachedDestination || !PawnOwner || !PawnOwner->WheelTrigger || !PawnOwner->WheelTrigger->WheelActor)
        return;
    const INT facingYaw = NormalizeAxis(PawnOwner->WheelTrigger->WheelActor->Rotation.Yaw - WheelYaw);
    if (NormalizeAxis(std::abs(PawnOwner->Rotation.Yaw - facingYaw)) < WheelYawTolerance) {
        bHasReachedDestination = 1;
        SendEvent(this, WARFAREGAME_StartGrabAnim);
    }
}

namespace {

// hits what a hand went through since the last frame
void SweepHand(UWarSpecialMove_Berzerker_Smash* move, FName socket, FVector& oldLocation, FColor color)
{
    // (left as they are by a mesh without the socket)
    FVector location{};
    FRotator rotation{};
    move->PawnOwner->Mesh->GetSocketWorldLocationAndRotation(socket, location, rotation);
    if (oldLocation != MakeVector(0.f, 0.f, 0.f)) {
        if (move->bDebugLines)
            DrawDebugLine(GWorld->PersistentLineBatcher, location, oldLocation, color);
        FCheckResult hit;
        if (!GWorld->SingleLineCheck(hit, move->PawnOwner, location, oldLocation, TRACE_Melee, MakeVector(1.f, 1.f, 1.f)) && hit.Actor) {
            AActor* victim = hit.Actor;
            SendEvent(move, WARFAREGAME_MeleeDamageTo, &victim);
        }
    }
    oldLocation = location;
}

}

// 8220a5c8
void UWarSpecialMove_Berzerker_Smash::TickSpecialMove(FLOAT deltaTime)
{
    if (!bDamageActive || !PawnOwner || !PawnOwner->Mesh)
        return;
    SweepHand(this, PawnOwner->RightHandSocketName, RHand_OldLocation, FColor{0, 0, 255, 255});
    SweepHand(this, PawnOwner->LeftHandSocketName, LHand_OldLocation, FColor{0, 255, 0, 255});
}

// 8220a920: turns the berserker into the direction of its charge, the speed turns with it
void UWarSpecialMove_Berzerker_Charge::TickSpecialMove(FLOAT deltaTime)
{
    if (!bInterpolateRotation || !PawnOwner)
        return;
    FRotator rotation;
    if (RotationInterpolationTime <= deltaTime) {
        rotation = DesiredChargeRot;
        bInterpolateRotation = 0;
    } else {
        rotation = RotateToward(PawnOwner->Rotation, DesiredChargeRot, deltaTime / RotationInterpolationTime);
        RotationInterpolationTime -= deltaTime;
    }
    if (rotation == PawnOwner->Rotation)
        return;
    RotatePawn(PawnOwner, rotation);
    if (!IsNearlyZero(PawnOwner->Velocity))
        PawnOwner->Velocity = RotatorVector(PawnOwner->Rotation) * Size(PawnOwner->Velocity);
    PawnOwner->DesiredRotation = PawnOwner->Rotation;
    if (PawnOwner->Controller) {
        PawnOwner->Controller->DesiredRotation = PawnOwner->Rotation;
        PawnOwner->Controller->SetRotation(PawnOwner->Rotation);
    }
}

// 82208f10
FVector UWarSpecialMove_MidLvlJumpOver::GetIdealCameraOrigin() { return GetPelvisLocation(this); }

// 82208f50
FVector UWarSpecialMove_MantleOverGears::GetIdealCameraOrigin()
{
    FVector origin = GetPelvisLocation(this);
    if (VariationIndex == RollVariation)
        origin.Z += RollCameraOriginZOffset;
    return origin;
}

// 82208fb8
FVector UWarSpecialMove_MantleOverLocust::GetIdealCameraOrigin()
{
    FVector origin = GetPelvisLocation(this);
    if (VariationIndex == RollVariation)
        origin.Z += RollCameraHeight;
    return origin;
}
