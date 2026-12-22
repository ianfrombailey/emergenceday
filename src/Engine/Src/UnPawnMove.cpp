// pawns: one step of an AI move, turning, and the side steps of advanced tactics.
#include "UnNavigation.h"

// 8238f0d8: moves only where it looks, as a flyer or swimmer
UBOOL APawn::IsGlider() { return !bCanStrafe && (Physics == PHYS_Flying || Physics == PHYS_Swimming); }

// 823b3700
INT APawn::calcMoveFlags() { return bCanWalk + bCanFly * 2 + bCanSwim * 4 + bJumpCapable * 8; }

// 8238f110
void APawn::rotateToward(FVector focalPoint)
{
    if (bRollToDesired || Physics == PHYS_Spider)
        return;
    if (IsGlider())
        Acceleration = RotatorVector(Rotation) * AccelRate;

    FVector direction = focalPoint - Location;
    if (Physics == PHYS_Flying && Controller && Controller->MoveTarget && Controller->MoveTarget != Controller->Focus) {
        const FVector toTarget = Controller->MoveTarget->Location - Location;
        const FLOAT distance = std::sqrt(SizeSquared(toTarget));
        if (distance < 1200.f) {
            direction = direction * (1.f / distance);
            const FVector targetDirection = SafeNormal(toTarget);
            if (Dot(targetDirection, direction) < 0.9f) {
                Controller->Focus = Controller->MoveTarget;
                direction = targetDirection;
            }
        }
    }
    DesiredRotation = VectorRotation(direction);
    DesiredRotation.Yaw &= 0xffff;
    if (Physics == PHYS_Walking && !(Controller && Controller->MoveTarget && Controller->MoveTarget->GetAPawn()))
        DesiredRotation.Pitch = 0;
}

