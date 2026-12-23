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

// 823c75c8: a projectile gets no faster than its acceleration
void AActor::BoundProjectileVelocity()
{
    if (Acceleration.X == 0.f && Acceleration.Y == 0.f && Acceleration.Z == 0.f)
        return;
    if (SizeSquared(Velocity) > SizeSquared(Acceleration))
        Velocity = SafeNormal(Velocity) * sqrtf(SizeSquared(Acceleration));
}

// 823c7728
void AProjectile::BoundProjectileVelocity()
{
    if (SizeSquared(Velocity) > MaxSpeed * MaxSpeed) {
        Velocity = SafeNormal(Velocity) * MaxSpeed;
        Acceleration = MakeVector(0.f, 0.f, 0.f);
    }
}

// 823c72e0
void AActor::physProjectile(FLOAT deltaTime, INT iterations)
{
    CheckStillInWorld();
    bJustTeleported = 0;
    if (bCollideActors)
        GrowCollision();
    if (Acceleration.X != 0.f || Acceleration.Y != 0.f || Acceleration.Z != 0.f) {
        Velocity = Velocity + Acceleration * deltaTime;
        BoundProjectileVelocity();
    }

    INT numBounces = 0;
    FLOAT remainingTime = deltaTime;
    while (remainingTime > 0.f && !bDeleteMe && Physics != PHYS_None) {
        iterations++;
        const FLOAT timeTick = remainingTime;
        remainingTime = 0.f;
        const FVector oldLocation = Location;
        FCheckResult hit;
        GWorld->MoveActor(this, Velocity * timeTick, Rotation, 0, hit);
        if (bDeleteMe || !(hit.Time < 1.f) || bJustTeleported)
            return;

        if (ShrinkCollision(hit.Actor, oldLocation)) {
            remainingTime = (1.f - hit.Time) * timeTick;
            continue;
        }
        processHitWall(hit.Normal, hit.Actor);
        if (bDeleteMe || !bBounce)
            return;
        if (numBounces < MaxBounces)
            remainingTime = (1.f - hit.Time) * timeTick;
        numBounces++;
        if (Physics == PHYS_Falling) {
            physFalling(remainingTime, iterations);
            return;
        }
    }
}

// 823c29c0
void AProjectile::processHitWall(FVector hitNormal, AActor* hitActor)
{
    if (hitActor) {
        // only the big collision hit it
        if (bSwitchToZeroCollision && hitActor->CollisionComponent && !hitActor->CollisionComponent->BlockZeroExtent)
            return;
        APortalTeleporter* const portal = hitActor->GetAPortalTeleporter();
        if (portal && portal->TransformActor(this))
            return;
    }
    eventHitWall(hitNormal, hitActor);
}

constexpr DWORD TRACE_Projectile = 0x62df;

// 823c3260
UBOOL AProjectile::ShrinkCollision(AActor* hitActor, const FVector& startLocation)
{
    if (!bSwitchToZeroCollision || !CylinderComponent || (CylinderComponent->CollisionHeight == 0.f && CylinderComponent->CollisionRadius == 0.f))
        return 0;
    // the way must be free for a thin projectile, seen from both sides
    const FVector ahead = SafeNormal(Location - startLocation) * 100.f;
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, Location + ahead, Location, TRACE_Projectile);
    if (hit.Time != 1.f)
        return 0;
    GWorld->SingleLineCheck(hit, this, Location, Location + ahead, TRACE_Projectile);
    if (hit.Time != 1.f)
        return 0;
    bSwitchToZeroCollision = 0;
    CylinderComponent->SetSize(0.f, 0.f);
    ZeroCollider = hitActor;
    return 1;
}

// 823c34e0: takes the size of the default object back when the actor that was passed is out of the way
void AProjectile::GrowCollision()
{
    if (!ZeroCollider)
        return;
    const UCylinderComponent* const cylinder = Cast<UCylinderComponent>(static_cast<AActor*>(Class->GetDefaultObject())->CollisionComponent);
    if (!cylinder)
        return;
    const FVector extent = MakeVector(cylinder->CollisionRadius, cylinder->CollisionRadius, cylinder->CollisionHeight);
    FCheckResult hit;
    const UBOOL bFree = ZeroCollider->CollisionComponent ? ZeroCollider->CollisionComponent->PointCheck(hit, Location, extent)
                                                         : GWorld->LevelPointCheck(hit, nullptr, Location, extent);
    if (bFree) {
        ZeroCollider = nullptr;
        bSwitchToZeroCollision = 1;
        SetCollisionSize(cylinder->CollisionRadius, cylinder->CollisionHeight);
    }
}

