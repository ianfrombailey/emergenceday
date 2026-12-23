// the game's bone controllers: weapon recoil, the corpser's legs, trailing chains and vehicle turrets.
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnNavigation.h"
#include "UnParticle.h"
#include "UnProp.h"
#include "UnSkelControl.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

static FLOAT Clamp01(FLOAT x) { return !(x >= 0.f) ? 0.f : x < 1.f ? x : 1.f; }
static FLOAT RecoilPhase(BYTE start) { return start == ERS_Random ? appRand() * 0.0001917535f : 0.f; }

// 8219e148
void UWarSkelCtrl_Recoil::TickSkelControl(FLOAT deltaSeconds, USkeletalMeshComponent* component)
{
    bApplyControl = 0;
    if (component && WarPawnOwner != component->Owner)
        WarPawnOwner = Cast<AWarPawn>(component->Owner);
    if (ControlStrength > 1e-05) {
        // the script flips bPlayRecoil to start one
        if (bPlayRecoil != bOldPlayRecoil) {
            Recoil.TimeToGo = Recoil.TimeDuration;
            bPlayRecoil = bOldPlayRecoil;
            Recoil.RotSinOffset.X = RecoilPhase(Recoil.RotParams.X);
            Recoil.RotSinOffset.Y = RecoilPhase(Recoil.RotParams.Y);
            Recoil.RotSinOffset.Z = RecoilPhase(Recoil.RotParams.Z);
            Recoil.LocSinOffset.X = RecoilPhase(Recoil.LocParams.X);
            Recoil.LocSinOffset.Y = RecoilPhase(Recoil.LocParams.Y);
            Recoil.LocSinOffset.Z = RecoilPhase(Recoil.LocParams.Z);
            Recoil.RotOffset = MakeRotator(0, 0, 0);
            Recoil.LocOffset = MakeVector(0.f, 0.f, 0.f);
        }
        if (Recoil.TimeToGo > deltaSeconds) {
            Recoil.TimeToGo -= deltaSeconds;
            if (Recoil.TimeToGo > 0.f) {
                bApplyControl = 1;
                const FLOAT x = Clamp01(Recoil.TimeToGo / Recoil.TimeDuration);
                const FLOAT strength = (3.f - x * 2.f) * x * x;
                const auto shake = [&](FLOAT amplitude, FLOAT frequency, FLOAT& phase, auto& offset) {
                    if (amplitude == 0.f)
                        return;
                    phase += frequency * (strength * deltaSeconds);
                    offset = static_cast<std::remove_reference_t<decltype(offset)>>(static_cast<FLOAT>(std::sin(static_cast<DOUBLE>(phase))) * amplitude * strength);
                };
                shake(Recoil.RotAmplitude.X, Recoil.RotFrequency.X, Recoil.RotSinOffset.X, Recoil.RotOffset.Pitch);
                shake(Recoil.RotAmplitude.Y, Recoil.RotFrequency.Y, Recoil.RotSinOffset.Y, Recoil.RotOffset.Yaw);
                shake(Recoil.RotAmplitude.Z, Recoil.RotFrequency.Z, Recoil.RotSinOffset.Z, Recoil.RotOffset.Roll);
                shake(Recoil.LocAmplitude.X, Recoil.LocFrequency.X, Recoil.LocSinOffset.X, Recoil.LocOffset.X);
                shake(Recoil.LocAmplitude.Y, Recoil.LocFrequency.Y, Recoil.LocSinOffset.Y, Recoil.LocOffset.Y);
                shake(Recoil.LocAmplitude.Z, Recoil.LocFrequency.Z, Recoil.LocSinOffset.Z, Recoil.LocOffset.Z);
            }
        }
    }
    Super::TickSkelControl(deltaSeconds, component);
}

// 8219e5b8
FVector2D UWarSkelCtrl_Recoil::GetAim()
{
    if (WarPawnOwner)
        Aim = WarPawnOwner->AimOffsetPct;
    return Aim;
}

// 8219e5f0
void UWarSkelCtrl_Recoil::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones)
{
    if (bApplyControl)
        bones.AddItem(boneIndex);
}

