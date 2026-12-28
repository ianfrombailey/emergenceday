// building the paths of a level: the scout that tries them and the connections it leaves in the navigation points.
#include "UnConfig.h"
#include "UnMatrix.h"
#include "UnMisc.h"
#include "UnModel.h"
#include "UnNavigation.h"
#include "UnNavigationOctree.h"
#include "UnOutputDevice.h"
#include "UnScript.h"

constexpr DWORD CLASS_Placeable = 0x200;

static AScout* GScout; // 82bfa114

template <class T> static T* NewReachSpec(ANavigationPoint* from, UClass* specClass)
{
    return static_cast<T*>(UObject::StaticConstructObject(specClass, from->Outer));
}

static INT DistanceBetween(const ANavigationPoint* a, const ANavigationPoint* b) { return static_cast<INT>(sqrtf(SizeSquared(a->Location - b->Location))); }

// 823a2980: the navigation point itself, or by its guid when it lies in another level
ANavigationPoint* ResolveNavReference(const FNavReference& reference)
{
    if (reference.Nav)
        return reference.Nav;
    const FGuid& guid = reference.Guid;
    return (guid.A | guid.B | guid.C | guid.D) ? GWorld->FindNavigationPointByGuid(guid) : nullptr;
}

// 821c1668
void AScout::InitForPathing(ANavigationPoint*, ANavigationPoint*)
{
    Physics = PHYS_Walking;
    JumpZ = TestJumpZ;
    GroundSpeed = TestGroundSpeed;
    MaxFallSpeed = TestMaxFallSpeed;
    bJumpCapable = bCanJump = bCanWalk = bCanSwim = 1;
    bCanFly = 0;
    bCanClimbLadders = 1;
}

// 821c16a0: radius and height of a named size, the first one when there is no such name
FVector AScout::GetSize(FName desc)
{
    INT index = 0;
    for (INT i = 0; i < PathSizes.Num(); i++) {
        if (PathSizes(i).Desc == desc) {
            index = i;
            break;
        }
    }
    return MakeVector(PathSizes(index).Radius, PathSizes(index).Height, 0.f);
}

// 821c1730
void AScout::SetPathColor(UReachSpec* spec)
{
    const FLOAT radius = static_cast<FLOAT>(spec->CollisionRadius);
    if (!(radius < GetSize(FName(TEXT("Common"), FNAME_Find)).X))
        spec->PathColorIndex = !(radius < GetSize(FName(TEXT("Human"), FNAME_Find)).X) ? 2 : 1;
    else
        spec->PathColorIndex = 0;
}

// 823b0ed0
FVector AScout::GetMaxSize()
{
    FLOAT radius = 0.f, height = 0.f;
    for (INT i = 0; i < PathSizes.Num(); i++) {
        radius = radius - PathSizes(i).Radius >= 0.f ? radius : PathSizes(i).Radius;
        height = height - PathSizes(i).Height >= 0.f ? height : PathSizes(i).Height;
    }
    return MakeVector(radius, height, 0.f);
}

// 823b0af0: the scout of the level, a new one when there is none
AScout* GetScout()
{
    if (GScout && !GScout->IsPendingKill())
        return GScout;

    UClass* const scoutClass = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, *GEngine->ScoutClassName));
    AScout* scout = nullptr;
    for (FActorIterator it; it && !scout; ++it)
        if (!scoutClass || it->IsA(scoutClass))
            scout = Cast<AScout>(*it);
    if (!scout) {
        const FVector origin = MakeVector(0.f, 0.f, 0.f);
        const FRotator noRotation = {0, 0, 0};
        scout = static_cast<AScout*>(GWorld->SpawnActor(scoutClass, NAME_None, origin, noRotation));
        scout->ObjectFlags |= RF_Transient;
        UClass* const controllerClass = static_cast<UClass*>(UObject::StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, TEXT("AIController")));
        scout->Controller = static_cast<AController*>(GWorld->SpawnActor(controllerClass, NAME_None, origin, noRotation));
        scout->Controller->ObjectFlags |= RF_Transient;
    }
    scout->SetCollision(1, 1, scout->bIgnoreEncroachers);
    scout->bCollideWorld = 1;
    scout->SetZone(1, 1);
    scout->PhysicsVolume = GWorld->GetWorldInfo()->GetDefaultPhysicsVolume();
    scout->SetVolumes();
    scout->bHiddenEd = 1;
    scout->SetPrototype();
    return scout;
}

// 823b0a38
void DestroyScout()
{
    for (FActorIterator it; it; ++it) {
        if (AScout* const scout = Cast<AScout>(*it)) {
            if (scout->Controller)
                GWorld->DestroyActor(scout->Controller);
            GWorld->DestroyActor(scout);
        }
    }
    GScout = nullptr;
}

