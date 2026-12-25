// the physics of pawns: the frame, velocity, walls, steps, landing and walking.
#include "PortCensus.h"
#include "UnMatrix.h"
#include "UnNavigation.h"

constexpr DWORD TRACE_Ledge = TRACE_AllBlocking | TRACE_SingleResult;
constexpr FLOAT MIN_FLOOR_DIST = 1.9f, MAX_FLOOR_DIST = 2.4f; // how far a walking pawn is above the floor
constexpr INT MaxPhysicsIterations = 8;

namespace {

struct FHitWallParms {
    FVector HitNormal;
    AActor* Wall;
    UBOOL ReturnValue;
};

FHitWallParms HitParms(const FVector& hitNormal, AActor* wall)
{
    FHitWallParms parms = {};
    parms.HitNormal = hitNormal;
    parms.Wall = wall;
    return parms;
}

UBOOL IsWalkable(const FCheckResult& hit, FLOAT walkableFloorZ) { return hit.Time < 1.f && !(hit.Normal.Z < walkableFloorZ); }

// the part of the time step that is left when only a part of the way was done
FLOAT TimeLeft(const FVector& moved, FLOAT desiredDist, FLOAT timeTick, FLOAT remainingTime)
{
    return (1.f - std::min(1.f, Size2D(moved) / desiredDist)) * timeTick + remainingTime;
}

} // namespace

// 823ca048
UBOOL AController::eventNotifyHitWall(FVector HitNormal, AActor* Wall)
{
    FHitWallParms parms = HitParms(HitNormal, Wall);
    if (IsProbing(ENGINE_NotifyHitWall))
        ProcessEvent(FindFunctionChecked(ENGINE_NotifyHitWall), &parms);
    return parms.ReturnValue;
}

// 823c9e00
void AController::eventNotifyFallingHitWall(FVector HitNormal, AActor* HitActor)
{
    FHitWallParms parms = HitParms(HitNormal, HitActor);
    ProcessEvent(FindFunctionChecked(ENGINE_NotifyFallingHitWall), &parms);
}

UBOOL AController::eventNotifyLanded(FVector HitNormal, AActor* FloorActor)
{
    FHitWallParms parms = HitParms(HitNormal, FloorActor);
    if (IsProbing(ENGINE_NotifyLanded))
        ProcessEvent(FindFunctionChecked(ENGINE_NotifyLanded), &parms);
    return parms.ReturnValue;
}

void AController::eventNotifyPostLanded() { ProcessEvent(FindFunctionChecked(ENGINE_NotifyPostLanded), nullptr); }

// 823c9ee8
void AController::eventMayFall()
{
    if (IsProbing(ENGINE_MayFall))
        ProcessEvent(FindFunctionChecked(ENGINE_MayFall), nullptr);
}

// 823ca0f0
void AActor::eventHitWall(FVector HitNormal, AActor* Wall)
{
    FHitWallParms parms = HitParms(HitNormal, Wall);
    if (IsProbing(ENGINE_HitWall))
        ProcessEvent(FindFunctionChecked(ENGINE_HitWall), &parms);
}

// 823c9d68
void AActor::eventLanded(FVector HitNormal, AActor* FloorActor)
{
    FHitWallParms parms = HitParms(HitNormal, FloorActor);
    if (IsProbing(ENGINE_Landed))
        ProcessEvent(FindFunctionChecked(ENGINE_Landed), &parms);
}

// 823c9e78
void AActor::eventFalling()
{
    if (IsProbing(ENGINE_Falling))
        ProcessEvent(FindFunctionChecked(ENGINE_Falling), nullptr);
}

// 823beab0
void APawn::performPhysics(FLOAT deltaSeconds)
{
    CENSUS_SCOPE("game/physics", "pawns moved");
    CheckStillInWorld();
    if (bDeleteMe)
        return;
    if (!PhysicsVolume)
        SetZone(0, 0);
    OldZ = Location.Z;
    const FVector oldVelocity = Velocity;

    if (Physics == PHYS_Walking) {
        if (bWantsToCrouch && bCanCrouch) {
            if (!bIsCrouched) {
                Crouch(0);
            } else if (bTryToUncrouch) {
                UncrouchTime -= deltaSeconds;
                if (!(UncrouchTime > 0.f)) {
                    bWantsToCrouch = 0;
                    bTryToUncrouch = 0;
                }
            }
        }
    } else if (Physics != PHYS_Falling && bIsCrouched) {
        UnCrouch(0);
    }

    startNewPhysics(deltaSeconds, 0);
    PostProcessPhysics(deltaSeconds, oldVelocity);
    bSimulateGravity = Physics == PHYS_Falling || Physics == PHYS_Walking;
    if (bIsCrouched && ((Physics != PHYS_Walking && Physics != PHYS_Falling) || !bWantsToCrouch))
        UnCrouch(0);

    if (Controller) {
        Controller->MoveTimer -= deltaSeconds;
        if (Physics != PHYS_RigidBody)
            physicsRotation(deltaSeconds, oldVelocity);
    }
    AvgPhysicsTime = deltaSeconds * 0.2f + AvgPhysicsTime * 0.8f;

    // one of the actors that waited for the end of the move
    if (PendingTouch) {
        PendingTouch->eventPostTouch(this);
        if (AActor* const touched = PendingTouch) {
            PendingTouch = touched->PendingTouch;
            touched->PendingTouch = nullptr;
        }
    }
}

