// the physics of pawns away from a floor: falling, water, air, climbing on walls and ladders.
#include "UnMatrix.h"
#include "UnNavigation.h"

constexpr INT MaxPhysicsIterations = 8;
constexpr FLOAT MinAirControl = 0.05f;    // less than this does not steer
constexpr FLOAT AirControlSpeed = 10.f;   // a slower pawn gets extra control up to here
constexpr FLOAT SpiderFloorCheck = 20.f;  // how far below the feet a standing spider looks
constexpr DWORD MOVE_IgnoreBases = 4;

namespace {

const FVector ZeroVector = {0.f, 0.f, 0.f};
const FVector UpVector = {0.f, 0.f, 1.f};
const FVector DownVector = {0.f, 0.f, -1.f};

// a long step is split
FLOAT HalfTick(FLOAT remainingTime) { return std::min(0.05f, remainingTime * 0.5f); }

FVector MeanVelocity(const FVector& from, const FVector& to, FLOAT time) { return (to - from) * (1.f / time); }

} // namespace

// 823c6588: only the part of the actor that is under water counts
void AActor::GetNetBuoyancy(FLOAT& netBuoyancy, FLOAT& netFluidFriction)
{
    if (!PhysicsVolume->bWaterVolume)
        return;
    APhysicsVolume* const volume = PhysicsVolume;
    FLOAT radius, height, submerged = 1.f;
    GetBoundingCylinder(radius, height);
    if (height != 0.f && Buoyancy != 0.f && volume->Brush) {
        FCheckResult hit;
        ModelLineCheck(volume->Brush, hit, volume, nullptr, MakeVector(Location.X, Location.Y, Location.Z - height),
            MakeVector(Location.X, Location.Y, Location.Z + height), ZeroVector, 0);
        if (hit.Time != 1.f)
            submerged = 1.f - hit.Time;
    }
    netBuoyancy = Buoyancy * submerged;
    netFluidFriction = volume->FluidFriction * submerged;
}

