// what an actor does around the arrival of its properties: the new values are taken out again and then
// applied one by one, so that components, collision and physics follow.
#include <algorithm>
#include <cmath>

#include "EngineClasses.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnScript.h"
#include "UnWorld.h"

namespace {

constexpr DWORD MOVE_NoFail = 0x2; // nothing stops it

// before the properties come the values of the actor, after it the ones that were received
FVector SavedLocation;         // 82c0c87c
FVector SavedRelativeLocation; // 82c0c888
FRotator SavedRotation;         // 82c0c894
FRotator SavedRelativeRotation; // 82c0c8a0
AActor* SavedBase;       // 82be81dc
UBOOL bSavedCollideActors; // 82be81d8
FLOAT SavedDrawScale;    // 82be81d4
UBOOL bSavedHardAttach;  // 82be81cc
UBOOL bSavedHidden;      // 82be3dbc
BYTE SavedPhysics;       // 82bd3c8a

AVehicle* SavedDrivenVehicle; // 82be81d0
UBOOL bSavedCrouched;         // 82be81c8

USeqAct_Interp* SavedInterpAction; // 82be81c4
UBOOL bSavedPlaying;               // 82be81c0
FLOAT SavedPosition;               // 82be41bc

}

// 823b5dc8
void AActor::MarkComponentsAsDirty()
{
    for (INT i = 0; i < Components.Num(); i++)
        if (Components(i))
            Components(i)->bDirty = 1;
}

// 8231e3f0
void AActor::PreNetReceive()
{
    SavedLocation = Location;
    SavedRotation = Rotation;
    SavedRelativeLocation = RelativeLocation;
    SavedRelativeRotation = RelativeRotation;
    SavedBase = Base;
    SavedDrawScale = DrawScale;
    SavedPhysics = Physics;
    bSavedHidden = bHidden;
    bSavedHardAttach = bHardAttach;
    bSavedCollideActors = bCollideActors;
}

// 8231e4f0
void AActor::PostNetReceive()
{
    std::swap(Location, SavedLocation);
    std::swap(Rotation, SavedRotation);
    std::swap(RelativeLocation, SavedRelativeLocation);
    std::swap(RelativeRotation, SavedRelativeRotation);
    std::swap(Base, SavedBase);
    std::swap(DrawScale, SavedDrawScale);
    const UBOOL bNewCollideActors = bCollideActors, bNewHidden = bHidden, bNewHardAttach = bHardAttach;
    bCollideActors = bSavedCollideActors;
    bHidden = bSavedHidden;
    bHardAttach = bSavedHardAttach;
    bSavedCollideActors = bNewCollideActors;
    bSavedHidden = bNewHidden;
    bSavedHardAttach = bNewHardAttach;

    if (bHidden != bSavedHidden) {
        bHidden = bSavedHidden;
        bNetDirty = 1;
        MarkComponentsAsDirty();
    }
    if (bCollideActors != bSavedCollideActors)
        SetCollision(bSavedCollideActors, bBlockActors, bIgnoreEncroachers);
    PostNetReceiveLocation();
    if (!(Rotation == SavedRotation)) {
        FCheckResult hit;
        GWorld->MoveActor(this, FVector{0.f, 0.f, 0.f}, SavedRotation, MOVE_NoFail, hit);
    }
    if (DrawScale != SavedDrawScale) {
        DrawScale = SavedDrawScale;
        MarkComponentsAsDirty();
        bNetDirty = 1;
    }
    if (Physics != SavedPhysics) {
        // SetPhysics leaves the old mode properly
        const BYTE newPhysics = Physics;
        Physics = SavedPhysics;
        SavedPhysics = newPhysics;
        SetPhysics(newPhysics);
    }
    PostNetReceiveBase(SavedBase);
}

// 8231eec8
void AActor::PostNetReceiveLocation()
{
    if (Location == SavedLocation)
        return;
    GWorld->FarMoveActor(this, SavedLocation, 0, 1, 1);
    if (Physics != PHYS_RigidBody)
        return;
    for (INT i = 0; i < Components.Num(); i++) {
        UPrimitiveComponent* const primitive = Cast<UPrimitiveComponent>(Components(i));
        if (!primitive)
            continue;
        const USkeletalMeshComponent* const mesh = Cast<USkeletalMeshComponent>(primitive);
        if (!mesh || mesh->bSyncActorLocationToRootRigidBody) {
            const FPlane& origin = primitive->LocalToWorld.WPlane;
            primitive->SetRBPosition(FVector{origin.X, origin.Y, origin.Z}, NAME_None);
        }
    }
}

