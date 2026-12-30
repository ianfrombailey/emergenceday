// the search over the paths of a level and the route a controller gets from it.
#include <cstdlib>
#include <vector>
#include "Decomp.h"
#include "UnMatrix.h"
#include "UnNavigation.h"
#include "UnNavigationOctree.h"

constexpr INT MaxRouteSteps = 200; // ends loops over lists that are broken
constexpr FLOAT MaxDetourWeight = 2400.f;

// takes nav out of the sorted list and returns the point to look for its new place from
static ANavigationPoint* Unlink(ANavigationPoint* nav, ANavigationPoint* lastAdded)
{
    if (!nav->prevOrdered)
        return lastAdded;
    nav->prevOrdered->nextOrdered = nav->nextOrdered;
    if (nav->nextOrdered)
        nav->nextOrdered->prevOrdered = nav->prevOrdered;
    if (lastAdded == nav || lastAdded->visitedWeight > nav->visitedWeight)
        lastAdded = nav->prevOrdered;
    nav->prevOrdered = nullptr;
    nav->nextOrdered = nullptr;
    return lastAdded;
}

// puts nav into the list by its weight, the search for the place starts at a point of the list
static void InsertSorted(ANavigationPoint* nav, ANavigationPoint* place)
{
    const INT weight = nav->visitedWeight;
    if (place->visitedWeight <= weight) {
        for (INT i = 0; i < MaxRouteSteps && place->nextOrdered && place->nextOrdered->visitedWeight < weight; i++)
            place = place->nextOrdered;
    } else {
        for (INT i = 0; i < MaxRouteSteps && place->prevOrdered && place->visitedWeight > weight; i++)
            place = place->prevOrdered;
    }
    if (place->nextOrdered == nav)
        return;
    if (place->nextOrdered)
        place->nextOrdered->prevOrdered = nav;
    nav->nextOrdered = place->nextOrdered;
    place->nextOrdered = nav;
    nav->prevOrdered = place;
}

// 8241f360: goes over the points by their distance until one is good enough. gives the best one, its weight goes to bestWeight
ANavigationPoint* APawn::breadthPathTo(NodeEvaluator nodeEval, ANavigationPoint* start, FLOAT& bestWeight, UBOOL bWeightDetours)
{
    INT radius = static_cast<INT>(CylinderComponent->CollisionRadius);
    INT height = static_cast<INT>(CylinderComponent->CollisionHeight);
    const INT maxFallSpeed = static_cast<INT>(AIMaxFallSpeedFactor * MaxFallSpeed);
    const INT moveFlags = calcMoveFlags();
    if (bCanCrouch) {
        radius = static_cast<INT>(CrouchRadius);
        height = static_cast<INT>(CrouchHeight);
    }

    ANavigationPoint* best = nullptr;
    ANavigationPoint* lastAdded = start;
    INT numVisited = 0;
    for (ANavigationPoint* current = start; current; current = current->nextOrdered) {
        current->bAlreadyVisited = 1;
        const FLOAT weight = nodeEval(current, this, bestWeight);
        if (weight > bestWeight) {
            bestWeight = weight;
            best = current;
        }
        if (!(bestWeight < 1.f))
            break;
        // after many points any that has a weight will do
        if (++numVisited > MaxRouteSteps) {
            if (bestWeight > 0.f)
                break;
            numVisited = 150;
        }

        for (INT i = 0; i < current->PathList.Num(); i++) {
            UReachSpec* const path = current->PathList(i);
            if (!path || !path->End.Nav || path->End.Nav->bAlreadyVisited || !Supports(path, radius, height, moveFlags, maxFallSpeed))
                continue;
            const INT cost = path->CostFor(this);
            if (cost >= BlockedPathCost)
                continue;
            ANavigationPoint* const end = path->End.Nav;
            const INT visitedWeight = current->visitedWeight + (cost > 0 ? cost : 1);
            if (end->visitedWeight <= visitedWeight)
                continue;
            end->previousPath = current;
            lastAdded = Unlink(end, lastAdded);
            end->visitedWeight = visitedWeight;
            InsertSorted(end, lastAdded);
            lastAdded = end;
        }
    }
    return CheckDetour(best, start, bWeightDetours);
}

