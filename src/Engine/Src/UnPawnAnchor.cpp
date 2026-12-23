// the navigation point where a pawn enters or leaves the paths.
#include "UnNavigationOctree.h"
#include "UnPathList.h"

namespace {

// nothing stands between the two, neither between their middles nor between their tops
UBOOL IsVisible(AActor* source, const FVector& end, const FVector& start, const FVector& endTop, const FVector& startTop)
{
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, source, end, start, TRACE_StaticSight);
    if (!hit.Actor)
        return 1;
    GWorld->SingleLineCheck(hit, source, endTop, startTop, TRACE_StaticSight);
    return !hit.Actor;
}

FVector Raised(const FVector& v, FLOAT height) { return MakeVector(v.X, v.Y, v.Z + height); }
FVector TopOf(const ANavigationPoint* nav) { return Raised(nav->Location, nav->CylinderComponent->CollisionHeight); }

} // namespace

ANavigationPoint* FSortedPathList::FindStartAnchor(APawn* pawn) const
{
    for (INT i = 0; i < NumPoints; i++)
        if (IsVisible(pawn, Path[i]->Location, pawn->Location, TopOf(Path[i]), Raised(pawn->Location, pawn->CylinderComponent->CollisionHeight))
            && pawn->actorReachable(Path[i], 1, 0))
            return Path[i];
    return nullptr;
}

ANavigationPoint* FSortedPathList::FindEndAnchor(APawn* pawn, AActor* goal, const FVector& endLocation, UBOOL bAnyVisible, UBOOL bOnlyCheckVisible) const
{
    if (bOnlyCheckVisible && !bAnyVisible)
        return nullptr;
    const FVector realLocation = pawn->Location;
    ANavigationPoint* nearest = nullptr;
    FLOAT radius = 0.f, height = 0.f;
    if (goal)
        goal->GetBoundingCylinder(radius, height);
    for (INT i = 0; i < NumPoints; i++) {
        ANavigationPoint* const nav = Path[i];
        if (!IsVisible(pawn, endLocation, nav->Location, Raised(endLocation, height), TopOf(nav)))
            continue;
        if (bOnlyCheckVisible)
            return nav;
        // the pawn is put there to see if it gets to the goal
        const FVector place = Raised(nav->Location, pawn->CylinderComponent->CollisionHeight - nav->CylinderComponent->CollisionHeight);
        if (!GWorld->FarMoveActor(pawn, place, 1, 1))
            continue;
        if (goal ? pawn->actorReachable(goal, 1, 0) : pawn->pointReachable(endLocation, 1)) {
            GWorld->FarMoveActor(pawn, realLocation, 1, 1);
            return nav;
        }
        if (bAnyVisible && !nearest)
            nearest = nav;
    }
    if (!(pawn->Location == realLocation))
        GWorld->FarMoveActor(pawn, realLocation, 1, 1);
    return nearest;
}