// 823b4d20: vehicles get their own size, the other size is only the one of the path in the game itself
FVector UReachSpec::GetForcedPathSize(ANavigationPoint* nav, AScout* scout)
{
    if (nav->bVehicleDestination)
        return scout->GetSize(FName(TEXT("Vehicle"), FNAME_Find));
    return scout->GetSize(appStricmp(GGameName, TEXT("War")) ? FName(TEXT("Common"), FNAME_Find) : ForcedPathSizeName);
}

// 823b4920
UBOOL UReachSpec::DefineFor(ANavigationPoint* begin, ANavigationPoint* dest, APawn* scoutPawn)
{
    Start = begin;
    End.Nav = dest;
    AScout* const scout = Cast<AScout>(scoutPawn);
    scout->InitForPathing(begin, dest);
    Start->PrePath();
    End.Nav->PrePath();
    const UBOOL bFound = FindBestReachable(scout);
    Start->PostPath();
    End.Nav->PostPath();
    scout->SetPathColor(this);
    return bFound;
}

// 823b49f0: the largest size of the scout that gets from the start to the end
UBOOL UReachSpec::FindBestReachable(AScout* scout)
{
    FLOAT radius = scout->PathSizes(0).Radius, height = scout->PathSizes(0).Height;
    scout->SetCollisionSize(radius, height);
    if (!Start->PlaceScout(scout))
        return 0;

    FVector up = MakeVector(0.f, 0.f, 1.f);
    Start->GetUpDir(up);
    scout->Floor = up;
    scout->MaxLandingVelocity = 0.f;
    FCheckResult hit;
    FVector eyes = Start->Location;
    eyes.Z += Start->CylinderComponent->CollisionHeight * up.Z;
    if (!GWorld->SingleLineCheck(hit, scout, End.Nav->Location, eyes, TRACE_StaticSight)
        && !GWorld->SingleLineCheck(hit, scout, End.Nav->Location, scout->Location, TRACE_StaticSight))
        return 0;

    const INT flags = scout->actorReachable(End.Nav, 1, 1);
    if (!flags)
        return 0;
    reachFlags = flags;
    MaxLandingVelocity = static_cast<INT>(scout->MaxLandingVelocity);
    for (INT i = 1; i < scout->PathSizes.Num(); i++) {
        const FPathSizeInfo& size = scout->PathSizes(i);
        scout->SetCollisionSize(size.Radius, size.Height);
        if (!Start->PlaceScout(scout) || !scout->actorReachable(End.Nav, 1, 1))
            break;
        radius = radius - size.Radius >= 0.f ? radius : size.Radius;
        height = height - size.Height >= 0.f ? height : size.Height;
    }
    CollisionRadius = static_cast<INT>(radius);
    CollisionHeight = static_cast<INT>(height);
    Distance = DistanceBetween(End.Nav, Start);
    return 1;
}

// 823af6d0: puts the scout where a pawn at this point stands
UBOOL ANavigationPoint::PlaceScout(AScout* scout)
{
    FCheckResult hit;
    UBOOL bPlaced = 0;
    if (Base) {
        // the scout can be larger than the point, so it comes down from a free place
        FVector up = MakeVector(0.f, 0.f, 1.f);
        GetUpDir(up);
        const FLOAT wider = scout->CylinderComponent->CollisionRadius - CylinderComponent->CollisionRadius;
        const FLOAT higher = scout->CylinderComponent->CollisionHeight - CylinderComponent->CollisionHeight;
        up = up * (higher + (-wider >= 0.f ? 0.f : wider));
        if (GWorld->FarMoveActor(scout, Location + up)) {
            GWorld->MoveActor(scout, up * -1.f, scout->Rotation, 0, hit);
            bPlaced = 1;
        }
    }
    if (!bPlaced && !GWorld->FarMoveActor(scout, Location))
        return 0;

    if ((scout->Physics == PHYS_Walking || scout->Physics == PHYS_Spider) && !scout->bCrawler && !scout->PhysicsVolume->bWaterVolume) {
        FVector up = MakeVector(0.f, 0.f, 1.f);
        GetUpDir(up);
        GWorld->MoveActor(scout, up * -CylinderComponent->CollisionHeight, scout->Rotation, 0, hit);
    }
    return 1;
}

// 823a41e0
UBOOL ANavigationPoint::ShouldBeBased() { return !PhysicsVolume->bWaterVolume && !bNotBased && CylinderComponent; }

// 823a4068
UBOOL ANavigationPoint::CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance)
{
    if (bOneWayPath && !(Dot(RotatorVector(Rotation), nav->Location - Location) > 0.f))
        return 0;
    if (bCheckDistance && SizeSquared(Location - nav->Location) > 1200.f * 1200.f)
        return 0;
    return !nav->bDeleteMe && !nav->bNoAutoConnect && !nav->bSourceOnly && !nav->bMakeSourceOnly && nav != this;
}

