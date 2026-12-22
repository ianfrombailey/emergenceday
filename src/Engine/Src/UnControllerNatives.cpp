// script natives of AController and what the waiting ones do each tick.
#include "UnNavigation.h"

// 82397830
void AController::execWaitForLanding(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(FLOAT, waitDuration, 4.f);
    P_FINISH;
    LatentFloat = waitDuration;
    if (Pawn && Pawn->Physics == PHYS_Falling)
        StateFrame->LatentAction = AI_PollWaitForLanding;
}

// 82397900
void AController::execPollWaitForLanding(FFrame& Stack, RESULT_DECL)
{
    const FLOAT deltaSeconds = *static_cast<FLOAT*>(Result);
    if (Pawn && Pawn->Physics != PHYS_Falling) {
        StateFrame->LatentAction = 0;
        return;
    }
    LatentFloat -= deltaSeconds;
    if (!(LatentFloat > 0.f))
        eventLongFall();
}

// 82397f20
void AActor::execSuggestTossVelocity(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FVector, TossVelocity);
    P_GET_STRUCT(FVector, Destination);
    P_GET_STRUCT(FVector, Start);
    P_GET_FLOAT(TossSpeed);
    P_GET_OPTX(FLOAT, BaseTossZ, 0.f);
    P_GET_OPTX(FLOAT, DesiredZPct, 0.05f);
    P_GET_OPTX(FVector, CollisionSize, {});
    P_GET_OPTX(FLOAT, TerminalVelocity, 0.f);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SuggestTossVelocity(TossVelocity, Destination, Start, TossSpeed, BaseTossZ, DesiredZPct, CollisionSize, TerminalVelocity);
}

// 82398690
void AController::execLineOfSightTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, Other);
    P_GET_OPTX(FVector, chkLocation, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = LineOfSightTo(Other, 0, chkLocation == FVector{} ? nullptr : &chkLocation);
}

// 823987f0
void AController::execMoveTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, NewDestination);
    P_GET_OPTX(AActor*, ViewFocus, nullptr);
    P_GET_UBOOL_OPTX(bShouldWalk, Pawn ? Pawn->bIsWalking : 0);
    P_FINISH;
    if (!Pawn)
        return;
    if (bShouldWalk != static_cast<UBOOL>(Pawn->bIsWalking))
        Pawn->eventSetWalking(bShouldWalk);
    const FVector moveDir = NewDestination - Pawn->Location;
    MoveTarget = nullptr;
    Pawn->bReducedSpeed = 0;
    Pawn->DesiredSpeed = Pawn->MaxDesiredSpeed;
    Pawn->DestinationOffset = 0.f;
    Pawn->NextPathRadius = 0.f;
    Focus = ViewFocus;
    Pawn->setMoveTimer(moveDir);
    StateFrame->LatentAction = AI_PollMoveTo;
    Destination = NewDestination;
    if (!Focus)
        FocalPoint = Destination;
    CurrentPath = nullptr;
    NextRoutePath = nullptr;
    bAdjusting = 0;
    Pawn->SerpentineTime = 999.f;
    Pawn->SerpentineDist = 0.f;
    AdjustLoc = Destination;
    bAdvancedTactics = 0;
    Pawn->moveToward(Destination, nullptr);
}

// 82398a90
void AController::execPollMoveTo(FFrame& Stack, RESULT_DECL)
{
    if (!Pawn || (MoveTimer < 0.f && Pawn->Physics != PHYS_Falling)) {
        StateFrame->LatentAction = 0;
        return;
    }
    if (bAdjusting)
        bAdjusting = !Pawn->moveToward(AdjustLoc, nullptr);
    if (!bAdjusting && (!Pawn || Pawn->moveToward(Destination, nullptr))) {
        StateFrame->LatentAction = 0;
        return;
    }
    PostPollMove();
}

// 8239a0f0
void AController::execPollFinishRotation(FFrame& Stack, RESULT_DECL)
{
    if (!Pawn || Pawn->ReachedDesiredRotation())
        StateFrame->LatentAction = 0;
}

// 822a3720
void AController::execFinishRotation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StateFrame->LatentAction = AI_PollFinishRotation;
}

// 822a4328
void AController::execStopLatentExecution(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StateFrame->LatentAction = 0;
    LatentFloat = -1.f;
}

// 822a4278
void AController::execInLatentExecution(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(LatentActionNumber);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = StateFrame->LatentAction == LatentActionNumber;
}

// 822a41f8
void AController::execEndClimbLadder(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    EndClimbLadder();
}

// 822a4138
void AController::execPickWallAdjust(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, HitNormal);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Pawn ? Pawn->PickWallAdjust(HitNormal, nullptr) : 0;
}

// 822a4090
void AController::execActorReachable(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, anActor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ActorReachable(anActor);
}

