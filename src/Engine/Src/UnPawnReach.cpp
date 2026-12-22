// tests whether a pawn can get straight to a point or an actor: at the goal, tried walks, flights, swims and jumps.
#include "UnMemStack.h"
#include "UnNavigation.h"

// 82320918
FVector AActor::GetCylinderExtent() const
{
    if (const UCylinderComponent* cylinder = Cast<UCylinderComponent>(CollisionComponent))
        return MakeVector(cylinder->CollisionRadius, cylinder->CollisionRadius, cylinder->CollisionHeight);
    return MakeVector(0.f, 0.f, 0.f);
}

// 82320978
void AActor::GetBoundingCylinder(FLOAT& collisionRadius, FLOAT& collisionHeight)
{
    const FBox box = GetComponentsBoundingBox(0);
    const FLOAT x = (box.Max.X - box.Min.X) * 0.5f;
    const FLOAT y = (box.Max.Y - box.Min.Y) * 0.5f;
    collisionHeight = (box.Max.Z - box.Min.Z) * 0.5f;
    collisionRadius = std::sqrt(x * x + y * y);
}

// 82399a60
FVector AActor::GetDestination(AController* c) { return Location; }

// 823909e0
UBOOL AActor::TouchReachSucceeded(APawn* p, const FVector& testPosition)
{
    if (!bCollideActors || !p->bCollideActors)
        return 0;
    if (testPosition == p->Location) {
        if (p->Base == this)
            return 1;
        for (INT i = 0; i < Touching.Num(); i++)
            if (Touching(i) == p)
                return 1;
        return 0;
    }
    const UCylinderComponent* cylinder = Cast<UCylinderComponent>(CollisionComponent);
    if (!cylinder || (bBlockActors && cylinder->BlockActors))
        return 0;
    return Square(Location.Z - testPosition.Z) < Square(p->CylinderComponent->CollisionHeight + cylinder->CollisionHeight)
        && Square(Location.X - testPosition.X) + Square(Location.Y - testPosition.Y)
            < Square(p->CylinderComponent->CollisionRadius + cylinder->CollisionRadius);
}

// 82390900
UBOOL AActor::ReachedBy(APawn* p, const FVector& testPosition, const FVector& dest)
{
    if (TouchReachSucceeded(p, testPosition))
        return 1;
    FLOAT radius, height;
    GetBoundingCylinder(radius, height);
    if (!bBlockActors && HasBegunPlay())
        radius = 0.f;
    return p->ReachThresholdTest(testPosition, dest, this, height, height, radius);
}

// 82390bc0
UBOOL APawn::ReachedDestination(const FVector& testPosition, const FVector& dest, AActor* goalActor)
{
    // on the way around something the point itself counts
    if (goalActor && (!Controller || !Controller->bAdjusting))
        return goalActor->ReachedBy(this, testPosition, dest);
    return ReachThresholdTest(testPosition, dest, nullptr, 0.f, 0.f, 0.f);
}

// 82390b40
UBOOL APawn::ReachedDestination(AActor* goal) { return goal && ReachedDestination(Location, goal->GetDestination(Controller), goal); }

// 82390c30
UBOOL APawn::ReachedPoint(FVector point, AActor* newAnchor)
{
    if (!ReachedDestination(Location, point, nullptr))
        return 0;
    if (ANavigationPoint* nav = Cast<ANavigationPoint>(newAnchor))
        SetAnchor(nav);
    return 1;
}

