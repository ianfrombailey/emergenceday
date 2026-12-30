// navigation points: the paths they keep, which points reach each other, and the references into other levels.
#include "UnInit.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNavigationOctree.h"
#include "UnOutputDevice.h"
#include "UnPathList.h"
#include "UnScript.h"

#include <iterator>

void SetOctreeBox(FNavigationOctreeObject& object, const FBox& box);

// 823a3ef8
UBOOL AActor::HasAssociatedLevelGeometry(AActor* other) { return bWorldGeometry && other == this; }

static UBOOL HasGuid(const FNavReference& reference)
{
    const FGuid& guid = reference.Guid;
    return (guid.A | guid.B | guid.C | guid.D) != 0;
}

static void AddReference(TArray<FNavReference*>& references, FNavReference& reference, UBOOL bIsRemovingLevel)
{
    if ((reference.Nav != nullptr) == (bIsRemovingLevel != 0))
        references.AddItem(&reference);
}

// 823a32a8
void ANavigationPoint::GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel)
{
    if (!bHasCrossLevelPaths)
        return;
    for (INT i = 0; i < PathList.Num(); i++)
        if (HasGuid(PathList(i)->End))
            AddReference(actorRefs, PathList(i)->End, bIsRemovingLevel);
    for (INT i = 0; i < EditorForcedPaths.Num(); i++)
        AddReference(actorRefs, EditorForcedPaths(i), bIsRemovingLevel);
    for (INT i = 0; i < EditorProscribedPaths.Num(); i++)
        AddReference(actorRefs, EditorProscribedPaths(i), bIsRemovingLevel);
}

// 823a6858: a mantle target is added whether it is resolved or not
void ACoverLink::GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel)
{
    Super::GetActorReferences(actorRefs, bIsRemovingLevel);
    for (INT i = 0; i < Slots.Num(); i++) {
        FCoverSlot& slot = Slots(i);
        if (HasGuid(slot.MantleTarget))
            actorRefs.AddItem(&slot.MantleTarget);
        for (INT j = 0; j < slot.TurnTarget.Num(); j++)
            AddReference(actorRefs, slot.TurnTarget(j), bIsRemovingLevel);
        for (INT j = 0; j < slot.SlipTarget.Num(); j++)
            AddReference(actorRefs, slot.SlipTarget(j), bIsRemovingLevel);
        for (INT j = 0; j < slot.FireLinks.Num(); j++)
            if (HasGuid(slot.FireLinks(j).TargetLink))
                AddReference(actorRefs, slot.FireLinks(j).TargetLink, bIsRemovingLevel);
        for (INT j = 0; j < slot.ExposedFireLinks.Num(); j++)
            if (HasGuid(slot.ExposedFireLinks(j)))
                AddReference(actorRefs, slot.ExposedFireLinks(j), bIsRemovingLevel);
        for (INT j = 0; j < slot.OverlapClaims.Num(); j++)
            if (HasGuid(slot.OverlapClaims(j)))
                AddReference(actorRefs, slot.OverlapClaims(j), bIsRemovingLevel);
    }
}

// 823a3538: the box in the octree follows the cylinder
void ANavigationPoint::UpdateComponents(UBOOL bCollisionUpdate)
{
    const UBOOL bMoved = CylinderComponent && CylinderComponent->bDirty && (!bCollisionUpdate || CylinderComponent == CollisionComponent);
    Super::UpdateComponents(bCollisionUpdate);
    if (!bMoved)
        return;
    const FVector extent = {MaxPathSize.Radius, MaxPathSize.Radius, MaxPathSize.Height};
    FBox box;
    box.Min = Location - extent;
    box.Max = Location + extent;
    box.IsValid = 1;
    SetOctreeBox(NavOctreeObject, box);
}

// 823a5640
void ANavigationPoint::ClearPaths()
{
    nextNavigationPoint = nullptr;
    nextOrdered = nullptr;
    prevOrdered = nullptr;
    previousPath = nullptr;
    PathList.Empty();
}

// 823a5680
void ALadder::ClearPaths()
{
    Super::ClearPaths();
    if (MyLadder)
        MyLadder->LadderList = nullptr;
    LadderList = nullptr;
    MyLadder = nullptr;
}

