// what actors of other classes block, trace and ignore, where it differs from AActor.
#include "UnNavigation.h"

// actors that push others away take no part in the collision of those that ignore them
static inline UBOOL IgnoresEncroacher(const AActor* actor, const AActor* other)
{
    return actor->bIgnoreEncroachers && other->bCollideActors && (other->Physics == PHYS_RigidBody || other->Physics == PHYS_Interpolating);
}

// 82322618
UBOOL AVehicle::IgnoreBlockingBy(const AActor* other) const { return other->bIgnoreVehicles || IgnoresEncroacher(this, other); }

// 82322670
UBOOL APlayerController::IgnoreBlockingBy(const AActor* other) const
{
    return (other->Physics == PHYS_RigidBody && !other->IsA(AVehicle::StaticClass())) || IgnoresEncroacher(this, other);
}

// 82322728
UBOOL AProjectile::IgnoreBlockingBy(const AActor* other) const
{
    if (IgnoresEncroacher(this, other))
        return 1;
    return !bBlockedByInstigator && Instigator && Instigator->SharingVehicleWith(const_cast<AActor*>(other)->GetAPawn());
}

// 823225d8
UBOOL ABlockingVolume::IgnoreBlockingBy(const AActor* other) const { return const_cast<AActor*>(other)->GetAProjectile() != nullptr; }

// 823bbda0
UBOOL AInterpActor::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (traceFlags & TRACE_ComplexCollision)
        return 0;
    return (traceFlags & TRACE_Movers) || AActor::ShouldTrace(primitive, source, traceFlags);
}

UBOOL AKActor::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (traceFlags & TRACE_ComplexCollision)
        return 0;
    return (traceFlags & TRACE_Movers) || AActor::ShouldTrace(primitive, source, traceFlags);
}

// 82323068
UBOOL AVolume::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (bWorldGeometry)
        return (traceFlags & TRACE_LevelGeometry) != 0;
    if (!(traceFlags & TRACE_Volumes))
        return 0;
    if (traceFlags & TRACE_OnlyProjActor)
        return bProjTarget || (bBlockActors && primitive->BlockActors);
    return !(traceFlags & TRACE_BlockingToSource) || (source && source->IsBlockedBy(this, primitive));
}

// 823231e8
UBOOL APhysicsVolume::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    return (traceFlags & TRACE_PhysicsVolumes) || AVolume::ShouldTrace(primitive, source, traceFlags);
}

constexpr DWORD TRACE_ProjTargets = 0x20bf; // any of the flags a shot is traced with

// 823232c0
UBOOL ATrigger::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (source && (traceFlags & TRACE_ProjTargets) && source->IsA(AWeapon::StaticClass()))
        return !bProjTarget;
    return AActor::ShouldTrace(primitive, source, traceFlags);
}

// 82323228
UBOOL ATriggerVolume::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    if (source && (traceFlags & TRACE_ProjTargets) && source->IsA(AWeapon::StaticClass()))
        return !bProjTarget;
    return AVolume::ShouldTrace(primitive, source, traceFlags);
}

// 8245cbd8
UBOOL AKAsset::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags)
{
    return (traceFlags & TRACE_Movers) || AActor::ShouldTrace(primitive, source, traceFlags);
}

// 824bc108
UBOOL ATerrain::ShouldTrace(UPrimitiveComponent* primitive, AActor* source, DWORD traceFlags) { return (traceFlags & TRACE_Blocking) != 0; }

// 82324c08
FVector ADynamicTriggerVolume::GetCylinderExtent() const { return BrushComponent ? BrushComponent->Bounds.BoxExtent : MakeVector(0.f, 0.f, 0.f); }
FVector ADynamicBlockingVolume::GetCylinderExtent() const { return BrushComponent ? BrushComponent->Bounds.BoxExtent : MakeVector(0.f, 0.f, 0.f); }

// 823cb028: the pawn of a local player goes on when only players move
UBOOL APawn::IgnoresPlayersOnly() { return IsLocallyControlled() && Controller && Controller->GetAPlayerController(); }

// 82421a38
UBOOL ACamera::IgnoresPlayersOnly() { return PCOwner != nullptr; }

// 823af020
AActor* ADoorMarker::AssociatedLevelGeometry() { return MyDoor; }

// 82322828
void APawn::SetBase(AActor* newBase, FVector newFloor, UBOOL bNotifyActor, USkeletalMeshComponent* skelComp, FName boneName)
{
    Floor = newFloor;
    AActor::SetBase(newBase, newFloor, bNotifyActor, skelComp, boneName);
}

// 82325880
FLOAT AGravityVolume::GetGravityZ() { return GravityZ; }

// 821c1948
void AScout::SetMaxLandingVelocity(FLOAT velocity)
{
    if (velocity * -1.f > MaxLandingVelocity)
        MaxLandingVelocity = velocity * -1.f;
}

// 823b0e70
void AScout::PostBeginPlay()
{
    // the virtual call at the end, slot 350, is empty for scouts
    AActor::PostBeginPlay();
    if (!bDeleteMe)
        GWorld->AddPawn(this);
}

// 823a1cb8
void AStaticMeshActor::PostBeginPlay() { bScriptInitialized = 1; }

// 8239be88
void AController::PostScriptDestroyed()
{
    AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    AController* c = worldInfo->ControllerList;
    if (c == this) {
        worldInfo->ControllerList = NextController;
        return;
    }
    while (c && c->NextController != this)
        c = c->NextController;
    if (c)
        c->NextController = NextController;
}

// 8239be10
void APlayerController::PostScriptDestroyed()
{
    PlayerInput = nullptr;
    CheatManager = nullptr;
    AController::PostScriptDestroyed();
}

// 82390770
UBOOL AVehicle::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    if (!bCollideActors || (p->Controller && p->Controller->Enemy == this))
        return AActor::ReachedBy(p, testPosition, dest);

    // near enough to one of the parts that collide
    for (INT i = 0; i < Components.Num(); i++) {
        const UPrimitiveComponent* primitive = Cast<UPrimitiveComponent>(Components(i));
        if (!primitive || !primitive->bAttached || !primitive->CollideActors)
            continue;
        const FVector lo = primitive->Bounds.Origin - primitive->Bounds.BoxExtent;
        const FVector hi = primitive->Bounds.Origin + primitive->Bounds.BoxExtent;
        const auto outside = [](FLOAT at, FLOAT from, FLOAT to) { return at > to ? at - to : from > at ? from - at : 0.f; };
        const FVector away = MakeVector(outside(testPosition.X, lo.X, hi.X), outside(testPosition.Y, lo.Y, hi.Y), outside(testPosition.Z, lo.Z, hi.Z));
        if (Square(p->VehicleCheckRadius) >= SizeSquared(away))
            return 1;
    }
    return 0;
}