// 82390cc8
UBOOL APawn::ReachThresholdTest(
    const FVector& testPosition, const FVector& dest, AActor* goalActor, FLOAT upThreshold, FLOAT downThreshold, FLOAT radius)
{
    const FLOAT defaultHeight = static_cast<APawn*>(Class->GetDefaultObject())->CylinderComponent->CollisionHeight;
    const FVector offset = dest - testPosition;
    radius += CylinderComponent->CollisionRadius;
    downThreshold += CylinderComponent->CollisionHeight;
    upThreshold = defaultHeight * 2.f + upThreshold - CylinderComponent->CollisionHeight;
    if (goalActor)
        radius += DestinationOffset;

    if (!bCanStrafe && (Physics == PHYS_Flying || Physics == PHYS_Swimming) && Dot(Velocity, offset) < 0.f) {
        // flew past it
        radius *= 2.f;
        downThreshold *= 2.f;
        upThreshold *= 2.f;
    } else if (Physics == PHYS_RigidBody) {
        if (goalActor) {
            FLOAT goalRadius, goalHeight;
            goalActor->GetBoundingCylinder(goalRadius, goalHeight);
            upThreshold = upThreshold - goalHeight >= 0.f ? upThreshold : goalHeight;
        }
        const FLOAT height = CylinderComponent->CollisionHeight;
        upThreshold = upThreshold - height >= 0.f ? upThreshold : height;
        downThreshold = height * 3.f - downThreshold >= 0.f ? height * 3.f : downThreshold;
    }

    if (offset.X * offset.X + offset.Y * offset.Y > radius * radius)
        return 0;
    const FLOAT zDiff = std::fabs(offset.Z);
    const FLOAT zLimit = offset.Z > 0.f ? upThreshold : downThreshold;
    if (!(zDiff > zLimit))
        return 1;
    if (zDiff > zLimit * 2.f)
        return 0;

    // a slope puts the pawn above or below the goal
    FCheckResult hit;
    FLOAT height = offset.Z;
    if (offset.Z < 0.f && CylinderComponent->CollisionRadius > CylinderComponent->CollisionHeight) {
        const FLOAT size = CylinderComponent->CollisionHeight;
        GWorld->SingleLineCheck(
            hit, this, MakeVector(testPosition.X, testPosition.Y, testPosition.Z - size), testPosition, TRACE_World, MakeVector(size, size, size));
        if (!(hit.Time < 1.f))
            return 0;
        height = dest.Z - hit.Location.Z;
    } else {
        GWorld->SingleLineCheck(hit, this, MakeVector(testPosition.X, testPosition.Y, testPosition.Z - 6.f), testPosition, TRACE_World,
            MakeVector(CylinderComponent->CollisionRadius, CylinderComponent->CollisionRadius, CylinderComponent->CollisionHeight));
        if (!(hit.Normal.Z < 0.95f) || hit.Normal.Z < WalkableFloorZ)
            return 0;
    }
    const FLOAT slope = std::sqrt(1.f / (hit.Normal.Z * hit.Normal.Z) - 1.f);
    if (height < 0.f && height * -1.f < CylinderComponent->CollisionRadius * slope + defaultHeight)
        return 1;
    FLOAT goalRadius, goalHeight;
    if (goalActor)
        goalActor->GetBoundingCylinder(goalRadius, goalHeight);
    else
        goalRadius = static_cast<ANavigationPoint*>(ANavigationPoint::StaticClass()->GetDefaultObject())->CylinderComponent->CollisionRadius;
    return CylinderComponent->CollisionRadius < goalRadius
        && height < (goalRadius + 15.f - CylinderComponent->CollisionRadius) * slope + defaultHeight;
}

// 82391f80
FVector APawn::GetDefaultCollisionSize()
{
    const APawn* pawn = HasBegunPlay() ? static_cast<APawn*>(Class->GetDefaultObject()) : this;
    if (!pawn->CylinderComponent)
        return MakeVector(0.f, 0.f, 0.f);
    return MakeVector(pawn->CylinderComponent->CollisionRadius, pawn->CylinderComponent->CollisionRadius, pawn->CylinderComponent->CollisionHeight);
}

// the volume path node the pawn is at reaches all that is inside of it
static UBOOL IsInAnchorVolume(APawn* pawn, AActor* other)
{
    if (!pawn->bCanFly || !pawn->ValidAnchor())
        return 0;
    const AVolumePathNode* node = Cast<AVolumePathNode>(pawn->Anchor);
    return node && std::fabs(other->Location.Z - node->Location.Z) < node->CylinderComponent->CollisionHeight
        && Square(other->Location.Y - node->Location.Y) + Square(other->Location.X - node->Location.X)
            < Square(node->CylinderComponent->CollisionRadius);
}

