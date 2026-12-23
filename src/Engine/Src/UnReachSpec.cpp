// the connections between navigation points: what they cost and what blocks them.
#include "EngineNames.h"
#include "UnMemStack.h"
#include "UnNavigation.h"

UBOOL ModelPointCheck(UModel* model, FCheckResult& hit, AActor* owner, const FMatrix* toWorld, FVector location, FVector extent); // 8256ea38

// 823a3e88
UReachSpec* ANavigationPoint::GetReachSpecTo(ANavigationPoint* nav)
{
    for (INT i = 0; i < PathList.Num(); i++)
        if (PathList(i) && PathList(i)->End.Nav == nav)
            return PathList(i);
    return nullptr;
}

// 823b3730
UBOOL UReachSpec::IsBlockedFor(APawn* p)
{
    const ANavigationPoint* const end = End.Nav;
    if (end->bBlocked || (end->bBlockedForVehicles && Cast<AVehicle>(p)))
        return 1;
    if (!BlockedBy)
        return 0;
    if (BlockedBy != p && BlockedBy->bBlocksNavigation) {
        // is it still in the way
        const FLOAT halfStep = p->MaxStepHeight * 0.5f, radius = static_cast<FLOAT>(CollisionRadius), height = static_cast<FLOAT>(CollisionHeight);
        const auto raised = [&](const ANavigationPoint* nav) {
            return MakeVector(nav->Location.X, nav->Location.Y, nav->Location.Z + height - nav->CylinderComponent->CollisionHeight + halfStep);
        };
        FCheckResult hit;
        if (!BlockedBy->ActorLineCheck(hit, raised(end), raised(Start), MakeVector(radius, radius, height - halfStep),
                TRACE_Pawns | TRACE_Others | TRACE_BlockingToSource))
            return 1;
    }
    BlockedBy = nullptr;
    return 0;
}

// what a place costs where somebody was in the last five seconds
static INT CostWhenTaken(ANavigationPoint* nav, INT cost)
{
    if (!(nav->LastAnchoredPawnTime > 0.f))
        return cost;
    const FLOAT elapsed = GWorld->GetTimeSeconds() - nav->LastAnchoredPawnTime;
    if (elapsed > 5.f) {
        nav->LastAnchoredPawnTime = 0.f;
        return cost;
    }
    return static_cast<INT>(static_cast<FLOAT>(cost) * 4.f - elapsed * 0.2f * 3.f);
}

// 823b3920
INT UReachSpec::CostFor(APawn* p)
{
    if (IsBlockedFor(p))
        return BlockedPathCost;
    ANavigationPoint* const end = End.Nav;
    if (end->bMayCausePain && end->PhysicsVolume && end->PhysicsVolume->WillHurt(p))
        return BlockedPathCost;

    INT cost = Distance + end->Cost;
    if (static_cast<FLOAT>(CollisionHeight) < p->FullHeight) // crouched it takes longer
        cost = static_cast<INT>(1.1f / p->CrouchedPct * static_cast<FLOAT>(Distance) + static_cast<FLOAT>(end->Cost));

    return end->AnchoredPawn ? cost * 10 : CostWhenTaken(end, cost);
}

// 823b3ad0: more for a path that leads away from the goal
INT UReachSpec::AdjustedCostFor(APawn* p, ANavigationPoint* anchor, ANavigationPoint* goal, INT cost)
{
    ANavigationPoint* const end = End.Nav;
    const FVector toGoal = SafeNormal2D(goal->Location - anchor->Location), along = SafeNormal2D(end->Location - Start->Location);
    const FLOAT away = 1.f - Dot(along, toGoal), weight = away < 0.1f ? 0.1f : away < 2.f ? away : 2.f;
    cost += static_cast<INT>(SizeSquared(end->Location - goal->Location) * weight + static_cast<FLOAT>(Distance * Distance) * weight);
    if (end->AnchoredPawn)
        return end->AnchoredPawn == p ? cost : cost * 10;
    return CostWhenTaken(end, cost);
}

// 823b3d90
INT UAdvancedReachSpec::CostFor(APawn* p)
{
    return p->Controller && p->Controller->bCanDoSpecial ? Super::CostFor(p) : BlockedPathCost;
}

// 823b3dc0
INT ULadderReachSpec::CostFor(APawn* p)
{
    return p->bCanClimbLadders ? Distance + End.Nav->Cost : BlockedPathCost;
}

// 823b3df0
INT UProscribedReachSpec::CostFor(APawn*)
{
    return BlockedPathCost;
}

// 823b5b88
INT ANavigationPoint::eventSpecialCost(APawn* Other, UReachSpec* Path)
{
    struct {
        APawn* Other;
        UReachSpec* Path;
        INT ReturnValue;
    } parms = {Other, Path, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_SpecialCost), &parms);
    return parms.ReturnValue;
}

// 823b3e00
INT UForcedReachSpec::CostFor(APawn* p)
{
    if (IsBlockedFor(p))
        return BlockedPathCost;
    ANavigationPoint* const end = End.Nav;
    return Distance + (end->bSpecialForced ? end->eventSpecialCost(p, this) : end->Cost);
}