// 823bed10
void APawn::startNewPhysics(FLOAT deltaTime, INT iterations)
{
    if (deltaTime < 0.0003f || iterations > 7)
        return;
    switch (Physics) {
    case PHYS_None: return;
    case PHYS_Walking: physWalking(deltaTime, iterations); break;
    case PHYS_Falling: physFalling(deltaTime, iterations); break;
    case PHYS_Swimming: physSwimming(deltaTime, iterations); break;
    case PHYS_Flying: physFlying(deltaTime, iterations); break;
    case PHYS_Spider: physSpider(deltaTime, iterations); break;
    case PHYS_Ladder: physLadder(deltaTime, iterations); break;
    case PHYS_RigidBody: physRigidBody(deltaTime); break;
    case PHYS_Interpolating: physInterpolating(deltaTime); break;
    default: SetPhysics(PHYS_None); break;
    }
}

// 823bf220
void APawn::physicsRotation(FLOAT deltaTime, FVector oldVelocity)
{
    if (!Controller || (!bCrawler && Rotation == DesiredRotation && !IsHumanControlled()))
        return;
    FRotator rotation = Rotation;
    const FRotator rate = Controller->SetRotationRate(deltaTime);
    const auto turn = [](INT& current, INT desired, INT step) {
        if (current != desired)
            current = fixedTurn(current, desired, step);
    };

    if (Physics == PHYS_Ladder && OnLadder) {
        rotation = OnLadder->WallDir;
    } else {
        turn(rotation.Yaw, DesiredRotation.Yaw, rate.Yaw);
        if (!bRollToDesired && (Physics == PHYS_Walking || Physics == PHYS_Falling))
            DesiredRotation.Pitch = 0;
        if (!bCrawler || Physics != PHYS_Walking)
            turn(rotation.Pitch, DesiredRotation.Pitch, rate.Pitch);
    }

    if (bRollToDesired) {
        turn(rotation.Roll, DesiredRotation.Roll, rate.Roll);
    } else if (!bCrawler) {
        rotation.Roll = 0;
    } else if (Physics == PHYS_Walking) {
        rotation = FindSlopeRotation(Floor, rotation);
    } else {
        rotation.Pitch = fixedTurn(rotation.Pitch, 0, rate.Pitch);
        rotation.Roll = fixedTurn(rotation.Roll, 0, rate.Roll);
    }

    if (!(rotation == MakeRotator(Rotation.Pitch & 0xffff, Rotation.Yaw & 0xffff, Rotation.Roll & 0xffff))) {
        FCheckResult hit;
        GWorld->MoveActor(this, MakeVector(0.f, 0.f, 0.f), rotation, 0, hit);
    }
}

// 823c1db0
FLOAT APawn::MaxSpeedModifier()
{
    const FLOAT speed = Controller && Controller->GetAPlayerController() ? 1.f : DesiredSpeed;
    if (bIsCrouched)
        return CrouchedPct * speed;
    return bIsWalking ? WalkingPct * speed : speed;
}

// 823c5700: goes along the wall, never higher than without it
FVector APawn::CalculateSlopeSlide(const FVector& adjusted, const FCheckResult& hit)
{
    const FLOAT left = 1.f - hit.Time;
    FVector slide = (adjusted - hit.Normal * Dot(adjusted, hit.Normal)) * left;
    if (slide.Z > 0.f)
        slide.Z = slide.Z - adjusted.Z * left >= 0.f ? adjusted.Z * left : slide.Z;
    return slide;
}

// 823bef78: keeps the yaw, pitch and roll come from the floor
FRotator AActor::FindSlopeRotation(FVector floorNormal, FRotator newRotation)
{
    if (!(floorNormal.Z < 0.99f) || IsNearlyZero(floorNormal))
        return MakeRotator(0, newRotation.Yaw, 0);
    const FVector yawDir = RotatorVector(MakeRotator(0, newRotation.Yaw, 0));
    const FVector pitchDir = yawDir - floorNormal * Dot(yawDir, floorNormal);
    const FVector rollDir = Cross(pitchDir, floorNormal);
    return MakeRotator(VectorRotation(pitchDir).Pitch, newRotation.Yaw, VectorRotation(rollDir).Pitch);
}