// 8238f428
UBOOL APawn::actorReachable(AActor* other, UBOOL bKnowVisible, UBOOL bNoAnchorCheck)
{
    if (!other || other->bDeleteMe || (other->Physics == PHYS_Flying && !bCanFly))
        return 0;
    if (IsInAnchorVolume(this, other))
        return 1;

    const INT radius = static_cast<INT>(CylinderComponent->CollisionRadius);
    const INT height = static_cast<INT>(CylinderComponent->CollisionHeight);
    const INT maxFallSpeed = static_cast<INT>(AIMaxFallSpeedFactor * MaxFallSpeed);
    if (!bNoAnchorCheck) {
        if (ANavigationPoint* nav = Cast<ANavigationPoint>(other)) {
            if (ReachedDestination(Location, other->Location, nav)) {
                SetAnchor(nav);
                return 1;
            }
            // between path nodes only the network counts
            if (ValidAnchor()) {
                UReachSpec* path = Anchor->GetReachSpecTo(nav);
                return path && !path->End.Nav->bSpecialMove && Supports(path, radius, height, calcMoveFlags(), maxFallSpeed)
                    && path->CostFor(this) < BlockedPathCost;
            }
        } else if (ValidAnchor()) {
            const FBox box = other->GetComponentsBoundingBox(0);
            const INT moveFlags = calcMoveFlags();
            for (INT i = 0; i < Anchor->PathList.Num(); i++) {
                UReachSpec* path = Anchor->PathList(i);
                if (!path || !path->NavOctreeObject || !path->End.Nav || path->End.Nav->bSpecialMove
                    || !Supports(path, radius, height, moveFlags, maxFallSpeed) || path->CostFor(this) >= BlockedPathCost)
                    continue;
                if (Intersects(static_cast<FNavigationOctreeObject*>(path->NavOctreeObject)->BoundingBox, box) && !path->NavigationOverlapCheck(box))
                    return 1;
            }
        }
    }

    const FVector offset = other->Location - Location;
    if (HasBegunPlay()) {
        if (offset.Y * offset.Y + offset.X * offset.X > MaxPathTestDistSq)
            return 0;
        if (other->PhysicsVolume) {
            if (other->PhysicsVolume->bWaterVolume ? !bCanSwim : !bCanFly && !bCanWalk)
                return 0;
            if (other->PhysicsVolume->WillHurt(this))
                return 0;
        }
    }
    if (!bKnowVisible) {
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, other->Location, MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight), TRACE_StaticSight);
        if (hit.Time != 1.f && hit.Actor != other)
            return 0;
    }
    if (const APawn* pawn = other->GetAPawn()) {
        const FLOAT far = CylinderComponent->CollisionRadius * 1.5f;
        const FLOAT reach = far - MeleeRange >= 0.f ? MeleeRange : far;
        const FLOAT distance = pawn->CylinderComponent->CollisionRadius + reach + CylinderComponent->CollisionRadius;
        if (!(SizeSquared(offset) > distance * distance))
            return 1;
    }

    const FVector savedLocation = Location;
    FVector dest = other->Location;
    if (other->Physics == PHYS_Falling) {
        // goes for the floor below
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, MakeVector(dest.X, dest.Y, dest.Z - 400.f), other->Location, TRACE_World);
        if (hit.Time == 1.f)
            return 0;
        dest = MakeVector(hit.Location.X, hit.Location.Y, hit.Location.Z + (CylinderComponent->CollisionRadius + MaxStepHeight));
        if (!GWorld->FarMoveActor(this, dest, 1))
            return 0;
        dest = Location;
        GWorld->FarMoveActor(this, savedLocation, 1, 1);
        FCheckResult sightHit;
        GWorld->SingleLineCheck(sightHit, this, dest, MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight), TRACE_World);
        if (sightHit.Time != 1.f && sightHit.Actor != other)
            return 0;
    } else {
        FLOAT otherRadius, otherHeight;
        other->GetBoundingCylinder(otherRadius, otherHeight);
        if ((CylinderComponent->CollisionRadius > otherRadius || CylinderComponent->CollisionHeight > otherHeight)
            && GWorld->FarMoveActor(this, dest, 1)) {
            dest = Location;
            GWorld->FarMoveActor(this, savedLocation, 1, 1);
        }
    }
    return Reachable(dest, other);
}

// 8238fce8
UBOOL APawn::pointReachable(FVector point, UBOOL bKnowVisible)
{
    if (HasBegunPlay() && Square(point.Y - Location.Y) + Square(point.X - Location.X) > MaxPathTestDistSq)
        return 0;
    if (!bKnowVisible) {
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, point, MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight), TRACE_StaticSight);
        if (hit.Actor)
            return 0;
    }
    const FVector savedLocation = Location;
    if (GWorld->FarMoveActor(this, point, 1)) {
        point = Location;
        GWorld->FarMoveActor(this, savedLocation, 1, 1);
    }
    return Reachable(point, nullptr);
}

