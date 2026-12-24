// the game's vehicles: damage on the body, burning wrecks, seats, and the engine of the car.
#include <algorithm>
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnInterpCurve.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnProp.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

namespace {

constexpr FLOAT BurnEnd = 10.f;
constexpr FLOAT BurnFadeStart = 7.5f;
constexpr FLOAT BurnFadeSpeed = 8.f;
constexpr FLOAT ScrapeSpeedSquared = 200000.f;
constexpr FLOAT UpsideDownSoundTime = 1.f;
constexpr FLOAT UpsideDownCheckTime = 0.5f;
constexpr FLOAT UpsideDownChecksToLeave = 2.f;
constexpr FLOAT MaxWheelShare = 3.f;

void SendEvent(UObject* object, FName name, void* parms = nullptr) { object->ProcessEvent(object->FindFunctionChecked(name), parms); }

// 82213140
void ForceDriverOut(AVehicle* vehicle)
{
    struct {
        BITFIELD bForceLeave : 1;
        BITFIELD : 0;
        BITFIELD ReturnValue : 1;
    } parms = {};
    parms.bForceLeave = 1;
    SendEvent(vehicle, FName(TEXT("DriverLeave")), &parms);
}

// the replicated variable of a vehicle that a seat names
template <class T> T UseSeatVariable(AWarVehicle* vehicle, INT seatIndex, FName FVehicleSeat::*variable, T newValue, UBOOL bReadValue)
{
    T result = {};
    if (seatIndex < 0 || seatIndex >= vehicle->Seats.Num())
        return result;
    UProperty* const property = vehicle->Class->FindField<UProperty, CLASS_IsAUProperty>(vehicle->Seats(seatIndex).*variable);
    if (!property)
        return result;
    BYTE* const value = reinterpret_cast<BYTE*>(vehicle) + property->Offset;
    if (bReadValue) {
        property->CopySingleValue(&result, value);
    } else {
        property->CopySingleValue(value, &newValue);
        vehicle->bNetDirty = 1;
    }
    return result;
}

// the damaged part whose bone is nearest to the hit
INT FindNearestDamagePart(const AWarVehicle* vehicle, const FVector& hitLocation)
{
    INT nearest = -1;
    FLOAT nearestDistance = 0.f;
    const TArray<FMeshBone>& bones = RefSkeleton(vehicle->Mesh->SkeletalMesh);
    for (INT i = 0; i < bones.Num(); i++) {
        for (INT part = 0; part < vehicle->DamageMorphTargets.Num(); part++) {
            if (!(bones(i).Name == vehicle->DamageMorphTargets(part).InfluenceBone))
                continue;
            FVector location = MakeVector(0.f, 0.f, 0.f);
            const INT bone = bones(i).Name != NAME_None ? vehicle->Mesh->SkeletalMesh->MatchRefBone(bones(i).Name) : -1;
            if (bone != -1) {
                const FMatrix frame = vehicle->Mesh->GetBoneMatrix(bone);
                location = MakeVector(frame.WPlane.X, frame.WPlane.Y, frame.WPlane.Z);
            }
            const FLOAT distance = Size(hitLocation - location);
            if (nearest < 0 || distance < nearestDistance) {
                nearestDistance = distance;
                nearest = part;
            }
            break;
        }
    }
    return nearest;
}

}

// 82210a18: damage a part has no health left for goes on to the part it is linked to
void AWarVehicle::ApplyMorphDamage(FVector hitLocation, INT damage)
{
    if (DamageMorphTargets.Num() > 0 && RefSkeleton(Mesh->SkeletalMesh).Num() > 0) {
        INT part = FindNearestDamagePart(this, hitLocation);
        while (part >= 0 && damage > 0) {
            UMorphNodeWeight* const node = DamageMorphTargets(part).MorphNode;
            if (DamageMorphTargets(part).Health > 0) {
                const INT used = damage < DamageMorphTargets(part).Health ? damage : DamageMorphTargets(part).Health;
                damage -= used;
                DamageMorphTargets(part).Health -= used;
                if (DamageMorphTargets(part).Health < 1) {
                    INT morphNodeIndex = part;
                    SendEvent(this, WARFAREGAME_MorphTargetDestroyed, &morphNodeIndex);
                }
            }
            const AWarVehicle* const defaults = static_cast<AWarVehicle*>(Class->GetDefaultObject());
            const FFDamageMorphTargets& target = DamageMorphTargets(part);
            node->SetNodeWeight(1.f - static_cast<FLOAT>(target.Health) / static_cast<FLOAT>(defaults->DamageMorphTargets(part).Health));
            if (target.LinkedMorphNodeName == NAME_None || target.LinkedMorphNodeIndex == part)
                break;
            part = target.LinkedMorphNodeIndex;
        }
    }
    UpdateDamageMaterial();
    bInitialDamageReplicated = 1;
}