// 823a4360: true when there must be no path, a path that says so is left in the list
UBOOL ANavigationPoint::ProscribePathTo(ANavigationPoint* nav, AScout*)
{
    if (!nav || nav == this)
        return 1;
    INT i = 0;
    while (i < EditorProscribedPaths.Num() && EditorProscribedPaths(i).Nav != nav)
        i++;
    if (i >= EditorProscribedPaths.Num())
        return 0;
    UReachSpec* const spec = NewReachSpec<UReachSpec>(this, UProscribedReachSpec::StaticClass());
    spec->Start = this;
    spec->End.Nav = nav;
    PathList.AddUniqueItem(spec);
    return 1;
}

// 823a4220
void ANavigationPoint::ForcePathTo(ANavigationPoint* nav, AScout* scout, UClass* specClass)
{
    if (!nav || nav == this)
        return;
    if (!scout)
        scout = GetScout();
    if (!scout)
        return;
    UReachSpec* const spec = NewReachSpec<UReachSpec>(this, specClass ? specClass : UForcedReachSpec::StaticClass());
    const FVector size = spec->GetForcedPathSize(nav, scout);
    spec->CollisionRadius = static_cast<INT>(size.X);
    spec->CollisionHeight = static_cast<INT>(size.Y);
    spec->Start = this;
    spec->End.Nav = nav;
    spec->Distance = DistanceBetween(this, nav);
    PathList.AddUniqueItem(spec);
}

// 823a4430
void ANavigationPoint::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    if (!Base && ShouldBeBased() && (Class->ClassFlags & CLASS_Placeable))
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("Navigation point not on valid base, or too close to steep slope"), MCACTION_NONE, TEXT("NavPointBadBase"));
    if (Base && Base->bPathColliding && !Base->bStatic && bStatic)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, *Printf(TEXT("This type of NavigationPoint cannot be based on %s"), *Base->GetName()), MCACTION_NONE, TEXT("NavPointLocationInvalid"));

    const FVector humanSize = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    UReachSpec* spec = NewReachSpec<UReachSpec>(this, scout->GetDefaultReachSpecClass());
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        if ((bOnlyChanged && !bPathsChanged && !nav->bPathsChanged) || nav == this)
            continue;
        if (SizeSquared(nav->Location - Location) < humanSize.X * 2.f && (nav->Class->ClassFlags & CLASS_Placeable))
            GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("May be too close to other navigation points"), MCACTION_NONE, TEXT("NavPointTooClose"));
        if (ProscribePathTo(nav, scout))
            continue;

        UBOOL bForced = 0;
        for (INT i = 0; i < EditorForcedPaths.Num() && !bForced; i++)
            bForced = EditorForcedPaths(i).Nav == nav;
        // a one way point only forces the paths ahead of it
        if (bForced && !(bOneWayPath && Dot(RotatorVector(Rotation), nav->Location - Location) < 0.f)) {
            ForcePathTo(nav, scout, nullptr);
            continue;
        }
        if (!bDestinationOnly && CanConnectTo(nav, 1) && spec->DefineFor(this, nav, scout)) {
            PathList.AddItem(spec);
            spec = NewReachSpec<UReachSpec>(this, scout->GetDefaultReachSpecClass());
        }
    }
}