// 82390310
UBOOL APawn::Reachable(FVector point, AActor* goalActor)
{
    if (PhysicsVolume->bWaterVolume)
        return swimReachable(point, Location, 0, goalActor);
    if (PhysicsVolume->IsA(ALadderVolume::StaticClass()))
        return ladderReachable(point, Location, 0, goalActor);
    switch (Physics) {
    case PHYS_Walking:
    case PHYS_Swimming:
    case PHYS_Ladder:
    case PHYS_Falling:
        return walkReachable(point, Location, 0, goalActor);
    case PHYS_Flying:
        return flyReachable(point, Location, 0, goalActor);
    case PHYS_Spider:
        return spiderReachable(point, Location, 0, goalActor);
    }

    FCheckResult hit;
    FVector size = GetDefaultCollisionSize();
    size.Z = 1.f;
    const FVector end = SafeNormal(Location - point) * size.X + point;
    if (!GWorld->SingleLineCheck(hit, this, end, Location, TRACE_StaticSight, size))
        return 0;
    if (bCanFly)
        return 1;
    FLOAT height = CylinderComponent->CollisionHeight;
    if (goalActor) {
        FLOAT goalRadius, goalHeight;
        goalActor->GetBoundingCylinder(goalRadius, goalHeight);
        height += goalHeight;
    }
    return !GWorld->SingleLineCheck(hit, this, MakeVector(end.X, end.Y, end.Z - height), end, TRACE_StaticSight, size)
        && !(hit.Normal.Z < WalkableFloorZ);
}

// 823910f8
UBOOL APawn::ladderReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor)
{
    if (OnLadder && goalActor && (goalActor->Physics == PHYS_Ladder || goalActor->IsA(ALadder::StaticClass()))) {
        const ALadderVolume* goalLadder = nullptr;
        if (const ALadder* ladder = Cast<ALadder>(goalActor))
            goalLadder = ladder->MyLadder;
        else if (const APawn* pawn = goalActor->GetAPawn())
            goalLadder = pawn->OnLadder;
        if (goalLadder == OnLadder)
            return bCanClimbLadders;
    }
    return walkReachable(dest, start, 0, goalActor);
}

// 823911e8
UBOOL APawn::flyReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor)
{
    reachFlags |= R_FLY;
    UBOOL bSuccess = 0;
    FVector position = start;
    const FLOAT radius = CylinderComponent->CollisionRadius;
    const FLOAT stepSize = 200.f - radius >= 0.f ? 200.f : radius;
    INT ticks = HasBegunPlay() ? 100 : 10000;
    UBOOL bMoving = 1;
    while (bMoving && ticks >= 0) {
        const FVector direction = dest - position;
        INT result = TESTMOVE_HitGoal;
        if (!ReachedDestination(position, dest, goalActor))
            result = SizeSquared(direction) < stepSize * stepSize
                ? flyMove(direction, position, goalActor, MINMOVETHRESHOLD * 2.f)
                : flyMove(SafeNormal(direction) * stepSize, position, goalActor, MINMOVETHRESHOLD);
        if (result == TESTMOVE_HitGoal) {
            bSuccess = 1;
            bMoving = 0;
        } else {
            bMoving = result != TESTMOVE_Stopped;
            if (bMoving) {
                APhysicsVolume* volume = GWorld->GetWorldInfo()->GetPhysicsVolume(position, this, 0);
                if (volume->bWaterVolume) {
                    bMoving = 0;
                    if (bCanSwim && !volume->WillHurt(this)) {
                        reachFlags = swimReachable(dest, position, reachFlags, goalActor);
                        bSuccess = reachFlags;
                    }
                }
            }
        }
        ticks--;
    }
    return bSuccess ? reachFlags : 0;
}

// 823914a8
UBOOL APawn::swimReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor)
{
    reachFlags |= R_SWIM;
    UBOOL bSuccess = 0;
    FVector position = start;
    const FVector size = GetDefaultCollisionSize();
    const FLOAT stepSize = 200.f - size.X >= 0.f ? 200.f : size.X;
    INT ticks = HasBegunPlay() ? 100 : 1000;
    UBOOL bMoving = 1;
    while (bMoving && ticks >= 0) {
        ticks--;
        const FVector direction = dest - position;
        if (ReachedDestination(position, dest, goalActor)) {
            bSuccess = 1;
            break;
        }
        INT result = SizeSquared(direction) < stepSize * stepSize
            ? swimMove(direction, position, goalActor, MINMOVETHRESHOLD * 2.f)
            : swimMove(SafeNormal(direction) * stepSize, position, goalActor, MINMOVETHRESHOLD);
        if (result == TESTMOVE_HitGoal) {
            bSuccess = 1;
            result = TESTMOVE_Stopped;
        }
        bMoving = result != TESTMOVE_Stopped;

        APhysicsVolume* volume = GWorld->GetWorldInfo()->GetPhysicsVolume(position, this, 0);
        if (volume->bWaterVolume && !bMoving && bCanWalk) {
            // tries to step out
            FCheckResult hit;
            TestMove(MakeVector(0.f, 0.f, MaxStepHeight), position, hit, size);
            volume = GWorld->GetWorldInfo()->GetPhysicsVolume(position, this, 0);
        }
        if (volume->bWaterVolume) {
            if (volume->WillHurt(this)) {
                bSuccess = 0;
                bMoving = 0;
            }
            continue;
        }
        bMoving = 0;
        if (bCanFly) {
            reachFlags = flyReachable(dest, position, reachFlags, goalActor);
            bSuccess = reachFlags;
        } else if (bCanWalk && dest.Z < MaxStepHeight + size.Z + position.Z) {
            const FLOAT climb = MaxStepHeight + size.Z;
            const FLOAT up = climb - (dest.Z - position.Z) >= 0.f ? climb : dest.Z - position.Z;
            FCheckResult hit;
            TestMove(MakeVector(0.f, 0.f, up), position, hit, size);
            if (hit.Time == 1.f) {
                bSuccess = flyReachable(dest, position, reachFlags, goalActor);
                reachFlags = R_WALK;
            }
        }
    }
    return bSuccess ? reachFlags : 0;
}

