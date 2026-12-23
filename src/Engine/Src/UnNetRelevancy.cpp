// whether a player on another machine has to know about an actor.
#include "UnNavigation.h"

// 823cbf08: whether the actor is seen from the other side of a portal in view
static UBOOL IsVisibleThroughPortal(const AActor* actor, const TArray<APortalTeleporter*>& portals)
{
    for (INT i = 0; i < portals.Num(); i++)
        if (portals(i) && portals(i)->SisterPortal && GWorld->FastLineCheck(actor->Location, portals(i)->SisterPortal->Location))
            return 1;
    return 0;
}

static UBOOL IsBasedOn(const AActor* actor, const AActor* other)
{
    for (; actor; actor = actor->Base)
        if (actor == other)
            return 1;
    return 0;
}

// 823cbfa0
UBOOL AActor::IsNetRelevantFor(APlayerController* realViewer, AActor* viewer, const FVector& srcLocation)
{
    if (bAlwaysRelevant || IsOwnedBy(viewer) || IsOwnedBy(realViewer) || this == viewer || viewer == Instigator)
        return 1;
    if (Base && (BaseSkelComponent || (Base == Owner && !bOnlyOwnerSee)))
        return Base->IsNetRelevantFor(realViewer, viewer, srcLocation);
    if ((bHidden || bOnlyOwnerSee) && !bBlockActors)
        return 0;
    return GWorld->FastLineCheck(Location, srcLocation) || IsVisibleThroughPortal(this, realViewer->VisiblePortals);
}

// 823cc0e0
UBOOL AProjectile::IsNetRelevantFor(APlayerController* realViewer, AActor* viewer, const FVector& srcLocation)
{
    if (SizeSquared(srcLocation - Location) > NetCullDistanceSquared)
        return 0;
    return Super::IsNetRelevantFor(realViewer, viewer, srcLocation);
}

// 823cc130: the controllers of the others are never sent
UBOOL APlayerController::IsNetRelevantFor(APlayerController* realViewer, AActor*, const FVector&) { return this == realViewer; }

// keeps the answer for the other connections with the same viewer in this frame
static UBOOL CacheRelevant(APawn* pawn, UBOOL bRelevant, APlayerController* realViewer, AActor* viewer)
{
    pawn->bCachedRelevant = bRelevant;
    pawn->NetRelevancyTime = GWorld->GetWorldInfo()->TimeSeconds;
    pawn->LastRealViewer = realViewer;
    pawn->LastViewer = viewer;
    return bRelevant;
}

static UBOOL HasCachedRelevance(const APawn* pawn, const APlayerController* realViewer, const AActor* viewer)
{
    return pawn->NetRelevancyTime == GWorld->GetWorldInfo()->TimeSeconds && pawn->LastRealViewer == realViewer && pawn->LastViewer == viewer;
}

// the checks of pawns that need no trace
static UBOOL IsCloseOrAttached(APawn* pawn, const APlayerController* realViewer, const AActor* viewer, const FVector& srcLocation)
{
    if (pawn->IsOwnedBy(viewer) || pawn->IsOwnedBy(realViewer) || pawn == viewer || viewer == pawn->Instigator || IsBasedOn(pawn, viewer)
        || IsBasedOn(viewer, pawn) || realViewer->bReplicateAllPawns)
        return 1;
    if (pawn->Controller && SizeSquared(pawn->Location - viewer->Location) < pawn->AlwaysRelevantDistanceSquared)
        return 1;
    return pawn->CheckRelevanceFrom(srcLocation);
}

// 823cc138
UBOOL APawn::IsNetRelevantFor(APlayerController* realViewer, AActor* viewer, const FVector& srcLocation)
{
    if (HasCachedRelevance(this, realViewer, viewer))
        return bCachedRelevant;
    if (bAlwaysRelevant || IsCloseOrAttached(this, realViewer, viewer, srcLocation))
        return CacheRelevant(this, 1, realViewer, viewer);
    if ((bHidden || bOnlyOwnerSee) && !bBlockActors)
        return CacheRelevant(this, 0, realViewer, viewer);
    if (Base && (BaseSkelComponent || (Base == Owner && !bOnlyOwnerSee)))
        return Base->IsNetRelevantFor(realViewer, viewer, srcLocation);
    const FVector eyes = MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight);
    return CacheRelevant(this,
        GWorld->FastLineCheck(eyes, srcLocation) || GWorld->FastLineCheck(Location, srcLocation)
            || IsVisibleThroughPortal(this, realViewer->VisiblePortals),
        realViewer, viewer);
}

// 823cc3d8: vehicles are sent without a trace
UBOOL AVehicle::IsNetRelevantFor(APlayerController* realViewer, AActor* viewer, const FVector& srcLocation)
{
    if (bAlwaysRelevant)
        return 1;
    if (HasCachedRelevance(this, realViewer, viewer))
        return bCachedRelevant;
    const UBOOL bRelevant = IsCloseOrAttached(this, realViewer, viewer, srcLocation) || (!bHidden && !bOnlyOwnerSee) || bBlockActors;
    return CacheRelevant(this, bRelevant, realViewer, viewer);
}