// 8241da20: a point or path the place is on comes first, then the points around it, then the middle of a path nearby
ANavigationPoint* APawn::FindBestAnchor(AActor* testActor, const FVector& testLocation, UBOOL bStartPoint, UBOOL bOnlyCheckVisible, FLOAT& outDist)
{
    const INT radius = static_cast<INT>(CylinderComponent->CollisionRadius), height = static_cast<INT>(CylinderComponent->CollisionHeight);
    const INT maxFallSpeed = static_cast<INT>(AIMaxFallSpeedFactor * MaxFallSpeed);
    const INT moveFlags = calcMoveFlags();
    const auto pointOf = [](const FNavigationOctreeObject* object) {
        return (object->OwnerType & NAVOCTREE_NavigationPoint) ? static_cast<ANavigationPoint*>(object->Owner) : nullptr;
    };
    const auto pathOf = [](const FNavigationOctreeObject* object) {
        UReachSpec* const path = (object->OwnerType & NAVOCTREE_ReachSpec) ? static_cast<UReachSpec*>(object->Owner) : nullptr;
        return path && path->Start && path->End.Nav && !path->End.Nav->bSpecialMove ? path : nullptr;
    };
    const auto fits = [&](const UReachSpec* path) {
        return radius <= path->CollisionRadius && height <= path->CollisionHeight && (path->reachFlags & moveFlags) == path->reachFlags
            && path->MaxLandingVelocity <= maxFallSpeed;
    };
    const auto canLeave = [&](const ANavigationPoint* nav) { return !bStartPoint || nav->PathList.Num() != 0; };

    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->OverlapCheck(testLocation,
        MakeVector(CylinderComponent->CollisionRadius, CylinderComponent->CollisionRadius, CylinderComponent->CollisionHeight), objects);
    ANavigationPoint* best = nullptr;
    FLOAT bestDist = 3.4e38f;
    for (INT i = 0; i < objects.Num(); i++) {
        ANavigationPoint* const nav = pointOf(objects(i));
        if (nav && nav->IsUsableAnchorFor(this) && (!bStartPoint || !nav->bDestinationOnly)) {
            outDist = 0.f;
            return nav;
        }
        UReachSpec* const path = pathOf(objects(i));
        if (!path || path->End.Nav->bDestinationOnly || !fits(path))
            continue;
        ANavigationPoint* const start = path->Start;
        ANavigationPoint* const end = path->End.Nav;
        const FLOAT startDist = SizeSquared(start->Location - testLocation), endDist = SizeSquared(end->Location - testLocation);
        // the start is only better when the path leads back to it
        if (startDist < endDist && start->IsUsableAnchorFor(this) && end->GetReachSpecTo(start)) {
            if (startDist < bestDist && canLeave(start)) {
                best = start;
                bestDist = startDist;
            }
        } else if (endDist < bestDist && end->IsUsableAnchorFor(this) && canLeave(end)) {
            best = end;
            bestDist = endDist;
        }
    }
    if (best) {
        outDist = std::sqrt(bestDist);
        return best;
    }

    objects.Empty();
    GWorld->NavigationOctree->RadiusCheck(testLocation, 1200.f, objects);
    FSortedPathList points;
    for (INT i = 0; i < objects.Num(); i++) {
        ANavigationPoint* const nav = pointOf(objects(i));
        if (nav && nav->IsUsableAnchorFor(this) && (!bStartPoint || !nav->bDestinationOnly))
            points.AddPath(nav, static_cast<INT>(SizeSquared(testLocation - nav->Location)));
    }
    if (!points.NumPoints)
        return nullptr;
    best = bStartPoint ? points.FindStartAnchor(this)
                       : points.FindEndAnchor(this, testActor, testLocation, testActor && Controller->AcceptNearbyPath(testActor), bOnlyCheckVisible);

    if (!best) {
        const FVector realLocation = Location;
        const UBOOL bMoved = GWorld->FarMoveActor(this, testLocation, 1, 1);
        // a far away point counts when the pawn sees it and gets there
        const auto isReachable = [&](ANavigationPoint* nav) {
            FCheckResult hit;
            return SizeSquared(nav->Location - Location) > MaxPathTestDistSq && GWorld->SingleLineCheck(hit, this, nav->Location, Location, TRACE_StaticSight)
                && Reachable(nav->Location, nav);
        };
        for (INT i = 0; bMoved && i < objects.Num() && !best; i++) {
            UReachSpec* const path = pathOf(objects(i));
            if (!path || !fits(path))
                continue;
            ANavigationPoint* const start = path->Start;
            ANavigationPoint* const end = path->End.Nav;
            const FVector direction = SafeNormal(end->Location - start->Location);
            // the pawn has to be between the two ends
            if (!(Dot(SafeNormal(start->Location - Location), direction) < 0.f) || !(Dot(SafeNormal(end->Location - Location), direction) > 0.f))
                continue;
            const FVector closest = start->Location + direction * Dot(Location - start->Location, direction);
            if (pointReachable(closest, 0)) {
                auto* const anchor = static_cast<ADynamicAnchor*>(
                    GWorld->SpawnActor(ADynamicAnchor::StaticClass(), FName(), closest, MakeRotator(0, 0, 0)));
                if (anchor) {
                    anchor->InitDynamicAnchor(Controller, start, end, path);
                    best = anchor;
                }
            } else if (isReachable(start)) {
                best = start;
            } else if (isReachable(end) && canLeave(end)) {
                best = end;
            }
        }
        GWorld->FarMoveActor(this, realLocation, 1, 1);
    }
    if (best)
        outDist = std::sqrt(SizeSquared(best->Location - testLocation));
    return best;
}

// 8238d260
ANavigationPoint* APawn::GetBestAnchor(AActor* testActor, FVector testLocation, UBOOL bStartPoint, UBOOL bOnlyCheckVisible, FLOAT& distance)
{
    return FindBestAnchor(testActor, testLocation, bStartPoint, bOnlyCheckVisible, distance);
}

// 8229e6d8
void APawn::execGetBestAnchor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, testActor);
    P_GET_STRUCT(FVector, testLocation);
    P_GET_UBOOL(bStartPoint);
    P_GET_UBOOL(bOnlyCheckVisible);
    P_GET_REF(FLOAT, out_Dist, 0.f);
    P_FINISH;
    *static_cast<ANavigationPoint**>(Result) = GetBestAnchor(testActor, testLocation, bStartPoint, bOnlyCheckVisible, *out_Dist);
}