// 8219e630: the offsets are in the space the pawn aims in
void UWarSkelCtrl_Recoil::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    FMatrix bone = component->SpaceBases(boneIndex);
    Aim = GetAim();
    FMatrix aimToActor = MakeRotationMatrix(MakeRotator(static_cast<INT>(Aim.Y * 16384.f), static_cast<INT>(Aim.X * 16384.f), 0));
    RemoveScaling(aimToActor);
    FMatrix toActor = component->CalcComponentToFrameMatrix(boneIndex, BCS_ActorSpace, NAME_None);
    RemoveScaling(toActor);
    const FMatrix fromActor = MatrixInverse(toActor);
    const UBOOL bMirrored = WarPawnOwner && WarPawnOwner->bIsMirrored;

    if (!IsZero(Recoil.RotOffset)) {
        FRotator offset = Recoil.RotOffset;
        if (bMirrored)
            offset.Yaw = -offset.Yaw;
        bone = TurnInPlace(bone, toActor * (MatrixInverse(aimToActor) * MakeRotationMatrix(offset) * aimToActor) * fromActor);
    }
    if (!IsZero(Recoil.LocOffset)) {
        FVector offset = Recoil.LocOffset;
        if (bMirrored)
            offset.Y = -offset.Y;
        MatrixRow(bone, 3) = MatrixRow(bone, 3) + TransformNormal(fromActor, TransformNormal(aimToActor, offset));
    }
    newMatrices.AddItem(bone);
}

// 821a50e0
void UWarSkelCtrl_CorpserIK::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    const INT knee = skeleton(boneIndex).ParentIndex;
    const INT hip = skeleton(knee).ParentIndex;
    const INT shoulder = skeleton(hip).ParentIndex;
    if (hip == 0 || knee == 0 || boneIndex == 0)
        return;
    bones.AddItem(shoulder);
    bones.AddItem(hip);
    bones.AddItem(knee);
    bones.AddItem(boneIndex);
}

// 821a5190: the shoulder turns towards the target first, then the rest of the leg reaches for it as a limb of two bones
void UWarSkelCtrl_CorpserIK::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    const INT knee = skeleton(boneIndex).ParentIndex;
    const INT hip = skeleton(knee).ParentIndex;
    const FVector shoulderPos = BoneOrigin(component->SpaceBases(skeleton(hip).ParentIndex));
    const FVector target = InverseTransformPoint(component->CalcComponentToFrameMatrix(boneIndex, EffectorLocationSpace, EffectorSpaceBoneName), EffectorLocation);
    const FVector toJointTarget =
        InverseTransformPoint(component->CalcComponentToFrameMatrix(boneIndex, JointTargetLocationSpace, JointTargetSpaceBoneName), JointTargetLocation) - shoulderPos;

    const auto split = [](const FVector& v, FLOAT& length) {
        length = std::sqrt(Dot(v, v));
        return length >= 0.0001 ? v * (1.f / length) : MakeVector(1.f, 0.f, 0.f);
    };
    FLOAT shoulderLength, targetDistance;
    const FVector shoulderDir = split(BoneOrigin(component->SpaceBases(hip)) - shoulderPos, shoulderLength);
    const FVector targetDir = split(target - shoulderPos, targetDistance);
    const FLOAT alpha = Clamp01((targetDistance - InterpDistRange.X) / (InterpDistRange.Y - InterpDistRange.X));

    // it keeps the height of its animation while the target is near
    const FMatrix& toWorld = component->LocalToWorld;
    const FVector animDir = TransformNormal(toWorld, shoulderDir);
    FVector worldDir = TransformNormal(toWorld, targetDir);
    worldDir.Z = (worldDir.Z - animDir.Z) * (alpha * alpha) + animDir.Z;
    const FVector direction = SafeNormal(InverseTransformDirection(toWorld, worldDir));
    const FLOAT stretch = ShoulderLengthStretchAllowance * alpha;
    if (stretch > 0.f)
        shoulderLength *= stretch + 1.f;

    const FLOAT boneSign = bInvertBoneAxis ? -1.f : 1.f, jointSign = bInvertJointAxis ? -1.f : 1.f;
    FVector shoulderAxis = MakeVector(0.f, 0.f, 1.f);
    if (std::sqrt(Dot(toJointTarget, toJointTarget)) >= 0.0001) {
        shoulderAxis = Cross(direction, toJointTarget);
        FVector bend;
        if (std::sqrt(Dot(shoulderAxis, shoulderAxis)) >= 0.0001)
            NormalizeInPlace(shoulderAxis);
        else
            FindAxesAcross(direction, shoulderAxis, bend);
    }
    FMatrix shoulderMatrix = MatrixFromAxes(BoneAxis, direction * boneSign, JointAxis, shoulderAxis * jointSign);
    MatrixRow(shoulderMatrix, 3) = shoulderPos;
    RemoveScaling(shoulderMatrix);
    FMatrix hipMatrix = BoneAtomMatrix(component->LocalAtoms(hip)) * shoulderMatrix;
    const FVector hipPos = shoulderPos + direction * shoulderLength;
    MatrixRow(hipMatrix, 3) = hipPos;
    RemoveScaling(hipMatrix);
    FMatrix kneeMatrix = BoneAtomMatrix(component->LocalAtoms(knee)) * hipMatrix;
    FMatrix footMatrix = BoneAtomMatrix(component->LocalAtoms(boneIndex)) * kneeMatrix;
    const FMatrix footToKnee = bMaintainEffectorRelRot ? footMatrix * MatrixInverse(kneeMatrix) : MatrixIdentity;

    const FVector &upper = skeleton(knee).BonePos.Position, &lower = skeleton(boneIndex).BonePos.Position;
    const FLimbSolution limb = SolveLimb(hipPos, target, toJointTarget, std::sqrt(Dot(upper, upper)), std::sqrt(Dot(lower, lower)));
    const FVector jointAxis = limb.JointAxis * jointSign;
    const auto aimBone = [&](FMatrix& m, const FVector& from, const FVector& to) {
        const FVector along = SafeNormal(to - from) * boneSign;
        if (!CanBuildLimbFrame(along, jointAxis))
            return;
        m = MatrixFromAxes(BoneAxis, along, JointAxis, jointAxis);
        MatrixRow(m, 3) = from;
    };
    aimBone(hipMatrix, hipPos, limb.Joint);
    aimBone(kneeMatrix, limb.Joint, limb.End);
    if (bMaintainEffectorRelRot)
        footMatrix = footToKnee * kneeMatrix;
    MatrixRow(footMatrix, 3) = limb.End;
    newMatrices.AddItem(shoulderMatrix);
    newMatrices.AddItem(hipMatrix);
    newMatrices.AddItem(kneeMatrix);
    newMatrices.AddItem(footMatrix);
}