// 8241f6c0: the controller may go to a point next to the anchor first, then the way back leads through the anchor
ANavigationPoint* APawn::CheckDetour(ANavigationPoint* bestDest, ANavigationPoint* start, UBOOL bWeightDetours)
{
    if (!bWeightDetours || !start || !bestDest || start == bestDest || !Anchor)
        return bestDest;

    ANavigationPoint* detour = nullptr;
    for (INT i = 0; i < Anchor->PathList.Num(); i++) {
        ANavigationPoint* const nav = Anchor->PathList(i)->End.Nav;
        if (!nav || !(static_cast<FLOAT>(nav->visitedWeight) < MaxDetourWeight))
            continue;
        UReachSpec* const back = nav->GetReachSpecTo(Anchor);
        if (!back || back->IsForced())
            continue;
        nav->LastDetourWeight = nav->eventDetourWeight(this, static_cast<FLOAT>(nav->visitedWeight));
        if (nav->LastDetourWeight > 0.f)
            detour = nav;
    }
    if (!detour)
        return bestDest;

    // a point of the route is no detour
    ANavigationPoint* first = bestDest;
    for (ANavigationPoint* nav = bestDest; nav; nav = nav->previousPath) {
        if (nav == detour)
            return bestDest;
        first = nav;
    }
    if (!Controller)
        return bestDest;
    Controller->RouteGoal = bestDest;
    Controller->RouteDist = static_cast<FLOAT>(bestDest->visitedWeight);
    if (!Controller->eventAllowDetourTo(detour))
        return bestDest;

    if (first != Anchor) {
        first->previousPath = Anchor;
        Anchor->previousPath = detour;
        detour->previousPath = nullptr;
        return bestDest;
    }
    for (ANavigationPoint* nav = bestDest; nav; nav = nav->previousPath)
        if (nav->previousPath == Anchor) {
            nav->previousPath = detour;
            detour->previousPath = Anchor;
            break;
        }
    return bestDest;
}

static FLOAT Distance(const AActor* a, const AActor* b) { return sqrtf(SizeSquared(a->Location - b->Location)); }

// whether the pawn can leave out the start of a route and go to the next point at once
static UBOOL IsCloseToNext(const APawn* pawn, const ANavigationPoint* start, const ANavigationPoint* next)
{
    FLOAT maxDistance = 900.f;
    if (next->IsA(AVolumePathNode::StaticClass()) && !(next->CylinderComponent->CollisionRadius <= maxDistance))
        maxDistance = next->CylinderComponent->CollisionRadius;
    const FLOAT distance = Distance(pawn, next);
    return distance < maxDistance && distance < Distance(start, next);
}

static UBOOL CanSkipTo(AController* controller, ANavigationPoint* next)
{
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, controller, next->Location, controller->Pawn->Location, TRACE_StaticSight);
    return !hit.Actor && controller->Pawn->actorReachable(next, 1, 1);
}

// the pawn has to fit into the path between the first two points
static void SetNextPathRadius(AController* controller)
{
    APawn* const pawn = controller->Pawn;
    if (!pawn || controller->RouteCache.Num() <= 1)
        return;
    ANavigationPoint* const first = controller->RouteCache(0);
    ANavigationPoint* const second = controller->RouteCache(1);
    const UReachSpec* const path = first && second ? first->GetReachSpecTo(second) : nullptr;
    pawn->NextPathRadius = path ? static_cast<FLOAT>(path->CollisionRadius) : 0.f;
}

// the last point of the route whose path the pawn stands on, or null
static ANavigationPoint* FindPointOfTouchedPath(const APawn* pawn, const ANavigationPoint* start)
{
    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->OverlapCheck(pawn->Location, pawn->GetCylinderExtent(), objects);
    for (INT i = 0; i < objects.Num(); i++) {
        const UReachSpec* const path = (objects(i)->OwnerType & NAVOCTREE_ReachSpec) ? static_cast<UReachSpec*>(objects(i)->Owner) : nullptr;
        if (!path)
            continue;
        for (ANavigationPoint* nav = start->nextOrdered; nav; nav = nav->nextOrdered)
            if (path->End.Nav == nav)
                return nav;
    }
    return nullptr;
}

// 82420638: the points of the search end at endPath and are linked backwards
void AController::SetRouteCache(ANavigationPoint* endPath, FLOAT startDist, FLOAT endDist)
{
    RouteGoal = endPath;
    if (!endPath)
        return;
    RouteDist = static_cast<FLOAT>(endPath->visitedWeight) + endDist;

    endPath->nextOrdered = nullptr;
    ANavigationPoint* path = endPath;
    for (INT i = 0; i < MaxRouteSteps && path->previousPath; i++) {
        path->previousPath->nextOrdered = path;
        path = path->previousPath;
    }

    if (ANavigationPoint* const next = path->nextOrdered) {
        if (!Pawn || !(startDist > 0.f))
            path = next;
        else if (ANavigationPoint* const touched = FindPointOfTouchedPath(Pawn, path))
            path = touched;
        else if (IsCloseToNext(Pawn, path, next) && CanSkipTo(this, next))
            path = next;
    }
    for (INT i = 0; i < MaxRouteSteps && path; i++, path = path->nextOrdered)
        RouteCache_AddItem(path);
    SetNextPathRadius(this);
}

