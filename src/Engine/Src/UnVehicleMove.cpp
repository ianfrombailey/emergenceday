// how the AI drives a vehicle: throttle, steering and rise on the way to a place.
#include "UnNavigation.h"

namespace {

FLOAT ClampInput(FLOAT value) { return value < -1.f ? -1.f : value < 1.f ? value : 1.f; }
FVector PathDirection(const UReachSpec* path) { return path->End.Nav->Location - path->Start->Location; }
FLOAT SizeSquared2D(const FVector& v) { return v.X * v.X + v.Y * v.Y; }

} // namespace

// 823b9ad8
UBOOL AVehicle::HasDriver() { return Driver != nullptr; }

// 823b9af0
FVector AVehicle::GetTargetLocation(AActor*)
{
    const UPrimitiveComponent* const body = Mesh ? static_cast<const UPrimitiveComponent*>(Mesh) : CylinderComponent;
    return TargetLocationAdjustment + body->LocalToWorld.WPlane;
}

// 823b9490: gets no higher than the stall height of the level
void AVehicle::performPhysics(FLOAT deltaSeconds)
{
    const FLOAT stallZ = WorldInfo->StallZ;
    if (Location.Z > stallZ) {
        if (Velocity.Z < (Location.Z - stallZ) * -2.f)
            Rise = Rise >= 0.f ? 0.f : Rise;
        else
            Rise = -1.f;
    }
    APawn::performPhysics(deltaSeconds);
}

// 823b79b8: vehicles get more time, and time to turn when the goal is behind them
void AVehicle::setMoveTimer(FVector moveDir)
{
    if (!Controller)
        return;
    APawn::setMoveTimer(moveDir);
    Controller->MoveTimer += 2.f;
    if (Dot(RotatorVector(Rotation), moveDir) < 0.f)
        Controller->MoveTimer += TurnTime;
}

// 823b7a70: stays stuck for a second once it stood still with the throttle on for one
UBOOL AVehicle::IsStuck()
{
    const FLOAT time = WorldInfo->TimeSeconds;
    if (time - StuckTime < 1.f)
        return 1;
    if (!(SizeSquared(Velocity) > 100.f) && !(time - ThrottleTime < 1.f)) {
        StuckCount++;
        StuckTime = time;
        return 1;
    }
    StuckCount = 0;
    return 0;
}

// 823b87f0: climbs or sinks to the height of the goal. true when a flying vehicle is close enough to land or be left
UBOOL AVehicle::AdjustRise(FLOAT zDiff, UBOOL bLand, FLOAT distance, AActor* goalActor)
{
    const FLOAT height = CylinderComponent->CollisionHeight;
    if (zDiff > height * -0.7f) {
        Rise = 1.f;
        if (!bLand || !(distance < 800.f))
            return 0;
        const ANavigationPoint* nav = Cast<ANavigationPoint>(goalActor);
        return nav && nav->bMustBeReachable;
    }
    const FLOAT riseSpeed = GetMaxRiseSpeed();
    if (zDiff < -height) {
        const FLOAT scale = 1.f / riseSpeed;
        Rise = ClampInput((zDiff - Velocity.Z) * scale);
        if (!bLand)
            return 0;
        // far from the goal it sinks slower
        const FLOAT drop = 400.f - std::fabs(zDiff) >= 0.f ? 400.f : std::fabs(zDiff);
        if (!(distance > drop))
            return JumpOutCheck(goalActor, distance, zDiff) != 0;
        Rise = ClampInput((distance - drop) * scale);
        return 0;
    }
    Rise = ClampInput(bLand && zDiff < 0.f ? (zDiff - Velocity.Z) / riseSpeed : Velocity.Z / riseSpeed * -1.f);
    return 0;
}

