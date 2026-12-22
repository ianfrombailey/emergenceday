// controllers: the latent move to an actor, how the pawn turns on the way, and jumps over walls.
#include "UnNavigation.h"

// 82399988
UReachSpec* AController::PrepareForMove(ANavigationPoint* navTarget, UReachSpec* path)
{
    path->PrepareForMove(this);
    return path;
}

// 8239c858
UBOOL ANavigationPoint::eventSuggestMovePreparation(APawn* Other)
{
    struct {
        APawn* Other;
        UBOOL ReturnValue;
    } parms = {Other, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_SuggestMovePreparation), &parms);
    return parms.ReturnValue;
}

// 82324548
void AActor::eventTouch(AActor* Other, FVector HitLocation, FVector HitNormal)
{
    if (!IsProbing(NAME_Touch))
        return;
    struct {
        AActor* Other;
        FVector HitLocation;
        FVector HitNormal;
    } parms = {Other, HitLocation, HitNormal};
    ProcessEvent(FindFunctionChecked(ENGINE_Touch), &parms);
}

// 821a8978
FVector AController::DesiredDirection() { return Pawn->Velocity; }

// 8239c328
FVector AAIController::DesiredDirection() { return Destination - Pawn->Location; }

// 8239be20
void AController::PostBeginPlay()
{
    AActor::PostBeginPlay();
    if (!bDeleteMe) {
        AWorldInfo* worldInfo = GWorld->GetWorldInfo();
        NextController = worldInfo->ControllerList;
        worldInfo->ControllerList = this;
    }
}

// 8239b8a8
void AController::JumpOverWall(FVector wallNormal)
{
    FVector jumpDir = SafeNormal2D(DesiredDirection());
    if (wallNormal.Z != 0.f)
        wallNormal = SafeNormal2D(wallNormal);
    const FVector intoWall = wallNormal * -1.f;
    if (Dot(jumpDir, intoWall) > 0.8f) {
        jumpDir = intoWall;
    } else {
        const FVector velocity = DesiredDirection();
        if (std::sqrt(velocity.X * velocity.X + velocity.Y * velocity.Y) < Pawn->CylinderComponent->CollisionRadius * 6.f) {
            jumpDir = intoWall;
        } else if (CurrentPath && CurrentPath->Start) {
            // far off the path, and the wall is between the pawn and the path
            FVector closest;
            if (PointDistToLine(Pawn->Location, CurrentPathDir, CurrentPath->Start->Location, closest) > Pawn->CylinderComponent->CollisionRadius
                && Dot(SafeNormal(closest - Pawn->Location), intoWall) > 0.5f)
                jumpDir = intoWall;
        }
    }
    Pawn->Velocity = jumpDir * Pawn->GroundSpeed;
    Pawn->Acceleration = intoWall * Pawn->AccelRate;
    Pawn->Velocity.Z = Pawn->JumpZ;
    Pawn->SetPhysics(PHYS_Falling);
}

// 8239bee8
void AController::UpdatePawnRotation()
{
    if (Focus) {
        FocalPoint = Focus->Location;
        const ANavigationPoint* nav = Cast<ANavigationPoint>(Focus);
        if (nav && CurrentPath && CurrentPath->Start && MoveTarget == nav && Pawn->Velocity != MakeVector(0.f, 0.f, 0.f)) {
            // looks along the path, a glider has to look at where it goes
            if (Pawn->IsGlider())
                FocalPoint = bAdjusting ? AdjustLoc : Focus->Location;
            else
                FocalPoint = Pawn->Location + (Focus->Location - CurrentPath->Start->Location);
        }
    }
    Pawn->rotateToward(FocalPoint);
    Rotation = Pawn->Rotation;
}

static INT RoundToInt(FLOAT f) { return static_cast<INT>(std::floor(f + 0.5f)); }