// 823a5408
void ALadder::InitForPathFinding()
{
    MyLadder = nullptr;
    for (FActorIterator it; it; ++it) {
        ALadderVolume* const volume = Cast<ALadderVolume>(*it);
        if (volume && (volume->Encompasses(Location) || volume->Encompasses(Location - FVector{0.f, 0.f, CylinderComponent->CollisionHeight}))) {
            MyLadder = volume;
            break;
        }
    }
    if (!MyLadder) {
        GWarn->MapCheck_Add(MCTYPE_WARNING, this, TEXT("Ladder is not in a LadderVolume"), MCACTION_NONE, TEXT("NoLadderVolume"));
        return;
    }
    LadderList = MyLadder->LadderList;
    MyLadder->LadderList = this;
}

// 823a3748: walks the paths until dist is used up, bUseFlag: a point that was found to reach it before is enough
UBOOL ANavigationPoint::CanReach(ANavigationPoint* dest, FLOAT dist, UBOOL bUseFlag, UBOOL bAllowFlying)
{
    if (dist < 1.f)
        return 0;
    if ((bUseFlag && bCanReach) || this == dest) {
        bCanReach = 1;
        return 1;
    }
    const INT weight = static_cast<INT>(dist);
    if (visitedWeight >= weight)
        return 0;
    visitedWeight = weight;
    for (INT i = 0; i < PathList.Num(); i++) {
        UReachSpec* const path = PathList(i);
        if (path->IsProscribed() || (!bAllowFlying && (path->reachFlags & R_FLY)))
            continue;
        if (!path->End.Nav)
            path->End.Nav = GWorld->FindNavigationPointByGuid(path->End.Guid);
        if (path->Distance > 0 && path->End.Nav && path->End.Nav->CanReach(dest, dist - path->Distance, 0, bAllowFlying)) {
            bCanReach = 1;
            return 1;
        }
    }
    return 0;
}

// 823a3900
void ANavigationPoint::ReviewPath(APawn*)
{
    constexpr INT MaxWarnings = 8;
    constexpr FLOAT AnyDistance = 10000000.f;

    for (INT i = 0; i < PathList.Num(); i++)
        if (PathList(i)->Distance <= 0 && !PathList(i)->IsProscribed()) {
            const ANavigationPoint* const end = PathList(i)->End.Nav;
            GWarn->MapCheck_Add(MCTYPE_ERROR, this, *Printf(TEXT("negative or zero distance to %s!"), end ? *end->GetName() : TEXT("None")), MCACTION_NONE,
                TEXT("NegativeOrZeroDistance"));
        }
    if (!bMustBeReachable)
        return;

    ANavigationPoint* const first = GWorld->GetWorldInfo()->NavigationPointList;
    for (ANavigationPoint* nav = first; nav; nav = nav->nextNavigationPoint)
        nav->bCanReach = 0;
    INT numWarnings = 0;
    for (ANavigationPoint* nav = first; nav; nav = nav->nextNavigationPoint) {
        if (nav->bDestinationOnly)
            continue;
        for (ANavigationPoint* other = first; other; other = other->nextNavigationPoint)
            other->visitedWeight = 0;
        if (nav->CanReach(this, AnyDistance, 1, 1))
            continue;
        GWarn->MapCheck_Add(MCTYPE_ERROR, nav, *Printf(TEXT("Cannot reach %s from this node!"), *GetName()), MCACTION_NONE, TEXT("NotReachableFromAll"));
        if (++numWarnings > MaxWarnings)
            return;
    }
}

// 823a3d90: by one path, or by others that are not much longer than the straight line
UBOOL ANavigationPoint::IsConnectedTo(ANavigationPoint* dest)
{
    for (INT i = 0; i < PathList.Num(); i++)
        if (PathList(i)->End.Nav == dest)
            return 1;
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        nav->visitedWeight = 0;
        nav->bCanReach = 0;
    }
    return CanReach(dest, std::fma(sqrtf(SizeSquared(Location - dest->Location)), 1.2f, 200.f), 0, bFlyingPreferred || dest->bFlyingPreferred);
}

// 823a4958
UBOOL ANavigationPoint::GetAllNavInRadius(AActor*, FVector chkPoint, FLOAT radius, TArray<ANavigationPoint*>& navList, UBOOL bSkipBlocked, INT networkID, FCylinder minSize)
{
    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->RadiusCheck(chkPoint, radius, objects);
    for (INT i = 0; i < objects.Num(); i++) {
        ANavigationPoint* const nav = (objects(i)->OwnerType & NAVOCTREE_NavigationPoint) ? static_cast<ANavigationPoint*>(objects(i)->Owner) : nullptr;
        if (!nav || (networkID >= 0 && nav->NetworkID != networkID) || (bSkipBlocked && nav->bBlocked))
            continue;
        const FCylinder& size = nav->MaxPathSize;
        if (!(minSize.Height <= 0.f || minSize.Height <= size.Height) || !(minSize.Radius <= 0.f || minSize.Radius <= size.Radius))
            continue;
        const FLOAT distance = SizeSquared(nav->Location - chkPoint);
        INT place = 0;
        while (place < navList.Num() && !(distance <= SizeSquared(navList(place)->Location - chkPoint)))
            place++;
        navList.InsertItem(nav, place);
    }
    return navList.Num() > 0;
}