// 82210d18: a parameter of the damage material shows the damage of all parts that name it
void AWarVehicle::UpdateDamageMaterial()
{
    if (!DamageMaterialInstance)
        return;
    const AWarVehicle* const defaults = Cast<AWarVehicle>(Class->GetDefaultObject());
    TArray<FName> names;
    TArray<INT> health;
    TArray<INT> fullHealth;
    for (INT part = 0; part < DamageMorphTargets.Num(); part++) {
        for (INT i = 0; i < DamageMorphTargets(part).DamagePropNames.Num(); i++) {
            const FName name = DamageMorphTargets(part).DamagePropNames(i);
            INT index = 0;
            while (index < names.Num() && !(names(index) == name))
                index++;
            if (index == names.Num()) {
                names.AddItem(name);
                health.AddItem(DamageMorphTargets(part).Health);
                fullHealth.AddItem(defaults->DamageMorphTargets(part).Health);
            } else {
                health(index) += DamageMorphTargets(part).Health;
                fullHealth(index) += defaults->DamageMorphTargets(part).Health;
            }
        }
    }
    for (INT i = 0; i < names.Num(); i++)
        DamageMaterialInstance->SetScalarParameterValue(names(i), 1.f - static_cast<FLOAT>(health(i)) / static_cast<FLOAT>(fullHealth(i)));
}

namespace {

void TickBurning(AWarVehicle* vehicle, FLOAT deltaSeconds)
{
    if (!vehicle->bIsBurning || vehicle->BurnOutMaterialInstances.Num() < 1)
        return;
    vehicle->RemainingBurn += deltaSeconds / vehicle->BurnOutTime * BurnEnd;
    if (BurnEnd <= vehicle->RemainingBurn) {
        vehicle->bHidden = 1;
        vehicle->bNetDirty = 1;
        vehicle->MarkComponentsAsDirty();
        return;
    }
    for (INT i = 0; i < vehicle->BurnOutMaterialInstances.Num(); i++) {
        UMaterialInstanceConstant* const material = vehicle->BurnOutMaterialInstances(i);
        if (!material)
            continue;
        material->SetScalarParameterValue(vehicle->BurnTimeParameterName, vehicle->RemainingBurn);
        if (BurnFadeStart < vehicle->RemainingBurn)
            material->SetScalarParameterValue(vehicle->BurnValueParameterName, (BurnEnd - vehicle->RemainingBurn) * BurnFadeSpeed);
    }
}

void StopScraping(AWarVehicle* vehicle)
{
    vehicle->ScrapeSound->Stop();
    vehicle->bIsScraping = 0;
}

void TickScraping(AWarVehicle* vehicle)
{
    if (!vehicle->ScrapeSound)
        return;
    if (vehicle->bWasChassisTouchingGroundLastTick && ScrapeSpeedSquared < Dot(vehicle->Velocity, vehicle->Velocity)
        && vehicle->CollisionIntervalSecs < vehicle->WorldInfo->TimeSeconds - vehicle->LastCollisionSoundTime) {
        if (!vehicle->bIsScraping) {
            vehicle->ScrapeSound->Play();
            vehicle->bIsScraping = 1;
        }
    } else if (vehicle->bIsScraping) {
        StopScraping(vehicle);
    }
}

// a vehicle that lies on its roof throws everybody out after a while
void TickUpsideDown(AWarVehicle* vehicle, FLOAT deltaSeconds)
{
    if (UpsideDownSoundTime < vehicle->WorldInfo->TimeSeconds - vehicle->LastCheckUpsideDownTime && vehicle->bIsScraping && vehicle->ScrapeSound)
        StopScraping(vehicle);
    if (vehicle->bEjectPassengersWhenFlipped && UpsideDownCheckTime < vehicle->WorldInfo->TimeSeconds - vehicle->LastCheckUpsideDownTime) {
        vehicle->FlippedCount += 1.f;
        if (UpsideDownChecksToLeave < vehicle->FlippedCount) {
            if (vehicle->Driver)
                ForceDriverOut(vehicle);
            for (INT i = 0; i < vehicle->Seats.Num(); i++)
                if (vehicle->Seats(i).SeatPawn)
                    ForceDriverOut(vehicle->Seats(i).SeatPawn);
            vehicle->FlippedCount = 0.f;
        }
        vehicle->LastCheckUpsideDownTime = vehicle->WorldInfo->TimeSeconds;
    }
    if (0.f < vehicle->UpsideDownDamage)
        SendEvent(vehicle, WARFAREGAME_TakeUpsideDownDamage, &deltaSeconds);
}

}

