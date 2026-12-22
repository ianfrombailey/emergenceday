// the physics modes of actors that are no pawns.
#include "UnMatrix.h"
#include "UnNavigation.h"

constexpr INT MaxPhysicsIterations = 8, MaxBounces = 2;
constexpr FLOAT MinWalkZ = 0.7f;
constexpr FLOAT MinFloorDist = 1.9f, MaxFloorDist = 2.4f; // how far a walking actor is above the floor

namespace {
FVector MeanVelocity(const FVector& from, const FVector& to, FLOAT time) { return (to - from) * (1.f / time); }
} // namespace

// 823c4c88
void AActor::physFalling(FLOAT deltaTime, INT iterations)
{
    CheckStillInWorld();
    const FVector realAcceleration = Acceleration;
    GrowCollision();

    INT numBounces = 0;
    FLOAT remainingTime = deltaTime;
    while (remainingTime > 0.f && iterations < MaxPhysicsIterations) {
        iterations++;
        FLOAT timeTick = remainingTime > 0.05f ? std::min(0.05f, remainingTime * 0.5f) : remainingTime;
        remainingTime -= timeTick;
        const FVector oldLocation = Location;
        FVector oldVelocity = Velocity;
        const FLOAT oldVelocityZ = Velocity.Z;
        bJustTeleported = 0;

        FLOAT buoyancy = 0.f, friction = 0.f;
        GetNetBuoyancy(buoyancy, friction);
        Velocity = Acceleration + oldVelocity * (1.f - friction * timeTick); // the acceleration is not scaled with the time
        Velocity.Z = (1.f - buoyancy) * GetGravityZ() * timeTick + Velocity.Z;

        const FVector moveVelocity = Velocity;
        FVector adjusted = (Velocity + PhysicsVolume->ZoneVelocity) * timeTick;
        FCheckResult hit;
        GWorld->MoveActor(this, adjusted, Rotation, 0, hit);
        if (Velocity != moveVelocity) // a touch changed it
            bJustTeleported = 1;
        if (bDeleteMe)
            return;

        if (hit.Time < 1.f && ShrinkCollision(hit.Actor, oldLocation)) {
            timeTick *= 1.f - hit.Time;
            adjusted = (PhysicsVolume->ZoneVelocity + Velocity) * timeTick;
            GWorld->MoveActor(this, adjusted, Rotation, 0, hit);
            if (bDeleteMe)
                return;
        }

        if (hit.Time < 1.f) {
            if (!bBounce && !(hit.Normal.Z < MinWalkZ)) {
                const FLOAT left = (1.f - hit.Time) * timeTick + remainingTime;
                if (!bJustTeleported && hit.Time > 0.1f && hit.Time * timeTick > 0.003f)
                    Velocity = MeanVelocity(oldLocation, Location, hit.Time * timeTick);
                processLanded(hit.Normal, hit.Actor, left, iterations);
                return;
            }
            processHitWall(hit.Normal, hit.Actor);
            if (bDeleteMe || Physics != PHYS_Falling)
                return;
            if (bBounce) {
                if (numBounces < MaxBounces)
                    remainingTime += (1.f - hit.Time) * timeTick;
                bJustTeleported = 1;
                numBounces++;
                continue;
            }

            const FVector oldHitNormal = hit.Normal;
            FVector delta = (adjusted - hit.Normal * Dot(adjusted, hit.Normal)) * (1.f - hit.Time);
            if (!(Dot(delta, adjusted) < 0.f)) {
                if (delta.Z > 0.f) // slows down on the way up
                    delta = delta * 0.5f;
                GWorld->MoveActor(this, delta, Rotation, 0, hit);
                if (bDeleteMe)
                    return;
                if (hit.Time < 1.f) {
                    if (!(hit.Normal.Z < MinWalkZ)) {
                        processLanded(hit.Normal, hit.Actor, 0.f, iterations);
                        return;
                    }
                    processHitWall(hit.Normal, hit.Actor);
                    if (bDeleteMe)
                        return;
                    TwoWallAdjust(SafeNormal(adjusted), delta, hit.Normal, oldHitNormal, hit.Time);
                    const UBOOL bDitch = oldHitNormal.Z > 0.f && hit.Normal.Z > 0.f && delta.Z == 0.f && Dot(hit.Normal, oldHitNormal) < 0.f;
                    GWorld->MoveActor(this, delta, Rotation, 0, hit);
                    if (bDeleteMe)
                        return;
                    if (bDitch || !(hit.Normal.Z < MinWalkZ)) {
                        processLanded(hit.Normal, hit.Actor, 0.f, iterations);
                        return;
                    }
                }
            }
            oldVelocity = MeanVelocity(oldLocation, Location, timeTick);
        }

        if (!bJustTeleported) {
            // the speed at the end of the step
            Velocity = MeanVelocity(oldLocation, Location, timeTick) - PhysicsVolume->ZoneVelocity;
            if (Velocity.Z < oldVelocityZ || !(oldVelocityZ < 0.f))
                Velocity = Velocity * 2.f - MakeVector(oldVelocity.X, oldVelocity.Y, oldVelocityZ);
            if (SizeSquared(Velocity) > Square(GetTerminalVelocity()))
                Velocity = SafeNormal(Velocity) * GetTerminalVelocity();
        }
    }
    Acceleration = realAcceleration;
}

// 823c6df8: slides over the floor and follows it down slopes
void AActor::physWalking(FLOAT deltaTime, INT iterations)
{
    Acceleration.Z = 0.f;
    Velocity.Z = 0.f;
    Velocity = Velocity + Acceleration * deltaTime;
    const FVector delta = Velocity * deltaTime;
    MoveSmooth(delta);

    const FVector gravDir = MakeVector(0.f, 0.f, GetGravityZ() > 0.f ? 1.f : -1.f);
    FVector down = gravDir * 37.f;
    FCheckResult hit;
    const FVector start = CollisionLocation(this);
    GWorld->SingleLineCheck(hit, this, start + down, start, TRACE_AllBlocking, GetCylinderExtent());
    const FLOAT floorDist = hit.Time * 37.f;

    const auto moveToFloor = [&](const FVector& move) {
        GWorld->MoveActor(this, move, Rotation, 0, hit);
        if (hit.Actor != Base && Physics == PHYS_Walking)
            SetBase(hit.Actor, hit.Normal);
    };
    // on a slope that is too steep the actor slides along it, unless it moves away from it
    if (hit.Normal.Z < MinWalkZ && !IsNearlyZero(delta) && Dot(delta, hit.Normal) < 0.f) {
        const FVector slide = MakeVector(0.f, 0.f, -35.f);
        moveToFloor(slide - hit.Normal * Dot(slide, hit.Normal));
        return;
    }
    if (hit.Time < 1.f && (hit.Actor != Base || floorDist > MaxFloorDist)) {
        moveToFloor(down);
        return;
    }
    if (floorDist < MinFloorDist) {
        GWorld->MoveActor(this, MakeVector(0.f, 0.f, (MinFloorDist + MaxFloorDist) * 0.5f - floorDist), Rotation, 0, hit);
        return;
    }
    if (!(hit.Time < 1.f) || hit.Normal.Z < MinWalkZ) {
        eventFalling();
        if (Physics == PHYS_Walking)
            SetPhysics(PHYS_Falling);
    }
}