// 822a3fc0
void AController::execPointReachable(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, aPoint);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Pawn ? Pawn->pointReachable(aPoint) : 0;
}

// 822a3df0
void AController::execFindPathToIntercept(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, P);
    P_GET_OBJECT(AActor, InRouteGoal);
    P_GET_UBOOL_OPTX(bWeightDetours, 0);
    P_GET_OPTX(FLOAT, MaxPathLength, 0.f);
    P_GET_UBOOL_OPTX(bReturnPartial, 0);
    P_FINISH;
    *static_cast<AActor**>(Result) = FindPathToIntercept(P, InRouteGoal, bWeightDetours, MaxPathLength, bReturnPartial);
}

// 822a3cf8
void AController::execFindRandomDest(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ANavigationPoint* found = nullptr;
    if (Pawn) {
        bPreparingMove = 0;
        if (Pawn->findPathToward(nullptr, FVector{}, RandomDestinationWeight, 0.f, 0, 1e7f, 0) > 0.f)
            found = Cast<ANavigationPoint>(RouteGoal);
    }
    *static_cast<ANavigationPoint**>(Result) = found;
}

// 822a3ac0
void AController::execFindPathTowardNearest(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, GoalClass);
    P_GET_UBOOL_OPTX(bWeightDetours, 0);
    P_GET_OPTX(FLOAT, MaxPathLength, 0.f);
    P_GET_UBOOL_OPTX(bReturnPartial, 0);
    P_FINISH;
    AActor* found = nullptr;
    if (GoalClass && Pawn) {
        ANavigationPoint* goal = nullptr;
        for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint)
            if (nav->Class == GoalClass) {
                nav->bTransientEndPoint = 1;
                goal = nav;
            }
        if (goal)
            found = FindPath(FVector{}, goal, bWeightDetours, MaxPathLength, bReturnPartial);
    }
    *static_cast<AActor**>(Result) = found;
}

// 822a38e8
void AController::execFindPathToward(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, anActor);
    P_GET_UBOOL_OPTX(bWeightDetours, 0);
    P_GET_OPTX(FLOAT, MaxPathLength, 0.f);
    P_GET_UBOOL_OPTX(bReturnPartial, 0);
    P_FINISH;
    *static_cast<AActor**>(Result) = anActor ? FindPath(FVector{}, anActor, bWeightDetours, MaxPathLength, bReturnPartial) : nullptr;
}

// 822a3798
void AController::execFindPathTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, aPoint);
    P_GET_OPTX(FLOAT, MaxPathLength, 0.f);
    P_GET_UBOOL_OPTX(bReturnPartial, 0);
    P_FINISH;
    *static_cast<AActor**>(Result) = FindPath(aPoint, nullptr, 0, MaxPathLength, bReturnPartial);
}

// 822a34d8
void AController::execPickTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, TargetClass);
    P_GET_FLOAT_REF(bestAim);
    P_GET_FLOAT_REF(bestDist);
    P_GET_STRUCT(FVector, FireDir);
    P_GET_STRUCT(FVector, projStart);
    P_GET_FLOAT(MaxRange);
    P_FINISH;
    *static_cast<APawn**>(Result) = PickTarget(TargetClass, *bestAim, *bestDist, FireDir, projStart, MaxRange);
}

// 822a33b8
void AController::execCanSeeByPoints(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, ViewLocation);
    P_GET_STRUCT(FVector, TestLocation);
    P_GET_STRUCT(FRotator, ViewRotation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanSeeByPoints(ViewLocation, TestLocation, ViewRotation);
}

// 822a3300
void AController::execCanSee(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, Other);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanSee(Other);
}

// 822a3240: this game has no distance fog that hides pawns
void AController::execBeyondFogDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, ViewPoint);
    P_GET_STRUCT(FVector, OtherPoint);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 0;
}

// 822a3150
void AController::execRouteCache_RemoveIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(Index);
    P_GET_INT_OPTX(Count, 1);
    P_FINISH;
    RouteCache_RemoveIndex(Index, Count);
}

// 822a30a8
void AController::execRouteCache_RemoveItem(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ANavigationPoint, Nav);
    P_FINISH;
    RouteCache_RemoveItem(Nav);
}

// 822a2fb8
void AController::execRouteCache_InsertItem(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ANavigationPoint, Nav);
    P_GET_INT_OPTX(idx, 0);
    P_FINISH;
    RouteCache_InsertItem(Nav, idx);
}

// 822a2f10
void AController::execRouteCache_AddItem(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ANavigationPoint, Nav);
    P_FINISH;
    RouteCache_AddItem(Nav);
}

// 822a2e90
void AController::execRouteCache_Empty(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    RouteCache_Empty();
}

// 821cf6d8
void AController::execIsLocalPlayerController(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = LocalPlayerController();
}