// 823b97d0: tries it with the driver alone. a route that the vehicle can not start needs a driver who goes on foot
FLOAT AVehicle::SecondRouteAttempt(ANavigationPoint* anchor, ANavigationPoint* endAnchor, NodeEvaluator nodeEval, FLOAT bestWeight, AActor* goal,
    const FVector& goalLocation, FLOAT startDist, FLOAT endDist)
{
    if (!Driver)
        return 0.f;
    AController* const driverController = Driver->Controller;
    Controller->Pawn = Driver;
    Driver->Controller = Controller;
    Driver->Anchor = anchor;
    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        nav->visitedWeight = BlockedPathCost;
        nav->nextOrdered = nullptr;
        nav->prevOrdered = nullptr;
        nav->previousPath = nullptr;
        nav->bAlreadyVisited = 0;
    }
    Controller->MarkEndPoints(endAnchor, goal, goalLocation);
    anchor->visitedWeight = static_cast<INT>(std::floor(startDist + 0.5f));
    ANavigationPoint* const dest = Driver->breadthPathTo(nodeEval, anchor, bestWeight, 0);
    Driver->Controller = driverController;
    Controller->Pawn = this;
    if (!dest)
        return 0.f;

    Controller->SetRouteCache(dest, startDist, endDist);
    ANavigationPoint* next = Controller->RouteCache.Num() > 0 ? Controller->RouteCache(0) : nullptr;
    if (next == anchor)
        next = Controller->RouteCache.Num() > 1 ? Controller->RouteCache(1) : nullptr;
    Controller->RouteCache_Empty();

    UBOOL bCanDrive = 0;
    if (UReachSpec* const path = next ? anchor->GetReachSpecTo(next) : nullptr) {
        const INT maxFallSpeed = static_cast<INT>(AIMaxFallSpeedFactor * MaxFallSpeed);
        const INT moveFlags = calcMoveFlags();
        bCanDrive = Supports(path, static_cast<INT>(CylinderComponent->CollisionRadius), static_cast<INT>(CylinderComponent->CollisionHeight), moveFlags, maxFallSpeed)
            && path->CostFor(this) < BlockedPathCost;
    }
    Controller->SetRouteCache(dest, startDist, endDist);
    return bCanDrive || eventContinueOnFoot() ? bestWeight : 0.f;
}

// 8241f1c8
void AController::MarkEndPoints(ANavigationPoint* endAnchor, AActor* goal, const FVector& goalLocation)
{
    if (Pawn)
        Pawn->MarkEndPoints(endAnchor, goal, goalLocation);
}

// 82420d40: the anchor goes away when no controller uses it any more
void ADynamicAnchor::TickSpecial(FLOAT)
{
    if (CurrentUser && !CurrentUser->bDeleteMe && CurrentUser->Pawn
        && (CurrentUser->Pawn->Anchor == this || CurrentUser->MoveTarget == this || PathList.FindItem(CurrentUser->CurrentPath) != -1))
        return;
    CurrentUser = nullptr;
    for (AController* c = GWorld->GetWorldInfo()->ControllerList; c && !CurrentUser; c = c->NextController)
        if (c->Pawn && (c->Pawn->Anchor == this || (c->MoveTarget == this && PathList.FindItem(c->CurrentPath) == -1)))
            CurrentUser = c;
    if (!CurrentUser)
        GWorld->DestroyActor(this, 0, 1);
}

FLOAT ANavigationPoint::eventDetourWeight(APawn* Other, FLOAT PathWeight)
{
    struct {
        APawn* Other;
        FLOAT PathWeight;
        FLOAT ReturnValue;
    } parms = {Other, PathWeight, 0.f};
    ProcessEvent(FindFunctionChecked(ENGINE_DetourWeight), &parms);
    return parms.ReturnValue;
}

UBOOL AController::eventAllowDetourTo(ANavigationPoint* N)
{
    struct {
        ANavigationPoint* N;
        UBOOL ReturnValue;
    } parms = {N, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_AllowDetourTo), &parms);
    return parms.ReturnValue;
}