// 823bf108
FRotator APawn::FindSlopeRotation(FVector floorNormal, FRotator newRotation)
{
    if (Physics != PHYS_Spider || !Controller)
        return AActor::FindSlopeRotation(floorNormal, newRotation);
    FMatrix m = MakeRotationMatrix(MakeRotator(0, 0, 0));
    MatrixRow(m, 0) = Cross(Controller->ViewY, Floor);
    MatrixRow(m, 1) = Controller->ViewY;
    MatrixRow(m, 2) = Floor;
    return MatrixRotator(m);
}

// 823be3f0
void AActor::SmoothHitWall(FVector hitNormal, AActor* hitActor) { eventHitWall(hitNormal, hitActor); }

// 823be420
void APawn::SmoothHitWall(FVector hitNormal, AActor* hitActor)
{
    if (Controller) {
        if (Physics == PHYS_Walking)
            hitNormal.Z = 0.f;
        if (Controller->eventNotifyHitWall(hitNormal, hitActor))
            return;
    }
    eventHitWall(hitNormal, hitActor);
}

// 823c2900
void AActor::processHitWall(FVector hitNormal, AActor* hitActor)
{
    if (hitActor) {
        if (APortalTeleporter* const portal = hitActor->GetAPortalTeleporter())
            if (portal->TransformActor(this))
                return;
        // a pawn is a bump, no wall
        if (!bBlockActors && hitActor->GetAPawn()
            && (!hitActor->bCollideActors || (hitActor->Physics != PHYS_RigidBody && hitActor->Physics != PHYS_Interpolating)))
            return;
    }
    eventHitWall(hitNormal, hitActor);
}

// 823c2a60
void APawn::processHitWall(FVector hitNormal, AActor* hitActor)
{
    if (!hitActor)
        return;
    if (APortalTeleporter* const portal = hitActor->GetAPortalTeleporter())
        if (portal->TransformActor(this))
            return;

    const FVector desiredDir = Controller ? Controller->DesiredDirection() : Velocity;
    if (APawn* const hitPawn = hitActor->GetAPawn()) {
        if (!Controller || Physics == PHYS_Falling || !hitActor->IsA(AVehicle::StaticClass()) || Controller->eventNotifyHitWall(hitNormal, hitActor))
            return;
        // goes around the vehicle, sometimes the other way
        const FVector side = Cross(desiredDir, MakeVector(0.f, 0.f, 1.f));
        FVector offset = SafeNormal(side) * (hitPawn->CylinderComponent->CollisionRadius * 1.2f);
        if (Dot(side, desiredDir) < 0.f)
            offset = offset * -1.f;
        if (appFrand() < 0.3f)
            offset = offset * -2.f;
        Controller->SetAdjustLocation(Location + offset);
        return;
    }
    if (bDirectHitWall || !Controller) {
        eventHitWall(hitNormal, hitActor);
        return;
    }
    if (IsZero(Acceleration))
        return;

    FVector dir = SafeNormal(desiredDir);
    if (Physics == PHYS_Walking) {
        hitNormal = SafeNormal2D(hitNormal);
        dir = SafeNormal2D(dir);
    }
    const auto notifyFalling = [&] {
        const FVector oldVelocity = Velocity;
        Controller->eventNotifyFallingHitWall(hitNormal, hitActor);
        if (Velocity != oldVelocity)
            bJustTeleported = 1;
    };
    if (Controller->MinHitWall < Dot(hitNormal, dir)) {
        if (Controller->bNotifyFallingHitWall && Physics == PHYS_Falling)
            notifyFalling();
        return;
    }
    if (Controller->eventNotifyHitWall(hitNormal, hitActor))
        return;

    if (Physics != PHYS_Falling) {
        // maybe the pawn fits under it
        const UBOOL bTryCrouch = Physics == PHYS_Walking && !IsHumanControlled() && bCanCrouch && !bIsCrouched;
        if (bTryCrouch && CanCrouchWalk(Location, Location + dir * CylinderComponent->CollisionRadius, hitActor))
            return;
        FCheckResult hit;
        GWorld->MoveActor(this, MakeVector(0.f, 0.f, -MaxStepHeight), Rotation, 0, hit);
        if (bTryCrouch && CanCrouchWalk(Location, Location + dir * CylinderComponent->CollisionRadius, hitActor))
            return;
        if (Controller && hitActor->bWorldGeometry)
            Controller->AdjustFromWall(hitNormal, hitActor);
    } else if (Controller->bNotifyFallingHitWall) {
        notifyFalling();
    }
    eventHitWall(hitNormal, hitActor);
}

