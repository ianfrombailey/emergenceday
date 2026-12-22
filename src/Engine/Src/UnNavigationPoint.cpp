// navigation points: when a pawn is there, where it goes to, and the lists they are in.
#include "UnNavigationOctree.h"

// 823a3658
void ANavigationPoint::GetBoundingCylinder(FLOAT& collisionRadius, FLOAT& collisionHeight)
{
    if (!CylinderComponent) {
        AActor::GetBoundingCylinder(collisionRadius, collisionHeight);
        return;
    }
    collisionRadius = CylinderComponent->CollisionRadius;
    collisionHeight = CylinderComponent->CollisionHeight;
}

// 823ad800: the place of the point, moved to the lane of the controller or around the inside of a corner
FVector ANavigationPoint::GetDestination(AController* c)
{
    FVector result = Location;
    if ((bCollideActors && bMustTouchToReach) || !c || !c->CurrentPath || !c->Pawn)
        return result;
    const UReachSpec* path = c->CurrentPath;
    if (path->reachFlags & R_JUMP)
        return result;
    if (c->bUsingPathLanes)
        return result - Cross(c->CurrentPathDir, MakeVector(0.f, 0.f, 1.f)) * c->LaneOffset;
    const UReachSpec* next = c->NextRoutePath;
    if (bSpecialMove || !next || !next->Start || !next->End.Nav || c->Pawn->Physics == PHYS_RigidBody || !path->bCanCutCorners || !next->bCanCutCorners)
        return result;
    const FLOAT room = static_cast<FLOAT>(path->CollisionRadius) - c->Pawn->CylinderComponent->CollisionRadius;
    if (!(room > 0.f))
        return result;
    return result + SafeNormal2D(next->End.Nav->Location - next->Start->Location) * room;
}

// 823ada68
UBOOL ANavigationPoint::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    if (TouchReachSucceeded(p, testPosition))
        return 1;

    if (bCollideActors && p->bCollideActors
        && !(p->Physics == PHYS_RigidBody && bBlockActors && p->bBlockActors
            && !(CollisionComponent && CollisionComponent->CollideActors && !CollisionComponent->BlockActors))) {
        if (!bBlockActors || bMustTouchToReach) {
            if (bMustTouchToReach)
                return 0;
        } else if (p->bBlockActors && CollisionComponent) {
            // stands against it
            FCheckResult hit;
            const FVector end = testPosition + SafeNormal(Location - testPosition) * 30.f;
            if (!CollisionComponent->LineCheck(hit, end, testPosition, p->GetCylinderExtent(), 0))
                return 1;
        }
    }

    if (const AVehicle* vehicle = p->GetVehicleBase()) {
        const UCylinderComponent* cylinder = vehicle->CylinderComponent;
        if (std::fabs(vehicle->Location.Z - dest.Z) < cylinder->CollisionHeight
            && Square(vehicle->Location.Y - dest.Y) + Square(vehicle->Location.X - dest.X) < Square(cylinder->CollisionRadius) * 1.21f)
            return 1;
    }
    if (p->Controller && p->Controller->OverrideReachTest(this, testPosition))
        return 1;

    const APawn* defaultPawn = static_cast<const APawn*>(p->Class->GetDefaultObject());
    if (!CylinderComponent)
        return 1;
    const FLOAT up = CylinderComponent->CollisionHeight - defaultPawn->CylinderComponent->CollisionHeight + p->MaxStepHeight + 2.f;
    const FLOAT down = p->MaxStepHeight + 2.f - CylinderComponent->CollisionHeight;
    return p->ReachThresholdTest(testPosition, dest, this, up * -1.f >= 0.f ? 0.f : up, down * -1.f >= 0.f ? 0.f : down, 0.f);
}

// 823ad790: level with it along the ladder
UBOOL ALadder::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    return p && p->OnLadder && std::fabs(Dot(p->OnLadder->ClimbDir, dest - testPosition)) < p->CylinderComponent->CollisionHeight;
}

// 823ade38: pawns that can take the item have to touch it, for the others being near is enough
UBOOL APickupFactory::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    if (!bMustTouchToReach)
        return ANavigationPoint::ReachedBy(p, testPosition, dest);
    bMustTouchToReach = p->bCanPickupInventory;
    const UBOOL bReached = ANavigationPoint::ReachedBy(p, testPosition, dest);
    bMustTouchToReach = 1;
    return bReached;
}

// 823af608
UBOOL APortalMarker::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    if (!p || (MyPortal && MyPortal->bCollideActors && !MyPortal->TouchReachSucceeded(p, testPosition)))
        return 0;
    return ANavigationPoint::ReachedBy(p, testPosition, dest);
}

// 82440d78
void ULevel::RemoveFromNavList(ANavigationPoint* nav)
{
    if (!nav)
        return;
    AWorldInfo* const worldInfo = GWorld->GetWorldInfo();

    // unlinks an item and gives the one before it
    const auto unlink = [](auto*& list, auto* item, auto next) {
        decltype(item) before = nullptr;
        if (list == item) {
            list = item->*next;
            return before;
        }
        for (before = list; before && before->*next != item;)
            before = before->*next;
        if (before)
            before->*next = item->*next;
        return before;
    };

    ANavigationPoint* const before = unlink(worldInfo->NavigationPointList, nav, &ANavigationPoint::nextNavigationPoint);
    if (nav == NavListStart)
        NavListStart = nav->nextNavigationPoint;
    if (nav == NavListEnd)
        NavListEnd = before && before->Outer == this ? before : nullptr;

    if (ACoverLink* const link = Cast<ACoverLink>(nav)) {
        ACoverLink* const beforeLink = unlink(worldInfo->CoverList, link, &ACoverLink::NextCoverLink);
        if (link == CoverListStart)
            CoverListStart = link->NextCoverLink;
        if (link == CoverListEnd)
            CoverListEnd = beforeLink && beforeLink->Outer == this ? beforeLink : nullptr;
    }
}

// 823b18a8
void RemoveFromNode(FNavigationOctreeObject* object)
{
    RemoveItem(static_cast<FNavigationOctreeNode*>(object->OctreeNode)->Objects, object);
    object->OctreeNode = nullptr;
}

// 823a3218
void ANavigationPoint::RemoveFromNavigationOctree()
{
    if (NavOctreeObject.OctreeNode)
        RemoveFromNode(&NavOctreeObject);
    for (INT i = 0; i < PathList.Num(); i++) {
        UReachSpec* const path = PathList(i);
        if (!path || !path->NavOctreeObject)
            continue;
        FNavigationOctreeObject* const object = static_cast<FNavigationOctreeObject*>(path->NavOctreeObject);
        if (object->OctreeNode)
            RemoveFromNode(object);
        path->bAddToNavigationOctree = 0;
    }
}

// 823a34f8
void ANavigationPoint::PostScriptDestroyed()
{
    static_cast<ULevel*>(Outer)->RemoveFromNavList(this);
    RemoveFromNavigationOctree();
}

// 823aef18: inside its cylinder, for pawns that can fly, or any in water
UBOOL AVolumePathNode::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    if (!p->bCanFly && !PhysicsVolume->bWaterVolume)
        return 0;
    return !(std::fabs(testPosition.Z - dest.Z) > CylinderComponent->CollisionHeight)
        && Square(testPosition.X - dest.X) + Square(testPosition.Y - dest.Y) < Square(CylinderComponent->CollisionRadius);
}