// 8238dae8
UBOOL APawn::moveToward(const FVector& dest, AActor* goalActor)
{
    if (!Controller)
        return 0;
    if (Controller->bAdjusting)
        goalActor = nullptr;
    FVector direction = dest - Location;
    const FLOAT zDiff = direction.Z;

    if (Physics == PHYS_Walking) {
        direction.Z = 0.f;
    } else if (Physics == PHYS_Falling) {
        // steers in the air when above the goal and falling to it, or in low gravity
        if (!(Velocity.Z < 0.f))
            return 0;
        if (!(zDiff < 0.f) && !(GetGravityZ() > GWorld->GetWorldInfo()->DefaultGravityZ * 0.9f))
            return 0;
        if (zDiff > 0.f) {
            if (zDiff > MaxJumpHeight * 2.f) {
                Controller->MoveTimer = -1.f;
                Controller->eventNotifyMissedJump();
            }
            return 0;
        }
        if (Velocity.X == 0.f && Velocity.Y == 0.f) {
            Acceleration = {};
            return 0;
        }
        const FLOAT distance2D = std::sqrt(direction.X * direction.X + direction.Y * direction.Y);
        direction.Z = 0.f;
        Acceleration = SafeNormal(direction) * AccelRate;
        // the height was cleared above, so this never turns the pawn back
        if (distance2D < std::fabs(direction.Z) * 0.5f && Dot(Velocity, direction) > distance2D * distance2D * 0.5f)
            Acceleration = Acceleration * -1.f;
        if (distance2D < CylinderComponent->CollisionRadius * 1.5f) {
            Velocity.X = 0.f;
            Velocity.Y = 0.f;
            Acceleration = {};
        } else if (Dot(Velocity, direction) < 0.f) {
            const FLOAT slowdown = 0.2f - AvgPhysicsTime > 0.f ? 0.2f - AvgPhysicsTime : 0.f;
            Velocity.X *= slowdown;
            Velocity.Y *= slowdown;
        }
        return 0;
    } else if (Physics == PHYS_Ladder && OnLadder) {
        if (ReachedDestination(Location, dest, goalActor)) {
            Acceleration = {};
            if (ANavigationPoint* nav = Cast<ANavigationPoint>(goalActor))
                SetAnchor(nav);
            return 1;
        }
        Acceleration = SafeNormal(direction);
        if (goalActor && OnLadder != goalActor->PhysicsVolume && Dot(OnLadder->LookDir + OnLadder->ClimbDir, Acceleration) > 0.f
            && goalActor->Location.Z < Location.Z)
            SetPhysics(PHYS_Falling);
        Acceleration = Acceleration * LadderSpeed;
        return 0;
    }

    // the touch of a pickup may not have come through when the pawn stands in it
    if (Controller->MoveTarget && Controller->MoveTarget->IsA(APickupFactory::StaticClass())
        && std::fabs(Location.Z - Controller->MoveTarget->Location.Z) < CylinderComponent->CollisionHeight) {
        const FVector offset = Location - Controller->MoveTarget->Location;
        if (offset.X * offset.X + offset.Y * offset.Y < Square(CylinderComponent->CollisionRadius))
            Controller->MoveTarget->eventTouch(this, Location, Controller->MoveTarget->Location - Location);
    }

    const FLOAT distance = std::sqrt(SizeSquared(direction));
    const UBOOL bGlider = !bCanStrafe && (Physics == PHYS_Flying || Physics == PHYS_Swimming);

    if (ReachedDestination(Location, dest, goalActor)) {
        if (!bGlider)
            Acceleration = {};
        if (ANavigationPoint* nav = Cast<ANavigationPoint>(goalActor))
            SetAnchor(nav);
        return 1;
    }

    // at the goal in the plane but not in reach: too far below it, or it is only a point
    if (Physics == PHYS_Walking && distance < CylinderComponent->CollisionRadius) {
        FCheckResult hit;
        if (!goalActor
            || (zDiff > MaxStepHeight * 2.f + CylinderComponent->CollisionHeight
                && !GWorld->SingleLineCheck(hit, this, dest, Location, TRACE_World))) {
            Controller->eventMoveUnreachable(dest, goalActor);
            return 1;
        }
    }

    if (bGlider) {
        direction = RotatorVector(Rotation);
    } else if (distance > 0.f) {
        direction = direction * (1.f / distance);
        if (Controller->CurrentPath)
            HandleSerpentineMovement(direction, distance, dest);
    }
    Acceleration = direction * AccelRate;

    if (!Controller->bAdjusting && Controller->MoveTarget && Controller->MoveTarget->GetAPawn()) {
        const APawn* other = Controller->MoveTarget->GetAPawn();
        return distance < MeleeRange * 0.8f + other->CylinderComponent->CollisionRadius + CylinderComponent->CollisionRadius;
    }

    // slows down close to the goal, so that a frame does not carry the pawn past it
    const FLOAT speed = std::sqrt(SizeSquared(Velocity));
    if (distance < AvgPhysicsTime * speed * 1.4f) {
        if (!bReducedSpeed) {
            DesiredSpeed *= 0.51f;
            bReducedSpeed = 1;
        }
        if (speed > 0.f) {
            const FLOAT limit = 200.f / speed;
            DesiredSpeed = DesiredSpeed - limit >= 0.f ? limit : DesiredSpeed;
        }
        return bGlider;
    }
    return 0;
}

// 8238e670: picks the first side to swerve to on the current path
void APawn::InitSerpentine()
{
    SerpentineTime = 0.f;
    SerpentineDir = SafeNormal(Velocity);
    const FLOAT radius = CylinderComponent->CollisionRadius;
    const FLOAT room = static_cast<FLOAT>(Controller->CurrentPath->CollisionRadius) - radius;
    const FLOAT maximum = radius * 4.f;
    const FLOAT distance = room < 0.f ? 0.f : room < maximum ? room : maximum;
    SerpentineDist = (0.5f + appFrand()) * distance;
    const FLOAT along = Dot(Controller->CurrentPathDir, SerpentineDir);
    const FLOAT across = 1.f - along * along * along * along;
    if (along < 0.f && across < 0.5f)
        SerpentineTime = 0.8f;
    else
        SerpentineDist *= across;
}

