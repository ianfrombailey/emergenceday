// how a pawn finds its place at a cover link.
#include <cmath>

#include "UnGeomTests.h"
#include "UnNavigation.h"
#include "UnOctree.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

namespace {

constexpr BYTE OwnerIsNavigationPoint = 1;
constexpr BYTE OwnerIsReachSpec = 2;
constexpr double kSmall = 0.0001;

FVector SlotLocation(ACoverLink* link, INT slotIdx) { return slotIdx < 0 ? link->Location : link->GetSlotLocation(slotIdx); }
FRotator SlotRotation(ACoverLink* link, INT slotIdx) { return slotIdx < 0 ? link->Rotation : link->GetSlotRotation(slotIdx); }

// away from the wall
FVector SlotNormal(const FRotator& rotation) { return SafeNormal2D(RotatorVector(rotation)) * -1.f; }
FVector NormalToTangent(const FVector& normal) { return Cross(normal, MakeVector(0.f, 0.f, 1.f)); }

// nan gives 1, two slots at the same place do that
FLOAT ClampPct(FLOAT f) { return f < 0.f ? 0.f : f < 1.f ? f : 1.f; }

}

// 821f4808: 0 at the left slot, 1 at the right one
FLOAT AWarPawn::GetCurrentSlotPct(ACoverLink* link, INT leftSlotIdx, INT rightSlotIdx)
{
    if (leftSlotIdx < 0)
        leftSlotIdx = LeftSlotIdx;
    if (rightSlotIdx < 0)
        rightSlotIdx = RightSlotIdx;
    const FVector left = SlotLocation(link, leftSlotIdx);
    const FVector delta = SlotLocation(link, rightSlotIdx) - left;
    return ClampPct(Dot(Location - left, SafeNormal(delta)) / std::sqrt(SizeSquared(delta)));
}

// 821f37c8: the place between slotIdx and the slot right of it that is nearest to the line from fromLoc
void AWarPawn::FillCoverPosInfo(ACoverLink* link, INT slotIdx, FVector fromLoc, FVector direction, FLOAT maxDistance, FCovPosInfo& out)
{
    const INT slots = link->Slots.Num();
    if (slots < 2) {
        out.Normal = SlotNormal(SlotRotation(link, slotIdx));
        out.Location = SlotLocation(link, slotIdx);
        out.LtToRtPct = 0.f;
        out.Link = link;
        out.LtSlotIdx = slotIdx;
        out.RtSlotIdx = slotIdx;
        out.Tangent = NormalToTangent(out.Normal);
        return;
    }
    if (link->bLooped && slotIdx + 1 == slots) {
        out.LtSlotIdx = slotIdx;
        out.RtSlotIdx = 0;
    } else if (link->bLooped && slotIdx == -1) {
        out.LtSlotIdx = 0;
        out.RtSlotIdx = slots - 1;
    } else if (slotIdx < slots - 1) {
        out.LtSlotIdx = slotIdx;
        out.RtSlotIdx = slotIdx + 1;
    }

    // the wall is AlignDist behind the slots
    const FVector leftNormal = SlotNormal(SlotRotation(link, out.LtSlotIdx));
    const FVector left = SlotLocation(link, out.LtSlotIdx) - leftNormal * link->AlignDist;
    const FVector rightNormal = SlotNormal(SlotRotation(link, out.RtSlotIdx));
    const FVector right = SlotLocation(link, out.RtSlotIdx) - rightNormal * link->AlignDist;
    const FVector delta = right - left;

    // measured at the height of the left slot
    FVector onWall, onLine;
    SegmentDistToSegment(left, MakeVector(right.X, right.Y, left.Z), fromLoc, fromLoc + direction * maxDistance, onWall, onLine);
    const FLOAT pct = ClampPct(Dot(onWall - left, SafeNormal2D(delta)) / std::sqrt(delta.X * delta.X + delta.Y * delta.Y));
    out.LtToRtPct = pct;
    out.Normal = SafeNormal2D(leftNormal + (rightNormal - leftNormal) * pct);
    out.Location = left + delta * pct + out.Normal * link->AlignDist;
    out.Link = link;
    out.Tangent = NormalToTangent(out.Normal);
}