// 8239c0b8
FRotator AController::SetRotationRate(FLOAT deltaTime)
{
    if (!Pawn || Pawn->IsHumanControlled())
        return MakeRotator(0, 0, 0);
    if (bForceDesiredRotation)
        Pawn->DesiredRotation = DesiredRotation;
    return MakeRotator(RoundToInt(RotationRate.Pitch * deltaTime), RoundToInt(RotationRate.Yaw * deltaTime), RoundToInt(RotationRate.Roll * deltaTime));
}

// keeps the pawn in a lane of its own beside the others on the same path
static void ChoosePathLanes(AController* controller, ANavigationPoint* goal)
{
    const UReachSpec* path = controller->CurrentPath;
    const UReachSpec* reversePath = goal->GetReachSpecTo(controller->Pawn->Anchor);
    TArray<AController*> others;
    for (AController* c = controller->WorldInfo->ControllerList; c; c = c->NextController) {
        if (c == controller || !c->Pawn)
            continue;
        UBOOL bOnPath = 0;
        if (c->StateFrame->LatentAction == AI_PollMoveToward)
            bOnPath = (c->CurrentPath && (c->CurrentPath == path || c->CurrentPath == reversePath))
                || (c->NextRoutePath && (c->NextRoutePath == path || c->NextRoutePath == reversePath));
        if (!bOnPath) {
            const FVector zero = MakeVector(0.f, 0.f, 0.f);
            bOnPath = c->Pawn->Velocity == zero && c->Pawn->Acceleration == zero && c->Pawn->Anchor == goal && c->Pawn->ValidAnchor();
        }
        if (bOnPath)
            AddUniqueItem(others, c);
    }
    if (!others.Num())
        return;

    controller->SetPathLane(static_cast<FLOAT>(path->CollisionRadius));
    FLOAT offset = controller->LaneOffset - controller->Pawn->CylinderComponent->CollisionRadius;
    for (INT i = 0; i < others.Num(); i++) {
        AController* other = others(i);
        if (i == others.Num() - 1)
            offset = -static_cast<FLOAT>(path->CollisionRadius);
        const FLOAT radius = other->Pawn->CylinderComponent->CollisionRadius;
        if (other->CurrentPath == reversePath || other->NextRoutePath == reversePath) {
            other->SetPathLane(radius - offset);
            offset = -other->LaneOffset;
        } else {
            other->SetPathLane(offset - radius);
            offset = other->LaneOffset;
        }
        offset -= radius;
    }
}

// flies or swims out of a volume path node over the point where the way to the goal leaves it
static void AdjustToVolumeExit(AController* controller)
{
    const AVolumePathNode* start = Cast<AVolumePathNode>(controller->CurrentPath->Start);
    if (!start)
        return;
    const FVector& destination = controller->Destination;
    const UCylinderComponent* cylinder = start->CylinderComponent;
    const FLOAT distance = std::sqrt(Square(start->Location.Y - destination.Y) + Square(start->Location.X - destination.X));
    if (!(std::fabs(start->Location.Z - destination.Z) > cylinder->CollisionHeight) && !(distance > cylinder->CollisionRadius))
        return;
    FVector from = start->Location;
    if (!Cast<AVolumePathNode>(controller->CurrentPath->End.Nav) && distance < cylinder->CollisionRadius && destination.Z < start->Location.Z)
        from = MakeVector(destination.X, destination.Y, start->Location.Z - cylinder->CollisionHeight + 10.f);
    FCheckResult hit;
    if (!start->CylinderComponent->LineCheck(hit, destination, from, MakeVector(0.f, 0.f, 0.f), 0)) {
        controller->AdjustLoc = hit.Location;
        controller->bAdjusting = 1;
    }
}