// 823c3d48
void APawn::physFalling(FLOAT deltaTime, INT iterations)
{
    if (Controller)
        Controller->PreAirSteering(deltaTime);

    // the animation can move the pawn sideways
    const UBOOL bUseRootMotion = Mesh && Mesh->PreviousRMM != RMM_Ignore && !bForceRegularVelocity;
    const UBOOL bRootAccel = bUseRootMotion && Mesh->RootMotionMode == RMM_Accel;
    const UBOOL bRootMotion = bRootAccel || (bUseRootMotion && Mesh->RootMotionMode == RMM_Velocity);
    if (bRootMotion) {
        if (bForceRMVelocity) {
            Velocity = RMVelocity;
        } else {
            if (bRootAccel) {
                const FVector moved = Mesh->RootMotionDelta.Translation * (1.f / deltaTime);
                Acceleration = ZeroVector;
                Velocity = MakeVector(moved.X, moved.Y, Velocity.Z);
                RMVelocity = Velocity;
            }
            Mesh->RootMotionDelta.Translation = ZeroVector;
        }
    }

    const FVector realAcceleration = Acceleration;
    Acceleration.Z = 0.f;
    FCheckResult hit;
    FLOAT boundSpeed = 0.f;
    if (!bRootMotion) {
        FLOAT control = AirControl;
        if (control > MinAirControl) {
            // no control against a wall
            const FVector dir = SafeNormal(Acceleration);
            const FVector move = MakeVector((dir.X * (AccelRate * control) + Velocity.X) * deltaTime, (Velocity.Y + dir.Y * (AccelRate * control)) * deltaTime, 0.f);
            if (!IsZero(move)) {
                const FVector start = CollisionLocation(this);
                const FLOAT radius = CylinderComponent->CollisionRadius;
                GWorld->SingleLineCheck(hit, this, start + move, start, TRACE_WorldSlice | TRACE_SingleResult,
                    MakeVector(radius, radius, CylinderComponent->CollisionHeight));
                if (hit.Actor)
                    control = 0.f;
            }
        }
        FLOAT maxAccel = AccelRate * control;
        const FLOAT speed = Size2D(Velocity);
        if (speed < AirControlSpeed && control > 0.f) {
            maxAccel += (AirControlSpeed - speed) / deltaTime;
        } else if (!(speed < GroundSpeed)) {
            // steers, but gets no faster
            if (control > MinAirControl)
                boundSpeed = speed;
            else
                maxAccel = 1.f;
        }
        if (SizeSquared(Acceleration) > maxAccel * maxAccel)
            Acceleration = SafeNormal(Acceleration) * maxAccel;
    }
    if (Controller)
        Controller->AirSteering(deltaTime);

    FLOAT remainingTime = deltaTime;
    while (remainingTime > 0.f && iterations < MaxPhysicsIterations) {
        iterations++;
        const FLOAT timeTick = remainingTime > 0.05f ? HalfTick(remainingTime) : remainingTime;
        remainingTime -= timeTick;
        const FVector oldLocation = Location;
        FVector oldVelocity = Velocity;
        const FLOAT oldVelocityZ = Velocity.Z;
        bJustTeleported = 0;

        FLOAT buoyancy = 0.f, friction = 0.f;
        const FVector accel = MakeVector(Acceleration.X, Acceleration.Y, Acceleration.Z + GetGravityZ());
        GetNetBuoyancy(buoyancy, friction);
        Velocity = oldVelocity * (1.f - friction * timeTick) + accel * (1.f - buoyancy) * timeTick;
        if (Controller && Controller->bNotifyApex && !(Velocity.Z > 0.f)) {
            bJustTeleported = 1;
            Controller->bNotifyApex = 0;
            Controller->NotifyJumpApex();
        }
        if (!bRootMotion && boundSpeed != 0.f && Square(Velocity.X) + Square(Velocity.Y) > boundSpeed * boundSpeed) {
            const FVector bound = SafeNormal2D(Velocity) * boundSpeed;
            Velocity = MakeVector(bound.X, bound.Y, Velocity.Z);
        }

        const FVector adjusted = (Velocity + PhysicsVolume->ZoneVelocity) * timeTick;
        GWorld->MoveActor(this, adjusted, Rotation, MOVE_IgnoreBases, hit);
        if (bDeleteMe)
            return;
        if (Physics == PHYS_Swimming) {
            startSwimming(oldLocation, oldVelocity, timeTick, (1.f - hit.Time) * timeTick + remainingTime, iterations);
            return;
        }

        if (hit.Time < 1.f) {
            if (!(hit.Normal.Z < WalkableFloorZ)) {
                const FLOAT left = (1.f - hit.Time) * timeTick + remainingTime;
                if (!bJustTeleported && hit.Time > 0.1f && hit.Time * timeTick > 0.003f)
                    Velocity = MeanVelocity(oldLocation, Location, hit.Time * timeTick);
                processLanded(hit.Normal, hit.Actor, left, iterations);
                return;
            }

            // a wall or a steep slope
            if (!IsZero(realAcceleration) || !Controller || !Controller->AirControlFromWall(timeTick, realAcceleration)) {
                processHitWall(hit.Normal, hit.Actor);
                if (bDeleteMe || Physics != PHYS_Falling)
                    return;
            }
            const FVector oldHitNormal = hit.Normal;
            FVector delta = CalculateSlopeSlide(adjusted, hit);
            if (!(Dot(delta, adjusted) < 0.f)) {
                GWorld->MoveActor(this, delta, Rotation, 0, hit);
                if (hit.Time < 1.f) {
                    if (!(hit.Normal.Z < WalkableFloorZ)) {
                        processLanded(hit.Normal, hit.Actor, 0.f, iterations);
                        return;
                    }
                    processHitWall(hit.Normal, hit.Actor);
                    if (bDeleteMe || Physics != PHYS_Falling)
                        return;
                    TwoWallAdjust(SafeNormal(adjusted), delta, hit.Normal, oldHitNormal, hit.Time);
                    // between two slopes that hold the pawn
                    const UBOOL bDitch = oldHitNormal.Z > 0.f && hit.Normal.Z > 0.f && delta.Z == 0.f && Dot(hit.Normal, oldHitNormal) < 0.f;
                    GWorld->MoveActor(this, delta, Rotation, 0, hit);
                    if (bDitch || !(hit.Normal.Z < WalkableFloorZ)) {
                        processLanded(hit.Normal, hit.Actor, 0.f, iterations);
                        return;
                    }
                }
            }
            oldVelocity = MeanVelocity(oldLocation, Location, timeTick);
        }

        if (!bRootMotion && !bJustTeleported) {
            // the speed at the end of the step
            Velocity = MeanVelocity(oldLocation, Location, timeTick) - PhysicsVolume->ZoneVelocity;
            if (Velocity.Z < oldVelocityZ || !(oldVelocityZ < 0.f))
                Velocity = Velocity * 2.f - MakeVector(oldVelocity.X, oldVelocity.Y, oldVelocityZ);
            if (SizeSquared(Velocity) > Square(GetTerminalVelocity()))
                Velocity = SafeNormal(Velocity) * GetTerminalVelocity();
        }
    }

    if (Controller)
        Controller->PostAirSteering(deltaTime);
    Acceleration = realAcceleration;
}