// 82392040
UBOOL APawn::walkReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor)
{
    return GroundReachable(dest, start, goalActor, 0);
}

// 82391928
UBOOL APawn::spiderReachable(const FVector& dest, const FVector& start, INT reachFlags, AActor* goalActor)
{
    return GroundReachable(dest, start, goalActor, 1);
}

INT APawn::GroundReachable(const FVector& dest, const FVector& start, AActor* goalActor, UBOOL bSpider)
{
    INT reachFlags = R_WALK;
    UBOOL bSuccess = 0;
    FVector position = start;
    const FVector size = !bSpider && bCanCrouch ? MakeVector(CrouchRadius, CrouchRadius, CrouchHeight) : GetDefaultCollisionSize();
    FLOAT stepSize = size.X;
    INT ticks = 1000;
    if (HasBegunPlay()) {
        ticks = 100;
        if (bJumpCapable)
            stepSize = 128.f - size.X >= 0.f ? 128.f : size.X;
    }
    // stays as it is when the step size gets smaller
    const FLOAT nearDistSq = stepSize * stepSize;
    APhysicsVolume* currentVolume = GWorld->GetWorldInfo()->GetPhysicsVolume(position, this, 0);
    FCheckResult hit;

    // only the height is scaled, also on a wall
    const FLOAT dropHeight = size.Z * 0.5f + MaxStepHeight + 4.f;
    FVector drop = MakeVector(0.f, 0.f, dropHeight * -1.f);
    if (bSpider && Physics == PHYS_Spider)
        drop = MakeVector(-Floor.X, -Floor.Y, dropHeight * -Floor.Z);
    if (!bSpider)
        TestMove(drop, position, hit, size);

    INT result = TESTMOVE_Moved;
    while (result == TESTMOVE_Moved && ticks >= 0) {
        if (ReachedDestination(position, dest, goalActor))
            return reachFlags;

        FVector direction = dest - position;
        direction.Z = 0.f;
        FLOAT threshold = MINMOVETHRESHOLD * 2.f;
        if (!(direction.Y * direction.Y + direction.X * direction.X < nearDistSq)) {
            direction = SafeNormal(direction) * stepSize;
            threshold = MINMOVETHRESHOLD;
        }
        result = walkMove(direction, position, size, hit, goalActor, threshold);

        if (result == TESTMOVE_Moved) {
            // the path builder notes where there is no floor below
            if (!HasBegunPlay()) {
                GWorld->SingleLineCheck(hit, this, position + drop, position, TRACE_StaticSight, size * 0.5f);
                if (hit.Time == 1.f)
                    reachFlags |= R_JUMP;
            }
        } else if (result == TESTMOVE_HitGoal) {
            bSuccess = 1;
            result = TESTMOVE_Stopped;
        } else if (bCanFly) {
            reachFlags = flyReachable(dest, position, reachFlags, goalActor);
            bSuccess = reachFlags;
            result = TESTMOVE_Stopped;
        } else if (bJumpCapable) {
            reachFlags |= R_JUMP;
            if (result == TESTMOVE_Fell) {
                FVector jumpDest = dest;
                if (goalActor) {
                    FLOAT goalRadius, goalHeight;
                    goalActor->GetBoundingCylinder(goalRadius, goalHeight);
                    jumpDest.Z = jumpDest.Z - goalHeight + size.Z;
                }
                result = FindBestJump(jumpDest, position);
            } else if (result == TESTMOVE_Stopped) {
                result = FindJumpUp(direction, position);
                if (result == TESTMOVE_HitGoal) {
                    bSuccess = 1;
                    result = TESTMOVE_Stopped;
                }
            }
            if (HasSpecialReach())
                reachFlags |= R_SPECIAL;
        } else if (result == TESTMOVE_Fell && stepSize > MaxStepHeight) {
            // goes on with smaller steps
            stepSize = MaxStepHeight;
            result = TESTMOVE_Moved;
        }

        APhysicsVolume* volume = GWorld->GetWorldInfo()->GetPhysicsVolume(position, this, 0);
        if (volume != currentVolume) {
            if (volume->WillHurt(this)) {
                bSuccess = 0;
                result = TESTMOVE_Stopped;
            } else if (volume->bWaterVolume) {
                result = TESTMOVE_Stopped;
                if (bCanSwim) {
                    reachFlags = swimReachable(dest, position, reachFlags, goalActor);
                    bSuccess = reachFlags;
                }
            } else if (bCanClimbLadders && goalActor && goalActor->PhysicsVolume == volume && volume->IsA(ALadderVolume::StaticClass())) {
                bSuccess = 1;
                result = TESTMOVE_Stopped;
            }
        }
        currentVolume = volume;
        ticks--;
    }
    return bSuccess ? reachFlags : 0;
}