// 821f4018: whether the place is better than the last one, by the angle or when near by the distance, and can be reached
UBOOL AWarPawn::ValidatePotentialCover(FVector fromLoc, FVector direction, FLOAT& outMinDotFov, FLOAT& outMaxDistanceSquared, FCovPosInfo& out)
{
    if (Dot(out.Normal, direction) > -((1.f - ClampPct(CoverAcquireFOV)) - kSmall))
        return 0;
    ACoverLink* link = out.Link;
    FVector place = out.Location;
    if (!link->bCircular) {
        place = place - out.Normal * link->AlignDist;
        // at the end of the wall the pawn may be up to AlignDist past the slot
        if (out.LtToRtPct <= kSmall || !(out.LtToRtPct < 0.9999)) {
            const FVector side = out.Tangent * link->AlignDist;
            FVector onLine;
            SegmentDistToSegment(place - side, side + place, fromLoc, direction * std::sqrt(outMaxDistanceSquared) + fromLoc, place, onLine);
        }
    }

    const FVector extent = GetCylinderExtent();
    const FVector delta = MakeVector(place.X - fromLoc.X, place.Y - fromLoc.Y, 0.f);
    const FLOAT distanceSquared = delta.Y * delta.Y + delta.X * delta.X;
    if (distanceSquared > outMaxDistanceSquared || std::fabs(place.Z - fromLoc.Z) > extent.Z * 2.5f)
        return 0;
    const FLOAT depth = Dot(out.Normal, delta);
    if (distanceSquared < extent.X * extent.X && !(depth < -0.001f) && !(depth > link->AlignDist)) {
        outMaxDistanceSquared = distanceSquared;
    } else {
        const FLOAT dot = Dot(SafeNormal2D(delta), direction);
        if (dot < outMinDotFov - kSmall)
            return 0;
        outMinDotFov = dot;
    }

    if (!link->bCircular && out.LtToRtPct != 0.f && out.LtToRtPct != 1.f) {
        const bool right = !(out.LtToRtPct < 0.5f);
        const FVector slot = SlotLocation(link, right ? out.RtSlotIdx : out.LtSlotIdx);
        const FLOAT distance = std::sqrt((slot.Y - out.Location.Y) * (slot.Y - out.Location.Y) + (slot.X - out.Location.X) * (slot.X - out.Location.X));
        if (distance < CoverSnapScale * extent.X) {
            out.LtToRtPct = right ? 1.f : 0.f;
            out.Location = slot;
        }
    }
    return pointReachable(out.Location, 0) != 0;
}