// 823c6150: moves in water. returns the part of the way that was above it
FLOAT APawn::Swim(FVector delta, FCheckResult& hit)
{
    const FVector start = Location;
    GWorld->MoveActor(this, delta, Rotation, 0, hit);
    if (PhysicsVolume->bWaterVolume)
        return 0.f;
    const FVector end = findWaterLine(start, Location);
    if (end == Location)
        return 0.f;
    // back to the surface
    const FVector back = end - Location;
    const FLOAT airTime = Dot(Location - start, back) > 0.f ? 0.f : Size(back) / Size(delta);
    GWorld->MoveActor(this, back, Rotation, 0, hit);
    return airTime;
}

// 823c6890
void APawn::physSwimming(FLOAT deltaTime, INT iterations)
{
    FLOAT buoyancy = 0.f, friction = 0.f;
    GetNetBuoyancy(buoyancy, friction);
    if (Velocity.Z > 100.f && Buoyancy != 0.f)
        Velocity.Z = Velocity.Z / Buoyancy * buoyancy;

    iterations++;
    FVector oldLocation = Location;
    bJustTeleported = 0;
    FVector accelDir = IsZero(Acceleration) ? Acceleration : SafeNormal(Acceleration);
    CalcVelocity(accelDir, deltaTime, WaterSpeed, PhysicsVolume->FluidFriction * 0.5f, 1, 0, 1);
    FLOAT velocityZ = Velocity.Z;

    FCheckResult hit;
    const FVector delta = (Velocity + PhysicsVolume->ZoneVelocity * 25.f * deltaTime) * deltaTime;
    const FLOAT remainingTime = Swim(delta, hit) * deltaTime;
    if (Physics != PHYS_Swimming) {
        startNewPhysics(remainingTime, iterations);
        return;
    }

    if (hit.Time < 1.f) {
        Floor = hit.Normal;
        const FLOAT stepZ = Location.Z;
        const FVector realVelocity = Velocity;
        Velocity.Z = 1.f; // steps up more easily with it
        stepUp(hit.Normal * -1.f, SafeNormal(delta), delta * (1.f - hit.Time), hit);
        if (Physics != PHYS_Swimming) {
            startNewPhysics(remainingTime, iterations);
            return;
        }
        Velocity = realVelocity;
        oldLocation.Z = oldLocation.Z - stepZ + Location.Z;
    } else {
        Floor = UpVector;
    }

    if (!bJustTeleported && remainingTime < deltaTime) {
        const UBOOL bLeftWater = !PhysicsVolume->bWaterVolume;
        if (bLeftWater)
            velocityZ = Velocity.Z;
        Velocity = MeanVelocity(oldLocation, Location, deltaTime - remainingTime);
        if (bLeftWater)
            Velocity.Z = velocityZ;
    }
    if (!PhysicsVolume->bWaterVolume) {
        SetPhysics(PHYS_Falling, nullptr, UpVector);
        if (Velocity.Z < 160.f && Velocity.Z > 0.f) // out of the water with a jump
            Velocity.Z = Size2D(Velocity) * 0.4f + 40.f;
    }
    if (Physics != PHYS_Swimming)
        startNewPhysics(remainingTime, iterations);
}