// 82393740: the step ran into the goal. a path node that blocks cannot be reached that way
INT APawn::HitGoal(AActor* goalActor)
{
    return goalActor->IsA(ANavigationPoint::StaticClass()) && goalActor->bBlockActors ? TESTMOVE_Stopped : TESTMOVE_HitGoal;
}

// 823937b8
void APawn::TestMove(const FVector& delta, FVector& currentPosition, FCheckResult& hit, const FVector& collisionExtent)
{
    GWorld->SingleLineCheck(hit, this, currentPosition + delta, currentPosition, TRACE_ReachTest, collisionExtent);
    currentPosition = hit.Actor ? hit.Location : currentPosition + delta;
}

// 823938a8
INT APawn::walkMove(
    FVector delta, FVector& currentPosition, const FVector& collisionExtent, FCheckResult& hit, AActor* goalActor, FLOAT threshold)
{
    const FVector start = currentPosition;
    delta.Z = 0.f;
    const FVector gravityDir = Physics == PHYS_Spider ? MakeVector(-Floor.X, -Floor.Y, -Floor.Z) : MakeVector(0.f, 0.f, -1.f);
    const FVector down = gravityDir * MaxStepHeight;
    // too steep to stand on
    const auto isSteep = [&] {
        return (gravityDir.Z < 0.f && hit.Normal.Z < WalkableFloorZ) || (gravityDir.Z > 0.f && hit.Normal.Z > -WalkableFloorZ);
    };

    TestMove(delta, currentPosition, hit, collisionExtent);
    if (goalActor && hit.Actor == goalActor)
        return HitGoal(goalActor);
    const FVector stopLocation = hit.Location;
    if (hit.Time < 1.f) {
        // steps up, goes on and comes down again
        delta = delta * (1.f - hit.Time);
        TestMove(down * -1.f, currentPosition, hit, collisionExtent);
        TestMove(delta, currentPosition, hit, collisionExtent);
        if (goalActor && hit.Actor == goalActor)
            return HitGoal(goalActor);
        TestMove(down, currentPosition, hit, collisionExtent);
        if (hit.Time < 1.f && isSteep()) {
            currentPosition = stopLocation;
            return TESTMOVE_Stopped;
        }
    }

    const FVector ledge = currentPosition;
    TestMove(gravityDir * (MaxStepHeight + 2.f), currentPosition, hit, collisionExtent);
    if (hit.Time == 1.f || isSteep()) {
        currentPosition = ledge;
        return TESTMOVE_Fell;
    }
    if (goalActor && hit.Actor == goalActor)
        return HitGoal(goalActor);
    return SizeSquared(currentPosition - start) < threshold * threshold ? TESTMOVE_Stopped : TESTMOVE_Moved;
}

// 82393c10
INT APawn::flyMove(FVector delta, FVector& currentPosition, AActor* goalActor, FLOAT threshold)
{
    // from where the pawn is, the tried position does not count
    const FVector start = Location;
    const FVector size = GetDefaultCollisionSize();
    FCheckResult hit;
    TestMove(delta, currentPosition, hit, size);
    if (goalActor && hit.Actor == goalActor)
        return HitGoal(goalActor);
    if (hit.Time < 1.f) {
        delta = delta * (1.f - hit.Time);
        TestMove(MakeVector(0.f, 0.f, MaxStepHeight), currentPosition, hit, size);
        TestMove(delta, currentPosition, hit, size);
        if (goalActor && hit.Actor == goalActor)
            return HitGoal(goalActor);
    }
    return SizeSquared(currentPosition - start) < threshold * threshold ? TESTMOVE_Stopped : TESTMOVE_Moved;
}