// 8231e828
void AActor::PostNetReceiveBase(AActor* newBase)
{
    const UBOOL bBaseChanged = newBase != Base;
    if (bBaseChanged) {
        bHardAttach = bSavedHardAttach;
        const UBOOL bLocationReceived = SavedRelativeLocation != RelativeLocation, bRotationReceived = !(SavedRelativeRotation == RelativeRotation);
        SetBase(newBase);
        // without a received place the one it has on the base now is right
        if (!bLocationReceived)
            SavedRelativeLocation = RelativeLocation;
        if (!bRotationReceived)
            SavedRelativeRotation = RelativeRotation;
    } else if (UBOOL(bHardAttach) != bSavedHardAttach) {
        bHardAttach = bSavedHardAttach;
        SetBase(nullptr);
        SetBase(newBase);
    }

    if (Base && !Base->bWorldGeometry) {
        const UBOOL bMoved = bBaseChanged || RelativeLocation != SavedRelativeLocation;
        if (bMoved) {
            GWorld->FarMoveActor(this, Base->Location + SavedRelativeLocation, 0, 1, 1);
            RelativeLocation = SavedRelativeLocation;
        }
        if (bBaseChanged || !(RelativeRotation == SavedRelativeRotation)) {
            const FRotator rotation = MatrixRotator(MakeRotationMatrix(SavedRelativeRotation) * MakeRotationMatrix(Base->Rotation));
            FCheckResult hit;
            GWorld->MoveActor(this, FVector{0.f, 0.f, 0.f}, rotation, MOVE_NoFail, hit);
        }
    }
    bJustTeleported = 0;
}

void AActor::eventInterpolationStarted(USeqAct_Interp* InterpAction)
{
    ProcessEvent(FindFunctionChecked(ENGINE_InterpolationStarted), &InterpAction);
}

void AActor::eventInterpolationFinished(USeqAct_Interp* InterpAction)
{
    ProcessEvent(FindFunctionChecked(ENGINE_InterpolationFinished), &InterpAction);
}

void AActor::eventInterpolationChanged(USeqAct_Interp* InterpAction)
{
    ProcessEvent(FindFunctionChecked(ENGINE_InterpolationChanged), &InterpAction);
}

void APawn::eventStartDriving(AVehicle* V) { ProcessEvent(FindFunctionChecked(ENGINE_StartDriving), &V); }
void APawn::eventStopDriving(AVehicle* V) { ProcessEvent(FindFunctionChecked(ENGINE_StopDriving), &V); }

// 8231a310: where the velocity will be half an update of the server later
void APawn::GetPredictedVelocity(FVector& velocity)
{
    velocity = Velocity;
    if (Physics != PHYS_Walking || (Mesh && Mesh->RootMotionMode != RMM_Ignore))
        return;

    const FLOAT time = 0.5f / FLOAT(GWorld->NetDriver->NetServerMaxTickRate);
    if (Acceleration == FVector{0.f, 0.f, 0.f}) {
        velocity = velocity - velocity * 2.f * time * PhysicsVolume->GroundFriction;
        // friction does not turn it around
        if (Dot(velocity, Velocity) < 0.f)
            velocity = FVector{0.f, 0.f, 0.f};
        return;
    }
    velocity = velocity + Acceleration * time;
    if (SizeSquared(velocity) > GroundSpeed * GroundSpeed)
        velocity = SafeNormal(velocity) * GroundSpeed;
}

// 8231e4d0
void APawn::PreNetReceive()
{
    SavedDrivenVehicle = DrivenVehicle;
    bSavedCrouched = bIsCrouched;
    Super::PreNetReceive();
}

