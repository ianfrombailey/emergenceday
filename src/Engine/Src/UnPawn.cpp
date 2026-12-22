// pawns: who controls them, anchors and the time a move may take.
#include "UnMemStack.h"
#include "UnNavigation.h"

// 8238d030
UBOOL APawn::IsHumanControlled() { return Controller && Controller->GetAPlayerController(); }

// 8238d080: an AI pawn counts as local on every machine
UBOOL APawn::IsLocallyControlled()
{
    if (!Controller)
        return 0;
    if (GWorld->GetWorldInfo()->NetMode == NM_Standalone || !Controller->GetAPlayerController())
        return 1;
    return Controller->IsLocalPlayerController();
}

// 8238d138
UBOOL APawn::ReachedDesiredRotation()
{
    const INT yawDiff = std::abs((DesiredRotation.Yaw & 0xffff) - (Rotation.Yaw & 0xffff));
    return yawDiff < AllowedYawError || yawDiff > 0xffff - AllowedYawError;
}

// 8238d1f0
void APawn::SetAnchor(ANavigationPoint* newAnchor)
{
    if (Anchor && Anchor->AnchoredPawn == this) {
        Anchor->AnchoredPawn = nullptr;
        Anchor->LastAnchoredPawnTime = GWorld->GetTimeSeconds();
    }
    Anchor = newAnchor;
    if (Anchor) {
        LastAnchor = Anchor;
        LastValidAnchorTime = GWorld->GetTimeSeconds();
        Anchor->AnchoredPawn = this;
    }
}

// 8238d7a0: gives the controller the time the move should take
void APawn::setMoveTimer(FVector moveDir)
{
    if (!Controller)
        return;
    if (DesiredSpeed == 0.f) {
        Controller->MoveTimer = 0.5f;
    } else {
        FLOAT slowdown = 2.f;
        if (bIsCrouched || bIsWalking) {
            const FLOAT inverse = 1.f / (bIsCrouched ? CrouchedPct : WalkingPct);
            slowdown = 2.f - inverse >= 0.f ? 2.f : inverse;
        }
        const FLOAT speed = Physics == PHYS_Flying ? AirSpeed : Physics == PHYS_Swimming ? WaterSpeed : GroundSpeed;
        Controller->MoveTimer = std::sqrt(SizeSquared(moveDir)) * slowdown / (DesiredSpeed * speed * 0.6f) + 0.5f;
    }
    if (Controller->bPreparingMove && Controller->PendingMover)
        Controller->MoveTimer += 2.f;
}

static void UnlinkPawn(AWorldInfo* worldInfo, APawn* pawn)
{
    for (APawn** link = &worldInfo->PawnList; *link; link = &(*link)->NextPawn)
        if (*link == pawn) {
            *link = pawn->NextPawn;
            break;
        }
}

// 82376b10
void UWorld::AddPawn(APawn* pawn)
{
    AWorldInfo* worldInfo = GetWorldInfo();
    if (pawn) {
        UnlinkPawn(worldInfo, pawn);
        pawn->NextPawn = worldInfo->PawnList;
    }
    worldInfo->PawnList = pawn;
}

// 8238cf00
void APawn::PostBeginPlay()
{
    AActor::PostBeginPlay();
    if (!bDeleteMe)
        GWorld->AddPawn(this);
}

// 8238cf50
void APawn::PostScriptDestroyed() { UnlinkPawn(GWorld->GetWorldInfo(), this); }

// 8238d188
UBOOL APawn::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    return (traceFlags & TRACE_Pawns) || (bStationary && (traceFlags & TRACE_Others));
}

// 8238d1c0
UBOOL APawn::DelayScriptReplication(FLOAT lastFullUpdateTime) { return lastFullUpdateTime != GWorld->GetTimeSeconds(); }

// 8238d438
void APawn::ForceCrouch() { Crouch(0); }

// 8238d440
FLOAT APawn::DampenNoise(AActor* noiseMaker, FLOAT loudness, FName noiseType)
{
    return noiseMaker == this || noiseMaker->Owner == this ? Instigator->SoundDampening : 1.f;
}