// 823ae638: volumes that touch are connected, and points that stand inside one
void AVolumePathNode::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    bPathsChanged = bPathsChanged || !bOnlyChanged;
    UReachSpec* spec = NewReachSpec<UReachSpec>(this, scout->GetDefaultReachSpecClass());
    const FVector humanSize = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    const FLOAT radius = CylinderComponent->CollisionRadius, height = CylinderComponent->CollisionHeight;
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        if (nav->bDeleteMe || (nav->bNoAutoConnect && !Cast<AVolumePathNode>(nav)) || nav->bSourceOnly || nav->bMakeSourceOnly || nav == this)
            continue;
        if ((!bPathsChanged && !nav->bPathsChanged) || nav->GetOutermost() != GetOutermost())
            continue;
        if (SizeSquared(nav->Location - Location) < humanSize.X * 2.f && (nav->Class->ClassFlags & CLASS_Placeable))
            GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("May be too close to other navigation points"), MCACTION_NONE, TEXT("NavPointTooClose"));
        if (ProscribePathTo(nav, scout))
            continue;
        UBOOL bForced = 0;
        for (INT i = 0; i < EditorForcedPaths.Num() && !bForced; i++)
            bForced = EditorForcedPaths(i).Nav == nav;
        if (bForced) {
            ForcePathTo(nav, scout, nullptr);
            continue;
        }
        if (bDestinationOnly)
            continue;

        AVolumePathNode* const other = Cast<AVolumePathNode>(nav);
        const FLOAT navRadius = nav->CylinderComponent->CollisionRadius, distance2D = Size2D(nav->Location - Location);
        if (!(distance2D < navRadius + radius))
            continue;
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, nav->Location, Location, TRACE_AllBlocking, MakeVector(0.f, 0.f, 0.f));
        if (hit.Actor && hit.Actor != nav)
            continue;

        FLOAT pathRadius = 0.f, pathHeight = 0.f;
        if (other) {
            // the circle in which the two cylinders cut each other
            pathHeight = other->CylinderComponent->CollisionHeight + height - std::fabs(other->Location.Z - Location.Z);
            if (!(humanSize.Y <= pathHeight))
                continue;
            if (distance2D <= 1.f) {
                pathRadius = radius < navRadius ? radius : navRadius;
            } else {
                const FLOAT middle = distance2D * 0.5f - (navRadius * navRadius - radius * radius) / (distance2D * 2.f);
                pathRadius = std::sqrt(-(middle * middle - radius * radius));
            }
        } else if (distance2D < radius) {
            if (std::fabs(nav->Location.Z - Location.Z) < height) {
                pathHeight = height * 0.75f;
                pathRadius = radius * 0.75f;
            } else if (nav->Location.Z < Location.Z) {
                // the largest size that fits between the point and the bottom of the volume
                const FVector bottom = MakeVector(nav->Location.X, nav->Location.Y, Location.Z - height + 2.f);
                for (INT i = scout->PathSizes.Num() - 1; i >= 0; i--) {
                    const FPathSizeInfo& size = scout->PathSizes(i);
                    FCheckResult sizeHit;
                    GWorld->SingleLineCheck(sizeHit, this, bottom, nav->Location, TRACE_AllBlocking, MakeVector(size.Radius, size.Radius, 1.f));
                    if (!sizeHit.Actor || sizeHit.Actor == nav) {
                        pathRadius = size.Radius;
                        pathHeight = size.Height;
                        break;
                    }
                }
            }
        }
        if (!(pathRadius > 0.f))
            continue;

        FLOAT distance = std::sqrt(SizeSquared(Location - nav->Location));
        INT flags = R_FLY | R_SWIM;
        const UBOOL bWater = PhysicsVolume->bWaterVolume, bNavWater = nav->PhysicsVolume->bWaterVolume;
        if (bWater && bNavWater) {
            flags = R_SWIM;
        } else if (!bWater && !bNavWater) {
            flags = R_FLY;
            if (other && distance > 100.f)
                distance = std::max(100.f, distance2D - std::max(radius, navRadius));
            else
                distance = std::max(1.f, distance2D);
        }
        const auto connect = [&](ANavigationPoint* from, ANavigationPoint* to) {
            spec->CollisionRadius = static_cast<INT>(pathRadius);
            spec->CollisionHeight = static_cast<INT>(pathHeight);
            spec->reachFlags = flags;
            spec->Start = from;
            spec->End.Nav = to;
            spec->Distance = static_cast<INT>(distance);
            from->PathList.AddItem(spec);
            spec = NewReachSpec<UReachSpec>(this, scout->GetDefaultReachSpecClass());
        };
        connect(this, nav);
        if (!other && !nav->bDestinationOnly)
            connect(nav, this);
    }
}

// 823a2a40: shows whether the point stands well, with the bad sprite when it had to come down to the floor
void ANavigationPoint::Validate()
{
    AScout* const scout = GetScout();
    if (scout && ShouldBeBased() && (GoodSprite || BadSprite)) {
        const FVector oldLocation = Location;
        FVector extent = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
        extent = MakeVector(extent.X, extent.X, 1.f);
        if (CylinderComponent->CollisionRadius < extent.X)
            extent.X = extent.Y = CylinderComponent->CollisionRadius;
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, MakeVector(Location.X, Location.Y, Location.Z - CylinderComponent->CollisionHeight * 4.f), Location, TRACE_AllBlocking, extent);
        UBOOL bGood = 1;
        if (hit.Actor) {
            GWorld->FarMoveActor(this, MakeVector(hit.Location.X, hit.Location.Y, hit.Location.Z + (CylinderComponent->CollisionHeight - 2.f)), 0, 1, 1);
            bGood = Location.X == oldLocation.X && Location.Y == oldLocation.Y && !(Location.Z > oldLocation.Z);
            GWorld->FarMoveActor(this, oldLocation, 0, 1, 1);
        }
        if (GoodSprite)
            GoodSprite->HiddenEditor = !bGood;
        if (BadSprite)
            BadSprite->HiddenEditor = bGood;
    }
    DestroyScout();
    ForceUpdateComponents(0);
}

// 823a3f20
void ANavigationPoint::PostEditMove(UBOOL bFinished)
{
    // the paths are drawn from both ends
    for (INT i = 0; i < PathList.Num(); i++)
        if (PathList(i))
            if (ANavigationPoint* const end = ResolveNavReference(PathList(i)->End))
                end->ForceUpdateComponents(0);
    if (bFinished) {
        GWorld->GetWorldInfo()->bPathsRebuilt = 0;
        bPathsChanged = 1;
        Validate();
    }
    Super::PostEditMove(bFinished);
}

// 823b0398
UBOOL APathNode::AddMyMarker(AActor*)
{
    GWorld->GetWorldInfo()->bHasPathNodes = 1;
    return 1;
}