// 821f2f58
UBOOL AWarPawn::FindCoverFromLocAndDir(FVector fromLoc, FVector direction, FLOAT fov, FLOAT maxDistance, FCovPosInfo& outCovPosInfo)
{
    const FLOAT radius = CylinderComponent->CollisionRadius * 1.1f; // 82bc64b0
    maxDistance = maxDistance - radius < 0.f ? radius : maxDistance;
    direction = SafeNormal2D(direction);
    const FVector reach = direction * radius;

    FCovPosInfo info = {};
    FCheckResult hit;
    if (!GWorld->SingleLineCheck(hit, this, reach * 1.25f + fromLoc, fromLoc, 0x2286))
        fromLoc = fromLoc - reach * 0.5f;

    UBOOL found = 0;
    FLOAT minDot = 1.f - ClampPct(fov);
    FLOAT maxDistanceSquared = maxDistance * maxDistance;
    const auto consider = [&] {
        FLOAT dot = minDot;
        FLOAT distanceSquared = maxDistanceSquared;
        if (ValidatePotentialCover(fromLoc, direction, dot, distanceSquared, info)) {
            outCovPosInfo = info;
            minDot = dot;
            maxDistanceSquared = distanceSquared;
            found = 1;
        }
    };

    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint)
        nav->ClearForPathFinding();
    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->RadiusCheck(fromLoc, maxDistance + 512.f, objects);
    for (INT i = 0; i < objects.Num(); i++) {
        ACoverSlotMarker* marker = Cast<ACoverSlotMarker>(objects(i)->Owner);
        if (!marker && (objects(i)->OwnerType & OwnerIsReachSpec) && objects(i)->Owner)
            marker = Cast<ACoverSlotMarker>(static_cast<UReachSpec*>(objects(i)->Owner)->End.Nav);
        if (!marker || marker->bAlreadyVisited)
            continue;
        marker->bAlreadyVisited = 1;
        ACoverLink* link = marker->OwningSlot.Link;
        const INT slotIdx = marker->OwningSlot.SlotIdx;
        if (!link || slotIdx < 0 || slotIdx > link->Slots.Num() - 1 || link->bDisabled || !link->Slots(slotIdx).bEnabled
            || !link->IsValidClaim(Controller, slotIdx, 1, 1))
            continue;

        const INT slots = link->Slots.Num();
        if (!link->bCircular) {
            if (slots == 1) {
                FillCoverPosInfo(link, 0, fromLoc, direction, maxDistance, info);
                consider();
                continue;
            }
            // to the right of the slot, only half way when the next one is off
            if (slotIdx + 1 < slots || (link->bLooped && slotIdx + 1 == slots)) {
                FillCoverPosInfo(link, slotIdx, fromLoc, direction, maxDistance, info);
                if (!link->Slots(info.RtSlotIdx).bEnabled && info.LtToRtPct - 0.5f >= 0.f)
                    info.LtToRtPct = 0.5f;
                consider();
            }
            if (slotIdx - 1 >= 0 || (link->bLooped && slotIdx == 0)) {
                FillCoverPosInfo(link, slotIdx - 1, fromLoc, direction, maxDistance, info);
                if (!link->Slots(info.LtSlotIdx).bEnabled && !(info.LtToRtPct - 0.5f >= 0.f))
                    info.LtToRtPct = 0.5f;
                consider();
            }
        } else if (slots == 2) {
            const FVector origin = link->CircularOrigin;
            const FVector onCircle = SafeNormal2D(fromLoc - origin) * link->CircularRadius + origin;
            const FLOAT x = onCircle.X - fromLoc.X;
            const FLOAT y = onCircle.Y - fromLoc.Y;
            if (y * y + x * x > maxDistanceSquared * 1.1f)
                continue;
            FVector place;
            SphereDistToLine(origin, link->CircularRadius, MakeVector(fromLoc.X, fromLoc.Y, origin.Z), direction, place);
            info.Link = link;
            info.LtSlotIdx = 0;
            info.RtSlotIdx = 0;
            info.LtToRtPct = 0.f;
            info.Location = place;
            info.Normal = SafeNormal2D(place - origin);
            info.Tangent = NormalToTangent(info.Normal);
            consider();
        }
    }
    return found;
}

// 821f29c0
UBOOL AWarPawn::SetCoverInfoFromSlotInfo(FCovPosInfo& out, FCoverInfo slotInfo)
{
    ACoverLink* link = slotInfo.Link;
    if (!link)
        return 0;
    const INT slots = link->Slots.Num();
    out.Link = link;
    if (slots == 1) {
        out.LtSlotIdx = 0;
        out.RtSlotIdx = 0;
    } else {
        out.LtSlotIdx = slotInfo.SlotIdx == slots - 1 ? slotInfo.SlotIdx - 1 : slotInfo.SlotIdx;
        out.RtSlotIdx = out.LtSlotIdx + 1;
    }
    const bool left = slotInfo.SlotIdx == out.LtSlotIdx;
    out.LtToRtPct = left ? 0.f : 1.f;
    out.Location = SlotLocation(link, left ? out.LtSlotIdx : out.RtSlotIdx);

    if (link->bCircular) {
        out.Normal = SafeNormal2D(out.Location - link->CircularOrigin);
        out.Tangent = NormalToTangent(out.Normal);
        return 1;
    }
    if (slots == 1) {
        out.Normal = SlotNormal(link->Rotation + link->Slots(0).RotationOffset);
        out.Tangent = NormalToTangent(out.Normal);
        return 1;
    }
    if (slots < 2)
        return 0;
    out.Tangent = SafeNormal(SlotLocation(link, out.RtSlotIdx) - SlotLocation(link, out.LtSlotIdx));
    out.Normal = Cross(MakeVector(0.f, 0.f, 1.f), out.Tangent);
    return 1;
}

// 821f1338: whether there is a way over the wall and down on the other side, and a floor between the two heights
UBOOL AWarPawn::CanPerformMantleDown(FLOAT minMantleHeight, FLOAT maxMantleHeight, FRotator testRotation)
{
    if (!Base)
        return 0;
    if (testRotation.Pitch == 0 && testRotation.Yaw == 0 && testRotation.Roll == 0)
        testRotation = Rotation;
    const FVector start = CollisionComponent ? Location + CollisionComponent->Translation : Location;
    const FVector over = start + RotatorVector(testRotation) * 2.5f * CylinderComponent->CollisionRadius;
    const FVector down = MakeVector(0.f, 0.f, -1.f);
    const FVector extent = GetCylinderExtent();
    const FVector high = down * minMantleHeight + over;
    const FVector low = down * maxMantleHeight + over;
    FCheckResult hit;
    return GWorld->SingleLineCheck(hit, this, over, start, 0x22df, extent) && GWorld->SingleLineCheck(hit, this, high, over, 0x22df, extent)
        && !GWorld->SingleLineCheck(hit, this, low, high, 0x22df, extent);
}