// 823c2710
UBOOL APawn::CanCrouchWalk(const FVector& startLocation, const FVector& endLocation, AActor* hitActor)
{
    const FVector down = MakeVector(0.f, 0.f, CrouchHeight - CylinderComponent->CollisionHeight);
    if (!bCanCrouch)
        return 0;
    const DWORD flags = hitActor && !hitActor->bWorldGeometry ? TRACE_AllBlocking : TRACE_World;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, endLocation + down, startLocation + down, flags | TRACE_SingleResult);
    if (hit.Actor)
        return 0;
    GWorld->SingleLineCheck(hit, this, endLocation + down, startLocation + down, flags, MakeVector(CrouchRadius, CrouchRadius, CrouchHeight));
    if (hit.Time != 1.f)
        return 0;
    bWantsToCrouch = 1;
    bTryToUncrouch = 1;
    UncrouchTime = 0.5f;
    return 1;
}

// 823c3618
void AActor::processLanded(FVector hitNormal, AActor* hitActor, FLOAT remainingTime, INT iterations)
{
    CheckStillInWorld();
    if (bDeleteMe)
        return;
    if (PhysicsVolume->bBounceVelocity && !IsZero(PhysicsVolume->ZoneVelocity)) {
        Velocity = PhysicsVolume->ZoneVelocity + MakeVector(0.f, 0.f, 70.f);
        return;
    }
    eventLanded(hitNormal, hitActor);
    if (bDeleteMe)
        return;
    if (Physics == PHYS_Falling) {
        SetPhysics(PHYS_None, hitActor, hitNormal);
        Velocity = MakeVector(0.f, 0.f, 0.f);
    }
    if (bOrientOnSlope && Physics == PHYS_None) {
        FCheckResult hit;
        GWorld->MoveActor(this, MakeVector(0.f, 0.f, 0.f), FindSlopeRotation(hitNormal, Rotation), 0, hit);
    }
}

// 823c3830
void APawn::processLanded(FVector hitNormal, AActor* hitActor, FLOAT remainingTime, INT iterations)
{
    // on an edge that is too small to stand on: moves to a place that fits
    const FVector start = CollisionLocation(this);
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, MakeVector(start.X, start.Y, start.Z - (CylinderComponent->CollisionHeight * 0.2f + 8.f)), start, 0x6297,
        GetCylinderExtent() * 0.9f);
    if (hit.Time == 1.f) {
        FVector newLocation = Location;
        if (GWorld->FindSpot(GetCylinderExtent() * 1.1f, newLocation) && newLocation != Location) {
            GWorld->FarMoveActor(this, newLocation);
            Velocity.X += (appFrand() - 0.5f) * GroundSpeed * 0.2f;
            Velocity.Y += (appFrand() - 0.5f) * GroundSpeed * 0.2f;
            return;
        }
    }

    Floor = hitNormal;
    if (!Controller || !Controller->eventNotifyLanded(hitNormal, hitActor))
        eventLanded(hitNormal, hitActor);
    if (Physics == PHYS_Falling)
        SetPhysics(Health > 0 ? PHYS_Walking : PHYS_None, hitActor, hitNormal);
    if (Physics == PHYS_Walking)
        Acceleration = SafeNormal(Acceleration);
    startNewPhysics(remainingTime, iterations);
    if (Controller && Controller->bNotifyPostLanded)
        Controller->eventNotifyPostLanded();
}

// 823c1e50
void APawn::stepUp(const FVector& gravDir, const FVector& desiredDir, const FVector& delta, FCheckResult& hit)
{
    const FVector down = gravDir * (MaxStepHeight + 2.f);
    UBOOL bStepDown = 1;
    if (Dot(gravDir, hit.Normal) * -1.f < 0.08f || !(hit.Normal.Z < WalkableFloorZ)) {
        GWorld->MoveActor(this, down * -1.f, Rotation, 0, hit);
        GWorld->MoveActor(this, delta, Rotation, 0, hit);
    } else if (Physics != PHYS_Walking) {
        // a slope, goes along it
        GWorld->MoveActor(this, MakeVector(delta.X, delta.Y, delta.Z + hit.Normal.Z * Size(delta)), Rotation, 0, hit);
        bStepDown = 0;
    }

    if (hit.Time < 1.f) {
        if (Dot(hit.Normal, gravDir) * -1.f < 0.08f && SizeSquared(delta) * hit.Time > 144.f) {
            // came far enough to try the next step
            if (bStepDown)
                GWorld->MoveActor(this, down, Rotation, 0, hit);
            stepUp(gravDir, desiredDir, delta * (1.f - hit.Time), hit);
            return;
        }
        processHitWall(hit.Normal, hit.Actor);
        if (Physics == PHYS_Falling)
            return;

        hit.Normal.Z = 0.f;
        hit.Normal = SafeNormal(hit.Normal);
        const FVector oldHitNormal = hit.Normal;
        FVector along = (delta - hit.Normal * Dot(delta, hit.Normal)) * (1.f - hit.Time);
        if (!(Dot(along, delta) < 0.f)) {
            GWorld->MoveActor(this, along, Rotation, 0, hit);
            if (hit.Time < 1.f) {
                processHitWall(hit.Normal, hit.Actor);
                if (Physics == PHYS_Falling)
                    return;
                TwoWallAdjust(desiredDir, along, hit.Normal, oldHitNormal, hit.Time);
                GWorld->MoveActor(this, along, Rotation, 0, hit);
            }
        }
    }
    if (bStepDown)
        GWorld->MoveActor(this, down, Rotation, 0, hit);
}