UBOOL AVehicle::eventContinueOnFoot()
{
    struct {
        UBOOL ReturnValue;
    } parms = {0};
    ProcessEvent(FindFunctionChecked(ENGINE_ContinueOnFoot), &parms);
    return parms.ReturnValue;
}

// a way the a star search has found so far
struct FPathStep {
    FLOAT Cost = 0.f;
    FLOAT Estimate = 0.f; // the straight line from the last point to the goal
    TArray<ANavigationPoint*> Path;

    // 8241f950: the way of parent and one more step, step is a path or the first point. false when that is too long
    UBOOL Set(const FPathStep* parent, UObject* step, const ANavigationPoint* goal, APawn* pawn, FLOAT maxLength)
    {
        UReachSpec* const spec = Cast<UReachSpec>(step);
        ANavigationPoint* const nav = spec ? spec->End.Nav : Cast<ANavigationPoint>(step);
        if (parent)
            Path = parent->Path;
        Cost = parent ? parent->Cost : 0.f;
        if (spec)
            Cost += static_cast<FLOAT>(spec->CostFor(pawn));
        Estimate = 0.f;
        if (nav) {
            if (nav != goal)
                Estimate = Distance(nav, goal);
            Path.AddItem(nav);
        }
        return static_cast<FLOAT>(static_cast<INT>(Cost)) < maxLength;
    }

    ANavigationPoint* Last() const { return Path.Num() ? Path(Path.Num() - 1) : nullptr; }

    // 8241fab8: true when the list has a shorter way to the same point, a longer one is taken out
    UBOOL IsWorseThanOneOf(TArray<FPathStep>& steps) const
    {
        for (INT i = 0; i < steps.Num(); i++)
            if (steps(i).Last() == Last()) {
                if (steps(i).Cost < Cost)
                    return 1;
                steps.Remove(i);
                return 0;
            }
        return 0;
    }

    void SetRoute(AController* controller, FLOAT startDist) const;
};

// 82421078: the shortest way is the last one
static void SortSteps(TArray<FPathStep>& steps)
{
    Sort(steps.GetData(), steps.Num(), [](const FPathStep& a, const FPathStep& b) {
        const FLOAT lengthA = a.Cost + a.Estimate, lengthB = b.Cost + b.Estimate;
        return lengthA < lengthB ? 1 : lengthA > lengthB ? -1 : 0;
    });
}

// 82420e90
static FPathStep PopStep(TArray<FPathStep>& steps)
{
    const FPathStep last = steps(steps.Num() - 1);
    steps.Remove(steps.Num() - 1);
    return last;
}

// port: the search below with each step linked to the one before it. the console copies the whole way for each step it tries and sorts the
// copies. the steps are compared, sorted and taken out in the same order, so the way found is the same
struct FLinkedStep {
    ANavigationPoint* Nav;
    INT Parent;
    FLOAT Cost, Estimate;
};
static UBOOL FindShortestPathByLinks(APawn* pawn, ANavigationPoint* start, ANavigationPoint* goal, FLOAT maxLength, UBOOL bReturnPartial, FPathStep& result,
    INT radius, INT height, INT maxFallSpeed, INT moveFlags)
{
    // (a cost can run a script, and one that looks for a way itself is turned away before it gets here)
    static std::vector<FLinkedStep> steps;
    static std::vector<INT> open; // the shortest way is the last one
    steps.clear();
    open.clear();
    steps.push_back({start, -1, 0.f, start != goal ? Distance(start, goal) : 0.f});
    open.push_back(0);
    INT closest = -1;
    FLOAT closestCost = 0.f, closestEstimate = 0.f;
    UBOOL bFoundGoal = 0;
    while (!open.empty() && steps[open.back()].Nav != goal) {
        const INT current = open.back();
        open.pop_back();
        const ANavigationPoint* const nav = steps[current].Nav;
        for (INT i = 0; i < nav->PathList.Num(); i++) {
            UReachSpec* const path = nav->PathList(i);
            ANavigationPoint* const next = path ? path->End.Nav : nullptr;
            if (!next || !Supports(path, radius, height, moveFlags, maxFallSpeed))
                continue;
            INT before = current;
            while (before != -1 && steps[before].Nav != next)
                before = steps[before].Parent;
            if (before != -1)
                continue;
            const FLOAT cost = steps[current].Cost + static_cast<FLOAT>(path->CostFor(pawn));
            const FLOAT estimate = next != goal ? Distance(next, goal) : 0.f;
            if (static_cast<FLOAT>(static_cast<INT>(cost)) < maxLength) {
                UBOOL bWorse = 0;
                for (size_t k = 0; k < open.size(); k++)
                    if (steps[open[k]].Nav == next) {
                        bWorse = steps[open[k]].Cost < cost;
                        if (!bWorse)
                            open.erase(open.begin() + static_cast<std::ptrdiff_t>(k));
                        break;
                    }
                if (bWorse)
                    continue;
                if (next == goal)
                    bFoundGoal = 1;
                open.push_back(static_cast<INT>(steps.size()));
                steps.push_back({next, current, cost, estimate});
            } else if (closestCost + closestEstimate == 0.f || estimate < closestEstimate) {
                closest = static_cast<INT>(steps.size());
                closestCost = cost;
                closestEstimate = estimate;
                steps.push_back({next, current, cost, estimate});
            }
        }
        Sort(open.data(), static_cast<INT>(open.size()), [](const INT& a, const INT& b) {
            const FLOAT lengthA = steps[a].Cost + steps[a].Estimate, lengthB = steps[b].Cost + steps[b].Estimate;
            return lengthA < lengthB ? 1 : lengthA > lengthB ? -1 : 0;
        });
    }

    INT last = closest;
    if (bFoundGoal) {
        while (steps[open.back()].Nav != goal)
            open.pop_back();
        last = open.back();
    } else if (!bReturnPartial || closest == -1) {
        return 0;
    }
    INT count = 0;
    for (INT i = last; i != -1; i = steps[i].Parent)
        count++;
    result.Path.Empty(count);
    result.Path.AddZeroed(count);
    for (INT i = last; i != -1; i = steps[i].Parent)
        result.Path(--count) = steps[i].Nav;
    result.Cost = steps[last].Cost;
    result.Estimate = 0.f;
    return bFoundGoal || result.Path.Num() > 1;
}

