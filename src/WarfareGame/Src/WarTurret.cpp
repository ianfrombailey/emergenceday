// turrets: the driver stands behind the gun and keeps both hands on it.
#include "UnClass.h"
#include "UnNavigation.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

// 821fae18: the driver walks to its place by root motion, physics runs for it once more here
void ATurret::UpdateDriver(FLOAT deltaTime)
{
    AWarPawn* const pawn = Cast<AWarPawn>(Driver);
    if (!pawn || !pawn->Mesh || pawn->bDeleteMe || pawn->bPlayedDeath)
        return;
    if (pawn->Rotation.Yaw != AimDir.Yaw)
        pawn->SetRotation(MakeRotator(pawn->Rotation.Pitch, AimDir.Yaw, pawn->Rotation.Roll));

    FVector ideal = {};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_GetDriverIdealPosition), &ideal);
    const FVector oldLocation = pawn->Location;
    pawn->Mesh->RootMotionMode = RMM_Accel;
    pawn->Mesh->PreviousRMM = RMM_Accel;
    pawn->Mesh->RootMotionDelta.Translation = MakeVector(ideal.X - oldLocation.X, ideal.Y - oldLocation.Y, 0.f);
    pawn->bRunPhysicsWithNoController = 1;
    pawn->performPhysics(deltaTime);
    pawn->Mesh->RootMotionMode = RMM_Ignore;
    pawn->Mesh->PreviousRMM = RMM_Ignore;
    pawn->Velocity = MakeVector(0.f, 0.f, pawn->Velocity.Z);
    pawn->bRunPhysicsWithNoController = 0;
    const FVector moved = pawn->Location - oldLocation;
    if (pawn->Mesh)
        pawn->Mesh->RootMotionVelocity = SizeSquared(moved) > 0.01f ? moved * (1.f / deltaTime) : FVector{};

    FVector2D aimOffset;
    aimOffset.X = 0.f;
    aimOffset.Y = static_cast<FLOAT>(NormalizeAxis(AimDir.Pitch)) * (1.f / 16384.f);
    pawn->UpdateAimOffset(aimOffset, deltaTime);

    if (Mesh && LeftHandBoneHandleName != NAME_None && RightHandBoneHandleName != NAME_None) {
        const auto boneRotation = [&](FName bone) { return MatrixRotator(MakeQuatMatrix(Mesh->GetBoneQuaternion(bone, 0), FVector{})); };
        // the hands are crossed: the left handle belongs to the right hand
        if (pawn->IKCtrl_RightHand)
            pawn->IKCtrl_RightHand->EffectorLocation = Mesh->GetBoneLocation(LeftHandBoneHandleName, 0);
        if (pawn->IKCtrl_LeftHand)
            pawn->IKCtrl_LeftHand->EffectorLocation = Mesh->GetBoneLocation(RightHandBoneHandleName, 0);
        if (pawn->IKRotCtrl_RightHand)
            pawn->IKRotCtrl_RightHand->BoneRotation = boneRotation(LeftHandBoneHandleName);
        if (pawn->IKRotCtrl_LeftHand)
            pawn->IKRotCtrl_LeftHand->BoneRotation = boneRotation(RightHandBoneHandleName);
    }
    pawn->Mesh->bDirty = 1;
}