// 823c0f88
void APawn::CalcVelocity(FVector& accelDir, FLOAT deltaTime, FLOAT maxSpeed, FLOAT friction, INT bFluid, INT bBrake, INT bBuoyant)
{
    if (bForceRMVelocity) {
        Velocity = RMVelocity;
        return;
    }
    const UBOOL bRootMotion = Mesh && Mesh->PreviousRMM != RMM_Ignore && !bForceRegularVelocity;
    const UBOOL bRootVelocity = bRootMotion && Mesh->RootMotionMode == RMM_Velocity;
    const UBOOL bRootAccel = bRootMotion && Mesh->RootMotionMode == RMM_Accel;

    // the speed limits come from the animation when it moves the pawn
    FVector rootDelta = MakeVector(0.f, 0.f, 0.f);
    FLOAT maxAccel = AccelRate * MaxSpeedModifier();
    if (bRootVelocity || bRootAccel) {
        rootDelta = Mesh->RootMotionDelta.Translation;
        Mesh->RootMotionDelta.Translation = MakeVector(0.f, 0.f, 0.f);
        maxSpeed = Size(rootDelta) / deltaTime;
        maxAccel = bRootAccel ? maxSpeed / deltaTime : maxAccel - maxSpeed / deltaTime >= 0.f ? maxAccel : maxSpeed / deltaTime;
    } else {
        maxSpeed = MaxSpeedModifier() * maxSpeed;
    }

    if (bRootAccel) {
        Velocity = rootDelta * (1.f / deltaTime);
        accelDir = SafeNormal(Velocity);
        RMVelocity = Velocity;
        Acceleration = Velocity * (1.f / deltaTime);
        return;
    }

    if (Controller && Controller->bPreciseDestination) {
        if (ReachedDestination(Location, Controller->Destination, nullptr)) {
            Controller->bPreciseDestination = 0;
            Velocity = MakeVector(0.f, 0.f, 0.f);
            Acceleration = MakeVector(0.f, 0.f, 0.f);
        } else if (bForceMaxAccel) {
            const FVector dir = SafeNormal(Controller->Destination - Location);
            Acceleration = dir * maxAccel;
            Velocity = dir * maxSpeed;
        } else {
            Velocity = (Controller->Destination - Location) * (1.f / deltaTime);
        }
        RMVelocity = Velocity;
    } else {
        if (bForceMaxAccel) {
            if (!IsNearlyZero(Acceleration)) {
                Acceleration = accelDir * maxAccel;
            } else {
                Acceleration = (IsNearlyZero(Velocity) ? RotatorVector(Rotation) : SafeNormal(Velocity)) * maxAccel;
                accelDir = SafeNormal(Acceleration);
            }
        } else if (bRootVelocity && !IsNearlyZero(Acceleration)) {
            Acceleration = accelDir * maxAccel;
        }

        if (bBrake && IsZero(Acceleration)) {
            // slows down in small steps, the mean of them is the speed of this frame
            const FVector oldVelocity = Velocity;
            FVector sum = MakeVector(0.f, 0.f, 0.f);
            for (FLOAT left = deltaTime; left > 0.f;) {
                const FLOAT dt = left > 0.03f ? 0.03f : left;
                left -= dt;
                Velocity = Velocity - Velocity * 2.f * dt * friction;
                if (Dot(oldVelocity, Velocity) > 0.f)
                    sum = sum + Velocity * dt * (1.f / deltaTime);
            }
            Velocity = sum;
            if (Dot(Velocity, oldVelocity) < 0.f || SizeSquared(Velocity) < 100.f)
                Velocity = MakeVector(0.f, 0.f, 0.f);
        } else {
            if (SizeSquared(Acceleration) > maxAccel * maxAccel)
                Acceleration = SafeNormal(Acceleration) * maxAccel;
            Velocity = Velocity - (Velocity - accelDir * Size(Velocity)) * deltaTime * friction;
        }
        Velocity = Velocity * (1.f - bFluid * deltaTime * friction) + Acceleration * deltaTime;
        if (bBuoyant)
            Velocity.Z += (1.f - Buoyancy) * GetGravityZ() * deltaTime;
    }

    if (SizeSquared(Velocity) > maxSpeed * maxSpeed)
        Velocity = SafeNormal(Velocity) * maxSpeed;
    RMVelocity = Velocity;
}