// 821a6708
void UWarSkelCtrl_CorpserIK::DrawSkelControl3D(const FSceneView* view, FPrimitiveDrawInterface* pdi, USkeletalMeshComponent* component, INT boneIndex)
{
    Super::DrawSkelControl3D(view, pdi, component, boneIndex);
    if (!component || !component->SkeletalMesh || !(ShoulderLengthStretchAllowance > 0.f) || !(InterpDistRange.Y > 0.f) || boneIndex == 0)
        return;
    const TArray<FMeshBone>& skeleton = RefSkeleton(component->SkeletalMesh);
    const INT knee = skeleton(boneIndex).ParentIndex;
    const INT hip = knee ? skeleton(knee).ParentIndex : 0;
    if (hip == 0)
        return;
    const FVector center = TransformPoint(component->LocalToWorld, BoneOrigin(component->SpaceBases(skeleton(hip).ParentIndex)));
    const FVector x = MakeVector(1.f, 0.f, 0.f), y = MakeVector(0.f, 1.f, 0.f);
    DrawWireCircle(pdi, center, x, y, FColor{0, 255, 0, 255}, InterpDistRange.X, 32, SDPG_Foreground);
    DrawWireCircle(pdi, center, x, y, FColor{0, 0, 255, 255}, InterpDistRange.Y, 32, SDPG_Foreground);
}

// 821a16f8
void UWarSkelCtrl_Trail::TickSkelControl(FLOAT deltaSeconds, USkeletalMeshComponent* component)
{
    Super::TickSkelControl(deltaSeconds, component);
    ThisTimstep = deltaSeconds;
}

// 821a1738: a chain that would go above the root is no chain
void UWarSkelCtrl_Trail::GetAffectedBones(INT boneIndex, USkeletalMeshComponent* component, TArray<INT>& bones)
{
    if (ChainLength < 2)
        return;
    bones.AddZeroed(ChainLength);
    for (INT i = ChainLength - 1;; i--) {
        bones(i) = boneIndex;
        if (i == 0)
            return;
        if (boneIndex == 0) {
            bones.Empty();
            return;
        }
        boneIndex = RefSkeleton(component->SkeletalMesh)(boneIndex).ParentIndex;
    }
}