static UBOOL IsTakenByOther(const ANavigationPoint* nav, const APawn* p) { return nav->AnchoredPawn && nav->AnchoredPawn != p; }

// 823b3e88
INT UMantleReachSpec::CostFor(APawn* p)
{
    ANavigationPoint* const end = End.Nav;
    if (IsTakenByOther(Start, p) || (end && IsTakenByOther(end, p)) || !p->bCanMantle || IsBlockedFor(p))
        return BlockedPathCost;
    return Distance + end->Cost;
}

// 823b3f38
INT USwatTurnReachSpec::CostFor(APawn* p)
{
    return p->bCanSwatTurn && !IsBlockedFor(p) ? Distance + End.Nav->Cost : BlockedPathCost;
}

// 823b3fb0
INT UCoverSlipReachSpec::CostFor(APawn* p)
{
    return IsBlockedFor(p) ? BlockedPathCost : Distance + End.Nav->eventSpecialCost(p, this);
}

// 823b4018
INT UWallTransReachSpec::CostFor(APawn* p)
{
    return p->bCanClimbCeilings && !IsBlockedFor(p) ? Distance : BlockedPathCost;
}

// 823b4080
INT UFloorToCeilingReachSpec::CostFor(APawn* p)
{
    return p->bCanClimbCeilings && !IsBlockedFor(p) && !IsTakenByOther(End.Nav, p) ? End.Nav->Cost + 100 : BlockedPathCost;
}

// 823b4108
INT UFloorToCeilingReachSpec::AdjustedCostFor(APawn*, ANavigationPoint*, ANavigationPoint*, INT cost)
{
    return cost;
}

// 823b4110
INT UCeilingReachSpec::CostFor(APawn* p)
{
    return p->bCanClimbCeilings && !IsBlockedFor(p) ? Distance + End.Nav->Cost : BlockedPathCost;
}

// 823b4188: the height does not count on a ceiling
INT UCeilingReachSpec::AdjustedCostFor(APawn*, ANavigationPoint* anchor, ANavigationPoint* goal, INT cost)
{
    const ANavigationPoint* const end = End.Nav;
    const FVector toGoal = SafeNormal2D(goal->Location - anchor->Location), along = SafeNormal2D(end->Location - anchor->Location);
    const FLOAT away = 1.f - Dot(along, toGoal), weight = away < 0.01f ? 0.01f : away < 2.f ? away : 2.f;
    const FLOAT x = end->Location.X - goal->Location.X, y = end->Location.Y - goal->Location.Y;
    return cost + static_cast<INT>(weight * (y * y + x * x));
}

// 823b4358
INT UTeleportReachSpec::CostFor(APawn* p)
{
    return Start && Start->CanTeleport(p) ? Super::CostFor(p) : BlockedPathCost;
}

// 8241d8c0
UBOOL APawn::ValidAnchor()
{
    if (!bForceKeepAnchor) {
        if (!Anchor || Anchor->bBlocked)
            return 0;
        const FLOAT radius = bCanCrouch ? CrouchRadius : CylinderComponent->CollisionRadius;
        const FLOAT height = bCanCrouch ? CrouchHeight : CylinderComponent->CollisionHeight;
        if (Anchor->MaxPathSize.Radius < radius || Anchor->MaxPathSize.Height < height
            || !ReachedDestination(Location, Anchor->GetDestination(Controller), Anchor))
            return 0;
    }
    LastAnchor = Anchor;
    LastValidAnchorTime = GWorld->GetTimeSeconds();
    return 1;
}

// 823c6730
UBOOL AVolume::Encompasses(FVector point)
{
    FCheckResult hit;
    const FVector noExtent = MakeVector(0.f, 0.f, 0.f);
    if (Brush)
        return !ModelPointCheck(Brush, hit, this, nullptr, point, noExtent);
    UBrushComponent* const component = Cast<UBrushComponent>(CollisionComponent);
    return component && !component->PointCheck(hit, point, noExtent);
}

// 823b5ac8
UBOOL AController::eventHandlePathObstruction(AActor* BlockedBy)
{
    struct {
        AActor* BlockedBy;
        UBOOL ReturnValue;
    } parms = {BlockedBy, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_HandlePathObstruction), &parms);
    return parms.ReturnValue;
}

// 823b43d0: true when something ahead stands in the way. unless the script knows what to do, the move ends and the path is blocked
UBOOL UReachSpec::PrepareForMove(AController* c)
{
    if (!c || !c->Pawn || !c->Pawn->CylinderComponent)
        return 0;
    APawn* const pawn = c->Pawn;
    const FVector direction = SafeNormal(End.Nav->Location - Start->Location);
    const FLOAT radius = static_cast<FLOAT>(CollisionRadius), height = static_cast<FLOAT>(CollisionHeight), halfStep = pawn->MaxStepHeight * 0.5f;
    const auto raised = [&](const ANavigationPoint* nav) {
        return MakeVector(nav->Location.X, nav->Location.Y, nav->Location.Z + (height - nav->CylinderComponent->CollisionHeight + halfStep));
    };
    UBOOL bBlocked = 0;
    FMemMark mark(GMem);
    for (FCheckResult* hit = GWorld->MultiLineCheck(GMem, raised(End.Nav), raised(Start), MakeVector(radius, radius, height - halfStep),
             TRACE_Pawns | TRACE_Others | TRACE_BlockingToSource, pawn);
         hit && !bBlocked; hit = hit->Next) {
        AActor* const other = hit->Actor;
        if (!other || !other->bBlocksNavigation || other == Start || other == End.Nav || !(Dot(SafeNormal(other->Location - Start->Location), direction) > 0.0001f))
            continue;
        if (!c->eventHandlePathObstruction(other)) {
            c->MoveTimer = -1.f;
            BlockedBy = other;
        }
        bBlocked = 1;
    }
    mark.Pop();
    return bBlocked;
}