// 823bf6d8
FVector APawn::CheckForLedges(FVector accelDir, FVector delta, FVector gravDir, INT& bCheckedFall, INT& bMustJump)
{
    const FVector center = CollisionLocation(this);
    const FVector noExtent = {};
    FCheckResult hit;
    if (!Base && GWorld->SingleLineCheck(hit, this, MakeVector(center.X, center.Y, center.Z - 4.f), center, TRACE_Ledge, GetCylinderExtent())) {
        bMustJump = 1;
        return delta;
    }

    // a line past the edge of the cylinder first
    FVector dest = delta + center + accelDir * CylinderComponent->CollisionRadius;
    if (!GWorld->SingleLineCheck(hit, this, dest, center, TRACE_Ledge, noExtent))
        return delta;
    const FLOAT desiredDist = Size(delta), reach = CylinderComponent->CollisionRadius + desiredDist;
    const FLOAT checkDist = CylinderComponent->CollisionHeight + (MaxStepHeight - reach >= 0.f ? MaxStepHeight : reach) + 4.f;
    GWorld->SingleLineCheck(hit, this, gravDir * checkDist + dest, dest, TRACE_AllBlocking, noExtent);
    if (!bAvoidLedges)
        dest = delta + center;

    const FVector down = gravDir * (MaxStepHeight + 4.f);
    if (hit.Time == 1.f || hit.Normal.Z < WalkableFloorZ
        || hit.Time * checkDist > CylinderComponent->CollisionHeight + 4.f
                + std::min(MaxStepHeight, reach / hit.Normal.Z * std::sqrt(1.f - hit.Normal.Z * hit.Normal.Z))) {
        // no floor there, or too low: with the whole cylinder
        if (!GWorld->SingleLineCheck(hit, this, dest, center, TRACE_Ledge, GetCylinderExtent()))
            return delta;
        GWorld->SingleLineCheck(hit, this, down + dest, dest, TRACE_Ledge, GetCylinderExtent());
    }
    if (hit.Time != 1.f && !(hit.Normal.Z < WalkableFloorZ))
        return delta;
    if (Controller && Controller->StopAtLedge())
        return MakeVector(0.f, 0.f, 0.f);

    // goes along the edge, to the one side or the other
    const FVector dir = SafeNormal(dest - center);
    const FVector side = MakeVector(dir.Y, dir.X * -1.f, 0.f) * desiredDist;
    for (const FVector& sideDest : {side + dest, dest - side}) {
        GWorld->SingleLineCheck(hit, this, sideDest, dest, TRACE_Ledge, GetCylinderExtent());
        if (hit.Time == 1.f)
            GWorld->SingleLineCheck(hit, this, down + sideDest, sideDest, TRACE_Ledge, GetCylinderExtent());
        if (IsWalkable(hit, WalkableFloorZ))
            return SafeNormal(sideDest - center) * desiredDist;
    }
    if (!bCheckedFall && Controller && Controller->IsProbing(ENGINE_MayFall)) {
        bCheckedFall = 1;
        Controller->eventMayFall();
        bMustJump = bCanJump;
    }
    return delta;
}

// 823c5798: the time above the water counts for the swimming
void APawn::startSwimming(FVector oldLocation, FVector oldVelocity, FLOAT timeTick, FLOAT remainingTime, INT iterations)
{
    if (!bJustTeleported) {
        if (timeTick > 0.f)
            Velocity = (Location - oldLocation) * (1.f / timeTick);
        Velocity = Velocity * 2.f - oldVelocity; // the speed at the end of the step
        if (SizeSquared(Velocity) > Square(GetTerminalVelocity()))
            Velocity = SafeNormal(Velocity) * GetTerminalVelocity();
    }
    const FVector end = findWaterLine(Location, oldLocation);
    if (end != Location) {
        remainingTime += Size(end - Location) / Size(Location - oldLocation) * timeTick;
        FCheckResult hit;
        GWorld->MoveActor(this, end - Location, Rotation, 0, hit);
    }
    if (Velocity.Z > -160.f && Velocity.Z < 0.f)
        Velocity.Z = -80.f - Size2D(Velocity) * 0.7f;
    if (remainingTime > 0.01f && iterations < MaxPhysicsIterations)
        physSwimming(remainingTime, iterations);
}