// 823b89f0: throttle and steering for a direction in the plane
void AVehicle::SteerTo(FVector direction)
{
    const FVector up = MakeVector(0.f, 0.f, 1.f);
    direction.Z = 0.f;
    const FVector side = SafeNormal(Cross(direction, up));
    const UBOOL bWasMoving = VehicleMovingTime == WorldInfo->TimeSeconds;

    // a strafing vehicle works against its drift to the side
    if (bFollowLookDir && bWasMoving) {
        const FVector drift = side * Dot(Velocity, side);
        const FLOAT driftSq = SizeSquared(drift), distanceSq = SizeSquared(direction);
        if (driftSq > 160000.f && driftSq < distanceSq)
            direction = direction - SafeNormal(drift) * std::sqrt(distanceSq);
        else if (driftSq > 10000.f)
            direction = direction - drift;
    }
    const FLOAT distance = Size(direction);
    if (distance != 0.f)
        direction = direction * (1.f / distance);

    const FVector forward = RotatorVector(MakeRotator(0, Rotation.Yaw, Rotation.Roll));
    const FVector right = Cross(forward, up);
    const FLOAT ahead = Dot(forward, direction);
    Throttle = 1.f;
    if (bTurnInPlace && ahead < 0.9f)
        Throttle = ahead < -0.9f && distance > CylinderComponent->CollisionRadius * 0.5f ? -1.f : 0.f;

    if (ahead > 0.995f) {
        if (VehicleMovingTime < WorldInfo->TimeSeconds)
            Throttle = 0.f;
        Steering = 0.f;
        DesiredRotation.Yaw = Rotation.Yaw;
    } else if (bFollowLookDir) {
        Throttle = ahead;
        Steering = Dot(SafeNormal(right), direction);
    } else if (!bTurnInPlace && ahead < -0.7f && distance < 500.f && distance > 1.5f) {
        // close behind: backs up to it
        Throttle = -1.f;
        Steering = Dot(right, direction) < 0.f ? 1.f : -1.f;
    } else {
        Steering = ClampInput(Dot(SafeNormal(right), direction) * 2.f);
        // keeps backing up a little longer once it does
        if (!bTurnInPlace && ahead < (OldThrottle == -1.f ? 0.3f : 0.f))
            Throttle = -1.f;
        if (Throttle < 0.f)
            Steering *= -1.f;
        if (IsStuck()) {
            if (bScriptedRise) {
                Rise = 1.f;
            } else {
                Steering *= -1.f;
                Throttle *= -1.f;
            }
        }
        if (bHasHandbrake) {
            // the rise input is the handbrake: slides through a sharp turn at speed
            const FLOAT turn = Dot(SafeNormal2D(direction), forward);
            if (turn < 0.9f && turn > 0.f && SizeSquared(Velocity) > 240000.f) {
                const FLOAT slide = Dot(SafeNormal2D(Velocity), forward);
                Rise = 0.f;
                if (!(slide < 0.96f))
                    Rise = 1.f;
                else if (slide > 0.f && slide < 0.9f)
                    Steering = 0.f;
                else if (slide > 0.f)
                    Throttle *= 0.1f;
                if (turn < 0.7f)
                    Throttle = 0.f;
            } else {
                Rise = 0.f;
            }
        }
    }
    OldThrottle = Throttle;
}

// 823b91e8
void AVehicle::rotateToward(FVector focalPoint)
{
    if (!Controller || bSeparateTurretFocus)
        return;
    if (Throttle == 0.f || SizeSquared(Velocity) > 10000.f)
        ThrottleTime = WorldInfo->TimeSeconds;
    FVector direction = focalPoint - Location;
    direction.Z -= BaseEyeHeight;

    if (bFollowLookDir) {
        Controller->Rotation = VectorRotation(direction);
        DesiredRotation = Controller->Rotation;
        if (VehicleMovingTime < WorldInfo->TimeSeconds)
            Throttle = bTurnInPlace ? 0.f : 1.f;
        return;
    }
    SteerTo(SafeNormal(direction));
    if (bTurnInPlace && VehicleMovingTime < WorldInfo->TimeSeconds) {
        // it only turns, and stays at its height
        Throttle = 0.f;
        if (bCanFly)
            Rise = Velocity.Z < -400.f ? 1.f : Velocity.Z > 800.f ? -1.f : 0.f;
    }
}