// 82398e50
void AController::execMoveToward(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, NewTarget);
    P_GET_OPTX(AActor*, ViewFocus, nullptr);
    P_GET_OPTX(FLOAT, DestinationOffset, 0.f);
    P_GET_UBOOL_OPTX(bUseStrafing, 0);
    P_GET_UBOOL_OPTX(bShouldWalk, Pawn ? Pawn->bIsWalking : 0);
    P_FINISH;
    if (!NewTarget || !Pawn)
        return;
    if (bShouldWalk != static_cast<UBOOL>(Pawn->bIsWalking))
        Pawn->eventSetWalking(bShouldWalk);
    const FVector moveDir = NewTarget->Location - Pawn->Location;
    Pawn->bReducedSpeed = 0;
    Pawn->DesiredSpeed = Pawn->MaxDesiredSpeed;
    MoveTarget = NewTarget;
    Focus = ViewFocus ? ViewFocus : NewTarget;
    if (NewTarget->GetAPawn())
        MoveTimer = 1.2f; // another pawn moves, looks again soon
    else
        Pawn->setMoveTimer(moveDir);
    Destination = MoveTarget->GetDestination(this);
    StateFrame->LatentAction = AI_PollMoveToward;
    AdjustLoc = Destination;
    bAdjusting = 0;
    Pawn->SerpentineTime = 999.f;
    Pawn->SerpentineDist = 0.f;

    // side steps only where a player can see them
    bAdvancedTactics = bUseStrafing
        && ((PlayerReplicationInfo && PlayerReplicationInfo->bHasFlag) || bForceStrafe || GWorld->GetWorldInfo()->NetMode != NM_Standalone
            || GWorld->GetWorldInfo()->TimeSeconds - Pawn->LastRenderTime < 5.f || bSoaking);
    LaneOffset = 0.f;
    bUsingPathLanes = 0;
    CurrentPath = nullptr;
    NextRoutePath = nullptr;

    FLOAT offset = 0.f;
    if (ANavigationPoint* nav = Cast<ANavigationPoint>(MoveTarget)) {
        if (Pawn->Anchor) {
            UReachSpec* path = Pawn->Anchor->GetReachSpecTo(nav);
            if (path && (Pawn->ValidAnchor() || path->IsOnPath(Pawn->Location, Pawn->GetCylinderExtent().X)))
                CurrentPath = path;
        }
        if (CurrentPath) {
            CurrentPath = PrepareForMove(nav, CurrentPath);
            if (CurrentPath) {
                NextRoutePath = GetNextRoutePath(nav);
                CurrentPathDir = SafeNormal(CurrentPath->End.Nav->Location - CurrentPath->Start->Location);
                if (nav->bSpecialMove)
                    nav->eventSuggestMovePreparation(Pawn);
                // the script may have stopped the move
                if (!MoveTarget)
                    return;
                Destination = MoveTarget->GetDestination(this);
                AdjustLoc = Destination;
                if (CurrentPath) {
                    if (Pawn->Physics == PHYS_Flying || Pawn->Physics == PHYS_Swimming)
                        AdjustToVolumeExit(this);
                    ChoosePathLanes(this, nav);
                }
            }
        } else if (nav->bSpecialMove) {
            nav->eventSuggestMovePreparation(Pawn);
        }

        if (!nav->bNeverUseStrafing && !nav->bForceNoStrafing) {
            if (CurrentPath)
                Pawn->InitSerpentine();
            if (nav != RouteGoal) {
                // does not have to come all the way to a node it only passes
                const FLOAT spare = Pawn->NextPathRadius - Pawn->CylinderComponent->CollisionRadius;
                offset = (appRand() * 9.155553e-06f + 0.7f) * (-spare >= 0.f ? 0.f : spare);
            }
        }
    }
    Pawn->DestinationOffset = DestinationOffset != 0.f ? DestinationOffset : offset;
    Pawn->NextPathRadius = 0.f;
    if (!bPreparingMove)
        Pawn->moveToward(Destination, MoveTarget);
}

// 8239c7e0
void AController::execPollMoveToward(FFrame& Stack, RESULT_DECL) { rePollMoveToward(); }

