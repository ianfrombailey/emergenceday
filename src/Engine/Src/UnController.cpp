// AI controllers: targets, sight, latent moves and the route cache.
#include "PortStages.h"
#include "UnNavigation.h"

// 82396058
void AController::ClearCrossLevelPaths(ULevel* level)
{
    if (Pawn) {
        if (Pawn->Anchor && Pawn->Anchor->Outer == level)
            Pawn->SetAnchor(nullptr);
        if (Pawn->LastAnchor && Pawn->LastAnchor->Outer == level)
            Pawn->LastAnchor = nullptr;
    }
    for (INT i = 0; i < RouteCache.Num(); i++)
        if (RouteCache(i) && RouteCache(i)->Outer == level) {
            RouteCache_Empty();
            StateFrame->LatentAction = 0;
            break;
        }
    if (MoveTarget && MoveTarget->Outer == level) {
        MoveTarget = nullptr;
        StateFrame->LatentAction = 0;
    }
    if (CurrentPath && CurrentPath->Start && CurrentPath->Start->Outer == level)
        CurrentPath = nullptr;
    if (NextRoutePath && NextRoutePath->Start && NextRoutePath->Start->Outer == level)
        NextRoutePath = nullptr;
}

// 82396238
UBOOL AController::LocalPlayerController()
{
    return GetAPlayerController() && (GWorld->GetWorldInfo()->NetMode == NM_Standalone || IsLocalPlayerController());
}

// 823962d0
UBOOL APlayerController::IsLocalPlayerController()
{
    return Player && Player->IsA(ULocalPlayer::StaticClass());
}

// 82396358: false when the pawn may leave the ledge, because its path goes over it or it can jump to the goal
UBOOL AController::WantsLedgeCheck()
{
    if (!Pawn)
        return 0;
    if (!Pawn->bCanJump || !MoveTarget || StateFrame->LatentAction != AI_PollMoveToward)
        return !Pawn->bCanFly;
    if (CurrentPath && CurrentPath->End.Nav == MoveTarget) {
        const FVector start = CurrentPath->Start->Location;
        const FVector closest = start + CurrentPathDir * Dot(CurrentPathDir, Pawn->Location - start);
        if (SizeSquared(Pawn->Location - closest) < Square(Pawn->CylinderComponent->CollisionRadius) * 0.5f)
            return 0;
    }
    if (MoveTarget->Physics == PHYS_Falling)
        return !Pawn->bCanFly;
    FVector velocity = {};
    return !Pawn->SuggestJumpVelocity(velocity, MoveTarget->Location, Pawn->Location) && !Pawn->bCanFly;
}

// 82396510
UBOOL APlayerController::WantsLedgeCheck()
{
    return Pawn && (Pawn->bIsCrouched || Pawn->bIsWalking);
}

// 82396548
UBOOL AController::StopAtLedge()
{
    if (Pawn && Pawn->bCanJump && !Pawn->bStopAtLedges)
        return 0;
    MoveTimer = -1.f;
    return 1;
}

// 82396590
FLOAT RandomDestinationWeight(ANavigationPoint* nav, APawn* seeker, FLOAT bestWeight)
{
    const FLOAT random = appRand() * (1.f / 32767.f);
    return nav->bEndPoint ? random + 1000.f : random;
}

// 82397178
UBOOL AController::CanSeeByPoints(FVector viewLocation, FVector testLocation, FRotator viewRotation)
{
    if (!Pawn)
        return 0;
    const FVector delta = testLocation - viewLocation;
    if (SizeSquared(delta) > Square(Pawn->SightRadius))
        return 0;
    if (Dot(MakeRotationMatrix(viewRotation).XPlane, SafeNormal(delta)) < Pawn->PeripheralVision)
        return 0;
    FCheckResult hit;
    return GWorld->SingleLineCheck(hit, Pawn, testLocation, viewLocation, 0x22286);
}

// 82397360
AVehicle* APawn::GetVehicleBase()
{
    return Base && Base->GetAPawn() ? Cast<AVehicle>(Base) : nullptr;
}

