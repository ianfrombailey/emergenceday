// navigation points: when a pawn is there, where it goes to, and the lists they are in.
#include "UnNavigationOctree.h"
#include "UnPathList.h"
#include "UnParticle.h"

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

// 82440cd0: puts a navigation point at the front of the lists of its level
void ULevel::AddToNavList(ANavigationPoint* nav)
{
    if (!nav)
        return;
    const UBOOL bFirst = !NavListStart;
    nav->nextNavigationPoint = NavListStart;
    NavListStart = nav;
    if (bFirst)
        NavListEnd = nav;
    if (ACoverLink* const link = Cast<ACoverLink>(nav)) {
        if (!CoverListStart)
            CoverListEnd = link;
        link->NextCoverLink = CoverListStart;
        CoverListStart = link;
    }
    if (bFirst && GIsGame)
        AddListsToWorld();
}

// 82376858: hangs the lists of the level in front of the ones of the world
void ULevel::AddListsToWorld()
{
    if (!NavListStart || !NavListEnd)
        return;
    if (GIsGame)
        for (ANavigationPoint* nav = NavListStart; nav; nav = nav->nextNavigationPoint)
            nav->AddToNavigationOctree();
    AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    NavListEnd->nextNavigationPoint = worldInfo->NavigationPointList;
    worldInfo->NavigationPointList = NavListStart;
    if (CoverListStart && CoverListEnd) {
        CoverListEnd->NextCoverLink = worldInfo->CoverList;
        worldInfo->CoverList = CoverListStart;
    }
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

// the child with this index: bit 2 is the upper half in x, bit 1 in y and bit 0 in z. 825695e8
static FOctreeNodeBounds GetChildBounds(const FOctreeNodeBounds& bounds, INT child)
{
    FOctreeNodeBounds result;
    const FLOAT extent = bounds.Extent * 0.5f;
    result.Extent = extent;
    result.Center.X = static_cast<FLOAT>((child >> 1 & 2) - 1) * extent + bounds.Center.X;
    result.Center.Y = static_cast<FLOAT>((child & 2) - 1) * extent + bounds.Center.Y;
    result.Center.Z = static_cast<FLOAT>((child << 1 & 2) - 1) * extent + bounds.Center.Z;
    return result;
}

// 823b1d58: the child that holds the whole box, -1 when it reaches into more than one
static INT FindChild(const FOctreeNodeBounds& bounds, const FBox& box)
{
    INT child = 0;
    if (box.Min.X > bounds.Center.X)
        child = 4;
    else if (box.Max.X > bounds.Center.X)
        return -1;
    if (box.Min.Y > bounds.Center.Y)
        child |= 2;
    else if (box.Max.Y > bounds.Center.Y)
        return -1;
    if (box.Min.Z > bounds.Center.Z)
        child |= 1;
    else if (box.Max.Z > bounds.Center.Z)
        return -1;
    return child;
}

// 823b1c10: every child the box reaches into, the last one first
static INT FindChildren(const FOctreeNodeBounds& bounds, const FBox& box, INT (&children)[8])
{
    const auto inHalf = [](FLOAT min, FLOAT max, FLOAT center, INT bUpper) { return bUpper ? max > center : !(min > center); };
    INT count = 0;
    for (INT child = 7; child >= 0; child--)
        if (inHalf(box.Min.X, box.Max.X, bounds.Center.X, child & 4) && inHalf(box.Min.Y, box.Max.Y, bounds.Center.Y, child & 2)
            && inHalf(box.Min.Z, box.Max.Z, bounds.Center.Z, child & 1))
            children[count++] = child;
    return count;
}

// 823b1150: a node gets children when an eleventh object comes, its objects then go to the children that hold them whole
void FNavigationOctreeNode::AddObject(FNavigationOctreeObject* object, const FOctreeNodeBounds& bounds)
{
    if (Children) {
        const INT child = FindChild(bounds, object->BoundingBox);
        if (child != -1) {
            Children[child].AddObject(object, GetChildBounds(bounds, child));
            return;
        }
    } else if (Objects.Num() >= 10) {
        Children = new FNavigationOctreeNode[8]();
        TArray<FNavigationOctreeObject*> pending = Objects;
        Objects.Empty();
        pending.AddItem(object);
        for (INT i = 0; i < pending.Num(); i++)
            AddObject(pending(i), bounds);
        return;
    }
    Objects.AddItem(object);
    object->OctreeNode = this;
}

// 823b13a8
void FNavigationOctreeNode::RadiusCheck(const FVector& point, FLOAT radiusSquared, const FBox& extent,
    TArray<FNavigationOctreeObject*>& objects, const FOctreeNodeBounds& bounds)
{
    // how far a coordinate is outside of the box
    const auto outside = [](FLOAT p, FLOAT min, FLOAT max) { return p > max ? p - max : min > p ? p - min : 0.f; };
    for (INT i = 0; i < Objects.Num(); i++) {
        const FBox& box = Objects(i)->BoundingBox;
        const FVector offset = MakeVector(outside(point.X, box.Min.X, box.Max.X), outside(point.Y, box.Min.Y, box.Max.Y),
            outside(point.Z, box.Min.Z, box.Max.Z));
        if (radiusSquared >= SizeSquared(offset))
            objects.AddItem(Objects(i));
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, extent, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].RadiusCheck(point, radiusSquared, extent, objects, GetChildBounds(bounds, children[i]));
}

// 823b1638
void FNavigationOctreeNode::OverlapCheck(const FBox& box, TArray<FNavigationOctreeObject*>& objects, const FOctreeNodeBounds& bounds)
{
    for (INT i = 0; i < Objects.Num(); i++) {
        FNavigationOctreeObject* const object = Objects(i);
        const FBox& other = object->BoundingBox;
        if (box.Max.X < other.Min.X || other.Max.X < box.Min.X || box.Max.Y < other.Min.Y || other.Max.Y < box.Min.Y || box.Max.Z < other.Min.Z
            || other.Max.Z < box.Min.Z)
            continue;
        UReachSpec* const path = (object->OwnerType & NAVOCTREE_ReachSpec) ? static_cast<UReachSpec*>(object->Owner) : nullptr;
        if (!path || !path->NavigationOverlapCheck(box))
            objects.AddItem(object);
    }
    if (!Children)
        return;
    INT children[8];
    const INT count = FindChildren(bounds, box, children);
    for (INT i = 0; i < count; i++)
        Children[children[i]].OverlapCheck(box, objects, GetChildBounds(bounds, children[i]));
}

// 82372ef0
void FNavigationOctree::OverlapCheck(const FVector& point, const FVector& extent, TArray<FNavigationOctreeObject*>& objects)
{
    FBox box;
    box.Min = point - extent;
    box.Max = point + extent;
    box.IsValid = 1;
    RootNode->OverlapCheck(box, objects, NavigationRootBounds);
}

// 823b1838: objects that reach out of the world are left out
void FNavigationOctree::AddObject(FNavigationOctreeObject* object)
{
    const FBox& box = object->BoundingBox;
    if (box.Max.X < -HalfWorldSize || box.Min.X > HalfWorldSize || box.Max.Y < -HalfWorldSize || box.Min.Y > HalfWorldSize
        || box.Max.Z < -HalfWorldSize || box.Min.Z > HalfWorldSize)
        return;
    RootNode->AddObject(object, NavigationRootBounds);
}

// 821c2910
void FNavigationOctree::RadiusCheck(const FVector& point, FLOAT radius, TArray<FNavigationOctreeObject*>& objects)
{
    const FVector size = MakeVector(radius, radius, radius);
    FBox extent;
    extent.Min = point - size;
    extent.Max = point + size;
    extent.IsValid = 1;
    RootNode->RadiusCheck(point, radius * radius, extent, objects, NavigationRootBounds);
}

// 823b02b0
void SetOctreeOwner(FNavigationOctreeObject& object, UObject* owner)
{
    object.Owner = owner;
    if (Cast<ANavigationPoint>(owner))
        object.OwnerType |= NAVOCTREE_NavigationPoint;
    else if (Cast<UReachSpec>(owner))
        object.OwnerType |= NAVOCTREE_ReachSpec;
}

// 823b1070: an object that is in the tree moves to its new place there
void SetOctreeBox(FNavigationOctreeObject& object, const FBox& box)
{
    const UBOOL bInTree = object.OctreeNode != nullptr;
    if (bInTree)
        RemoveFromNode(&object);
    object.BoundingBox = box;
    object.BoxCenter = (box.Min + box.Max) * 0.5f;
    if (bInTree)
        GWorld->NavigationOctree->AddObject(&object);
}

// 823b4ee8: only a path that is longer than its two ends are wide goes in, and only one of the two directions
void UReachSpec::AddToNavigationOctree()
{
    ANavigationPoint* const end = End.Nav;
    if (!bAddToNavigationOctree || !Start || !end || !Start->CylinderComponent || !end->CylinderComponent || Start->Location == end->Location)
        return;
    FNavigationOctreeObject* object = static_cast<FNavigationOctreeObject*>(NavOctreeObject);
    if (object && object->OctreeNode)
        return;
    const FVector delta = end->Location - Start->Location;
    if (!(std::sqrt(SizeSquared(delta)) > end->NavOctreeSize.Radius + Start->NavOctreeSize.Radius)) {
        bAddToNavigationOctree = 0;
        return;
    }
    if (const UReachSpec* const back = end->GetReachSpecTo(Start)) {
        const auto* const backObject = static_cast<const FNavigationOctreeObject*>(back->NavOctreeObject);
        if (backObject && backObject->OctreeNode)
            return;
    }
    if (!object) {
        object = new FNavigationOctreeObject();
        NavOctreeObject = object;
        SetOctreeOwner(*object, this);
    }

    // the box around the swept rectangle, it stands on the floor of the two cylinders
    const FVector direction = delta * static_cast<FLOAT>(1.0 / std::sqrt(static_cast<DOUBLE>(SizeSquared(delta))));
    const FVector side = Cross(direction, MakeVector(0.f, 0.f, 1.f)) * static_cast<FLOAT>(CollisionRadius);
    const FVector top = MakeVector(0.f, 0.f, static_cast<FLOAT>(CollisionHeight) * 2.f);
    FBox box = {};
    for (const ANavigationPoint* const nav : {Start, end}) {
        const FVector floor = nav->Location - MakeVector(0.f, 0.f, nav->CylinderComponent->CollisionHeight);
        for (const FVector& corner : {floor + side + top, floor + side, floor - side + top, floor - side})
            AddPoint(box, corner);
    }
    SetOctreeBox(*object, box);
    if (!object->OctreeNode)
        GWorld->NavigationOctree->AddObject(object);
}

// 823a30f8
void ANavigationPoint::AddToNavigationOctree()
{
    if (CylinderComponent) {
        SetOctreeOwner(NavOctreeObject, this);
        const FLOAT radius = NavOctreeSize.Radius, height = NavOctreeSize.Height;
        // the box stands on the floor of the cylinder
        const FVector center = MakeVector(Location.X, Location.Y, Location.Z + height - CylinderComponent->CollisionHeight);
        const FVector extent = MakeVector(radius, radius, height);
        FBox box = {};
        box.Min = center - extent;
        box.Max = center + extent;
        box.IsValid = 1;
        SetOctreeBox(NavOctreeObject, box);
        GWorld->NavigationOctree->AddObject(&NavOctreeObject);
    }
    for (INT i = 0; i < PathList.Num(); i++)
        if (PathList(i))
            PathList(i)->AddToNavigationOctree();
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

// 82396ae0: gives the pickup to the nearest navigation point a player can reach it from, so that the AI finds it
void ADroppedPickup::AddToNavigation()
{
    if (!Inventory)
        return;
    if (PickupCache) {
        if (PickupCache->InventoryCache == this)
            PickupCache->InventoryCache = nullptr;
        PickupCache = nullptr;
    }

    // any player's pawn stands for all of them
    APawn* pawn = nullptr;
    for (AController* c = GWorld->GetWorldInfo()->ControllerList; c && !pawn; c = c->NextController)
        if (c->bIsPlayer)
            pawn = c->Pawn;
    if (!pawn)
        return;

    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->RadiusCheck(Location, 1200.f, objects);
    FSortedPathList points;
    for (INT i = 0; i < objects.Num(); i++) {
        ANavigationPoint* const nav = (objects(i)->OwnerType & NAVOCTREE_NavigationPoint) ? static_cast<ANavigationPoint*>(objects(i)->Owner) : nullptr;
        if (!nav || !(Location.Z - nav->Location.Z < pawn->MaxStepHeight + pawn->MaxJumpHeight))
            continue;
        // a better pickup keeps its place
        const ADroppedPickup* const other = nav->InventoryCache;
        if (!other || other->bDeleteMe || !other->Inventory || other->Inventory->MaxDesireability <= Inventory->MaxDesireability)
            points.AddPath(nav, static_cast<INT>(SizeSquared(Location - nav->Location)));
    }
    if (points.NumPoints < 1)
        return;

    const FVector pickupLocation = Location;
    const FVector pawnLocation = pawn->Location;
    const auto isClear = [pawn](const FVector& end, const FVector& start) {
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, pawn, end, start, TRACE_StaticSight);
        return hit.Actor == nullptr;
    };
    ANavigationPoint* found = nullptr;
    for (INT i = 0; i < points.NumPoints && !found; i++) {
        ANavigationPoint* const nav = points.Path[i];
        UBOOL bSeen = isClear(pickupLocation, nav->Location);
        if (!bSeen) {
            FLOAT radius = 0.f, height = 0.f;
            GetBoundingCylinder(radius, height);
            bSeen = isClear(pickupLocation + MakeVector(0.f, 0.f, height), nav->Location + MakeVector(0.f, 0.f, nav->CylinderComponent->CollisionHeight));
        }
        if (!bSeen)
            continue;
        const FVector standing = MakeVector(nav->Location.X, nav->Location.Y,
            pawn->CylinderComponent->CollisionHeight + nav->Location.Z - nav->CylinderComponent->CollisionHeight);
        if (GWorld->FarMoveActor(pawn, standing, 1, 1) && pawn->actorReachable(this, 1))
            found = nav;
    }
    if (pawn->Location != pawnLocation)
        GWorld->FarMoveActor(pawn, pawnLocation, 1, 1);

    PickupCache = found;
    if (found) {
        found->InventoryCache = this;
        found->InventoryDist = Size(Location - found->Location);
    }
}

// 82420a18: a point in the middle of a path, with a way to both of its ends
void ADynamicAnchor::InitDynamicAnchor(AController* user, ANavigationPoint* start, ANavigationPoint* end, UReachSpec* path)
{
    CurrentUser = user;
    const UCylinderComponent* const cylinder = user->Pawn->CylinderComponent;
    const INT radius = static_cast<INT>(cylinder->CollisionRadius), height = static_cast<INT>(cylinder->CollisionHeight);
    for (ANavigationPoint* nav : {start, end}) {
        UReachSpec* const spec = static_cast<UReachSpec*>(UObject::StaticConstructObject(path->Class, Outer));
        spec->reachFlags = path->reachFlags;
        spec->MaxLandingVelocity = path->MaxLandingVelocity;
        spec->PathColorIndex = path->PathColorIndex;
        spec->bCanCutCorners = path->bCanCutCorners;
        spec->Start = this;
        spec->End.Nav = nav;
        spec->End.Guid = nav->NavGuid;
        spec->Distance = static_cast<INT>(Size(nav->Location - Location));
        spec->bAddToNavigationOctree = 0;
        spec->bCanCutCorners = 0;
        spec->CollisionRadius = radius;
        spec->CollisionHeight = height;
        PathList.AddItem(spec);
    }

    MaxPathSize.Height = cylinder->CollisionHeight;
    MaxPathSize.Radius = cylinder->CollisionRadius;
    const auto larger = [](FLOAT a, FLOAT b) { return a - b >= 0.f ? a : b; };
    SetCollisionSize(larger(start->CylinderComponent->CollisionRadius, end->CylinderComponent->CollisionRadius),
        larger(start->CylinderComponent->CollisionHeight, end->CylinderComponent->CollisionHeight));
    NavOctreeSize.Height = larger(CylinderComponent->CollisionHeight, MaxPathSize.Height);
    NavOctreeSize.Radius = larger(CylinderComponent->CollisionRadius, MaxPathSize.Radius);
    AddToNavigationOctree();

    ULevel* const level = static_cast<ULevel*>(Outer);
    level->AddToNavList(this);
    level->CrossLevelActors.AddItem(this);
    bHasCrossLevelPaths = 1;
}