// 821f15f0: moves the pawn out of what it is stuck in, or to the nearest navigation point
UBOOL AWarPawn::FitCollision()
{
    const FVector offset = CollisionComponent ? CollisionComponent->Translation : FVector{};
    const FVector start = Location + offset;
    FVector place = start;
    if (GWorld->FindSpot(GetCylinderExtent(), place)) {
        if (place.X != start.X || place.Y != start.Y || place.Z != start.Z)
            GWorld->FarMoveActor(this, place - offset);
        return 1;
    }

    TArray<FNavigationOctreeObject*> objects;
    GWorld->NavigationOctree->RadiusCheck(Location, 128.f, objects);
    ANavigationPoint* best = nullptr;
    FLOAT bestDistance = 1000000.f;
    for (INT i = 0; i < objects.Num(); i++) {
        if (!(objects(i)->OwnerType & OwnerIsNavigationPoint) || !objects(i)->Owner)
            continue;
        ANavigationPoint* nav = static_cast<ANavigationPoint*>(objects(i)->Owner);
        if (!nav->IsUsableAnchorFor(this))
            continue;
        const FLOAT height = (nav->Location.Z - Location.Z) * 2.f;
        const FLOAT distance = Square(nav->Location.X - Location.X) + height * height + Square(nav->Location.Y - Location.Y);
        if (distance < bestDistance) {
            bestDistance = distance;
            best = nav;
        }
    }
    return best && GWorld->FarMoveActor(this, best->Location);
}

// 821c4128
void AWarPawn::execGetCurrentSlotPct(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ACoverLink, link);
    P_GET_INT_OPTX(leftSlotIdx, -1);
    P_GET_INT_OPTX(rightSlotIdx, -1);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetCurrentSlotPct(link, leftSlotIdx, rightSlotIdx);
}

// 821c43e8
void AWarPawn::execFindCoverFromLocAndDir(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, fromLoc);
    P_GET_STRUCT(FVector, direction);
    P_GET_FLOAT(fov);
    P_GET_FLOAT(maxDistance);
    P_GET_STRUCT_REF(FCovPosInfo, outCovPosInfo);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FindCoverFromLocAndDir(fromLoc, direction, fov, maxDistance, *outCovPosInfo);
}

// 821c45b8
void AWarPawn::execValidatePotentialCover(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, fromLoc);
    P_GET_STRUCT(FVector, direction);
    P_GET_FLOAT_REF(outMinDotFov);
    P_GET_FLOAT_REF(outMaxDistanceSquared);
    P_GET_STRUCT_REF(FCovPosInfo, outCovPosInfo);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ValidatePotentialCover(fromLoc, direction, *outMinDotFov, *outMaxDistanceSquared, *outCovPosInfo);
}

// 821c4800
void AWarPawn::execFillCoverPosInfo(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ACoverLink, link);
    P_GET_INT(slotIdx);
    P_GET_STRUCT(FVector, fromLoc);
    P_GET_STRUCT(FVector, direction);
    P_GET_FLOAT(maxDistance);
    P_GET_STRUCT_REF(FCovPosInfo, outCovPosInfo);
    P_FINISH;
    FillCoverPosInfo(link, slotIdx, fromLoc, direction, maxDistance, *outCovPosInfo);
}

// 821c4fb0
void AWarPawn::execFitCollision(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FitCollision();
}

// 821c5030
void AWarPawn::execCanPerformMantleDown(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(minMantleHeight);
    P_GET_FLOAT(maxMantleHeight);
    P_GET_STRUCT(FRotator, testRotation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanPerformMantleDown(minMantleHeight, maxMantleHeight, testRotation);
}

// 821c52a0
void AWarPawn::execSetCoverInfoFromSlotInfo(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT_REF(FCovPosInfo, outCovInfo);
    P_GET_STRUCT(FCoverInfo, slotInfo);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetCoverInfoFromSlotInfo(*outCovInfo, slotInfo);
}