// 823a7848
FVector ACoverLink::GetSlotLocation(INT slotIdx)
{
    return slotIdx >= 0 && slotIdx < Slots.Num() ? Location + TransformPoint(MakeRotationMatrix(Rotation), Slots(slotIdx).LocationOffset) : Location;
}

// 823a7968
FRotator ACoverLink::GetSlotRotation(INT slotIdx) { return slotIdx >= 0 && slotIdx < Slots.Num() ? Rotation + Slots(slotIdx).RotationOffset : Rotation; }

// 823a65f8: a marker for every slot, which the paths can lead to
UBOOL ACoverLink::AddMyMarker(AActor*)
{
    for (INT i = 0; i < Slots.Num(); i++) {
        ACoverSlotMarker* const marker = Cast<ACoverSlotMarker>(
            GWorld->SpawnActor(ACoverSlotMarker::StaticClass(), NAME_None, GetSlotLocation(i), GetSlotRotation(i), nullptr, 1, 0, this));
        Slots(i).SlotMarker = marker;
        if (marker) {
            marker->OwningSlot.Link = this;
            marker->OwningSlot.SlotIdx = i;
        }
    }
    return Slots.Num();
}

// 823b03c0: the middle of the middles of the sides
FVector ALadderVolume::FindCenter()
{
    FVector sum = MakeVector(0.f, 0.f, 0.f);
    const TArray<FPoly>& polys = Brush->Polys->Element;
    for (INT i = 0; i < polys.Num(); i++) {
        FVector poly = MakeVector(0.f, 0.f, 0.f);
        for (INT j = 0; j < polys(i).Vertices.Num(); j++)
            poly = poly + polys(i).Vertices(j);
        sum = sum + poly * (1.f / static_cast<FLOAT>(polys(i).Vertices.Num()));
    }
    return sum * (1.f / static_cast<FLOAT>(polys.Num()));
}

// 823b0888: where the ladder ends above a point
FVector ALadderVolume::FindTop(FVector v)
{
    if (Encompasses(v))
        return FindTop(v + ClimbDir * 500.f);
    FCheckResult hit;
    BrushComponent->LineCheck(hit, v - ClimbDir * 10000.f, v, MakeVector(0.f, 0.f, 0.f), 0);
    return hit.Location;
}

// 823b04d8: a ladder point at the bottom and one at the top
UBOOL ALadderVolume::AddMyMarker(AActor* scoutActor)
{
    if (!bAutoPath || !Brush)
        return 0;
    const FVector center = TransformPoint(LocalToWorld(), FindCenter());
    if (!Cast<AScout>(scoutActor))
        return 0;
    UClass* const ladderClass = AAutoLadder::StaticClass();
    const AAutoLadder* const defaults = static_cast<const AAutoLadder*>(ladderClass->GetDefaultObject());
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, center - ClimbDir * 10000.f, center, TRACE_World);
    if (hit.Time == 1.f)
        return 0;
    const FRotator noRotation = {0, 0, 0};
    GWorld->SpawnActor(ladderClass, NAME_None, hit.Location + ClimbDir * defaults->CylinderComponent->CollisionHeight, noRotation);
    GWorld->SpawnActor(ladderClass, NAME_None, FindTop(center + ClimbDir * 500.f) - ClimbDir * 5.f, noRotation);
    return 2;
}

// 823af1f8
UBOOL APortalTeleporter::AddMyMarker(AActor* scoutActor)
{
    AScout* const scout = Cast<AScout>(scoutActor);
    if (!scout)
        return 0;
    if (!MyMarker || MyMarker->bDeleteMe) {
        // on the floor under the portal, or at its lower edge
        const FVector extent = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
        const FLOAT bottom = GetComponentsBoundingBox(0).Min.Z;
        const FVector below = MakeVector(Location.X, Location.Y, Location.Z + bottom);
        FCheckResult hit;
        if (GWorld->SingleLineCheck(hit, this, below, Location, TRACE_AllBlocking, extent))
            hit.Location = below;
        const FRotator noRotation = {0, 0, 0};
        MyMarker = static_cast<APortalMarker*>(GWorld->SpawnActor(APortalMarker::StaticClass(), NAME_None, hit.Location, noRotation));
        if (MyMarker)
            MyMarker->MyPortal = this;
        else
            GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("Failed to add PortalMarker!"), MCACTION_NONE, TEXT("PortalMarkerFailed"));
    }
    return MyMarker != nullptr;
}

// 823af690
UBOOL APortalMarker::CanTeleport(AActor* actor) { return MyPortal && MyPortal->CanTeleport(actor); }

// 823af4c8: the way through the portal comes before the ways on foot
void APortalMarker::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    if (MyPortal && (MyPortal->bCollideActors || MyPortal->bPathTemp) && MyPortal->SisterPortal) {
        APortalMarker* const other = MyPortal->SisterPortal->MyMarker;
        if (other && (!bOnlyChanged || bPathsChanged || other->bPathsChanged)) {
            UReachSpec* const spec = NewReachSpec<UReachSpec>(this, UTeleportReachSpec::StaticClass());
            const FVector size = scout->GetMaxSize();
            spec->CollisionRadius = static_cast<INT>(size.X);
            spec->CollisionHeight = static_cast<INT>(size.Y);
            spec->Start = this;
            spec->End.Nav = other;
            spec->Distance = 100;
            PathList.AddUniqueItem(spec);
        }
    }
    Super::AddReachSpecs(scout, bOnlyChanged);
}