// 82393e18
INT APawn::swimMove(FVector delta, FVector& currentPosition, AActor* goalActor, FLOAT threshold)
{
    const FVector start = currentPosition;
    const FVector size = GetDefaultCollisionSize();
    FCheckResult hit;
    TestMove(delta, currentPosition, hit, size);
    if (goalActor && hit.Actor == goalActor)
        return HitGoal(goalActor);
    if (!PhysicsVolume->bWaterVolume) {
        // came out of the water, back to its surface
        const FVector surface = findWaterLine(start, currentPosition);
        if (surface != currentPosition)
            TestMove(surface - currentPosition, currentPosition, hit, size);
        return TESTMOVE_Stopped;
    }
    if (hit.Time < 1.f) {
        delta = delta * (1.f - hit.Time);
        TestMove(MakeVector(0.f, 0.f, MaxStepHeight), currentPosition, hit, size);
        TestMove(delta, currentPosition, hit, size);
        if (goalActor && hit.Actor == goalActor)
            return HitGoal(goalActor);
    }
    return SizeSquared(currentPosition - start) < threshold * threshold ? TESTMOVE_Stopped : TESTMOVE_Moved;
}

// 823c6320
FVector APawn::findWaterLine(FVector start, FVector end)
{
    FMemMark mark(GMem);
    for (FCheckResult* hit = GWorld->MultiLineCheck(GMem, start, end, MakeVector(0.f, 0.f, 0.f), TRACE_World | TRACE_Volumes, this); hit; hit = hit->Next) {
        if (IsOwnedBy(hit->Actor))
            continue;
        if (hit->Actor->bWorldGeometry)
            break;
        const APhysicsVolume* volume = hit->Actor->GetAPhysicsVolume();
        if (volume && volume->bWaterVolume) {
            // a little to the side the pawn is not on
            const FVector direction = SafeNormal(start - end) * 0.1f;
            const FVector surface = volume == PhysicsVolume ? hit->Location + direction : hit->Location - direction;
            mark.Pop();
            return surface;
        }
    }
    mark.Pop();
    return end;
}

// 823926c0
INT APawn::FindJumpUp(FVector direction, FVector& currentPosition)
{
    FVector start = currentPosition;
    const FVector size = GetDefaultCollisionSize();
    FCheckResult hit;
    TestMove(MakeVector(0.f, 0.f, MaxJumpHeight - MaxStepHeight), currentPosition, hit, size);
    const INT result = walkMove(direction, currentPosition, size, hit, nullptr, MINMOVETHRESHOLD);
    start.Z = currentPosition.Z;
    if (result == TESTMOVE_Stopped) {
        currentPosition = start;
        return result;
    }
    TestMove(MakeVector(0.f, 0.f, MaxJumpHeight * -1.f), currentPosition, hit, size);
    if (Square(start.X - currentPosition.X) + Square(start.Y - currentPosition.Y) < MINMOVETHRESHOLD * MINMOVETHRESHOLD)
        return TESTMOVE_Stopped;
    return result;
}

// 82392e48
UBOOL APawn::SuggestJumpVelocity(FVector& jumpVelocity, FVector destination, FVector start)
{
    const FVector offset = destination - start;
    const FLOAT distance = std::sqrt(offset.Y * offset.Y + offset.X * offset.X);
    if (distance == 0.f || !(JumpZ > 0.f)) {
        jumpVelocity = MakeVector(0.f, 0.f, JumpZ);
        return 0;
    }
    const FLOAT gravityZ = GetGravityZ();
    const FLOAT time = distance / GroundSpeed;
    const FLOAT minJump = JumpZ * 0.25f;
    FLOAT speed = GroundSpeed;
    FLOAT upSpeed = offset.Z / time - time * gravityZ;
    if (upSpeed < minJump && offset.Z < 0.f) {
        // a small hop down, slower over the ground
        const FLOAT fallTime = (minJump * -1.f - std::sqrt(minJump * minJump + gravityZ * offset.Z * 4.f)) / (gravityZ * 2.f);
        speed = distance / fallTime;
        upSpeed = minJump;
    }
    const UBOOL bReaches = !(upSpeed > JumpZ);
    const FLOAT scale = 1.f / distance;
    jumpVelocity = MakeVector(offset.X * speed * scale, offset.Y * speed * scale, bReaches ? upSpeed : JumpZ);
    return bReaches;
}