// 82407440
UInterpGroupInst* USeqAct_Interp::FindGroupInst(AActor* actor)
{
    if (!actor || actor->bDeleteMe)
        return nullptr;
    for (INT i = 0; i < GroupInst.Num(); i++)
        if (GroupInst(i)->GroupActor == actor)
            return GroupInst(i);
    return nullptr;
}

// 82404c98
UBOOL AActor::FindInterpMoveTrack(UInterpTrackMove*& track, UInterpTrackInst*& trackInst, USeqAct_Interp*& seq)
{
    for (INT i = 0; i < LatentActions.Num(); i++) {
        USeqAct_Interp* const interp = Cast<USeqAct_Interp>(LatentActions(i));
        if (!interp)
            continue;
        UInterpGroupInst* const group = interp->FindGroupInst(this);
        for (INT j = 0; j < group->Group->InterpTracks.Num(); j++) {
            if (UInterpTrackMove* const move = Cast<UInterpTrackMove>(group->Group->InterpTracks(j))) {
                track = move;
                trackInst = group->TrackInst(j);
                seq = interp;
                return 1;
            }
        }
    }
    track = nullptr;
    trackInst = nullptr;
    seq = nullptr;
    return 0;
}

constexpr FLOAT MaxRootMotionLag = 200.f; // farther away an actor goes to its place at once

// 823c96c0: the move track of a matinee moves the actor
void AActor::physInterpolating(FLOAT deltaTime)
{
    UInterpTrackMove* track;
    UInterpTrackInst* trackInst;
    USeqAct_Interp* seq;
    UBOOL bMoved = 0;
    if (FindInterpMoveTrack(track, trackInst, seq)) {
        FVector newLocation = Location;
        FRotator newRotation = Rotation;
        track->GetLocationAtTime(trackInst, seq->Position, newLocation, newRotation);
        const FVector oldLocation = Location;
        const FRotator oldRotation = Rotation;

        // an animation with root motion sets how far a pawn gets
        APawn* const pawn = GetAPawn();
        USkeletalMeshComponent* const mesh = pawn ? pawn->Mesh : nullptr;
        if (mesh && mesh->RootMotionMode == RMM_Velocity && mesh->PreviousRMM != RMM_Ignore) {
            const FVector toGo = newLocation - Location;
            const FLOAT distance = sqrtf(SizeSquared(toGo));
            if (distance > 0.0001f && distance < MaxRootMotionLag) {
                const FLOAT rootDistance = sqrtf(SizeSquared(mesh->RootMotionDelta.Translation));
                newLocation = Location + SafeNormal(toGo) * (distance - rootDistance >= 0.f ? rootDistance : distance);
                mesh->RootMotionDelta.Translation = MakeVector(0.f, 0.f, 0.f);
            }
        }

        FCheckResult hit;
        Velocity = MeanVelocity(Location, newLocation, deltaTime);
        GWorld->MoveActor(this, newLocation - Location, newRotation, 0, hit);
        Velocity = MeanVelocity(oldLocation, Location, deltaTime);
        bMoved = !(oldRotation == Rotation) || oldLocation != Location;

        if (Base) {
            const INT bone = BaseSkelComponent ? BaseSkelComponent->MatchRefBone(BaseBoneName) : -1;
            const FMatrix baseToWorld = bone != -1 ? BaseSkelComponent->GetBoneMatrix(bone) : MakeTransform(Base->Rotation, Base->Location);
            const FMatrix relative = MakeTransform(Rotation, Location) * MatrixInverse(baseToWorld);
            RelativeLocation = MatrixRow(relative, 3);
            RelativeRotation = MatrixRotator(relative);
        }
    } else {
        Velocity = MakeVector(0.f, 0.f, 0.f);
    }

    if (bIsMoving && !bMoved)
        ForceUpdateComponents();
    bIsMoving = bMoved;
}