// 8238d468
void APawn::CheckNoiseHearing(AActor* noiseMaker, FLOAT loudness, FName noiseType)
{
    if (!Controller)
        return;
    loudness = DampenNoise(noiseMaker, loudness, noiseType) * loudness;

    // a noise that is not louder than one just made at the same place is left out
    const FLOAT now = GWorld->GetTimeSeconds();
    const FVector& spot = noiseMaker->Location;
    if (noise1time > now - 0.2f && SizeSquared(noise1spot - spot) < 2500.f && !(noise1loudness < loudness * 0.9f))
        return;
    if (noise2time > now - 0.2f && SizeSquared(noise2spot - spot) < 2500.f && !(noise2loudness < loudness * 0.9f))
        return;
    if (noise1time < now - 0.18f) {
        noise1time = now;
        noise1spot = spot;
        noise1loudness = loudness;
    } else if (noise2time < now - 0.18f) {
        noise2time = now;
        noise2spot = spot;
        noise2loudness = loudness;
    } else if ((SizeSquared(noise1spot - spot) < 2500.f && !(noise1loudness > loudness)) || !(noise2loudness > loudness)) {
        noise1time = now;
        noise1spot = spot;
        noise1loudness = loudness;
    }

    for (AController* c = GWorld->GetWorldInfo()->ControllerList; c; c = c->NextController) {
        if (WorldInfo && WorldInfo->bPlayersOnly && !c->IgnoresPlayersOnly())
            continue;
        if (c->Pawn != this && c->IsProbing(NAME_HearNoise) && c->CanHear(spot, loudness, noiseMaker, noiseType))
            c->eventHearNoise(loudness, noiseMaker, noiseType);
    }
}

void AController::eventHearNoise(FLOAT Loudness, AActor* NoiseMaker, FName NoiseType)
{
    if (!IsProbing(NAME_HearNoise))
        return;
    struct {
        FLOAT Loudness;
        AActor* NoiseMaker;
        FName NoiseType;
    } parms = {Loudness, NoiseMaker, NoiseType};
    ProcessEvent(FindFunctionChecked(NAME_HearNoise), &parms);
}

// 8238d2a8
UBOOL AActor::TestCanSeeMe(APlayerController* viewer)
{
    if (!viewer)
        return 0;
    if (viewer->GetViewTarget() == this)
        return 1;
    const FVector offset = Location - viewer->ViewTarget->Location;
    const FLOAT distSq = SizeSquared(offset);
    FLOAT radius, height;
    GetBoundingCylinder(radius, height);
    if (!(distSq < ((radius - height >= 0.f ? radius : height) + 3.6f) * 100000.f))
        return 0;
    // without a camera the view goes along the rotation
    if (!viewer->PlayerCamera && Square(Dot(RotatorVector(viewer->Rotation), offset)) < distSq * 0.25f)
        return 0;
    return viewer->LineOfSightTo(this) != 0;
}

// 823906a8
UBOOL APawn::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    const FLOAT height = CylinderComponent->CollisionHeight;
    const FLOAT otherHeight = static_cast<APawn*>(p->Class->GetDefaultObject())->CylinderComponent->CollisionHeight;
    FLOAT up = -(height - otherHeight) >= 0.f ? 0.f : height - otherHeight;
    if (Physics == PHYS_Falling)
        up += p->MaxJumpHeight * 2.f;
    const FLOAT heightDiff = height - p->CylinderComponent->CollisionHeight;
    const FLOAT down = -heightDiff >= 0.f ? 0.f : heightDiff;
    const FLOAT farReach = p->CylinderComponent->CollisionRadius * 1.5f;
    const FLOAT reach = farReach - p->MeleeRange >= 0.f ? p->MeleeRange : farReach;
    return p->ReachThresholdTest(testPosition, dest, this, up, down, CylinderComponent->CollisionRadius + reach);
}

// something the physics or a matinee moves
UBOOL AActor::IsEncroacher() const { return bCollideActors && (Physics == PHYS_RigidBody || Physics == PHYS_Interpolating); }