// 823c0000
void APawn::physWalking(FLOAT deltaTime, INT iterations)
{
    const FVector zero = MakeVector(0.f, 0.f, 0.f);
    if (!Controller && !bRunPhysicsWithNoController) {
        Acceleration = zero;
        Velocity = zero;
        return;
    }
    Velocity.Z = 0.f;
    Acceleration.Z = 0.f;
    FVector accelDir = IsZero(Acceleration) ? Acceleration : SafeNormal(Acceleration);
    CalcVelocity(accelDir, deltaTime, GroundSpeed, PhysicsVolume->GroundFriction, 0, 1, 0);

    const FVector desiredMove = MakeVector(Velocity.X + PhysicsVolume->ZoneVelocity.X * 25.f * deltaTime,
        Velocity.Y + PhysicsVolume->ZoneVelocity.Y * 25.f * deltaTime, 0.f);
    const FVector gravDir = MakeVector(0.f, 0.f, -1.f), down = gravDir * (MaxStepHeight + 2.f);
    const FVector oldLocation = Location, oldFloor = Floor;
    AActor* const oldBase = Base;
    AActor* const worldInfo = GWorld->GetWorldInfo();
    bJustTeleported = 0;
    INT bCheckedFall = 0, bMustJump = 0;
    FLOAT remainingTime = deltaTime;

    while (remainingTime > 0.f && iterations < MaxPhysicsIterations && (Controller || bRunPhysicsWithNoController)) {
        iterations++;
        const FLOAT timeTick = remainingTime > 0.05f ? std::min(0.05f, remainingTime * 0.5f) : remainingTime;
        remainingTime -= timeTick;
        FVector delta = desiredMove * timeTick;
        const FVector subLocation = Location;
        const UBOOL bZeroMove = IsNearlyZero(delta);
        AActor* wall = nullptr; // what stopped the step
        FVector wallNormal = {};
        FCheckResult hit;

        if (bZeroMove) {
            remainingTime = 0.f;
        } else {
            if (Controller && Controller->WantsLedgeCheck()) {
                delta = CheckForLedges(accelDir, delta, gravDir, bCheckedFall, bMustJump);
                if (Controller->MoveTimer == -1.f)
                    remainingTime = 0.f;
            }
            if (Floor.Z < 0.98f && Dot(delta, Floor) < 0.f)
                hit.Time = 0.f; // up a slope
            else
                GWorld->MoveActor(this, delta, Rotation, 0, hit);

            if (hit.Time < 1.f) {
                stepUp(gravDir, delta * (1.f / Size(delta)), delta * (1.f - hit.Time), hit);
                if (Physics == PHYS_Falling) {
                    remainingTime = TimeLeft(Location - subLocation, Size(delta), timeTick, remainingTime);
                    eventFalling();
                    if (Physics == PHYS_Flying) {
                        Velocity = MakeVector(0.f, 0.f, AirSpeed);
                        Acceleration = MakeVector(0.f, 0.f, AccelRate);
                    }
                    startNewPhysics(remainingTime, iterations);
                    return;
                }
                if (hit.Time < 1.f) {
                    wall = hit.Actor;
                    wallNormal = hit.Normal;
                }
            }
            if (Physics == PHYS_Swimming) {
                startSwimming(oldLocation, Velocity, timeTick, remainingTime, iterations);
                return;
            }
        }

        if (Base && !Base->bCollideActors && Base != worldInfo)
            bForceFloorCheck = 1;

        // the floor below
        FLOAT floorDist = MAX_FLOOR_DIST;
        if (wall) {
            hit.Actor = wall;
            hit.Normal = wallNormal;
            hit.Time = 0.1f;
        } else if (bZeroMove && Base && RelativeLocation == Location - Base->Location && !bForceFloorCheck) {
            hit.Actor = Base;
            hit.Normal = Floor;
            hit.Time = 0.1f;
        } else {
            bForceFloorCheck = 0;
            const FVector start = CollisionLocation(this);
            GWorld->SingleLineCheck(hit, this, start + down, start, TRACE_AllBlocking, GetCylinderExtent());
            floorDist = (MaxStepHeight + 2.f) * hit.Time;
        }
        Floor = hit.Normal;

        const auto takeBase = [&] {
            if (hit.Actor != Base && Physics == PHYS_Walking)
                SetBase(hit.Actor, hit.Normal);
        };
        if (hit.Normal.Z < WalkableFloorZ && !IsNearlyZero(delta) && Dot(hit.Normal, delta) < 0.f) {
            // too steep, slides down
            const FVector fall = MakeVector(0.f, 0.f, -MaxStepHeight);
            GWorld->MoveActor(this, fall - hit.Normal * Dot(fall, hit.Normal), Rotation, 0, hit);
            takeBase();
            Floor = hit.Normal;
        } else if (hit.Time < 1.f && (hit.Actor != Base || floorDist > MAX_FLOOR_DIST)) {
            GWorld->MoveActor(this, down, Rotation, 0, hit);
            takeBase();
        } else if (floorDist < MIN_FLOOR_DIST) {
            const FVector floorNormal = hit.Normal;
            GWorld->MoveActor(this, MakeVector(0.f, 0.f, 2.15f - floorDist), Rotation, 0, hit);
            hit.Time = 0.f;
            hit.Normal = floorNormal;
        }
        if (Physics == PHYS_Swimming) {
            startSwimming(oldLocation, Velocity, timeTick, remainingTime, iterations);
            return;
        }

        if (!bMustJump && IsWalkable(hit, WalkableFloorZ)) {
            if (hit.Normal.Z < 0.99f && PhysicsVolume->GroundFriction * hit.Normal.Z < 3.3f) {
                // not enough friction for the slope
                const FLOAT friction = PhysicsVolume->GroundFriction;
                const FVector pull = MakeVector(0.f, 0.f, GetGravityZ() * deltaTime / (std::max(0.5f, friction) * 2.f) * deltaTime);
                const FVector slide = pull - hit.Normal * Dot(pull, hit.Normal);
                if (!(Dot(pull, slide) < 0.f))
                    GWorld->MoveActor(this, slide, Rotation, 0, hit);
                if (Physics == PHYS_Swimming) {
                    startSwimming(oldLocation, Velocity, timeTick, remainingTime, iterations);
                    return;
                }
            }
            continue;
        }

        // nothing to walk on
        if (!bMustJump && bCanJump && !bCheckedFall && Controller && Controller->IsProbing(ENGINE_MayFall)) {
            bCheckedFall = 1;
            Controller->eventMayFall();
        }
        if (!bMustJump && !bCanJump && (!oldBase || (!oldBase->bCollideActors && oldBase != worldInfo)))
            bMustJump = 1; // the base is gone
        if (!bCheckedFall && !bJustTeleported && !bMustJump && (!bCanJump || (!bCanWalkOffLedges && (bIsWalking || bIsCrouched)))) {
            // stays on the edge
            Velocity = zero;
            Acceleration = zero;
            GWorld->FarMoveActor(this, oldLocation);
            if (oldBase && (oldBase->bStatic || oldBase->bWorldGeometry || !oldBase->bMovable))
                SetBase(oldBase, oldFloor);
            if (Controller)
                Controller->MoveTimer = -1.f;
            return;
        }
        const FLOAT desiredDist = Size(delta);
        remainingTime = desiredDist == 0.f ? 0.f : TimeLeft(Location - subLocation, desiredDist, timeTick, remainingTime);
        Velocity.Z = 0.f;
        eventFalling();
        if (Physics == PHYS_Walking)
            SetPhysics(PHYS_Falling);
        startNewPhysics(remainingTime, iterations);
        return;
    }

    if (Physics == PHYS_Walking) {
        if (!bJustTeleported)
            Velocity = (Location - oldLocation) * (1.f / deltaTime);
        Velocity.Z = 0.f;
    }
    if (Controller)
        Controller->PostPhysWalking(deltaTime);
}