// 8238d8c8: turns to the other side of the path
void APawn::StartNewSerpentine(const FVector& pathDir, const FVector& start)
{
    FVector side = MakeVector(pathDir.Y, pathDir.X * -1.f, pathDir.Z);
    if (Dot(Location - start, side) > 0.f)
        side = side * -1.f;
    SerpentineDir = side;
    if (!Controller->bAdvancedTactics || Controller->bUsingPathLanes) {
        SerpentineDist = 0.f;
        SerpentineTime = 999.f;
    } else if (appFrand() < 0.2f) {
        SerpentineTime = 0.1f + 0.4f * appFrand();
    } else {
        SerpentineTime = 0.f;
        const FLOAT radius = CylinderComponent->CollisionRadius;
        const FLOAT pathRadius = static_cast<FLOAT>(Controller->CurrentPath->CollisionRadius);
        const FLOAT ratio = radius * 4.f / pathRadius;
        const FLOAT least = 1.f - ratio >= 0.f ? ratio : 1.f;
        SerpentineDist = (pathRadius - radius) * ((1.f - least) * appFrand() + least);
    }
}

// true when the pawn is SerpentineDist or more off the path on the side it swerves to. inlined twice in the original
UBOOL APawn::IsPastSerpentineEdge(const FVector& dest)
{
    const FVector& start = Controller->CurrentPath->Start->Location;
    const FVector& pathDir = Controller->CurrentPathDir;
    const FVector fromStart = Location - start;
    const FVector offset = Location - (start + pathDir * Dot(pathDir, fromStart));
    const FVector lineDir = SafeNormal(dest - start);
    const FVector lineOffset = Location - (start + lineDir * Dot(fromStart, lineDir));
    const FLOAT limit = SerpentineDist * SerpentineDist;
    if (!(SizeSquared(offset) < limit) && Dot(SerpentineDir, SafeNormal(offset)) > 0.f)
        return 1;
    return !(SizeSquared(lineOffset) < limit) && Dot(SerpentineDir, SafeNormal(lineOffset)) > 0.f;
}

// 8238e860
void APawn::HandleSerpentineMovement(FVector& outDirection, FLOAT distance, const FVector& dest)
{
    if (SerpentineTime > 0.f) {
        SerpentineTime -= AvgPhysicsTime;
        if (!(SerpentineTime > 0.f)) {
            StartNewSerpentine(Controller->CurrentPathDir, Controller->CurrentPath->Start->Location);
        } else if (SerpentineDist > 0.f) {
            if (distance < SerpentineDist * 2.f) {
                SerpentineTime = 999.f;
                SerpentineDist = 0.f;
            } else if (IsPastSerpentineEdge(dest)) {
                outDirection = SafeNormal(dest - Location + SerpentineDir * SerpentineDist);
            } else {
                outDirection = SafeNormal(outDirection + SerpentineDir * 0.2f);
            }
        }
    }
    if (SerpentineTime > 0.f)
        return;
    if (distance < SerpentineDist * 2.f) {
        SerpentineTime = 999.f;
        SerpentineDist = 0.f;
    } else if (IsPastSerpentineEdge(dest)) {
        StartNewSerpentine(Controller->CurrentPathDir, Controller->CurrentPath->Start->Location);
    } else {
        outDirection = SafeNormal(outDirection + SerpentineDir);
    }
}

void AController::eventNotifyMissedJump() { ProcessEvent(FindFunctionChecked(ENGINE_NotifyMissedJump), nullptr); }
void AController::eventMoveUnreachable(FVector AttemptedDest, AActor* AttemptedTarget)
{
    struct {
        FVector AttemptedDest;
        AActor* AttemptedTarget;
    } parms = {AttemptedDest, AttemptedTarget};
    ProcessEvent(FindFunctionChecked(ENGINE_MoveUnreachable), &parms);
}
