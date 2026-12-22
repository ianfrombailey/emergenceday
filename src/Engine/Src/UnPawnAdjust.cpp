// pawns that ran into something: jumps out, and the ways around a wall.
#include "UnNavigation.h"

// 8239bdd8
void AAIController::SetAdjustLocation(FVector location)
{
    AdjustLoc = location;
    bAdjusting = 1;
}

// 823a3ee0
AActor* AActor::AssociatedLevelGeometry() { return bWorldGeometry ? this : nullptr; }

// 823940d0: whether a jump clears the wall ahead. checks the head on the way up and at the end
UBOOL APawn::PlayerJumpOutCheck(FVector dir, FVector destination, DWORD traceFlags, UBOOL bCheckHead)
{
    const FVector ahead = dir * 14.f;
    FCheckResult hit;
    if (bCheckHead) {
        const FVector head = MakeVector(Location.X, Location.Y, Location.Z + CylinderComponent->CollisionHeight);
        FVector top = MakeVector(head.X, head.Y, head.Z + MaxJumpHeight);
        GWorld->SingleLineCheck(hit, this, top, head, TRACE_World);
        if (hit.Time < 1.f)
            top = hit.Location;
        GWorld->SingleLineCheck(hit, this, destination, top, traceFlags);
        if (hit.Time < 1.f && hit.Actor != Controller->MoveTarget)
            return 0;
    }
    const FLOAT jumpHeight = MaxJumpHeight;
    GWorld->SingleLineCheck(hit, this, MakeVector(Location.X, Location.Y, Location.Z + jumpHeight), Location, TRACE_World, GetCylinderExtent());
    if (!(hit.Time > 0.5f))
        return 0;
    const FVector top = MakeVector(Location.X, Location.Y, Location.Z + jumpHeight * hit.Time);
    GWorld->SingleLineCheck(hit, this, top + ahead, top, traceFlags, GetCylinderExtent());
    return hit.Time == 1.f;
}

UBOOL APawn::TryAdjustLocation(const FVector& position, const FVector& ahead, DWORD traceFlags)
{
    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, position, Location, traceFlags, GetCylinderExtent());
    if (hit.Time != 1.f)
        return 0;
    GWorld->SingleLineCheck(hit, this, position + ahead, position, traceFlags, GetCylinderExtent());
    if (hit.Time != 1.f)
        return 0;
    Controller->SetAdjustLocation(position);
    return 1;
}

// the flags for the ways around hitActor, pawns count when it is no part of the world
static DWORD AdjustTraceFlags(const AActor* hitActor) { return hitActor && !hitActor->bWorldGeometry ? TRACE_AllBlocking | TRACE_SingleResult : TRACE_StaticSight; }

// 823943a0
UBOOL APawn::PickWallAdjust(FVector wallHitNormal, AActor* hitActor)
{
    if (Physics == PHYS_Falling || !Controller)
        return 0;
    if (Physics == PHYS_Flying || Physics == PHYS_Swimming)
        return PickWallAdjust3D(wallHitNormal, hitActor);

    const DWORD traceFlags = AdjustTraceFlags(hitActor);
    const FVector eye = MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight);
    FVector dir = Controller->DesiredDirection();
    const FLOAT zDiff = dir.Z;
    dir.Z = 0.f;
    FLOAT adjustDist = CylinderComponent->CollisionRadius * 2.5f;
    AActor* goal = Controller->MoveTarget ? Controller->MoveTarget->AssociatedLevelGeometry() : nullptr;
    if (zDiff < CylinderComponent->CollisionHeight && SizeSquared(dir) - Square(CylinderComponent->CollisionRadius) < 0.f)
        return 0;
    const FLOAT distance = std::sqrt(SizeSquared(dir));
    if (distance == 0.f)
        return 0;
    dir = dir * (1.f / distance);
    const FVector& destination = Controller->Destination;

    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, destination, eye, traceFlags);
    if (hit.Actor && hit.Actor != goal)
        adjustDist = CylinderComponent->CollisionRadius + adjustDist;

    // looks for the side the destination can be seen from
    FVector side = MakeVector(dir.Y, dir.X * -1.f, 0.f);
    FVector eyeOffset = side * 1.4f * CylinderComponent->CollisionRadius;
    UBOOL bOtherSide = 0;
    UBOOL bBothBlocked = 0;
    GWorld->SingleLineCheck(hit, this, destination, eye + eyeOffset, traceFlags);
    if (hit.Actor && hit.Actor != goal) {
        side = side * -1.f;
        eyeOffset = eyeOffset * -1.f;
        bOtherSide = 1;
        GWorld->SingleLineCheck(hit, this, destination, eye + eyeOffset, traceFlags);
        bBothBlocked = hit.Actor && hit.Actor != goal;
    }

    if (Physics == PHYS_Walking && bCanJump && PlayerJumpOutCheck(dir, destination, traceFlags, bBothBlocked)) {
        Controller->JumpOverWall(wallHitNormal);
        return 1;
    }
    if (bBothBlocked)
        return 0;

    const FVector ahead = dir * 14.f;
    if (TryAdjustLocation(Location + side * adjustDist, ahead, traceFlags))
        return 1;
    if (bOtherSide)
        return 0;
    GWorld->SingleLineCheck(hit, this, destination, eye - eyeOffset, traceFlags);
    if (hit.Time < 1.f)
        return 0;
    return TryAdjustLocation(Location - side * adjustDist, ahead, traceFlags);
}