// 82393008
INT APawn::FindBestJump(FVector dest, FVector& currentPosition)
{
    FVector velocity;
    SuggestJumpVelocity(velocity, dest, currentPosition);
    const FVector start = currentPosition;
    const FVector size = GetDefaultCollisionSize();
    const FLOAT distance = std::sqrt(SizeSquared(currentPosition - dest));
    if (distance < size.X) {
        currentPosition = dest;
        return TESTMOVE_Moved;
    }

    // follows the arc of the jump in steps, times are parts of the whole
    const FLOAT radiusPart = CylinderComponent->CollisionRadius / distance;
    const FLOAT step = 0.03f - radiusPart >= 0.f ? 0.03f : radiusPart;
    const FLOAT totalTime = distance / GroundSpeed;
    const FVector planeVelocity = MakeVector(velocity.X, velocity.Y, 0.f);
    AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    FCheckResult hit;
    FVector from = currentPosition;
    FVector to = currentPosition;
    FLOAT part = 0.f;
    FLOAT fallSpeed;
    for (;;) {
        APhysicsVolume* volume = worldInfo->GetPhysicsVolume(from, nullptr, 0);
        const FLOAT time = (part + step) * totalTime;
        fallSpeed = volume->GetGravityZ() * time * time;
        to = currentPosition + velocity * time;
        to.Z += fallSpeed;
        if (fallSpeed < MaxFallSpeed * AIMaxFallSpeedFactor * -1.f) {
            currentPosition = start;
            return TESTMOVE_Stopped;
        }
        if (volume->bWaterVolume)
            break;
        if (!GWorld->SingleLineCheck(hit, this, to, from, TRACE_AllBlocking, size)) {
            if (!(hit.Normal.Z < WalkableFloorZ)) {
                to = hit.Location;
                break;
            }
            // ran into a wall. on the way up it slides to the top of the jump and goes on over it
            FLOAT timeFalling = time;
            UBOOL bBlocked = 1;
            if (to.Z > from.Z) {
                const FLOAT gravityZ = volume->GetGravityZ();
                const FLOAT upSpeed = gravityZ * time + velocity.Z;
                const FLOAT timeUp = -(velocity.Z / gravityZ) - time;
                to = hit.Location;
                to.Z += gravityZ * timeUp * timeUp * 0.5f + upSpeed * timeUp;
                if (!GWorld->SingleLineCheck(hit, this, to, hit.Location, TRACE_AllBlocking, size))
                    to = hit.Location;
                from = to;
                to = to + planeVelocity * step;
                bBlocked = !GWorld->SingleLineCheck(hit, this, to, from, TRACE_AllBlocking, size);
                currentPosition = currentPosition - planeVelocity * timeUp;
                part += timeUp / totalTime;
                timeFalling = timeUp;
            }
            if (bBlocked) {
                // falls down along the wall, as far as the pawn may fall
                const FLOAT gravityZ = volume->GetGravityZ();
                const FLOAT fallTime = std::sqrt(std::fabs(MaxFallSpeed * AIMaxFallSpeedFactor / gravityZ)) - timeFalling;
                to = hit.Location;
                to.Z += gravityZ * fallTime * fallTime;
                GWorld->SingleLineCheck(hit, this, to, hit.Location, TRACE_AllBlocking, size);
                UBOOL bFailed = 0;
                if (hit.Time == 1.f || hit.Normal.Z < WalkableFloorZ)
                    bFailed = !worldInfo->GetPhysicsVolume(hit.Location, nullptr, 0)->bWaterVolume;
                to = hit.Location;
                if (bFailed) {
                    currentPosition = start;
                    return TESTMOVE_Stopped;
                }
                break;
            }
        }
        from = to;
        part += step;
    }
    SetMaxLandingVelocity(fallSpeed);
    currentPosition = to;
    return TESTMOVE_Moved;
}

// 823b5730
UBOOL UReachSpec::IsOnPath(const FVector& testLocation, FLOAT collisionRadius)
{
    const FLOAT radius = static_cast<FLOAT>(CollisionRadius);
    const FVector dir = SafeNormal(End.Nav->Location - Start->Location);
    // between the two ends, with the radius on both sides
    if (!(Dot(SafeNormal(Start->Location - dir * radius - testLocation), dir) < 0.f)
        || !(Dot(SafeNormal(End.Nav->Location + dir * radius - testLocation), dir) > 0.f))
        return 0;
    const FVector closest = Start->Location + dir * Dot(testLocation - Start->Location, dir);
    return !(SizeSquared(testLocation - closest) > Square(radius + collisionRadius));
}