// 8241ff28: a star. with bReturnPartial the way that comes closest will do
static UBOOL FindShortestPath(APawn* pawn, ANavigationPoint* start, ANavigationPoint* goal, FLOAT maxLength, UBOOL bReturnPartial, FPathStep& result)
{
    const INT radius = static_cast<INT>(pawn->bCanCrouch ? pawn->CrouchRadius : pawn->CylinderComponent->CollisionRadius);
    const INT height = static_cast<INT>(pawn->bCanCrouch ? pawn->CrouchHeight : pawn->CylinderComponent->CollisionHeight);
    const INT maxFallSpeed = static_cast<INT>(pawn->AIMaxFallSpeedFactor * pawn->MaxFallSpeed);
    const INT moveFlags = pawn->calcMoveFlags();

    static const bool copies = std::getenv("EDAY_PATH_COPIES") != nullptr;
    if (!copies)
        return FindShortestPathByLinks(pawn, start, goal, maxLength, bReturnPartial, result, radius, height, maxFallSpeed, moveFlags);

    TArray<FPathStep> open;
    FPathStep first, closest;
    first.Set(nullptr, start, goal, pawn, maxLength);
    open.AddItem(first);
    UBOOL bFoundGoal = 0;
    while (open.Num() && !(open(open.Num() - 1).Path.Num() && open(open.Num() - 1).Last() == goal)) {
        const FPathStep current = PopStep(open);
        const ANavigationPoint* const nav = current.Last();
        for (INT i = 0; i < nav->PathList.Num(); i++) {
            UReachSpec* const path = nav->PathList(i);
            if (!path || !path->End.Nav || !Supports(path, radius, height, moveFlags, maxFallSpeed) || current.Path.FindItem(path->End.Nav) != -1)
                continue;
            FPathStep step;
            if (step.Set(&current, path, goal, pawn, maxLength)) {
                if (!step.IsWorseThanOneOf(open)) {
                    if (path->End.Nav == goal)
                        bFoundGoal = 1;
                    open.AddItem(step);
                }
            } else if (closest.Cost + closest.Estimate == 0.f || step.Estimate < closest.Estimate) {
                closest = step;
            }
        }
        SortSteps(open);
    }

    if (bFoundGoal) {
        while (open(open.Num() - 1).Last() != goal)
            PopStep(open);
        result.Set(&open(open.Num() - 1), nullptr, goal, pawn, maxLength);
        return 1;
    }
    if (!bReturnPartial || !closest.Path.Num())
        return 0;
    result.Set(&closest, nullptr, goal, pawn, maxLength);
    return result.Path.Num() > 1;
}