// 823bb730: the physics take the mesh over, and the pawn collides with it
UBOOL APawn::InitRagdoll()
{
    if (bDeleteMe || !Mesh || !Mesh->PhysicsAsset)
        return 0;
    if (Physics == PHYS_RigidBody && Mesh == CollisionComponent)
        return 1;
    if (Mesh->Owner != this)
        return 0;
    if (Physics == PHYS_RigidBody)
        SetPhysics(PHYS_Falling);
    PreRagdollCollisionComponent = CollisionComponent;
    CollisionComponent = Mesh;
    Mesh->PhysicsWeight = 1.f;
    if (!Mesh->bHasPhysicsAssetInstance) {
        Mesh->UpdateSkelPose(0.f, 1);
        Mesh->InitArticulated(Mesh->bSkelCompFixed);
    }
    Mesh->bHasPhysicsAssetInstance = 1;
    if (Mesh->PhysicsAssetInstance)
        for (INT i = 0; i < Mesh->PhysicsAssetInstance->Bodies.Num(); i++)
            Mesh->PhysicsAssetInstance->Bodies(i)->SetFixed(0);
    SetPhysics(PHYS_RigidBody);
    Mesh->WakeRigidBody();
    return 1;
}

// 823bb918
UBOOL APawn::TermRagdoll()
{
    if (bDeleteMe || !Mesh || !Mesh->PhysicsAsset || Mesh != CollisionComponent || Mesh->Owner != this)
        return 0;
    UPrimitiveComponent* const before = PreRagdollCollisionComponent;
    CollisionComponent = before && before->bAttached && before->Owner == this ? before : CylinderComponent;
    PreRagdollCollisionComponent = nullptr;
    Mesh->PhysicsWeight = 0.f;
    if (Mesh->bHasPhysicsAssetInstance)
        Mesh->TermArticulated(nullptr);
    Mesh->bHasPhysicsAssetInstance = 0;
    if (Physics == PHYS_RigidBody)
        SetPhysics(PHYS_Falling);
    return 1;
}

// 8247b338
UBOOL ASVehicle::HasWheelsOnGround()
{
    for (INT i = 0; i < Wheels.Num(); i++)
        if (Wheels(i)->bWheelOnGround)
            return 1;
    return 0;
}