// 823c5b88
void APawn::physFlying(FLOAT deltaTime, INT iterations)
{
    FVector accelDir = IsZero(Acceleration) ? Acceleration : SafeNormal(Acceleration);
    CalcVelocity(accelDir, deltaTime, AirSpeed, PhysicsVolume->FluidFriction * 0.5f, 1, 0, 0);

    bJustTeleported = 0;
    FVector oldLocation = Location;
    const FVector adjusted = (Velocity + PhysicsVolume->ZoneVelocity) * deltaTime;
    FCheckResult hit;
    GWorld->MoveActor(this, adjusted, Rotation, 0, hit);
    if (hit.Time < 1.f) {
        Floor = hit.Normal;
        const FVector desiredDir = SafeNormal(adjusted);
        const FLOAT down = Dot(DownVector, SafeNormal(Velocity));
        if (std::fabs(hit.Normal.Z) < 0.2f && down < 0.5f && down > -0.2f) {
            const FLOAT stepZ = Location.Z;
            stepUp(DownVector, desiredDir, adjusted * (1.f - hit.Time), hit);
            oldLocation.Z = oldLocation.Z - stepZ + Location.Z;
        } else {
            processHitWall(hit.Normal, hit.Actor);
            const FVector oldHitNormal = hit.Normal;
            FVector delta = (adjusted - hit.Normal * Dot(adjusted, hit.Normal)) * (1.f - hit.Time);
            if (!(Dot(delta, adjusted) < 0.f)) {
                GWorld->MoveActor(this, delta, Rotation, 0, hit);
                if (hit.Time < 1.f) {
                    processHitWall(hit.Normal, hit.Actor);
                    TwoWallAdjust(desiredDir, delta, hit.Normal, oldHitNormal, hit.Time);
                    GWorld->MoveActor(this, delta, Rotation, 0, hit);
                }
            }
        }
    } else {
        Floor = UpVector;
    }
    if (!bJustTeleported)
        Velocity = MeanVelocity(oldLocation, Location, deltaTime);
}

// 823c8410
UBOOL APawn::checkFloor(FVector dir, FCheckResult& hit)
{
    GWorld->SingleLineCheck(hit, nullptr, Location - dir * MaxStepHeight, Location, TRACE_WorldSlice, GetCylinderExtent());
    if (!(hit.Time < 1.f))
        return 0;
    SetBase(hit.Actor, hit.Normal, 1);
    return 1;
}

// 823c8520: falls when there is none
UBOOL APawn::findNewFloor(FVector oldLocation, FLOAT deltaTime, FLOAT remainingTime, INT iterations)
{
    static const FVector directions[] = {{0.f, 0.f, 1.f}, {0.f, 1.f, 0.f}, {0.f, -1.f, 0.f}, {1.f, 0.f, 0.f}, {-1.f, 0.f, 0.f}, {0.f, 0.f, -1.f}};
    FCheckResult hit;
    for (const FVector& dir : directions)
        if (checkFloor(dir, hit))
            return 1;

    eventFalling();
    if (Physics == PHYS_Spider)
        SetPhysics(PHYS_Falling, nullptr, UpVector);
    if (Physics == PHYS_Falling) {
        const FLOAT velocityZ = Velocity.Z;
        if (!bJustTeleported && deltaTime > remainingTime)
            Velocity = MeanVelocity(oldLocation, Location, deltaTime - remainingTime);
        Velocity.Z = velocityZ;
        if (remainingTime > 0.005f)
            physFalling(remainingTime, iterations);
    }
    return 0;
}