// 8241fb88: gives the way to the controller without the points the pawn does not need any more
void FPathStep::SetRoute(AController* controller, FLOAT startDist) const
{
    if (!Path.Num() || !controller)
        return;
    TArray<ANavigationPoint*> route = Path;
    APawn* const pawn = controller->Pawn;
    while (pawn && route.Num() && pawn->ReachedDestination(route(0)))
        route.Remove(0);
    if (pawn && startDist > 0.f && route.Num() > 1 && IsCloseToNext(pawn, route(0), route(1))) {
        // a pawn that was drawn lately may skip at once, one nobody saw needs a long way to its anchor first
        const AWorldInfo* const info = GWorld->GetWorldInfo();
        if ((info->NetMode != NM_Standalone || info->TimeSeconds - pawn->LastRenderTime < 5.f || startDist > 250.f) && CanSkipTo(controller, route(1)))
            route.Remove(0);
    }
    for (INT i = 0; i < route.Num(); i++)
        controller->RouteCache_AddItem(route(i));
    controller->RouteGoal = route.Num() ? route(route.Num() - 1) : nullptr;
    SetNextPathRadius(controller);
}

constexpr INT MaxPathPoints = 500;
constexpr INT BlockedCost = 10000000;

// puts nav into the list behind first by the weight of the best path through it. a broken list gives 0
static UBOOL InsertByPathWeight(ANavigationPoint* nav, ANavigationPoint* first)
{
    ANavigationPoint* place = first;
    for (INT i = 0; i < MaxRouteSteps; i++) {
        ANavigationPoint* const next = place->nextOrdered;
        if (!next || nav->bestPathWeight <= next->bestPathWeight) {
            if (next)
                nav->nextOrdered = next;
            place->nextOrdered = nav;
            return 1;
        }
        if (place == next)
            return 1;
        place = next;
    }
    return 0;
}

// takes nav out of the list behind first. the console looks for it along the previous paths of each point of the list. a broken list gives 0
static UBOOL RemoveFromPathList(ANavigationPoint* nav, ANavigationPoint* first)
{
    INT count = 0;
    for (ANavigationPoint* place = first; place; place = place->nextOrdered) {
        if (++count >= MaxRouteSteps)
            return 0;
        ANavigationPoint* found = place->nextOrdered;
        for (INT i = 0; found && found != nav; found = found->previousPath)
            if (++i >= MaxRouteSteps)
                return 0;
        if (found == nav) {
            place->nextOrdered = place->nextOrdered->nextOrdered;
            return 1;
        }
    }
    return 1;
}

// 8241cf88: a search from start to end that looks at the points with the lowest expected cost first. gives whether the controller got a route,
// after too many points it is the one to the last point
INT APawn::NewBestPathTo(ANavigationPoint* start, ANavigationPoint* end)
{
    if (start == end) {
        Controller->RouteCache_InsertItem(start, 0);
        return 1;
    }
    const INT radius = static_cast<INT>(bCanCrouch ? CrouchRadius : CylinderComponent->CollisionRadius);
    const INT height = static_cast<INT>(bCanCrouch ? CrouchHeight : CylinderComponent->CollisionHeight);
    const INT maxFallSpeed = static_cast<INT>(AIMaxFallSpeedFactor * MaxFallSpeed);
    const INT moveFlags = calcMoveFlags();

    end->nextOrdered = start;
    start->visitedWeight = 0;
    start->bestPathWeight = 0;
    start->bAlreadyVisited = 1;
    UBOOL bFound = 0;
    UBOOL bGaveUp = 0;
    for (INT count = 1; end->nextOrdered && !bFound; count++) {
        ANavigationPoint* const current = end->nextOrdered;
        end->nextOrdered = current->nextOrdered;
        if (count >= MaxPathPoints) {
            end->previousPath = current;
            bGaveUp = 1;
            break;
        }
        for (INT i = 0; i < current->PathList.Num(); i++) {
            UReachSpec* const spec = current->PathList(i);
            if (!spec || !spec->End.Nav || spec->End.Nav->IsPendingKill() || spec->CollisionRadius < radius || spec->CollisionHeight < height
                || (spec->reachFlags & moveFlags) != spec->reachFlags || spec->MaxLandingVelocity > maxFallSpeed)
                continue;
            ANavigationPoint* const next = spec->End.Nav;
            const INT cost = spec->CostFor(this);
            if (cost >= BlockedCost)
                continue;
            if (!next->bAlreadyVisited) {
                next->previousPath = current;
                if (next == end) {
                    bFound = 1;
                    break;
                }
                next->bAlreadyVisited = 1;
                next->visitedWeight = current->visitedWeight + cost;
                if (next->visitedWeight <= 0)
                    continue;
            } else {
                // the console adds the weight of the point itself where the cost of the step belongs
                if (next == start || next->previousPath == start || current->visitedWeight + next->visitedWeight >= next->visitedWeight)
                    continue;
                if (!RemoveFromPathList(next, end))
                    return 0;
                next->previousPath = current;
            }
            next->bestPathWeight = spec->AdjustedCostFor(this, current, end, next->visitedWeight);
            if (next->bestPathWeight > 0 && !InsertByPathWeight(next, end))
                return 0;
        }
    }
    if (!bFound && !bGaveUp)
        return 0;

    INT steps = 0;
    for (ANavigationPoint* nav = bFound ? end : end->previousPath; nav && nav != start; nav = nav->previousPath) {
        if (++steps > MaxRouteSteps)
            return 0;
        Controller->RouteCache_InsertItem(nav, 0);
    }
    if (!ReachedDestination(start))
        Controller->RouteCache_InsertItem(start, 0);
    return 1;
}