// 823973d0: the pawn that is closest to the line of fire. one that is only near it is taken when there is no better.
APawn* AController::PickTarget(UClass* targetClass, FLOAT& bestAim, FLOAT& bestDist, FVector fireDir, FVector projStart, FLOAT maxRange)
{
    if (Role < ROLE_Authority)
        return nullptr;
    if (!targetClass)
        targetClass = APawn::StaticClass();
    if (!(bestAim < 1.f))
        return nullptr;
    const FLOAT looseAim = bestAim * 3.f - 2.f;
    APawn* best = nullptr;
    FCheckResult hit;
    for (AController* c = GWorld->GetWorldInfo()->ControllerList; c; c = c->NextController) {
        APawn* target = c->Pawn;
        if (!target || target == Pawn)
            continue;
        if (!target->bProjTarget) {
            target = target->GetVehicleBase();
            if (!target || target->Controller)
                continue;
        }
        if (!target->IsA(targetClass) || !target->IsValidTargetFor(this))
            continue;
        const FVector aim = target->Location - projStart;
        const FLOAT along = Dot(aim, fireDir);
        if (!(along > 0.f))
            continue;
        const FLOAT distSquared = SizeSquared(aim);
        if (!(distSquared < maxRange * maxRange))
            continue;
        const FLOAT dist = std::sqrt(distSquared);
        const FLOAT invDist = 1.f / dist;
        const FLOAT aimDot = invDist * along;
        const FVector eyes = MakeVector(target->Location.X, target->Location.Y, target->Location.Z + target->EyeHeight);
        if (aimDot > bestAim) {
            GWorld->SingleLineCheck(hit, this, eyes, projStart, TRACE_StaticSight);
            if (hit.Actor) {
                GWorld->SingleLineCheck(hit, this, target->Location, projStart, TRACE_StaticSight);
                if (hit.Actor)
                    continue;
            }
            bestAim = aimDot;
        } else {
            if (best)
                continue;
            if (!(Dot(aim, SafeNormal(fireDir)) * invDist > bestAim) || !(aimDot > looseAim))
                continue;
            GWorld->SingleLineCheck(hit, this, target->Location, projStart, TRACE_StaticSight);
            if (hit.Actor) {
                GWorld->SingleLineCheck(hit, this, eyes, projStart, TRACE_StaticSight);
                if (hit.Actor)
                    continue;
            }
        }
        bestDist = dist;
        best = target;
    }
    return best;
}

// 823979a0: the pitch that looks along the stairs in front of the player
INT APlayerController::FindStairRotation(FLOAT deltaTime)
{
    if (!Pawn || deltaTime > 0.33f)
        return Rotation.Pitch;
    if (Rotation.Pitch > 32768)
        Rotation.Pitch = (Rotation.Pitch & 0xffff) - 65536;

    const FVector dir = MakeRotationMatrix(Rotation).XPlane;
    const FVector eyes = MakeVector(Pawn->Location.X, Pawn->Location.Y, Pawn->Location.Z + Pawn->BaseEyeHeight);
    const FLOAT height = Pawn->CylinderComponent->CollisionHeight + Pawn->BaseEyeHeight;
    const FLOAT radius = Pawn->CylinderComponent->CollisionRadius;
    const FVector slice = MakeVector(radius, radius, 1.f);
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, eyes + dir * (height * 2.f), eyes, TRACE_WorldSlice, slice);

    const FLOAT dist = hit.Time * height * 2.f;
    INT stairPitch = 0;
    if (dist > height * 0.8f) {
        const FLOAT down = height * 3.f;
        FVector spot = eyes + dir * (dist * 0.5f);
        GWorld->SingleLineCheck(hit, this, spot - MakeVector(0.f, 0.f, down), spot, TRACE_WorldSlice, slice);
        if (hit.Time < 1.f) {
            const FLOAT firstDown = down * hit.Time;
            if (firstDown < height * 0.7f - 6.f) {
                // up or level
                spot = eyes + dir * dist;
                GWorld->SingleLineCheck(hit, this, spot - MakeVector(0.f, 0.f, down), spot, TRACE_WorldSlice, slice);
                if (Rotation.Pitch > 0)
                    stairPitch = Rotation.Pitch;
                if (down * hit.Time < firstDown - 10.f)
                    stairPitch = 3600;
            } else if (firstDown > height * 0.7f + 6.f) {
                // down or level
                GWorld->SingleLineCheck(hit, this, Pawn->Location + dir * (dist * 0.9f), Pawn->Location, 0x6286);
                if (hit.Time == 1.f) {
                    spot = eyes + dir * dist;
                    GWorld->SingleLineCheck(hit, this, spot - MakeVector(0.f, 0.f, down), spot, TRACE_WorldSlice, slice);
                    if (down * hit.Time > firstDown + 10.f)
                        stairPitch = -4000;
                }
            }
        }
    }

    const INT diff = std::abs(Rotation.Pitch - stairPitch);
    if (diff > 0 && GWorld->GetTimeSeconds() - GroundPitchTime > 0.25f) {
        FLOAT rate = 4.f;
        if (diff < 1000)
            rate = static_cast<FLOAT>(4000 / diff);
        rate *= deltaTime;
        if (!(1.f - rate >= 0.f))
            rate = 1.f;
        return appTrunc(std::floor((1.f - rate) * Rotation.Pitch + stairPitch * rate + 0.5f));
    }
    if (diff < 10 && std::abs(stairPitch) < 10)
        GroundPitchTime = GWorld->GetTimeSeconds();
    return Rotation.Pitch;
}