// 823a52a8
void APlayerStart::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    Super::AddReachSpecs(scout, bOnlyChanged);
    const FVector size = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    scout->SetCollisionSize(size.X, size.Y);
    if (!GWorld->FarMoveActor(scout, Location, 1))
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("PlayerStart is not useable"), MCACTION_NONE, TEXT("PlayerStartInvalid"));
}

// 823a4180
UBOOL ALadder::CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance)
{
    const ALadder* const ladder = Cast<ALadder>(nav);
    return !(ladder && MyLadder == ladder->MyLadder) && Super::CanConnectTo(nav, bCheckDistance);
}

static UReachSpec* NewLiftPath(ALiftCenter* center, ANavigationPoint* start, ANavigationPoint* end, const FVector& size)
{
    constexpr INT LiftDistance = 500;
    UReachSpec* const spec = NewReachSpec<UReachSpec>(center, UAdvancedReachSpec::StaticClass());
    spec->CollisionRadius = static_cast<INT>(size.X);
    spec->CollisionHeight = static_cast<INT>(size.Y);
    spec->Start = start;
    spec->End.Nav = end;
    spec->Distance = LiftDistance;
    return spec;
}

// 823ad358: to every exit and back, a lift center has no other paths
void ALiftCenter::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    bPathsChanged = bPathsChanged || !bOnlyChanged;
    FindBase();
    MyLift = Cast<AInterpActor>(Base);
    if (MyLift && MyLift->GetOutermost() != GetOutermost())
        MyLift = nullptr;
    if (MyLift)
        MyLift->MyMarker = this;
    else
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("LiftCenter not based on an InterpActor"), MCACTION_NONE, TEXT("NeedInterpActorBase"));

    const FVector size = scout->GetSize(FName(TEXT("Max"), FNAME_Find));
    INT numExits = 0;
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        ALiftExit* const exit = Cast<ALiftExit>(nav);
        if (!exit || exit->bDeleteMe || exit->MyLiftCenter != this || (bOnlyChanged && !bPathsChanged && !exit->bPathsChanged)
            || exit->GetOutermost() != GetOutermost())
            continue;
        numExits++;
        PathList.AddItem(NewLiftPath(this, this, exit, size));
        if (!exit->bExitOnly)
            exit->PathList.AddItem(NewLiftPath(this, exit, this, size));
    }
    if (numExits == 0)
        GWarn->MapCheck_Add(MCTYPE_ERROR, this, TEXT("No LiftExits associated with this LiftCenter"), MCACTION_NONE, TEXT("NoLiftExit"));
}

// 823a4bd8: the points of one ladder are connected through it
void ALadder::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    UReachSpec* spec = NewReachSpec<UReachSpec>(this, ULadderReachSpec::StaticClass());
    bPathsChanged = bPathsChanged || !bOnlyChanged;
    if (MyLadder) {
        for (FActorIterator it; it; ++it) {
            ALadder* const other = Cast<ALadder>(*it);
            if (!other || other == this || other->MyLadder != MyLadder || (!bPathsChanged && !other->bPathsChanged) || other->GetOutermost() != GetOutermost())
                continue;
            const FVector size = scout->GetSize(FName(TEXT("Common"), FNAME_Find));
            spec->CollisionRadius = static_cast<INT>(size.X);
            spec->CollisionHeight = static_cast<INT>(size.Y);
            spec->Start = this;
            spec->End.Nav = other;
            spec->Distance = DistanceBetween(this, other);
            PathList.AddUniqueItem(spec);
            spec = NewReachSpec<UReachSpec>(this, scout->GetDefaultReachSpecClass());
        }
    }
    Super::AddReachSpecs(scout, bOnlyChanged);

    // nobody jumps down where he can climb
    for (INT i = 0; i < PathList.Num(); i++) {
        UReachSpec* const path = PathList(i);
        if (path && (path->reachFlags & R_JUMP) && path->End.Nav->Location.Z < path->Start->Location.Z - path->Start->CylinderComponent->CollisionHeight)
            path->bPruned = 1;
    }
}

// 823aef10
UBOOL AVolumePathNode::CanConnectTo(ANavigationPoint* nav, UBOOL) { return Super::CanConnectTo(nav, 0); }