// 823b7b00
UBOOL AVehicle::moveToward(const FVector& dest, AActor* goalActor)
{
    if (!Controller)
        return 0;
    FVector destination = dest;
    UBOOL bLand = 0;

    if (goalActor) {
        FLOAT goalRadius = 0.f, goalHeight = 0.f;
        goalActor->GetBoundingCylinder(goalRadius, goalHeight);
        if (UReachSpec* const path = Controller->CurrentPath) {
            const ANavigationPoint* const start = path->Start;
            const UBOOL bToVolume = Cast<AVolumePathNode>(goalActor) != nullptr, bFromVolume = Cast<AVolumePathNode>(path->Start) != nullptr;
            if (bToVolume && !bFromVolume) {
                // straight up when it is under the node
                if (goalActor->Location.Z - Location.Z > goalHeight && SizeSquared2D(goalActor->Location - Location) < goalRadius * goalRadius)
                    destination = MakeVector(Location.X, Location.Y, goalActor->Location.Z);
            } else if (!bToVolume && bFromVolume) {
                // comes down, but under the node it came from it stays high until it is over the goal
                bLand = 1;
                const FLOAT offsetSq = SizeSquared2D(start->Location - dest);
                if (start->Location.Z - dest.Z > start->CylinderComponent->CollisionHeight
                    && offsetSq < Square(start->CylinderComponent->CollisionRadius)
                    && offsetSq > (40000.f - goalRadius * goalRadius >= 0.f ? 40000.f : goalRadius * goalRadius)) {
                    if (Location.Z < start->Location.Z)
                        destination.Z = std::fma(CylinderComponent->CollisionHeight, -0.7f, Location.Z); // AdjustRise compares with this height, so no rounding in between
                    if (ReachedDestination(MakeVector(Location.X, Location.Y, dest.Z), dest, goalActor))
                        destination = dest;
                }
            } else if (!bToVolume && Controller->NextRoutePath) {
                // cuts the corner once it is beside the next path
                UReachSpec* const next = Controller->NextRoutePath;
                const FVector along = PathDirection(next);
                if (Dot(Location - next->Start->Location, along) > 0.f && Dot(Location - next->End.Nav->Location, along) < 0.f) {
                    const FVector line = SafeNormal(along);
                    const FVector closest = next->Start->Location + line * Dot(Location - next->Start->Location, line);
                    const FVector offset = Location - closest;
                    const FLOAT radiusSq = static_cast<FLOAT>(next->CollisionRadius * next->CollisionRadius);
                    UBOOL bCut = SizeSquared(offset) < radiusSq;
                    if (!bCut && offset.Z > 0.f && offset.Z < 400.f && WorldInfo->TimeSeconds - AIMoveCheckTime > 0.2f
                        && SizeSquared2D(offset) < radiusSq) {
                        FCheckResult hit;
                        GWorld->SingleLineCheck(hit, this, closest, Location, TRACE_World, GetCylinderExtent());
                        bCut = !hit.Actor;
                    }
                    if (bCut) {
                        if (Controller->Focus == Controller->MoveTarget)
                            Controller->Focus = next->End.Nav;
                        if (Controller->RouteCache.Num() > 0 && Controller->RouteCache(0) == goalActor)
                            Controller->RouteCache_RemoveIndex(0, 1);
                        Controller->MoveTarget = Controller->NextRoutePath->End.Nav;
                        goalActor = Controller->MoveTarget;
                        destination = goalActor->Location;
                        Controller->CurrentPath = Controller->NextRoutePath;
                        Controller->NextRoutePath = nullptr;
                        setMoveTimer(destination - Location);
                    }
                }
            }
        }
    }

    if (Throttle == 0.f || SizeSquared(Velocity) > 10000.f)
        ThrottleTime = WorldInfo->TimeSeconds;
    VehicleMovingTime = WorldInfo->TimeSeconds;
    const FVector direction = destination - Location;
    const FLOAT distance = std::sqrt(SizeSquared2D(direction));

    if (ReachedDestination(Location, dest, goalActor)) {
        Throttle = 0.f;
        if (ANavigationPoint* nav = Cast<ANavigationPoint>(goalActor)) {
            SetAnchor(nav);
            return 1;
        }
        if (bScriptedRise && goalActor) {
            const APawn* other = goalActor->GetAPawn();
            if (other && other == Controller->Enemy)
                Rise = -1.f;
        }
        return 1;
    }

    // over or under the goal, but it can not get there
    if (distance < CylinderComponent->CollisionRadius) {
        FCheckResult hit;
        if (!goalActor
            || (direction.Z > MaxStepHeight * 2.f + CylinderComponent->CollisionHeight
                && !GWorld->SingleLineCheck(hit, this, dest, Location, TRACE_World)))
            return 1;
    }

    if (bCanFly) {
        if (AdjustRise(direction.Z, bLand, distance, goalActor))
            return 1;
    } else if (!bScriptedRise) {
        Rise = 0.f;
    } else if (WorldInfo->TimeSeconds - AIMoveCheckTime > 0.2f) {
        AIMoveCheckTime = WorldInfo->TimeSeconds;
        if (Rise == 0.f) {
            // jumps over walls, vehicles and team mates
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, this, Location + SafeNormal(direction) * 500.f, Location, TRACE_World | 1);
            const auto isInTheWay = [this](AActor* actor) -> UBOOL {
                APawn* const other = actor->GetAPawn();
                if (!other)
                    return 0;
                return Cast<AVehicle>(actor)
                    || (PlayerReplicationInfo && PlayerReplicationInfo->Team && other->PlayerReplicationInfo
                        && other->PlayerReplicationInfo->Team == PlayerReplicationInfo->Team);
            };
            if (hit.Actor && ((hit.Actor->bWorldGeometry && distance > 300.f) || isInTheWay(hit.Actor)))
                Rise = 1.f;
        }
    }
    SteerTo(MakeVector(direction.X, direction.Y, 0.f));

    if (Controller->MoveTarget && Controller->MoveTarget->GetAPawn()) {
        const APawn* const other = Controller->MoveTarget->GetAPawn();
        return distance < MeleeRange * 0.8f + other->CylinderComponent->CollisionRadius + CylinderComponent->CollisionRadius;
    }
    if (IsStuck())
        Controller->MoveTimer = -1.f;
    const FLOAT speed = Size(Velocity);
    if (speed > 0.f) {
        const UReachSpec* const next = Controller->NextRoutePath;
        if (!bCanStrafe && Throttle > 0.f && distance < speed && Controller->CurrentPath && next && next->Start && next->End.Nav) {
            // less than a second away: slows down for the turn into the next path
            Throttle = Throttle / speed * distance;
            Throttle = Dot(SafeNormal(PathDirection(next)), Controller->CurrentPathDir) * Throttle;
        } else {
            const FLOAT limit = distance / speed * 2.f;
            Throttle *= 1.f - limit >= 0.f ? limit : 1.f;
        }
    }
    return 0;
}