// 823981e0
UBOOL AController::ActorReachable(AActor* actor)
{
    if (!actor || !Pawn)
        return 0;
    if (LastFailedReach == actor && FailedReachTime == GWorld->GetTimeSeconds() && FailedReachLocation == Pawn->Location)
        return 0;
    if (Pawn->actorReachable(actor))
        return 1;
    LastFailedReach = actor;
    FailedReachTime = GWorld->GetTimeSeconds();
    FailedReachLocation = Pawn->Location;
    return 0;
}

// 823982e0
AActor* AController::FindPath(const FVector& point, AActor* goal, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial)
{
    if (!Pawn)
        return nullptr;
    STAGE_SCOPE("ai: paths looked for");
    LastRouteFind = GWorld->GetTimeSeconds();
    bPreparingMove = 0;
    const FLOAT weight = Pawn->findPathToward(goal, point, nullptr, 0.f, bWeightDetours, maxPathLength, bReturnPartial);
    return weight > 0.f ? SetPath() : nullptr;
}

// 823983a8: a path to the target that comes from ahead of it on its way to routeGoal
AActor* AController::FindPathToIntercept(APawn* target, AActor* routeGoal, UBOOL bWeightDetours, FLOAT maxPathLength, UBOOL bReturnPartial)
{
    APawn* pawn = target ? target->GetAPawn() : nullptr;
    if (!pawn || !Pawn)
        return nullptr;
    if (Pawn->ValidAnchor() && pawn->Controller && routeGoal) {
        UBOOL newPath = 0;
        if (pawn->IsHumanControlled()) {
            APlayerController* player = Cast<APlayerController>(pawn->Controller);
            if (player && pawn->Location != player->FailedPathStart) {
                newPath = pawn->Controller->FindPath(FVector{}, routeGoal, 0, maxPathLength, bReturnPartial) != nullptr;
                if (!newPath)
                    player->FailedPathStart = pawn->Location;
            }
        }
        AController* other = pawn->Controller;
        if (other->StateFrame->LatentAction == AI_PollMoveToward || GWorld->GetTimeSeconds() - other->LastRouteFind < 0.75f || newPath) {
            UBOOL usable = other->RouteCache.Num() > 0 && other->RouteCache(0);
            for (INT i = 0; usable && i < other->RouteCache.Num() && other->RouteCache(i); i++)
                if (other->RouteCache(i) == Pawn->Anchor)
                    usable = 0;
            if (usable) {
                if (ANavigationPoint* nav = Cast<ANavigationPoint>(other->MoveTarget))
                    nav->bTransientEndPoint = 1;
                for (INT i = 0; i < other->RouteCache.Num() && other->RouteCache(i); i++)
                    other->RouteCache(i)->bTransientEndPoint = 1;
            }
        }
    }
    return FindPath(FVector{}, pawn, bWeightDetours, maxPathLength, bReturnPartial);
}

// 82398b90
void AController::EndClimbLadder()
{
    if (StateFrame->LatentAction != AI_PollMoveToward || !Pawn || !MoveTarget || !MoveTarget->IsA(ALadder::StaticClass()))
        return;
    if (Pawn->IsOverlapping(MoveTarget))
        Pawn->SetAnchor(Cast<ANavigationPoint>(MoveTarget));
    StateFrame->LatentAction = 0;
}