// 822111a8
void AWarVehicle::TickSpecial(FLOAT deltaSeconds)
{
    APawn::TickSpecial(deltaSeconds);
    if (bDeadVehicle) {
        TickBurning(this, deltaSeconds);
        return;
    }

    if (Role == ROLE_Authority) {
        if (PhysicsVolume->bWaterVolume && 0.f < WaterDamage) {
            FLOAT time = deltaSeconds;
            SendEvent(this, WARFAREGAME_TakeWaterDamage, &time);
            if (bDeleteMe)
                return;
        }
        if (bIsInverted && bWasChassisTouchingGroundLastTick) {
            TickUpsideDown(this, deltaSeconds);
            if (bDeleteMe)
                return;
        } else {
            TickScraping(this);
            FlippedCount = 0.f;
        }
        if (!Controller && WorldInfo->TimeSeconds - deltaSeconds < ResetTime && ResetTime <= WorldInfo->TimeSeconds) {
            SendEvent(this, WARFAREGAME_CheckReset);
            if (bDeleteMe)
                return;
        }
    }

    if (Controller && (Role == ROLE_Authority || IsLocallyControlled()))
        ApplyWeaponRotation(0, Controller->Rotation);

    if (Role != ROLE_Authority) {
        if (bInitialDamageReplicated && Health < static_cast<AWarVehicle*>(Class->GetDefaultObject())->Health) {
            SendEvent(this, WARFAREGAME_SetInitialMorph);
            bInitialDamageReplicated = 0;
        }
        if (OldVehicleHealth < Health) {
            INT heal = Health - OldVehicleHealth;
            SendEvent(this, WARFAREGAME_ApplyMorphHeal, &heal);
        }
        OldVehicleHealth = Health;
    }
}

// 82211920
INT AWarVehicle::GetBarrelIndex(INT seatIndex)
{
    const INT numBarrels = Seats(seatIndex).GunSocket.Num();
    return numBarrels > 0 ? static_cast<DWORD>(Seats(seatIndex).BarrelIndex) % static_cast<DWORD>(numBarrels) : 0;
}

// 82211870
FVector AWarVehicle::GetSeatPivotPoint(INT seatIndex)
{
    const INT barrel = GetBarrelIndex(seatIndex);
    const TArray<FName>& pivots = Seats(seatIndex).GunPivotPoints;
    if (!Mesh || pivots.Num() < 1)
        return Location;
    return Mesh->GetBoneLocation(pivots(barrel < pivots.Num() ? barrel : pivots.Num() - 1));
}

// 822107b8
FVector AWarVehicle::SeatFlashLocation(INT seatIndex, FVector newLoc, UBOOL bReadValue)
{
    return UseSeatVariable(this, seatIndex, &FVehicleSeat::FlashLocationName, newLoc, bReadValue);
}

// 82210888: the variables of the next two are bytes, so only the first byte of the number goes in or out
INT AWarVehicle::SeatFlashCount(INT seatIndex, INT newCount, UBOOL bReadValue)
{
    return UseSeatVariable(this, seatIndex, &FVehicleSeat::FlashCountName, static_cast<BYTE>(newCount), bReadValue);
}

// 82210950
INT AWarVehicle::SeatFiringMode(INT seatIndex, INT newFireMode, UBOOL bReadValue)
{
    return UseSeatVariable(this, seatIndex, &FVehicleSeat::FiringModeName, static_cast<BYTE>(newFireMode), bReadValue);
}

// 82211978
void AWarVehicle::ForceWeaponRotation(INT seatIndex, FRotator newRotation) { ApplyWeaponRotation(seatIndex, newRotation); }