// 8241d9f8
static FLOAT EndPointWeight(ANavigationPoint* nav, APawn*, FLOAT) { return nav->bEndPoint ? 2.f : 0.f; }

// the last anchor of a goal is good for a moment
static UBOOL CanUseLastAnchor(const APawn* seeker, const APawn* goal, FLOAT maxAge)
{
    return goal->LastAnchor && seeker->Anchor != goal->LastAnchor && GWorld->GetWorldInfo()->TimeSeconds - goal->LastValidAnchorTime < maxAge
        && goal->Controller && goal->Controller->LineOfSightTo(goal->LastAnchor);
}

// the point a pawn that is the goal stands at. bOnlyCheckVisible is set when the way to it can not be tested
static ANavigationPoint* FindAnchorOfGoal(APawn* seeker, APawn* goal, const FVector& goalLocation, UBOOL& bOnlyCheckVisible, FLOAT& distance)
{
    const auto withDistance = [&](ANavigationPoint* nav) {
        distance = sqrtf(SizeSquared(nav->Location - goalLocation));
        return nav;
    };
    if (goal->ValidAnchor())
        return withDistance(goal->Anchor);
    // the point it already moves to counts without a distance
    AAIController* const ai = Cast<AAIController>(goal->Controller);
    if (ai && ai->StateFrame->LatentAction == AI_PollMoveToward)
        if (ANavigationPoint* const nav = Cast<ANavigationPoint>(ai->MoveTarget))
            return nav;
    if (CanUseLastAnchor(seeker, goal, 0.25f))
        return withDistance(goal->LastAnchor);
    if (goal->Physics == PHYS_Falling) {
        if (CanUseLastAnchor(seeker, goal, 1.f))
            return withDistance(goal->LastAnchor);
        bOnlyCheckVisible = 1;
    }
    const APlayerController* const player = Cast<APlayerController>(goal->Controller);
    if (player && goal->Location == player->FailedPathStart)
        bOnlyCheckVisible = 1;
    return nullptr;
}

static UBOOL GIsFindingPath; // 82bfa300