// 8231f1b0
void APawn::PostNetReceiveLocation()
{
    if (Physics == PHYS_RigidBody) {
        Super::PostNetReceiveLocation();
        return;
    }

    if (DrivenVehicle != SavedDrivenVehicle) {
        if (DrivenVehicle) {
            // the vehicle places its driver, nothing of what came is applied
            eventStartDriving(DrivenVehicle);
            SavedPhysics = Physics;
            bSavedHardAttach = bHardAttach;
            SavedBase = Base;
            SavedRelativeLocation = RelativeLocation;
            SavedRotation = Rotation;
            SavedRelativeRotation = RelativeRotation;
            return;
        }
        const FVector received = SavedLocation;
        SavedLocation = Location;
        eventStopDriving(SavedDrivenVehicle);
        if (Location == SavedLocation)
            SavedLocation = received;
    }

    if (UBOOL(bIsCrouched) != bSavedCrouched) {
        if (bIsCrouched)
            Crouch(1);
        else
            UnCrouch(1);
    }
    if (Location == SavedLocation && CreationTime != WorldInfo->TimeSeconds)
        return;
    if (Role != ROLE_SimulatedProxy) {
        Super::PostNetReceiveLocation();
        return;
    }

    FCheckResult hit;
    const FVector extent = GetCylinderExtent();
    if (GWorld->EncroachingWorldGeometry(hit, SavedLocation + CollisionComponent->Translation, extent)) {
        // a bit smaller it may fit, and it must not fall through the floor
        const APawn* const defaults = static_cast<const APawn*>(Class->GetDefaultObject());
        if (CylinderComponent->CollisionRadius == defaults->CylinderComponent->CollisionRadius)
            SetCollisionSize(CylinderComponent->CollisionRadius - 1.f, CylinderComponent->CollisionHeight - 1.f);
        bSimGravityDisabled = 1;
    } else if (!bIsCrouched && Velocity != FVector{0.f, 0.f, 0.f}) {
        SavedLocation.Z += 2.f;
        bSimGravityDisabled = 0;
    } else {
        bSimGravityDisabled = 1;
    }

    const FVector oldLocation = Location;
    GWorld->FarMoveActor(this, SavedLocation, 0, 1, 1);
    if (bSimGravityDisabled)
        return;
    // smooths a small correction, a pawn that moves on is put back a part of the way
    const FVector correction = oldLocation - Location;
    const FLOAT size = sqrtf(SizeSquared(correction));
    if (size > 4.f) {
        const FLOAT length = size * 0.75f;
        const FLOAT radius = CylinderComponent->CollisionRadius;
        MoveSmooth(SafeNormal(correction) * (length - radius >= 0.f ? radius : length));
    }
}

// 8231f890
void AMatineeActor::PreNetReceive()
{
    Super::PreNetReceive();
    SavedInterpAction = InterpAction;
    SavedPosition = Position;
    bSavedPlaying = bIsPlaying;
}

// 8231f8d8
void AMatineeActor::PostNetReceive()
{
    Super::PostNetReceive();
    if (!InterpAction)
        return;
    if (!SavedInterpAction) {
        const AMatineeActor* const defaults = static_cast<const AMatineeActor*>(Class->GetDefaultObject());
        SavedPosition = defaults->Position;
        bSavedPlaying = defaults->bIsPlaying;
    }

    InterpAction->PlayRate = PlayRate;
    if (InterpAction->bReversePlayback != bReversePlayback) {
        InterpAction->bReversePlayback = bReversePlayback;
        if (bSavedPlaying && bIsPlaying)
            for (INT i = 0; i < InterpAction->LatentActors.Num(); i++)
                if (AActor* const actor = InterpAction->LatentActors(i))
                    actor->eventInterpolationChanged(InterpAction);
    }

    if (!bSavedPlaying && (bIsPlaying || Position != SavedPosition)) {
        InterpAction->InitInterp();
        if (!bReversePlayback)
            InterpAction->Play();
        TArray<UObject**> objects;
        InterpAction->GetObjectVars(objects, nullptr);
        for (INT i = 0; i < objects.Num(); i++) {
            AActor* const actor = Cast<AActor>(*objects(i));
            if (!actor || actor->bDeleteMe)
                continue;
            actor->LatentActions.AddItem(InterpAction);
            InterpAction->LatentActors.AddItem(actor);
            if (bIsPlaying) {
                actor->performPhysics(1.f);
                actor->eventInterpolationStarted(InterpAction);
            }
        }
    }

    if (Position != SavedPosition) {
        InterpAction->UpdateInterp(Position, 0, 0);
        for (INT i = 0; i < InterpAction->LatentActors.Num(); i++) {
            AActor* const actor = InterpAction->LatentActors(i);
            if (actor && !actor->IsPendingKill() && actor->Physics == PHYS_Interpolating)
                InterpAction->LatentActors(i)->physInterpolating(0.f);
        }
    }

    if ((bSavedPlaying || Position != SavedPosition) && !bIsPlaying) {
        InterpAction->TermInterp();
        while (InterpAction->LatentActors.Num() > 0) {
            const INT last = InterpAction->LatentActors.Num() - 1;
            AActor* const actor = InterpAction->LatentActors(last);
            InterpAction->LatentActors.Remove(last);
            if (actor) {
                RemoveItem(actor->LatentActions, static_cast<USeqAct_Latent*>(InterpAction));
                if (bSavedPlaying)
                    actor->eventInterpolationFinished(InterpAction);
            }
        }
    }
    InterpAction->bIsPlaying = bIsPlaying;
    InterpAction->bPaused = bPaused;
}