// 82398c60: walks beside the middle of the path, as far as the path is wide
void AController::SetPathLane(FLOAT pathOffset)
{
    if (StateFrame->LatentAction != AI_PollMoveToward || !CurrentPath)
        return;
    bUsingPathLanes = 1;
    const FLOAT pawnRadius = Pawn->CylinderComponent->CollisionRadius;
    const FLOAT maxOffset = static_cast<FLOAT>(CurrentPath->CollisionRadius) - pawnRadius;
    LaneOffset = pathOffset < -maxOffset ? -maxOffset : pathOffset < maxOffset ? pathOffset : maxOffset;
    const FLOAT laneRadius = pawnRadius + LaneOffset;
    if (!(LaneOffset > 0.f) || bAdjusting)
        return;
    const FVector& end = CurrentPath->End.Nav->Location;
    if (!(laneRadius * laneRadius < Square(Pawn->Location.X - end.X) + Square(Pawn->Location.Y - end.Y)))
        return;
    bAdjusting = 1;
    const FVector& start = CurrentPath->Start->Location;
    const FVector closest = start + CurrentPathDir * Dot(CurrentPathDir, Pawn->Location - start);
    AdjustLoc = closest + CurrentPathDir * laneRadius - Cross(CurrentPathDir, MakeVector(0.f, 0.f, 1.f)) * LaneOffset;
}

// 823999d0: the path after navTarget when it is the next stop
UReachSpec* AController::GetNextRoutePath(ANavigationPoint* navTarget)
{
    if (!RouteGoal || navTarget != CurrentPath->End.Nav || navTarget == RouteGoal)
        return nullptr;
    for (INT i = 0; i < RouteCache.Num() - 1 && RouteCache(i); i++)
        if (RouteCache(i) == CurrentPath->End.Nav)
            return RouteCache(i + 1) ? RouteCache(i)->GetReachSpecTo(RouteCache(i + 1)) : nullptr;
    return nullptr;
}

// 8239a4a0
AActor* AController::GetViewTarget()
{
    if (Pawn)
        return Pawn;
    return this;
}

// 8239a4b8
void APlayerController::ChangeViewTarget(AActor* newViewTarget)
{
    AActor* const old = ViewTarget;
    if (newViewTarget == old || !newViewTarget)
        return;
    ViewTarget = newViewTarget;
    APlayerController* parms = this;
    newViewTarget->ProcessEvent(newViewTarget->FindFunctionChecked(ENGINE_BecomeViewTarget), &parms);
    if (old) {
        parms = this;
        old->ProcessEvent(old->FindFunctionChecked(ENGINE_EndViewTarget), &parms);
    }
    if (!IsLocalPlayerController() && GWorld->GetWorldInfo()->NetMode != NM_Client)
        eventClientSetViewTarget(ViewTarget, 0.f);
}

// 8239b580
void AController::RouteCache_Empty() { RouteCache.Empty(); }

// 8239b5b0
void AController::RouteCache_AddItem(ANavigationPoint* nav)
{
    if (nav)
        RouteCache.AddItem(nav);
}

// 8239b5e8
void AController::RouteCache_InsertItem(ANavigationPoint* nav, INT index)
{
    if (nav)
        InsertItem(RouteCache, index, nav);
}

// 8239b640
void AController::RouteCache_RemoveItem(ANavigationPoint* nav)
{
    if (nav)
        RemoveItem(RouteCache, nav);
}

// 8239b678
void AController::RouteCache_RemoveIndex(INT index, INT count)
{
    if (index >= 0 && index < RouteCache.Num())
        RouteCache.Remove(index, count);
}

// 8239bcb8
void AController::NotifyJumpApex() { ProcessEvent(FindFunctionChecked(ENGINE_NotifyJumpApex), nullptr); }
void AController::eventLongFall() { ProcessEvent(FindFunctionChecked(ENGINE_LongFall), nullptr); }

// 8239c7f0
void APlayerController::eventClientSetViewTarget(AActor* A, FLOAT TransitionTime)
{
    struct {
        AActor* A;
        FLOAT TransitionTime;
    } parms = {A, TransitionTime};
    ProcessEvent(FindFunctionChecked(ENGINE_ClientSetViewTarget), &parms);
}

// 8239c8b8
void APawn::eventSetWalking(UBOOL bNewIsWalking)
{
    ProcessEvent(FindFunctionChecked(ENGINE_SetWalking), &bNewIsWalking);
}

// 823977b0: a living pawn that is not on the team of the controller
UBOOL APawn::IsValidTargetFor(const AController* controller) const
{
    if (!controller || Health <= 0 || bDeleteMe)
        return 0;
    const APlayerReplicationInfo* const own = PlayerReplicationInfo;
    const APlayerReplicationInfo* const other = controller->PlayerReplicationInfo;
    if (!own || !other || (WorldInfo->Game && !WorldInfo->Game->bTeamGame))
        return 1;
    return own->Team != other->Team;
}