// 82394b50: the same for pawns that fly or swim, they can also go over or under
UBOOL APawn::PickWallAdjust3D(FVector wallHitNormal, AActor* hitActor)
{
    const DWORD traceFlags = AdjustTraceFlags(hitActor);
    const FVector eye = MakeVector(Location.X, Location.Y, Location.Z + BaseEyeHeight);
    FVector dir = Controller->DesiredDirection();
    const FLOAT zDiff = dir.Z;
    dir.Z = 0.f;
    const FLOAT adjustDist = CylinderComponent->CollisionRadius * 2.5f;
    AActor* goal = Controller->MoveTarget ? Controller->MoveTarget->AssociatedLevelGeometry() : nullptr;
    const FVector& destination = Controller->Destination;
    const FLOAT distSq = SizeSquared(dir);
    INT triedVertical = 0; // 1 up, -1 down
    FCheckResult hit;

    if (zDiff < CylinderComponent->CollisionHeight) {
        if (distSq - Square(CylinderComponent->CollisionRadius) < 0.f)
            return 0;
        if (distSq < CylinderComponent->CollisionHeight * CylinderComponent->CollisionHeight * 4.f) {
            // close to it, goes up or down first
            triedVertical = Location.Z > destination.Z ? -1 : 1;
            const FVector position = MakeVector(Location.X, Location.Y, Location.Z + CylinderComponent->CollisionHeight * 2.f * triedVertical);
            if (TryAdjustLocation(position, SafeNormal(dir) * CylinderComponent->CollisionRadius, traceFlags))
                return 1;
        }
    }
    const FLOAT distance = std::sqrt(distSq);
    if (distance == 0.f)
        return 0;
    dir = dir * (1.f / distance);
    const FVector ahead = dir * 14.f;

    GWorld->SingleLineCheck(hit, this, destination, eye, traceFlags);
    if (hit.Actor != goal && zDiff > 0.f) {
        // the goal is higher. there must be room for twice the way
        const FLOAT up = CylinderComponent->CollisionHeight * 2.f;
        GWorld->SingleLineCheck(hit, this, MakeVector(Location.X, Location.Y, Location.Z + up * 2.f), Location, traceFlags, GetCylinderExtent());
        if (hit.Time == 1.f) {
            Controller->SetAdjustLocation(MakeVector(Location.X, Location.Y, Location.Z + up));
            return 1;
        }
    }

    FVector side = MakeVector(dir.Y, dir.X * -1.f, 0.f);
    FVector eyeOffset = side * 1.4f * CylinderComponent->CollisionRadius;
    UBOOL bOtherSide = 0;
    GWorld->SingleLineCheck(hit, this, destination, eye + eyeOffset, traceFlags);
    if (hit.Actor != goal) {
        side = side * -1.f;
        eyeOffset = eyeOffset * -1.f;
        bOtherSide = 1;
        GWorld->SingleLineCheck(hit, this, destination, eye + eyeOffset, traceFlags);
        if (hit.Actor != goal)
            return 0;
    }
    if (TryAdjustLocation(Location + side * adjustDist, ahead, traceFlags))
        return 1;
    if (!bOtherSide) {
        GWorld->SingleLineCheck(hit, this, destination, eye - eyeOffset, traceFlags);
        if (hit.Time < 1.f)
            return 0;
        if (TryAdjustLocation(Location - side * adjustDist, ahead, traceFlags))
            return 1;
    }

    const FLOAT climb = CylinderComponent->CollisionHeight * 2.5f;
    if (triedVertical != 1) {
        const FVector position = MakeVector(Location.X, Location.Y, Location.Z + climb);
        GWorld->SingleLineCheck(hit, this, position, Location, traceFlags, GetCylinderExtent());
        if (hit.Time > 0.7f) {
            GWorld->SingleLineCheck(hit, this, position + ahead, position, traceFlags, GetCylinderExtent());
            if (hit.Time == 1.f || hit.Normal.Z > 0.7f) {
                Controller->SetAdjustLocation(position);
                return 1;
            }
        }
    }
    if (triedVertical != -1) {
        const FVector position = MakeVector(Location.X, Location.Y, Location.Z + climb * -1.f);
        GWorld->SingleLineCheck(hit, this, position, Location, traceFlags, GetCylinderExtent());
        if (hit.Time > 0.7f) {
            GWorld->SingleLineCheck(hit, this, position + ahead, position, traceFlags, GetCylinderExtent());
            if (hit.Time == 1.f) {
                Controller->SetAdjustLocation(position);
                return 1;
            }
        }
    }
    return 0;
}