// 821a1810: every bone of the chain follows the one before it with a delay in the world
void UWarSkelCtrl_Trail::CalculateNewBoneTransforms(INT boneIndex, USkeletalMeshComponent* component, TArray<FMatrix>& newMatrices)
{
    if (ChainLength < 2)
        return;
    newMatrices.AddZeroed(ChainLength);
    TArray<INT> chain;
    chain.AddZeroed(ChainLength);
    chain(ChainLength - 1) = boneIndex;
    for (INT i = ChainLength - 2; i >= 0; i--)
        chain(i) = RefSkeleton(component->SkeletalMesh)(chain(i + 1)).ParentIndex;
    const auto animLocation = [&](INT link) { return TransformPoint(component->LocalToWorld, BoneOrigin(component->SpaceBases(chain(link)))); };

    const UBOOL bValidStrength = ControlStrength > 0.f;
    if (TrailBoneLocations.Num() != ChainLength || (bValidStrength && !bHadValidStrength)) {
        TrailBoneLocations.Empty();
        TrailBoneLocations.AddZeroed(ChainLength);
        for (INT i = 0; i < ChainLength; i++)
            TrailBoneLocations(i) = animLocation(i);
    }
    bHadValidStrength = bValidStrength;

    newMatrices(0) = component->SpaceBases(chain(0));
    TrailBoneLocations(0) = animLocation(0);
    for (INT i = 1; i < ChainLength; i++) {
        const FVector& parent = TrailBoneLocations(i - 1);
        FVector& location = TrailBoneLocations(i);
        const FVector animDelta = animLocation(i) - animLocation(i - 1);
        location = location + (parent + animDelta - location) * Clamp01(ThisTimstep * TrailRelaxation);
        if (bLimitStretch) {
            const FVector delta = location - parent;
            const FLOAT animLength = std::sqrt(Dot(animDelta, animDelta)), length = std::sqrt(Dot(delta, delta));
            if (length - animLength > StretchLimit)
                location = parent + delta * (1.f / length) * (animLength + StretchLimit);
        }
        FMatrix &bone = newMatrices(i), &parentBone = newMatrices(i - 1);
        bone = component->SpaceBases(chain(i));
        MatrixRow(bone, 3) = TransformPoint(component->WorldToLocal, location);
        const FVector oldDir = SafeNormal(TransformNormal(parentBone, AxisVector(ChainBoneAxis, bInvertChainBoneAxis)));
        const FVector newDir = SafeNormal(BoneOrigin(bone) - BoneOrigin(parentBone));
        parentBone = TurnInPlace(parentBone, MakeQuatMatrix(FindQuatBetween(oldDir, newDir), FVector{}));
    }
    // nothing follows the last bone, it takes the rotation of the one before
    for (INT row = 0; row < 3; row++)
        MatrixRow(newMatrices(ChainLength - 1), row) = MatrixRow(newMatrices(ChainLength - 2), row);
}

// 821a11c0: the limits are in degrees
static INT ClampTurretAngle(INT angle, INT minAngle, INT maxAngle)
{
    constexpr DOUBLE degreesToUnits = 182.04444885253906;
    angle &= 0xffff;
    if (angle > 0x7fff)
        angle -= 0xffff;
    if (static_cast<INT>(maxAngle * degreesToUnits) < angle)
        return static_cast<INT>(maxAngle * degreesToUnits);
    if (angle < static_cast<INT>(minAngle * degreesToUnits))
        return static_cast<INT>(minAngle * degreesToUnits);
    return angle;
}

static INT TurnTurretAxis(INT current, INT desired, INT rate)
{
    if (current == desired)
        return desired;
    return rate == 0 ? current & 0xffff : fixedTurn(current, desired, rate);
}