// 8241f1f0
void APawn::MarkEndPoints(ANavigationPoint* endAnchor, AActor*, const FVector&)
{
    if (endAnchor)
        endAnchor->bEndPoint = 1;
}

// 823b95b8: the points around the goal are good enough for a vehicle too
void AVehicle::MarkEndPoints(ANavigationPoint* endAnchor, AActor* goal, const FVector& goalLocation)
{
    if (endAnchor)
        endAnchor->bEndPoint = 1;
    const UBOOL bGoalIsPoint = Cast<ANavigationPoint>(goal) != nullptr;
    for (INT i = 0; i < endAnchor->PathList.Num(); i++)
        if (endAnchor->PathList(i)->End.Nav == Anchor)
            return;

    for (INT i = 0; i < endAnchor->PathList.Num(); i++) {
        ANavigationPoint* const nav = endAnchor->PathList(i)->End.Nav;
        if (!nav)
            continue;
        // only with a way back to the goal on the ground
        UReachSpec* const back = nav->GetReachSpecTo(endAnchor);
        if (!back || back->IsProscribed() || (back->reachFlags & R_FLY))
            continue;
        if (!bGoalIsPoint) {
            FCheckResult hit;
            GWorld->SingleLineCheck(hit, this, nav->Location, goalLocation, TRACE_StaticSight);
            if (hit.Actor)
                continue;
        }
        nav->bEndPoint = 1;
    }
}