// 823a4f50: a path to the first teleporter whose tag is in the url
void ATeleporter::AddReachSpecs(AScout* scout, UBOOL bOnlyChanged)
{
    bPathsChanged = bPathsChanged || !bOnlyChanged;
    for (FActorIterator it; it; ++it) {
        if (!it->IsA(ATeleporter::StaticClass()))
            continue;
        ATeleporter* const other = static_cast<ATeleporter*>(*it);
        if (other == this || other->Tag == NAME_None || !(URL == other->Tag.ToString()) || (!bPathsChanged && !other->bPathsChanged))
            continue;
        UReachSpec* const spec = NewReachSpec<UReachSpec>(this, UTeleportReachSpec::StaticClass());
        const FVector size = scout->GetMaxSize();
        spec->CollisionRadius = static_cast<INT>(size.X);
        spec->CollisionHeight = static_cast<INT>(size.Y);
        spec->Start = this;
        spec->End.Nav = other;
        spec->Distance = 100;
        PathList.AddItem(spec);
        break;
    }
    Super::AddReachSpecs(scout, bOnlyChanged);
}

// 823a6528
UBOOL ACoverSlotMarker::CanConnectTo(ANavigationPoint* nav, UBOOL bCheckDistance)
{
    const ACoverSlotMarker* const marker = Cast<ACoverSlotMarker>(nav);
    return !(marker && OwningSlot.Link == marker->OwningSlot.Link) && Super::CanConnectTo(nav, bCheckDistance);
}

// 823a5ec8: a step back from the slot, further when the slot stands diagonal to the axes of the scout's box
FVector ACoverSlotMarker::FindPlaceBehindSlot(AScout* scout)
{
    const FVector size = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    FLOAT radius, height;
    GetBoundingCylinder(radius, height);
    ACoverLink* const link = OwningSlot.Link;
    const INT slot = OwningSlot.SlotIdx;
    const FVector location = slot < 0 ? link->Location : link->GetSlotLocation(slot);
    const FVector forward = RotatorVector(slot < 0 ? link->Rotation : link->GetSlotRotation(slot));
    const FLOAT degrees = acosf(fabsf(forward.X)) * 57.29577951f;
    const FLOAT diagonal = degrees > 45.f ? 1.f - (degrees - 45.f) * 0.02222222f : degrees * 0.02222222f;
    FVector place = location - forward * (size.X * (diagonal - 0.05f >= 0.f ? diagonal : 0.05f));
    place.Z += size.Y * 1.1f - height;
    return place;
}

// 823a6178: a marker that its slot does not know any more goes away
void ACoverSlotMarker::AddReachSpecs(AScout* scout, UBOOL)
{
    ACoverLink* const link = OwningSlot.Link;
    const INT slot = OwningSlot.SlotIdx;
    if (link && slot >= 0 && slot < link->Slots.Num() && link->Slots(slot).SlotMarker == this) {
        GWorld->FarMoveActor(this, FindPlaceBehindSlot(scout));
        link->FindBase();
        Super::AddReachSpecs(scout, 0);
    } else {
        GWorld->DestroyActor(this);
    }
}

// 823a5700: puts the point on the floor below it, only in the editor
void ANavigationPoint::FindBase()
{
    if (GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay)
        return;
    SetZone(1, 1);
    if (!ShouldBeBased())
        return;
    AScout* const scout = GetScout();
    FVector extent = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    extent = MakeVector(extent.X, extent.X, 1.f);
    if (CylinderComponent->CollisionRadius < extent.X)
        extent.X = extent.Y = CylinderComponent->CollisionRadius;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, scout, MakeVector(Location.X, Location.Y, Location.Z - CylinderComponent->CollisionHeight * 4.f), Location, TRACE_AllBlocking, extent);
    AActor* floor = hit.Actor;
    if (floor) {
        if (hit.Normal.Z > scout->WalkableFloorZ)
            GWorld->FarMoveActor(this, MakeVector(hit.Location.X, hit.Location.Y, hit.Location.Z + (CylinderComponent->CollisionHeight - 2.f)), 0, 1);
        else
            floor = nullptr;
    }
    SetBase(floor, hit.Normal);
    if (GoodSprite)
        GoodSprite->HiddenEditor = 0;
    if (BadSprite)
        BadSprite->HiddenEditor = 1;
}

// the lifts are only solid while the paths are built
static void SetPathTempCollision(UBOOL bCollide)
{
    for (FActorIterator it; it; ++it)
        if (AInterpActor* const mover = Cast<AInterpActor>(*it))
            if (!mover->bDeleteMe && mover->bPathTemp)
                mover->SetCollision(bCollide, mover->bBlockActors, mover->bIgnoreEncroachers);
}