// 821a1258
void UWarSkelCtrl_TurretConstrained::TickSkelControl(FLOAT deltaSeconds, USkeletalMeshComponent* component)
{
    if (component) {
        AWarVehicle* const vehicle = Cast<AWarVehicle>(component->Owner);
        if (vehicle)
            for (INT i = 0; i < vehicle->Seats.Num(); i++)
                if (const AVehicle* const seatPawn = vehicle->Seats(i).SeatPawn)
                    if (seatPawn->Controller) {
                        const AWarPC* const player = Cast<AWarPC>(seatPawn->Controller);
                        vehicle->ApplyWeaponRotation(i, player ? player->Rotation : vehicle->Rotation);
                    }

        const AVehicle* const seatPawn = bResetWhenUnattended && vehicle ? vehicle->Seats(AssociatedSeatIndex).SeatPawn : nullptr;
        if (seatPawn && !seatPawn->Driver) {
            StrengthTarget = 0.f;
            ControlStrength = 0.f;
            Super::TickSkelControl(deltaSeconds, component);
        } else {
            StrengthTarget = 1.f;
            ControlStrength = 1.f;
        }

        const FVector direction = MatrixRow(MakeRotationMatrix(DesiredBoneRotation), 0);
        FRotator rotation = VectorRotation(InverseTransformDirection(component->LocalToWorld, direction));
        rotation.Yaw *= bInvertYaw ? -1 : 1;
        rotation.Pitch *= bInvertPitch ? -1 : 1;
        rotation.Roll *= bInvertRoll ? -1 : 1;
        if (bConstrainYaw) {
            const INT wanted = rotation.Yaw;
            rotation.Yaw = ClampTurretAngle(wanted, MinAngle.YawConstraint, MaxAngle.YawConstraint);
            bConstrainedYaw = rotation.Yaw == wanted;
        }
        if (bConstrainPitch) {
            const INT wanted = rotation.Pitch;
            rotation.Pitch = ClampTurretAngle(wanted, MinAngle.PitchConstraint, MaxAngle.PitchConstraint);
            bConstrainedPitch = rotation.Pitch == wanted;
        }
        if (bConstrainRoll) {
            const INT wanted = rotation.Roll;
            rotation.Roll = ClampTurretAngle(wanted, MinAngle.RollConstraint, MaxAngle.RollConstraint);
            bConstrainedRoll = rotation.Roll == wanted;
        }
        if (!(BoneRotation == rotation)) {
            if (LagDegreesPerSecond > 0.f && component->Owner) {
                const INT rate = static_cast<INT>(static_cast<FLOAT>(LagDegreesPerSecond * 182.04444885253906 * deltaSeconds));
                BoneRotation.Yaw = TurnTurretAxis(BoneRotation.Yaw, rotation.Yaw, rate);
                BoneRotation.Pitch = TurnTurretAxis(BoneRotation.Pitch, rotation.Pitch, rate);
                BoneRotation.Roll = TurnTurretAxis(BoneRotation.Roll, rotation.Roll, rate);
            } else {
                BoneRotation = rotation;
            }
        }
    }
    Super::TickSkelControl(deltaSeconds, component);
}

// 82211720
void AWarVehicle::ApplyWeaponRotation(INT seatIndex, FRotator newRotation)
{
    if (seatIndex >= Seats.Num())
        return;
    // the vehicle's own weapon is the gun of the first seat
    if (seatIndex == 0 && Weapon && !Seats(0).Gun)
        Seats(0).Gun = Cast<AWarVehicleWeapon>(Weapon);
    const AVehicle* const seatPawn = Seats(seatIndex).SeatPawn;
    if (!seatPawn)
        return;
    if (seatPawn->Controller)
        SeatWeaponRotation(seatIndex, newRotation, 0);
    const TArray<UWarSkelCtrl_TurretConstrained*>& controllers = Seats(seatIndex).TurretControllers;
    for (INT i = 0; i < controllers.Num(); i++)
        if (controllers(i))
            controllers(i)->DesiredBoneRotation = newRotation;
}

// 822106e8: the rotation of a seat's weapon is in the replicated variable the seat names
FRotator AWarVehicle::SeatWeaponRotation(INT seatIndex, FRotator newRot, UBOOL bReadValue)
{
    FRotator rotation = MakeRotator(0, 0, 0);
    if (seatIndex < 0 || seatIndex >= Seats.Num())
        return rotation;
    UProperty* const property = Class->FindField<UProperty, CLASS_IsAUProperty>(Seats(seatIndex).WeaponRotationName);
    if (!property)
        return rotation;
    BYTE* const value = reinterpret_cast<BYTE*>(this) + property->Offset;
    if (bReadValue) {
        property->CopySingleValue(&rotation, value);
    } else {
        property->CopySingleValue(value, &newRot);
        bNetDirty = 1;
    }
    return rotation;
}