// 82322418
UBOOL AActor::IsBlockedBy(const AActor* other, const UPrimitiveComponent* primitive) const
{
    if (primitive && !primitive->BlockActors)
        return 0;
    if (other->bWorldGeometry)
        return bCollideWorld && other->bBlockActors;
    if (other->IgnoreBlockingBy(this) || IgnoreBlockingBy(other))
        return 0;
    if (other->IsBrush() || other->IsEncroacher())
        return bCollideWorld && other->bBlockActors;
    if (IsBrush() || IsEncroacher())
        return other->bCollideWorld && bBlockActors;
    return other->bBlockActors && bBlockActors;
}

// 82322590
UBOOL AActor::IgnoreBlockingBy(const AActor* other) const { return bIgnoreEncroachers && other->IsEncroacher(); }

// 82322e88
UBOOL AActor::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (bWorldGeometry)
        return (traceFlags & TRACE_LevelGeometry) != 0;
    if (!(traceFlags & TRACE_Others))
        return 0;
    if (traceFlags & TRACE_OnlyProjActor)
        return bProjTarget || (bBlockActors && primitive->BlockActors);
    return !(traceFlags & TRACE_BlockingToSource) || (source && source->IsBlockedBy(this, primitive));
}

// whether something stands in the way of a pawn with the size it has now
static UBOOL IsEncroached(APawn* pawn, const FVector& location)
{
    FMemMark mark(GMem);
    UBOOL bEncroached = 0;
    for (FCheckResult* hit = GWorld->Hash->ActorEncroachmentCheck(GMem, pawn, location, pawn->Rotation, TRACE_Pawns | TRACE_Movers | TRACE_Others); hit;
         hit = hit->Next)
        if (hit->Actor != pawn && pawn->IsBlockedBy(hit->Actor, hit->Component)) {
            bEncroached = 1;
            break;
        }
    mark.Pop();
    return bEncroached;
}

static void SendCrouchEvent(APawn* pawn, FName event, FLOAT heightAdjust)
{
    FLOAT parms = heightAdjust;
    pawn->bForceFloorCheck = 1;
    pawn->ProcessEvent(pawn->FindFunctionChecked(event), &parms);
}

// 8238fed0
void APawn::Crouch(UBOOL bClientSimulation)
{
    const FLOAT oldHeight = CylinderComponent->CollisionHeight;
    const FLOAT oldRadius = CylinderComponent->CollisionRadius;
    if (oldHeight == CrouchHeight && oldRadius == CrouchRadius)
        return;
    SetCollisionSize(CrouchRadius, CrouchHeight);
    const FLOAT heightAdjust = oldHeight - CrouchHeight;
    if (!bClientSimulation) {
        if ((CrouchRadius > oldRadius || CrouchHeight > oldHeight)
            && IsEncroached(this, MakeVector(Location.X, Location.Y, Location.Z - heightAdjust))) {
            SetCollisionSize(oldRadius, oldHeight);
            return;
        }
        bNetDirty = 1;
        bIsCrouched = 1;
    }
    SendCrouchEvent(this, ENGINE_StartCrouch, heightAdjust);
}

// 823900b0
void APawn::UnCrouch(UBOOL bClientSimulation)
{
    const UCylinderComponent* defaultCylinder = Cast<APawn>(Class->GetDefaultObject())->CylinderComponent;
    const FLOAT heightAdjust = defaultCylinder->CollisionHeight - CylinderComponent->CollisionHeight;
    const FVector newLocation = MakeVector(Location.X, Location.Y, Location.Z + heightAdjust);
    SetCollisionSize(defaultCylinder->CollisionRadius, defaultCylinder->CollisionHeight);
    if (!bClientSimulation) {
        // stands on nothing while it grows
        AActor* oldBase = Base;
        const FVector oldFloor = Floor;
        SetBase(nullptr, Floor, 0);
        if (IsEncroached(this, newLocation) || !GWorld->FarMoveActor(this, newLocation, 0, 0, 1)) {
            SetCollisionSize(CrouchRadius, CrouchHeight);
            SetBase(oldBase, oldFloor, 0);
            return;
        }
        bNetDirty = 1;
        bIsCrouched = 0;
    }
    SendCrouchEvent(this, ENGINE_EndCrouch, heightAdjust);
}