// 823acc60: puts the point on the lift below it, only in the editor
void ALiftCenter::FindBase()
{
    if (HasBegunPlay())
        return;
    SetZone(1, 1);
    SetPathTempCollision(1);

    AScout* const scout = GetScout();
    FVector extent = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    extent = MakeVector(extent.X, extent.X, 1.f);
    if (CylinderComponent->CollisionRadius < extent.X)
        extent.X = extent.Y = CylinderComponent->CollisionRadius;
    // the trace with the size of a pawn overwrites the one of the line
    const FVector end = MakeVector(Location.X, Location.Y, Location.Z - CylinderComponent->CollisionHeight * 2.f);
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, scout, end, Location, TRACE_AllBlocking);
    GWorld->SingleLineCheck(hit, scout, end, Location, TRACE_AllBlocking, extent);
    AActor* floor = hit.Actor;
    if (floor) {
        if (hit.Normal.Z > scout->WalkableFloorZ)
            GWorld->FarMoveActor(this, MakeVector(hit.Location.X, hit.Location.Y, hit.Location.Z + (CylinderComponent->CollisionHeight - 1.f)), 0, 1);
        else
            floor = nullptr;
    }
    SetBase(floor, hit.Normal);
    SetPathTempCollision(0);
}

// halves the step until the largest box that fits is found, along one axis up to a limit
static void FitExtent(const FVector& location, FVector& extent, FVector& step, FLOAT FVector::*axis, FLOAT limit)
{
    FCheckResult hit;
    while (step.*axis > 2.f) {
        if (GWorld->EncroachingWorldGeometry(hit, location, extent))
            extent = extent - step;
        else if (extent.*axis < limit)
            extent = extent + step;
        else
            step.*axis = 0.f;
        step = step * 0.5f;
    }
}

// 823adf78: grows or shrinks the cylinder to the free room around the point
void AVolumePathNode::InitForPathFinding()
{
    FLOAT& radius = CylinderComponent->CollisionRadius;
    FLOAT& height = CylinderComponent->CollisionHeight;
    const auto clip = [this](FLOAT& size, FLOAT x, FLOAT y, FLOAT z) {
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, Location + MakeVector(x * size, y * size, z * size), Location, TRACE_World);
        if (hit.Actor)
            size *= hit.Time;
    };
    clip(height, 0.f, 0.f, -1.f);
    clip(height, 0.f, 0.f, 1.f);
    const FLOAT clearHeight = height;
    clip(radius, -1.f, 0.f, 0.f);
    clip(radius, 1.f, 0.f, 0.f);
    clip(radius, 0.f, -1.f, 0.f);
    clip(radius, 0.f, 1.f, 0.f);

    // a cube first
    FVector extent = MakeVector(radius, radius, radius);
    FVector step = extent * 0.5f;
    FitExtent(Location, extent, step, &FVector::X, radius);
    const FLOAT cube = extent.X - step.X - 2.f;
    if (cube < 2.f) {
        radius = 2.f;
        height = 2.f;
        return;
    }
    radius = cube;
    height = cube;

    // then the height, when there is room over the cube
    FCheckResult hit;
    if (!GWorld->EncroachingWorldGeometry(hit, Location, MakeVector(radius, radius, height + 4.f))) {
        extent = MakeVector(radius, radius, clearHeight);
        step = MakeVector(0.f, 0.f, clearHeight * 0.5f);
        FitExtent(Location, extent, step, &FVector::Z, clearHeight);
        height = extent.Z;
    }

    // and the width at that height
    extent = MakeVector(radius * 4.f, radius * 4.f, height);
    step = MakeVector(radius * 2.f, radius * 2.f, 0.f);
    FitExtent(Location, extent, step, &FVector::X, radius * 6.f);
    radius = extent.X;
}

// 823a5238
UBOOL ATeleporter::CanTeleport(AActor* actor) { return actor && actor->bCanTeleport && (bCanTeleportVehicles || !Cast<AVehicle>(actor)); }

// 822a07b8, one body for the three classes
void ANavigationPoint::execCanTeleport(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, actor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanTeleport(actor);
}

void ATeleporter::execCanTeleport(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, actor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanTeleport(actor);
}

void APortalMarker::execCanTeleport(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, actor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanTeleport(actor);
}

// 823ab000: with a slot left to take
UBOOL ACoverLink::IsEnabled()
{
    if (!bDisabled)
        for (INT i = 0; i < Slots.Num(); i++)
            if (Slots(i).bEnabled)
                return 1;
    return 0;
}

// 823ab058
UBOOL ACoverLink::IsLeftEdgeSlot(INT slotIdx, UBOOL bIgnoreLeans)
{
    if (bLooped || bCircular)
        return 0;
    return slotIdx == 0 || !Slots(slotIdx - 1).bEnabled || (!bIgnoreLeans && Slots(slotIdx).CoverType < Slots(slotIdx - 1).CoverType);
}

// 823ab0c8
UBOOL ACoverLink::IsRightEdgeSlot(INT slotIdx, UBOOL bIgnoreLeans)
{
    if (bLooped || bCircular)
        return 0;
    return slotIdx == Slots.Num() - 1 || !Slots(slotIdx + 1).bEnabled || (!bIgnoreLeans && Slots(slotIdx).CoverType < Slots(slotIdx + 1).CoverType);
}

// an actor that goes away leaves the octree
FNavigationOctreeObject::~FNavigationOctreeObject()
{
    if (OctreeNode && GWorld && GWorld->NavigationOctree)
        RemoveFromNode(this);
}