// 8238b848: a line with an extent against a box
UBOOL LineExtentBoxIntersection(const FBox& box, const FVector& start, const FVector& end, const FVector& extent, FVector& hitLocation, FVector& hitNormal, FLOAT& hitTime)
{
    const FVector low = box.Min - extent, high = box.Max + extent, direction = end - start;
    const FLOAT lows[3] = {low.X, low.Y, low.Z}, highs[3] = {high.X, high.Y, high.Z};
    const FLOAT starts[3] = {start.X, start.Y, start.Z}, directions[3] = {direction.X, direction.Y, direction.Z};

    // when the line passes the near plane of each axis, and which way that plane looks
    FLOAT times[3] = {0.f, 0.f, 0.f}, faces[3] = {1.f, 1.f, 1.f};
    UBOOL bStartsInside = 1;
    for (INT axis = 0; axis < 3; axis++) {
        if (starts[axis] < lows[axis]) {
            if (directions[axis] <= 0.f)
                return 0;
            bStartsInside = 0;
            faces[axis] = -1.f;
            times[axis] = (lows[axis] - starts[axis]) / directions[axis];
        } else if (starts[axis] > highs[axis]) {
            if (directions[axis] >= 0.f)
                return 0;
            bStartsInside = 0;
            times[axis] = (highs[axis] - starts[axis]) / directions[axis];
        }
    }
    if (bStartsInside) {
        hitLocation = start;
        hitNormal = MakeVector(0.f, 0.f, 1.f);
        hitTime = 0.f;
        return 1;
    }

    // it can only enter through the plane it passes last
    if (times[1] > times[2]) {
        hitTime = times[1];
        hitNormal = MakeVector(0.f, faces[1], 0.f);
    } else {
        hitTime = times[2];
        hitNormal = MakeVector(0.f, 0.f, faces[2]);
    }
    if (times[0] > hitTime) {
        hitTime = times[0];
        hitNormal = MakeVector(faces[0], 0.f, 0.f);
    }
    if (!(hitTime >= 0.f && hitTime <= 1.f))
        return 0;
    constexpr FLOAT slack = 0.1f;
    hitLocation = start + direction * hitTime;
    return hitLocation.X > low.X - slack && hitLocation.X < high.X + slack && hitLocation.Y > low.Y - slack && hitLocation.Y < high.Y + slack
        && hitLocation.Z > low.Z - slack && hitLocation.Z < high.Z + slack;
}

// 823b53f0
UBOOL UReachSpec::NavigationOverlapCheck(const FBox& box)
{
    const ANavigationPoint* const end = End.Nav;
    if (!end)
        return 1;
    const FVector center = (box.Min + box.Max) * 0.5f, extent = (box.Max - box.Min) * 0.5f;
    const FLOAT radius = static_cast<FLOAT>(CollisionRadius), height = static_cast<FLOAT>(CollisionHeight);
    const FLOAT startHeight = Start->CylinderComponent->CollisionHeight, endHeight = end->CylinderComponent->CollisionHeight;
    if ((extent.X - extent.Y) * (extent.X - extent.Y) < 0.0001f) {
        // a round one, against the nearest place of the path
        const FVector direction = SafeNormal(end->Location - Start->Location);
        const FVector nearest = Start->Location + direction * Dot(center - Start->Location, direction);
        const FLOAT distance = static_cast<FLOAT>(Distance);
        const FLOAT pointHeight = (endHeight - startHeight) * (SizeSquared(nearest - Start->Location) / (distance * distance)) + startHeight;
        const FLOAT reach = radius + extent.X, x = center.X - nearest.X, y = center.Y - nearest.Y;
        return extent.Z + center.Z < nearest.Z - pointHeight || center.Z - extent.Z > static_cast<FLOAT>(CollisionHeight * 2) + nearest.Z - pointHeight
            || y * y + x * x > reach * reach;
    }
    const FVector from = MakeVector(Start->Location.X, Start->Location.Y, Start->Location.Z + (height - startHeight));
    const FVector to = MakeVector(end->Location.X, end->Location.Y, end->Location.Z + (height - endHeight));
    FVector hitLocation, hitNormal;
    FLOAT hitTime;
    return !LineExtentBoxIntersection(box, from, to, MakeVector(radius, radius, height), hitLocation, hitNormal, hitTime);
}