// 8241e678: the length or weight of the route to the goal, or without one to the best point by nodeEval. 0 when there is none
FLOAT APawn::findPathToward(AActor* goal, FVector goalLocation, NodeEvaluator nodeEval, FLOAT bestWeight, UBOOL bWeightDetours, FLOAT maxPathLength,
    UBOOL bReturnPartial)
{
    if (GIsFindingPath)
        return 0.f;
    NextPathRadius = 0.f;
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    if (!info->NavigationPointList || FindAnchorFailedTime == info->TimeSeconds || !Controller)
        return 0.f;
    struct FPathGuard {
        FPathGuard() { GIsFindingPath = 1; }
        ~FPathGuard() { GIsFindingPath = 0; }
    } guard;
    Controller->RouteCache_Empty();

    const FVector startLocation = Location;
    UBOOL bOnlyCheckVisible = Physics == PHYS_RigidBody;
    ANavigationPoint* endAnchor = Cast<ANavigationPoint>(goal);
    APawn* const goalPawn = goal ? goal->GetAPawn() : nullptr;
    ACarriedObject* const goalObject = goalPawn ? nullptr : Cast<ACarriedObject>(goal);
    FLOAT startDist = 0.f, endDist = 0.f;
    if (goal) {
        goalLocation = goal->GetDestination(Controller);
        if (!endAnchor) {
            if (goalPawn) {
                endAnchor = FindAnchorOfGoal(this, goalPawn, goalLocation, bOnlyCheckVisible, endDist);
            } else if (goalObject && goalObject->LastAnchor && info->TimeSeconds - goalObject->LastValidAnchorTime < 0.25f) {
                endAnchor = goalObject->LastAnchor;
                endDist = sqrtf(SizeSquared(endAnchor->Location - goalLocation));
            } else if (goal->Physics == PHYS_Falling || (goalObject && goal->Physics == PHYS_Projectile)) {
                bOnlyCheckVisible = 1;
            }
        }
    }

    if (!ValidAnchor())
        SetAnchor(nullptr);
    const UBOOL bNeedsStart = !Anchor;
    if (bNeedsStart) {
        SetAnchor(GetBestAnchor(this, Location, 1, 0, startDist));
        if (!Anchor) {
            FindAnchorFailedTime = info->TimeSeconds;
            return 0.f;
        }
        LastAnchor = Anchor;
        LastValidAnchorTime = info->TimeSeconds;
    }
    const UBOOL bNeedsEnd = !endAnchor && !nodeEval;
    if (bNeedsEnd) {
        endAnchor = GetBestAnchor(goal, goalLocation, 0, bOnlyCheckVisible, endDist);
        if (!endAnchor) {
            if (ACarriedObject* const object = Cast<ACarriedObject>(goal))
                object->eventNotReachableBy(this);
            return 0.f;
        }
        if (goalPawn) {
            goalPawn->LastAnchor = endAnchor;
            goalPawn->LastValidAnchorTime = info->TimeSeconds;
        } else if (goalObject) {
            goalObject->LastAnchor = endAnchor;
            goalObject->LastValidAnchorTime = info->TimeSeconds;
        }
    }

    // both ends at one point: straight to the goal when the pawn is there or already on the side of the goal
    if ((bNeedsStart || bNeedsEnd) && endAnchor == Anchor) {
        ANavigationPoint* next = Anchor;
        if (ReachedDestination(Location, Anchor->Location, goal)) {
            if (!goal)
                return 0.f;
            next = Cast<ANavigationPoint>(goal);
        } else if (Dot(SafeNormal(goalLocation - Anchor->Location), SafeNormal(Location - Anchor->Location)) > 0.9f) {
            next = Cast<ANavigationPoint>(goal);
        }
        if (next)
            Controller->RouteCache_AddItem(next);
        return sqrtf(SizeSquared(goalLocation - Location));
    }

    for (ANavigationPoint* nav = info->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        if (bCanFly && !nav->bFlyingPreferred)
            nav->TransientCost += 4000;
        nav->ClearForPathFinding();
    }
    if (endAnchor)
        Controller->MarkEndPoints(endAnchor, goal, goalLocation);
    GWorld->FarMoveActor(this, startLocation, 1, 1);
    Anchor->visitedWeight = static_cast<INT>(std::floor(startDist + 0.5f));
    if (!nodeEval)
        nodeEval = EndPointWeight;
    if (endAnchor && Anchor->NetworkID != -1 && endAnchor->NetworkID != -1 && Anchor->NetworkID != endAnchor->NetworkID)
        return 0.f;
    if (Controller)
        Controller->eventSetupSpecialPathAbilities();
    if (maxPathLength == 0.f)
        maxPathLength = static_cast<FLOAT>(BlockedPathCost);

    if (PathSearchType == PST_AStar) {
        FPathStep path;
        if (!FindShortestPath(this, Anchor, endAnchor, maxPathLength, bReturnPartial, path) || (!bReturnPartial && (!path.Path.Num() || path.Last() != endAnchor)))
            return 0.f;
        path.SetRoute(Controller, startDist);
        return path.Cost + path.Estimate;
    }
    if (PathSearchType == PST_NewBestPathTo)
        return endAnchor ? static_cast<FLOAT>(NewBestPathTo(Anchor, endAnchor)) : 0.f;
    if (ANavigationPoint* const best = breadthPathTo(nodeEval, Anchor, bestWeight, bWeightDetours)) {
        Controller->SetRouteCache(best, startDist, endDist);
        return bestWeight;
    }
    return SecondRouteAttempt(Anchor, endAnchor, nodeEval, bestWeight, goal, goalLocation, startDist, endDist);
}

void ACarriedObject::eventNotReachableBy(APawn* P)
{
    struct {
        APawn* P;
    } parms = {P};
    ProcessEvent(FindFunctionChecked(ENGINE_NotReachableBy), &parms);
}

void AController::eventSetupSpecialPathAbilities() { ProcessEvent(FindFunctionChecked(ENGINE_SetupSpecialPathAbilities), nullptr); }