// 822119d8: turns the wheels, and shares the engine's torque and the brakes out between them
void UWarVehicleSimCar::UpdateVehicle(ASVehicle* vehicle, FLOAT deltaTime)
{
    const FLOAT maxSteer = EvalCurve(MaxSteerAngleCurve, Size(vehicle->Velocity));
    const FLOAT maxTurn = SteerSpeed * deltaTime;
    const FLOAT turn = -(vehicle->OutputSteering * maxSteer) - ActualSteering;
    ActualSteering += -maxTurn <= turn ? maxTurn <= turn ? maxTurn : turn : -maxTurn;

    if (bForceStop) {
        vehicle->Throttle = 0.f;
        vehicle->OutputBrake = 1.f;
    }
    ActualThrottle = FInterpTo(ActualThrottle, vehicle->Throttle, deltaTime, ThrottleSpeed);

    FLOAT brake = vehicle->OutputBrake * MaxBrakeTorque;
    FLOAT torque = ActualThrottle * EvalCurve(TorqueVSpeedCurve, vehicle->ForwardVel);
    if (vehicle->AirSpeed < vehicle->ForwardVel && Dot(vehicle->Velocity, RotatorVector(vehicle->Rotation)) > 0.f) {
        brake = MaxBrakeTorque;
        torque = 0.f;
    } else if (ActualThrottle == 0.f && StopThreshold < std::fabs(vehicle->ForwardVel)) {
        torque -= EngineBrakeFactor * vehicle->ForwardVel;
    }
    if (MakeRotationMatrix(vehicle->Rotation).ZPlane.Z < SlopeLimitFactor)
        torque = 0.f;

    // with a limited slip differential no wheel gets more than its limit, and none in the air gets any
    INT numOnGround = 0;
    FLOAT totalSpin = 0.f;
    if (0.f < LSDFactor) {
        for (INT i = 0; i < vehicle->Wheels.Num(); i++) {
            totalSpin += vehicle->Wheels(i)->SpinVel;
            if (vehicle->Wheels(i)->bWheelOnGround)
                numOnGround++;
        }
    }
    for (INT i = 0; i < vehicle->Wheels.Num(); i++) {
        USVehicleWheel* const wheel = vehicle->Wheels(i);
        if (wheel->bPoweredWheel) {
            const FLOAT numPowered = static_cast<FLOAT>(vehicle->NumPoweredWheels);
            TotalTorque = numPowered * torque;
            FLOAT share = 1.f / (numOnGround > 0 ? static_cast<FLOAT>(numOnGround) : numPowered);
            if (0.f < LSDFactor) {
                const FLOAT limit = 1.f / numPowered * MaxWheelShare;
                if (0.1f < totalSpin && !wheel->bWheelOnGround)
                    share = 0.f;
                if (!(share - limit < 0.f))
                    share = limit;
            }
            wheel->BrakeTorque = share * (numPowered * brake);
            wheel->MotorTorque = share * TotalTorque;
            wheel->ChassisTorque = wheel->bWheelOnGround ? ChassisTorqueScale * wheel->MotorTorque * -1.f : 0.f;
            ProcessWheel(wheel->WheelShape, wheel);
        }
        wheel->Steer = wheel->SteerFactor * ActualSteering;
    }
}

// 822105f8
void AWarVehicle::PostEditChange(UProperty* property)
{
    FName name = property ? FName(*property->GetName()) : FName(NAME_None);
    ProcessEvent(FindFunctionChecked(FName(TEXT("OnPropertyChange"))), &name);
    Super::PostEditChange(property);
}

// 822119b8
void AWarVehicle::SteerTo(FVector)
{
    Throttle = 0.f;
    OutputBrake = 1.f;
}

// 82211d68: once a second the driver may leave near the goal. true when nobody drives any more
UBOOL AWarVehicle::JumpOutCheck(AActor* goalActor, FLOAT distance, FLOAT zDiff)
{
    if (!goalActor || !(zDiff > -500.f) || !(WorldInfo->TimeSeconds - LastJumpOutCheck > 1.f))
        return 0;
    FLOAT radius, height;
    goalActor->GetBoundingCylinder(radius, height);
    if (!(distance < std::min(ObjectiveGetOutDist, radius * 2.f)))
        return 0;
    LastJumpOutCheck = WorldInfo->TimeSeconds;
    ProcessEvent(FindFunctionChecked(WARFAREGAME_JumpOutCheck), nullptr);
    return Controller == nullptr;
}

// 82211e80: the seat follows the player, or the vehicle when nobody plays
void AWarWeaponPawn::TickSpecial(FLOAT)
{
    if (!Controller || !MyVehicle)
        return;
    const AWarPC* const player = Cast<AWarPC>(Controller);
    MyVehicle->ApplyWeaponRotation(MySeatIndex, player ? player->Rotation : MyVehicle->Rotation);
}

// 82211e78
AVehicle* AWarWeaponPawn::GetVehicleBase() { return MyVehicle; }

// 82212610
void AWarVehicle::physRigidBody(FLOAT deltaTime)
{
    if (!GWorld->GetWorldInfo()->bPlayersOnly)
        ASVehicle::physRigidBody(deltaTime);
}