// 823c8808: stepUp with the floor as the ground, a steep wall becomes the new floor
void APawn::SpiderstepUp(const FVector& desiredDir, const FVector& delta, FCheckResult& hit)
{
    FVector down = Floor * -1.f * MaxStepHeight;
    if (Dot(hit.Normal, Floor) < 0.1f) {
        GWorld->MoveActor(this, down * -1.f, Rotation, 0, hit);
        GWorld->MoveActor(this, delta, Rotation, 0, hit);
    } else {
        Floor = hit.Normal;
        down = Floor * -1.f * MaxStepHeight;
        GWorld->MoveActor(this, MakeVector(delta.X, delta.Y, hit.Normal.Z * Size(delta) + delta.Z), Rotation, 0, hit);
    }

    if (hit.Time < 1.f) {
        if (Dot(Floor, hit.Normal) < 0.1f && SizeSquared(delta) * hit.Time > 144.f) {
            // came far enough to try the next step
            GWorld->MoveActor(this, down, Rotation, 0, hit);
            SpiderstepUp(desiredDir, delta * (1.f - hit.Time), hit);
            return;
        }

        // turns the move from the old floor to the new one
        const FVector oldFloor = Floor;
        Floor = hit.Normal;
        down = Floor * -1.f * MaxStepHeight;
        hit.Normal.Z = 0.f;
        hit.Normal = SafeNormal(hit.Normal);
        const FVector oldHitNormal = hit.Normal;
        const FVector side = NormalizeOrKeep(Cross(Floor, oldFloor));
        const FVector oldForward = NormalizeOrKeep(Cross(side, oldFloor));
        FVector along = Cross(side, Floor) * Dot(delta, oldForward) + side * Dot(delta, side) + Floor * Dot(delta, oldFloor);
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
    GWorld->MoveActor(this, down, Rotation, 0, hit);
}

// 823c8dd8
void APawn::physSpider(FLOAT deltaTime, INT iterations)
{
    if (!Controller)
        return;
    if (IsNearlyZero(Floor) && !findNewFloor(Location, deltaTime, deltaTime, iterations))
        return;
    FVector accelDir = SafeNormal(Acceleration);
    CalcVelocity(accelDir, deltaTime, GroundSpeed, PhysicsVolume->GroundFriction, 0, 1, 0);

    // the whole speed goes along the floor
    Velocity = SafeNormal(Velocity - Floor * Dot(Floor, Velocity)) * Size(Velocity);
    const FVector desiredMove = Velocity, oldLocation = Location;
    const FLOAT maxStepSq = Square(MaxStepHeight);
    bJustTeleported = 0;
    iterations++;

    for (FLOAT remainingTime = deltaTime; remainingTime > 0.f && iterations < MaxPhysicsIterations;) {
        iterations++;
        FLOAT timeTick = remainingTime;
        if (remainingTime > 0.05f
            && ((Controller && Controller->GetAPlayerController())
                || SizeSquared(desiredMove) * remainingTime * remainingTime > std::min(Square(CylinderComponent->CollisionRadius), maxStepSq)))
            timeTick = HalfTick(remainingTime);
        remainingTime -= timeTick;

        const FVector delta = desiredMove * timeTick;
        FCheckResult hit;
        if (IsNearlyZero(delta)) {
            remainingTime = 0.f;
            const FVector feet = Location - Floor * CylinderComponent->CollisionHeight;
            GWorld->SingleLineCheck(hit, this, feet - Floor * SpiderFloorCheck, feet, TRACE_WorldSlice);
            const FLOAT floorDist = hit.Time * SpiderFloorCheck;
            if (Base == hit.Actor && !(floorDist > 4.6f) && !(floorDist < 4.1f))
                break;
        } else {
            GWorld->MoveActor(this, delta, Rotation, 0, hit);
            if (hit.Time < 1.f && !(hit.Actor && hit.Actor->GetAPawn()))
                SpiderstepUp(SafeNormal(delta), delta * (1.f - hit.Time), hit);
            if (Physics == PHYS_Swimming) {
                startSwimming(oldLocation, Velocity, timeTick, remainingTime, iterations);
                return;
            }
        }

        const FVector start = CollisionLocation(this);
        const FLOAT checkDist = MaxStepHeight + 2.f;
        GWorld->SingleLineCheck(hit, this, start - Floor * checkDist, start, TRACE_BaseCheck, GetCylinderExtent());
        if (hit.Time == 1.f) {
            GWorld->MoveActor(this, Floor * -8.f, Rotation, 0, hit);
            if (!findNewFloor(Location, deltaTime, deltaTime, iterations))
                return;
        } else {
            Floor = hit.Normal;
            GWorld->MoveActor(this, Floor * -1.f * checkDist, Rotation, 0, hit);
            if (hit.Actor != Base)
                SetBase(hit.Actor, hit.Normal, 1);
        }
    }

    if (!bJustTeleported)
        Velocity = MeanVelocity(oldLocation, Location, deltaTime);
    if (Controller)
        Controller->PostPhysSpider(deltaTime);
}

// 823c7840
void APawn::physLadder(FLOAT deltaTime, INT iterations)
{
    iterations++;
    Velocity = ZeroVector;
    const auto leaveLadder = [this] { SetPhysics(PhysicsVolume->bWaterVolume ? PHYS_Swimming : PHYS_Walking, nullptr, UpVector); };
    const auto fallIfAlone = [this] {
        if (!Controller)
            SetPhysics(PHYS_Falling, nullptr, UpVector);
    };
    if (!OnLadder || !Controller || IsZero(Acceleration)) {
        fallIfAlone();
        return;
    }

    ALadderVolume* const ladder = OnLadder;
    const UBOOL bClimbUp = Dot(Acceleration, ladder->ClimbDir + ladder->LookDir) > 0.f;
    FLOAT remainingTime = deltaTime;
    FCheckResult hit;
    if (!ladder->bNoPhysicalLadder && bClimbUp) {
        // first all the way to the ladder
        Velocity = ladder->LookDir * GroundSpeed;
        GWorld->MoveActor(this, ladder->LookDir * deltaTime * GroundSpeed, Rotation, 0, hit);
        remainingTime = (1.f - hit.Time) * deltaTime;
        if (!OnLadder) {
            leaveLadder();
            startNewPhysics(remainingTime, iterations);
            return;
        }
        if (remainingTime == 0.f)
            return;
    }

    const FVector accelDir = SafeNormal(Acceleration);
    Velocity = ZeroVector;
    if (!OnLadder->bAllowLadderStrafing || std::fabs(Dot(OnLadder->ClimbDir, accelDir)) > 0.1f)
        Velocity = OnLadder->ClimbDir * LadderSpeed;
    if (!bClimbUp)
        Velocity = Velocity * -1.f;
    if (OnLadder->bAllowLadderStrafing) {
        const FVector side = SafeNormal(Cross(OnLadder->LookDir, OnLadder->ClimbDir));
        Velocity = Velocity + side * Dot(side, accelDir) * LadderSpeed;
    }

    FVector delta = Velocity * remainingTime;
    GWorld->MoveActor(this, delta, Rotation, 0, hit);
    remainingTime = (1.f - hit.Time) * remainingTime;

    if (!OnLadder) {
        // past an end of the ladder
        if (GetGravityZ() * delta.Z > 0.f) {
            SetPhysics(PHYS_Falling, nullptr, UpVector);
            return;
        }
        // over the edge at the top: further up, forward, down again
        const FVector further = SafeNormal(delta) * (CylinderComponent->CollisionHeight * 1.1f);
        GWorld->MoveActor(this, further, Rotation, 0, hit);
        GWorld->MoveActor(this, ladder->LookDir * 0.5f * CylinderComponent->CollisionRadius, Rotation, 0, hit);
        GWorld->MoveActor(this, (further + delta) * -1.f, Rotation, 0, hit);
        GWorld->MoveActor(this, ladder->LookDir * (3.f - CylinderComponent->CollisionRadius * 0.5f), Rotation, 0, hit);
        Velocity = ZeroVector;
        leaveLadder();
        startNewPhysics(remainingTime, iterations);
        return;
    }

    if (hit.Time < 1.f && hit.Actor->bWorldGeometry) {
        // the floor or the ceiling, goes to the ladder or away from it
        const FVector oldLocation = Location;
        delta = OnLadder->LookDir * GroundSpeed * remainingTime;
        if (!bClimbUp)
            delta = delta * -1.f;
        GWorld->MoveActor(this, delta, Rotation, 0, hit);
        if (hit.Time < 1.f) {
            stepUp(DownVector, SafeNormal(delta), delta, hit);
            if (OnLadder && Physics != PHYS_Ladder)
                SetPhysics(PHYS_Ladder, nullptr, UpVector);
        }
        Velocity = MeanVelocity(oldLocation, Location, remainingTime);
    } else if (!OnLadder->bNoPhysicalLadder && !bClimbUp) {
        // stays close to a ladder that is not vertical
        const FVector climbDir = OnLadder->ClimbDir, lookDir = OnLadder->LookDir;
        GWorld->MoveActor(this, climbDir * -1.f * MaxStepHeight, Rotation, 0, hit);
        const FLOAT dist = hit.Time * MaxStepHeight;
        if (hit.Time == 1.f)
            GWorld->MoveActor(this, lookDir * deltaTime * GroundSpeed, Rotation, 0, hit);
        GWorld->MoveActor(this, climbDir * dist, Rotation, 0, hit);
        if (!OnLadder)
            leaveLadder();
    }
    fallIfAlone();
}