// 82399a80
void AController::rePollMoveToward()
{
    if (!MoveTarget || !Pawn || (MoveTimer < 0.f && Pawn->Physics != PHYS_Falling)) {
        StateFrame->LatentAction = 0;
        return;
    }
    if (bPreparingMove)
        return;
    if (bAdjusting)
        bAdjusting = !Pawn->moveToward(AdjustLoc, MoveTarget);
    if (!MoveTarget || !Pawn) {
        StateFrame->LatentAction = 0;
        return;
    }
    if (bAdjusting && Cast<AVolumePathNode>(MoveTarget)) {
        if (Pawn->ReachedDestination(Pawn->Location, MoveTarget->Location, MoveTarget)) {
            StateFrame->LatentAction = 0;
            return;
        }
        if (Dot(Pawn->Velocity, AdjustLoc - Pawn->Location) < 0.f)
            bAdjusting = 0;
    }
    if (bAdjusting)
        return;

    const FVector targetLocation = MoveTarget->GetDestination(this);
    Destination = targetLocation;
    FLOAT targetRadius, targetHeight;
    MoveTarget->GetBoundingCylinder(targetRadius, targetHeight);
    if (Pawn->Physics == PHYS_Flying) {
        if (const APawn* targetPawn = MoveTarget->GetAPawn()) {
            if (targetPawn->bStationary) {
                const FLOAT minHeight = Pawn->CylinderComponent->CollisionHeight * 2.5f;
                Destination.Z += (targetHeight - minHeight >= 0.f ? targetHeight : minHeight) * 2.f;
            } else {
                Destination.Z += targetHeight * 0.7f;
            }
        } else if (MoveTarget->IsA(ANavigationPoint::StaticClass()) && !MoveTarget->IsA(AVolumePathNode::StaticClass())) {
            if (MoveTarget->IsA(ALiftExit::StaticClass()) && CurrentPath && CurrentPath->Start->IsA(ALiftCenter::StaticClass())) {
                // straight up out of the lift
                Destination = MakeVector(Pawn->Location.X, Pawn->Location.Y, MoveTarget->Location.Z);
            } else if (Pawn->Location.Z < Destination.Z) {
                Destination.Z += Pawn->Location.Z > Destination.Z - targetHeight ? targetHeight : 500.f;
            }
        }
    } else if (Pawn->Physics == PHYS_Spider) {
        Destination = Destination - Pawn->Floor * targetRadius;
    }

    const FLOAT oldDesiredSpeed = Pawn->DesiredSpeed;
    if (Pawn->moveToward(Destination, MoveTarget)) {
        StateFrame->LatentAction = 0;
    } else if (MoveTarget && Pawn && Pawn->Physics == PHYS_Walking
        && Square(Pawn->Location.X - Destination.X) + Square(Pawn->Location.Y - Destination.Y) < Square(Pawn->CylinderComponent->CollisionRadius)) {
        // stands above or below the target. gives up when something is between
        MoveTimer -= Pawn->AvgPhysicsTime;
        if (Pawn->Location.Z - Destination.Z > Pawn->MaxStepHeight * 2.f + Pawn->CylinderComponent->CollisionRadius) {
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, Pawn, Destination, Pawn->Location, TRACE_StaticSight);
            if (hit.Time < 1.f && hit.Actor != MoveTarget)
                StateFrame->LatentAction = 0;
        }
    }

    if (!MoveTarget || !Pawn) {
        StateFrame->LatentAction = 0;
        return;
    }
    if (StateFrame->LatentAction)
        PostPollMove();
    Destination = targetLocation;
    if (MoveTarget->GetAPawn()) {
        Pawn->DesiredSpeed = oldDesiredSpeed;
        if (!Pawn->bCanSwim && MoveTarget->PhysicsVolume->bWaterVolume)
            MoveTimer = -1.f; // the target went into the water
    }
}