// 822a0868
void ANavigationPoint::execGetAllNavInRadius(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, chkActor);
    P_GET_STRUCT(FVector, ChkPoint);
    P_GET_FLOAT(Radius);
    P_GET_REF(TArray<ANavigationPoint*>, out_NavList, {});
    P_GET_UBOOL_OPTX(bSkipBlocked, 0);
    P_GET_INT_OPTX(inNetworkID, -1);
    P_GET_OPTX(FCylinder, MinSize, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetAllNavInRadius(chkActor, ChkPoint, Radius, *out_NavList, bSkipBlocked, inNetworkID, MinSize);
}

// 823a5c40: a scout that is too wide does not fit behind the cover
UBOOL ACoverSlotMarker::PlaceScout(AScout* scout)
{
    if (!(scout->CylinderComponent->CollisionRadius < 60.f))
        return 0;
    GWorld->FarMoveActor(scout, Location, 0, 1);
    return 1;
}

// 823adea8
UBOOL ANavigationPoint::IsUsableAnchorFor(APawn* pawn)
{
    if (bBlocked || (bFlyingPreferred && !pawn->bCanFly) || (bBlockedForVehicles && Cast<AVehicle>(pawn)))
        return 0;
    return pawn->CylinderComponent->CollisionRadius <= MaxPathSize.Radius && pawn->CylinderComponent->CollisionHeight <= MaxPathSize.Height;
}

// 823aefa0: paths between two volume nodes are kept
UBOOL AVolumePathNode::CanPrunePath(INT index) { return !PathList(index)->End.Nav->IsA(AVolumePathNode::StaticClass()); }

// 823b1940
void FNavigationOctreeNode::CollectStats(INT& numNodes, INT& numObjects) const
{
    numNodes++;
    numObjects += Objects.Num();
    if (Children)
        for (INT i = 0; i < 8; i++)
            Children[i].CollectStats(numNodes, numObjects);
}

// 823b19b0
UBOOL FNavigationOctree::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    if (!ParseCommand(&cmd, TEXT("NAVOCTREE")))
        return 0;
    if (ParseCommand(&cmd, TEXT("STATS"))) {
        INT numNodes = 0, numObjects = 0;
        RootNode->CollectStats(numNodes, numObjects);
        // an array and the children of every node, and a pointer to every object
        ar.Logf(TEXT("Number of objects: %i"), numObjects);
        ar.Logf(TEXT("Number of nodes: %i"), numNodes);
        ar.Logf(TEXT("Memory used by octree structures: %i bytes"), (numNodes * 4 + numObjects + 1) * 4);
        ar.Logf(TEXT("Memory used by objects in the octree: %i bytes"), numObjects * 52);
    } else if (ParseCommand(&cmd, TEXT("FIND"))) {
        TCHAR name[1024];
        if (Parse(cmd, TEXT("NAME="), name, static_cast<INT>(std::size(name))))
            UObject::StaticFindObject(UObject::StaticClass(), ANY_PACKAGE, name);
    }
    return 1;
}

// 823a5570: a search starts with the costs and links of the last one gone
void ANavigationPoint::ClearForPathFinding()
{
    visitedWeight = BlockedPathCost;
    nextOrdered = nullptr;
    prevOrdered = nullptr;
    previousPath = nullptr;
    bEndPoint = bTransientEndPoint;
    bTransientEndPoint = 0;
    bAlreadyVisited = 0;
    Cost = ExtraCost + TransientCost + FearCost + PathCost;
    TransientCost = 0;
    if (AnchoredPawn && !AnchoredPawn->IsPendingKill() && (!AnchoredPawn->Controller || AnchoredPawn->Health <= 0))
        AnchoredPawn = nullptr;
}

// 823af958
void ARoute::GetActorReferences(TArray<FNavReference*>& actorRefs, UBOOL bIsRemovingLevel)
{
    for (INT i = 0; i < NavList.Num(); i++)
        if (HasGuid(NavList(i)) && (NavList(i).Nav != nullptr) == (bIsRemovingLevel != 0))
            actorRefs.AddUniqueItem(&NavList(i));
}
