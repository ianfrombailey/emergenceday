// cover links: where the slots look from, how they are set up, and what they can fire at.
#include "EngineClasses.h"
#include "UnNavigation.h"

void DestroyScout();
AScout* GetScout();

namespace {

const FVector OneUnitExtent = {1.f, 1.f, 1.f};

FVector AxisX(const FRotator& r) { return TransformNormal(MakeRotationMatrix(r), MakeVector(1.f, 0.f, 0.f)); }
FVector AxisX(const FMatrix& m) { return TransformNormal(m, MakeVector(1.f, 0.f, 0.f)); }
FVector AxisY(const FMatrix& m) { return TransformNormal(m, MakeVector(0.f, 1.f, 0.f)); }
FVector AxisZ(const FMatrix& m) { return TransformNormal(m, MakeVector(0.f, 0.f, 1.f)); }

// a negative index means the link itself
FVector LocationOf(ACoverLink* link, INT slotIdx) { return slotIdx < 0 ? link->Location : link->GetSlotLocation(slotIdx); }
FRotator RotationOf(ACoverLink* link, INT slotIdx) { return slotIdx < 0 ? link->Rotation : link->GetSlotRotation(slotIdx); }

FLOAT HeightOf(const ACoverLink* link, INT slotIdx)
{
    if (slotIdx < 0 || slotIdx >= link->Slots.Num())
        return 0.f;
    return link->Slots(slotIdx).CoverType == CT_MidLevel ? link->MidHeight : link->StandHeight;
}

FVector ToLocal(const ACoverLink* link, const FVector& worldPoint)
{
    return InverseTransformNormal(MakeRotationMatrix(link->Rotation), worldPoint - link->Location);
}

FCoverReference MakeCoverReference(ACoverLink* link, INT slotIdx, INT direction = 0)
{
    FCoverReference ref = {};
    ref.Nav = link;
    ref.Guid = link->NavGuid;
    ref.SlotIdx = slotIdx;
    ref.Direction = direction;
    return ref;
}

// a slot that looks for targets, with what the tests for each target need
struct FFireLinkSource {
    ACoverLink* Link;
    INT SlotIdx;
    FCoverSlot* Slot;
    FVector ViewPoint;
    FVector Location;
    FRotator Rotation;
    FMatrix Axes;
    BYTE Type;
    INT* OutLinkIdx; // where the index of a new link goes

    // 823afec0
    FFireLinkSource(ACoverLink* link, INT slotIdx, BYTE type, INT* outLinkIdx)
        : Link(link), SlotIdx(slotIdx), Slot(&link->Slots(slotIdx)), ViewPoint(link->GetSlotViewPoint(slotIdx, type, CA_Default)),
          Location(LocationOf(link, slotIdx)), Rotation(RotationOf(link, slotIdx)), Axes(MakeRotationMatrix(Rotation)), Type(type),
          OutLinkIdx(outLinkIdx)
    {
    }
};

// 823a7cc8: whether a slot, or a pawn that leans out of it, is seen from viewPoint
UBOOL IsSlotVisibleFrom(AActor* source, ACoverLink* link, INT slotIdx, const FVector& viewPoint)
{
    const FCoverSlot& slot = link->Slots(slotIdx);
    const auto isClear = [&](BYTE action) {
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, source, link->GetSlotViewPoint(slotIdx, CT_None, action), viewPoint, TRACE_StaticSight);
        return hit.Actor == nullptr;
    };
    return isClear(slot.CoverType == CT_MidLevel ? CA_PopUp : CA_Default) || (slot.bLeanLeft && isClear(CA_LeanLeft))
        || (slot.bLeanRight && isClear(CA_LeanRight));
}

// 823ab460: links a slot to a target that it can fire at, and marks the slots that are open to it
UBOOL FindFireActions(ACoverLink* link, FFireLinkSource& source, const FCoverInfo& target)
{
    FVector targetLocation = LocationOf(target.Link, target.SlotIdx);
    targetLocation.Z += HeightOf(target.Link, target.SlotIdx) * 0.2f;
    const FMatrix targetAxes = MakeRotationMatrix(RotationOf(target.Link, target.SlotIdx));

    const FVector toTarget = targetLocation - source.Location;
    if (!(Size(toTarget) <= link->MaxFireLinkDist))
        return 0;

    const FVector direction = SafeNormal(toTarget);
    const FVector side = AxisY(source.Axes);
    const auto canHit = [&](BYTE action) {
        return IsSlotVisibleFrom(link, target.Link, target.SlotIdx, source.Link->GetSlotViewPoint(source.SlotIdx, source.Type, action));
    };
    TArray<INT> actions;
    if (source.Slot->bLeanLeft && Dot(direction, side * -1.f) >= -0.45 && canHit(CA_LeanLeft))
        actions.AddItem(CA_StepLeft);
    if (source.Slot->bLeanRight && Dot(direction, side) >= -0.45 && canHit(CA_LeanRight))
        actions.AddItem(CA_StepRight);
    if (source.Type == CT_MidLevel
        && IsSlotVisibleFrom(link, target.Link, target.SlotIdx, source.Link->GetSlotViewPoint(source.SlotIdx, CT_MidLevel, CA_PopUp)))
        actions.AddItem(CA_PopUp);

    UBOOL bLinked = 0;
    const FVector forward = AxisX(source.Rotation);
    if (actions.Num() > 0 && Dot(forward, direction) >= 0.45 && Dot(toTarget, forward) > 128.f) {
        TArray<FFireLink>& links = source.Slot->FireLinks;
        const INT linkIdx = links.AddZeroed();
        FFireLink& fireLink = links(linkIdx);
        fireLink.TargetLink.Nav = target.Link;
        fireLink.TargetSlotIdx = target.SlotIdx;
        fireLink.LastLinkLocation = target.Link->Location;
        fireLink.bFallbackLink = Dot(direction, forward) < 0.65;
        fireLink.CoverType = source.Type;
        for (INT i = 0; i < actions.Num(); i++)
            fireLink.CoverActions.AddItem(static_cast<BYTE>(actions(i)));
        if (source.OutLinkIdx)
            *source.OutLinkIdx = linkIdx;
        bLinked = 1;
    }

    if (!target.Link->IsExposedTo(target.SlotIdx, FCoverInfo{link, source.SlotIdx})) {
        const FVector toSource = NormalizeOrKeep(source.Location - targetLocation);
        const FCoverSlot& targetSlot = target.Link->Slots(target.SlotIdx);
        const FLOAT aside = Dot(AxisY(targetAxes), toSource);
        const UBOOL bLeansThere = (targetSlot.bLeanLeft && aside < -0.25f) || (targetSlot.bLeanRight && aside > 0.25f);
        if (Dot(AxisX(targetAxes), toSource) <= (bLeansThere ? 0.85f : 0.4f))
            source.Slot->ExposedFireLinks.AddItem(MakeCoverReference(target.Link, target.SlotIdx));
    }
    return bLinked;
}

// 823a9500: the slots of the level that share the place of this one
void BuildOverlaps(AScout* scout, ACoverLink* link, INT slotIdx)
{
    if (!scout || !link)
        return;
    const FVector location = LocationOf(link, slotIdx);
    const FLOAT width = scout->GetSize(FName(TEXT("Human"), FNAME_Find)).X * 2.f;
    const FLOAT height = HeightOf(link, slotIdx);
    const FLOAT top = height * 0.5f + location.Z;
    const FLOAT bottom = top - height;

    for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
        ACoverLink* const other = Cast<ACoverLink>(nav);
        if (!other)
            continue;
        for (INT i = 0; i < other->Slots.Num(); i++) {
            if (other == link && i == slotIdx)
                continue;
            const FVector otherLocation = LocationOf(other, i);
            const FLOAT otherHeight = HeightOf(other, i);
            const FLOAT otherTop = otherHeight * 0.5f + otherLocation.Z;
            const FLOAT otherBottom = otherTop - otherHeight;
            if (!(Square(otherLocation.X - location.X) + Square(otherLocation.Y - location.Y) < width * width))
                continue;
            if ((otherTop <= top && bottom <= otherBottom) || (top <= otherTop && otherBottom <= bottom) || (otherTop <= top && bottom <= otherTop)
                || (otherBottom <= top && bottom <= otherBottom))
                link->Slots(slotIdx).OverlapClaims.AddItem(MakeCoverReference(other, i));
        }
    }
}

// 823a8350: whether a pawn can climb from a slot over its cover to a slot at the other side
UBOOL CanMantleTo(ACoverLink* link, INT slotIdx, ACoverLink* other, INT otherIdx, FLOAT& facing, FLOAT& distance)
{
    if (!other || other->Slots(otherIdx).CoverType != CT_MidLevel)
        return 0;
    facing = 0.f;
    distance = 0.f;
    const FVector location = LocationOf(link, slotIdx);
    const FVector otherLocation = LocationOf(other, otherIdx);
    const FVector delta = otherLocation - location;
    if (!(Size(delta) < 256.f))
        return 0;

    const FVector forward = AxisX(RotationOf(link, slotIdx));
    const FMatrix otherAxes = MakeRotationMatrix(RotationOf(other, otherIdx));
    if (!(Dot(SafeNormal(delta), forward) > 0.95f))
        return 0;
    facing = Dot(AxisX(otherAxes), forward);
    if (!(facing < -0.8f))
        return 0;
    FVector closest;
    distance = PointDistToLine(location, AxisY(otherAxes), otherLocation, closest);
    if (!(distance > 32.f && distance < 180.f))
        return 0;

    // nothing stands on the cover between the two
    const FVector up = MakeVector(0.f, 0.f, 96.f);
    FCheckResult hit;
    return GWorld->SingleLineCheck(hit, link, location + up, otherLocation + up, TRACE_StaticSight, MakeVector(34.f, 34.f, 34.f));
}

// 823a8730: takes the nearest slot of an other link to climb to
UBOOL BuildMantleTarget(AScout*, ACoverLink* link, INT slotIdx)
{
    UBOOL bFound = 0;
    FCoverSlot& slot = link->Slots(slotIdx);
    const FVector location = LocationOf(link, slotIdx);
    for (FActorIterator it; it; ++it) {
        ACoverLink* const other = Cast<ACoverLink>(*it);
        if (!other || other == link)
            continue;
        for (INT i = 0; i < other->Slots.Num(); i++) {
            FLOAT facing, distance;
            if (!CanMantleTo(link, slotIdx, other, i, facing, distance))
                continue;
            if (ACoverLink* const current = Cast<ACoverLink>(slot.MantleTarget.Nav))
                if (Size(LocationOf(current, slot.MantleTarget.SlotIdx) - location) <= Size(LocationOf(other, i) - location))
                    continue;
            slot.MantleTarget.Nav = other;
            slot.MantleTarget.Guid = other->NavGuid;
            slot.MantleTarget.SlotIdx = i;
            bFound = 1;
        }
    }
    return bFound;
}

}

// 823a8950: whether a pawn can slip around the end of the cover at this side
UBOOL BuildCoverSlip(AScout* scout, ACoverLink* link, INT, const FVector& slotLocation, const FMatrix& slotAxes, INT direction)
{
    scout->InitForPathing(nullptr, nullptr);
    FLOAT linkRadius = 0.f, linkHeight = 0.f;
    link->GetBoundingCylinder(linkRadius, linkHeight);
    linkRadius = link->AlignDist;
    const FVector size = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    const FVector forward = AxisX(slotAxes);

    const FVector standing = slotLocation - forward * (size.X * (1.f / 3.f) + (size.X - linkRadius)) + AxisZ(slotAxes) * (size.Y - linkHeight);
    if (!GWorld->FarMoveActor(scout, standing))
        return 0;
    const FVector aside = scout->Location + AxisY(slotAxes) * static_cast<FLOAT>(direction) * (size.X * 3.f);
    if (!scout->pointReachable(aside) || !GWorld->FarMoveActor(scout, aside))
        return 0;

    FCheckResult hit;
    const FVector slip = forward * link->SlipDist;
    FVector end = scout->Location + slip;
    if (!GWorld->SingleLineCheck(hit, scout, end, scout->Location, TRACE_AllColliding))
        end.Z += linkHeight;
    const UBOOL bReachable = scout->pointReachable(end);
    if (bReachable) {
        INT bCheckedFall = 0, bMustJump = 0;
        const FVector moved = scout->CheckForLedges(forward, slip, MakeVector(0.f, 0.f, -1.f), bCheckedFall, bMustJump);
        if (SizeSquared(moved) < Square(link->SlipDist * 0.9f))
            return 0;
    }
    return bReachable;
}

// 823a8e10: finds the nearest slot to turn to that faces the same way at this side
UBOOL BuildSwatTurn(AScout* scout, ACoverLink* link, INT slotIdx, const FMatrix& slotAxes, INT direction)
{
    const FVector location = LocationOf(link, slotIdx);
    scout->InitForPathing(nullptr, nullptr);
    FLOAT linkRadius = 0.f, linkHeight = 0.f;
    link->GetBoundingCylinder(linkRadius, linkHeight);
    linkRadius = link->AlignDist;
    const FVector size = scout->GetSize(FName(TEXT("Human"), FNAME_Find));
    const FLOAT standOff = size.X * 1.25f;
    const FVector forward = AxisX(slotAxes);
    const FVector start = location - forward * (standOff * 1.25f - linkRadius) + AxisZ(slotAxes) * (size.Y - linkHeight);

    ACoverLink* bestLink = nullptr;
    INT bestSlot = -1;
    FLOAT bestDistance = 9999.f;
    for (ACoverLink* other = GWorld->GetWorldInfo()->CoverList; other; other = other->NextCoverLink) {
        if (other == link || other->bCircular || !GWorld->FarMoveActor(scout, start))
            continue;
        for (INT i = 0; i < other->Slots.Num(); i++) {
            const FCoverSlot& slot = other->Slots(i);
            if ((direction == 1 && !slot.bLeanLeft) || (direction == -1 && !slot.bLeanRight))
                continue;
            const FVector otherLocation = LocationOf(other, i);
            const FVector delta = otherLocation - location;
            const FLOAT distance = Size(delta);
            if (!(distance <= link->TurnDist))
                continue;
            const FMatrix otherAxes = MakeRotationMatrix(RotationOf(other, i));
            const FVector otherForward = AxisX(otherAxes);
            if (!(Dot(otherForward, forward) >= 0.8f))
                continue;
            if (!(Dot(AxisY(slotAxes) * static_cast<FLOAT>(direction), SafeNormal(delta)) >= 0.9f))
                continue;
            const FVector dest = otherLocation - otherForward * (standOff - linkRadius) + AxisZ(otherAxes) * (size.Y - linkHeight) - otherForward * standOff;
            if (!scout->pointReachable(dest) || !GWorld->FarMoveActor(scout, dest) || !(distance < bestDistance))
                continue;
            bestDistance = distance;
            bestLink = other;
            bestSlot = i;
        }
    }
    if (!bestLink)
        return 0;
    link->Slots(slotIdx).TurnTarget.AddItem(MakeCoverReference(bestLink, bestSlot, direction));
    return 1;
}

// 823a98e8: works out what a pawn can do from a slot and where it leads
void ACoverLink::BuildSlotInfo(INT slotIdx)
{
    FCoverSlot& slot = Slots(slotIdx);
    slot.bCanPopUp = slot.bAllowPopup;
    slot.bCanMantle = slot.bAllowPopup && slot.bAllowMantle && slot.CoverType == CT_MidLevel;
    slot.bCanSwatTurn_Left = !bCircular && slot.bAllowSwatTurn && slot.bLeanLeft && slotIdx == 0;
    slot.bCanSwatTurn_Right = !bCircular && slot.bAllowSwatTurn && slot.bLeanRight && slotIdx == Slots.Num() - 1;

    AScout* const scout = GetScout();
    const FVector location = LocationOf(this, slotIdx);
    const FMatrix axes = MakeRotationMatrix(RotationOf(this, slotIdx));
    if (!GIsGame) {
        slot.OverlapClaims.Empty();
        BuildOverlaps(scout, this, slotIdx);
    }

    slot.MantleTarget.Nav = nullptr;
    slot.MantleTarget.Guid = {};
    slot.MantleTarget.SlotIdx = -1;
    if (slot.bCanMantle)
        slot.bCanMantle = BuildMantleTarget(scout, this, slotIdx);

    const UBOOL bCanSlip = slot.bAllowCoverSlip && !bLooped && !bCircular && (slot.CoverType == CT_Standing || slot.CoverType == CT_MidLevel);
    slot.bCanCoverSlip_Left = bCanSlip && slot.bLeanLeft && (slotIdx == 0 || !Slots(slotIdx - 1).bEnabled);
    slot.bCanCoverSlip_Right = bCanSlip && slot.bLeanRight && (slotIdx == Slots.Num() - 1 || !Slots(slotIdx + 1).bEnabled);
    slot.SlipTarget.Empty();
    if (slot.bCanCoverSlip_Left)
        slot.bCanCoverSlip_Left = BuildCoverSlip(scout, this, slotIdx, location, axes, -1);
    if (slot.bCanCoverSlip_Right)
        slot.bCanCoverSlip_Right = BuildCoverSlip(scout, this, slotIdx, location, axes, 1);

    slot.TurnTarget.Empty();
    if (slot.bCanSwatTurn_Left)
        slot.bCanSwatTurn_Left = BuildSwatTurn(scout, this, slotIdx, axes, -1);
    if (slot.bCanSwatTurn_Right)
        slot.bCanSwatTurn_Right = BuildSwatTurn(scout, this, slotIdx, axes, 1);

    if (slot.SlotMarker && scout) {
        slot.SlotMarker->AddForcedSpecs(scout);
        slot.SlotMarker->ForceUpdateComponents();
    }
    if (GIsGame && scout)
        DestroyScout();
}

// 823a79e8: where a pawn in the slot looks from while it does an action
FVector ACoverLink::GetSlotViewPoint(INT slotIdx, BYTE type, BYTE action)
{
    if (slotIdx < 0 || slotIdx >= Slots.Num())
        return Location;

    const FVector location = GetSlotLocation(slotIdx);
    if (type == CT_None)
        type = Slots(slotIdx).CoverType;
    FVector offset = type == CT_Standing ? StandingLeanOffset : CrouchLeanOffset;
    if (action == CA_Default)
        return location + MakeVector(0.f, 0.f, offset.Z);

    const FMatrix axes = MakeRotationMatrix(GetSlotRotation(slotIdx));
    switch (action) {
    case CA_LeanLeft:
    case CA_StepLeft:
    case CA_BlindLeft:
    case CA_PeekLeft:
        offset.Y = -offset.Y;
        return location + TransformNormal(axes, offset);
    case CA_LeanRight:
    case CA_StepRight:
    case CA_BlindRight:
    case CA_PeekRight:
        return location + TransformNormal(axes, offset);
    case CA_PopUp:
    case CA_BlindUp:
    case CA_PeekUp:
        return type == CT_MidLevel ? location + TransformNormal(axes, PopupOffset) : location;
    default:
        return location;
    }
}

// 823a71f0: the two slots with a place between them, when it is no farther from their line than maxDistance
UBOOL ACoverLink::FindSlots(FVector checkLocation, FLOAT maxDistance, INT& leftSlotIdx, INT& rightSlotIdx)
{
    leftSlotIdx = -1;
    rightSlotIdx = -1;
    const FMatrix axes = MakeRotationMatrix(Rotation);
    const INT last = Slots.Num() - 1;
    for (INT i = 0; i < last; i++) {
        FVector left = Location + TransformNormal(axes, Slots(i).LocationOffset);
        FVector right = Location + TransformNormal(axes, Slots(i + 1).LocationOffset);
        // the ends reach out a little
        if (i == 0)
            left = left + SafeNormal(left - right) * AlignDist;
        if (i == last - 1)
            right = right + SafeNormal(right - left) * AlignDist;

        const FVector delta = right - left;
        const FVector along = SafeNormal(delta);
        const FLOAT part = Dot(checkLocation - left, along) / Size(delta);
        const FLOAT clamped = part >= 0.f ? (part < 1.f ? part : 1.f) : 0.f;
        if (!Slots(clamped < 0.5f ? i : i + 1).bEnabled)
            continue;
        if (!(Dot(SafeNormal(left - checkLocation), along * -1.f) > 0.f) || !(Dot(SafeNormal(right - checkLocation), along) > 0.f))
            continue;
        const FVector onLine = left + along * Dot(checkLocation - left, along);
        if (Size(onLine - checkLocation) <= maxDistance) {
            leftSlotIdx = i;
            rightSlotIdx = i + 1;
            break;
        }
    }
    return leftSlotIdx != -1 && rightSlotIdx != -1;
}

// 823a9ea8: fits a slot to the world around it. true when the kind of cover changed
UBOOL ACoverLink::AutoAdjustSlot(INT slotIdx, UBOOL bOnlyCheckLeans)
{
    if (slotIdx < 0 || slotIdx >= Slots.Num())
        return 0;

    UBOOL bChanged = 0;
    FCoverSlot& slot = Slots(slotIdx);
    FVector location = GetSlotLocation(slotIdx);
    const BYTE oldType = slot.CoverType;
    const FVector extent = GetCylinderExtent();
    const FLOAT traceDist = AlignDist * 4.f;
    FCheckResult hit;
    const auto isClear = [&](const FVector& end, const FVector& start) {
        return GWorld->SingleLineCheck(hit, this, end, start, TRACE_World, OneUnitExtent);
    };

    if (!GIsGame || !bOnlyCheckLeans) {
        // down to the floor
        if (!isClear(location - MakeVector(0.f, 0.f, traceDist), location)) {
            slot.LocationOffset = ToLocal(this, hit.Location + MakeVector(0.f, 0.f, extent.Z));
            location = GetSlotLocation(slotIdx);
        }
        BYTE type = slot.ForceCoverType;
        if (type == CT_None) {
            // standing cover has a wall all the way up from the height of low cover
            const FVector forward = AxisX(Rotation + slot.RotationOffset);
            FVector start = location + MakeVector(0.f, 0.f, MidHeight - extent.Z);
            UBOOL bWall = 1;
            for (FLOAT left = StandHeight - MidHeight; bWall && left > 0.f; left -= 16.f) {
                bWall = !isClear(start + forward * traceDist, start);
                start.Z += 16.f;
            }
            type = bWall ? CT_Standing : CT_MidLevel;
            if (!bWall && GIsGame && isClear(location + forward * traceDist, location))
                slot.bEnabled = 0;
        }
        slot.CoverType = type;
        bChanged = type != oldType;
    }

    if (bAutoAdjust) {
        if (!bOnlyCheckLeans) {
            FRotator rotation = Rotation + slot.RotationOffset;
            FVector start = GetSlotLocation(slotIdx);
            start.Z -= extent.Z * 0.5f;

            // the wall that is nearest and faces the slot the most
            FCheckResult best;
            FLOAT bestWeight = 0.f, angle = 0.f;
            FRotator turned = rotation;
            for (INT i = 0; i < 128; i++) {
                angle += i * 512.f;
                turned.Yaw += static_cast<INT>(angle);
                if (isClear(start + AxisX(turned) * traceDist, start))
                    continue;
                FLOAT weight = 1.f - std::sqrt(Square(hit.Location.X - location.X) + Square(hit.Location.Y - location.Y)) / traceDist;
                weight -= Dot(AxisX(GetSlotRotation(slotIdx)), hit.Normal) * 0.5f;
                if (hit.Actor && hit.Actor->IsA(ABlockingVolume::StaticClass()))
                    weight *= 1.25f;
                if (weight > 0.f && (!best.Actor || weight > bestWeight)) {
                    bestWeight = weight;
                    best = hit;
                    best.Time = weight;
                }
            }

            if (best.Actor) {
                rotation.Yaw = VectorRotation(best.Normal * -1.f).Yaw;
                const FMatrix axes = MakeRotationMatrix(rotation);
                const FVector ahead = AxisX(axes) * traceDist;
                const FVector side = AxisY(axes) * 32.f;
                FCheckResult rightHit, leftHit;
                if (!GWorld->SingleLineCheck(rightHit, this, location + side + ahead, location + side, TRACE_World, OneUnitExtent)
                    && !GWorld->SingleLineCheck(leftHit, this, location - side + ahead, location - side, TRACE_World, OneUnitExtent))
                    rotation.Yaw = VectorRotation((rightHit.Normal + leftHit.Normal) * 0.5f * -1.f).Yaw;
                slot.RotationOffset = rotation - Rotation;

                if (!isClear(location + AxisX(rotation) * traceDist, location)) {
                    slot.LocationOffset = ToLocal(this, hit.Location - AxisX(rotation) * AlignDist);
                    location = GetSlotLocation(slotIdx);
                }

                // back from the wall until a pawn fits
                AScout* const scout = GetScout();
                scout->SetCollisionSize(AlignDist, HeightOf(this, slotIdx) * 0.5f);
                FVector place = location + MakeVector(0.f, 0.f, 8.f);
                for (INT tries = 16; tries > 0 && !GWorld->FarMoveActor(scout, place, 1); tries--)
                    place = place - AxisX(rotation) * 4.f;
                slot.LocationOffset = ToLocal(this, place);
                location = GetSlotLocation(slotIdx);
            }
            slot.RotationOffset.Pitch = 0;
            slot.RotationOffset.Roll = 0;
            slot.bCanPopUp = 0;
            if (slot.CoverType == CT_MidLevel)
                slot.bCanPopUp = isClear(GetSlotViewPoint(slotIdx, slot.CoverType, CA_PopUp), GetSlotLocation(slotIdx));
        }

        if (!bCircular || Slots.Num() < 2) {
            if (slot.LeanTraceDist <= 0.f)
                slot.LeanTraceDist = 64.f;
            slot.bLeanLeft = 0;
            slot.bLeanRight = 0;
            const FVector lean = AxisX(GetSlotRotation(slotIdx)) * slot.LeanTraceDist;
            FVector base = GetSlotLocation(slotIdx);
            base.Z += HeightOf(this, slotIdx) * 0.375f;
            const auto canLean = [&](BYTE action) {
                const FVector view = GetSlotViewPoint(slotIdx, CT_None, action);
                return isClear(view, base) && isClear(view + lean, view);
            };
            // a slot next to lower or missing cover can be leaned out of
            const auto isOpen = [&](INT neighbor) { return !Slots(neighbor).bEnabled || slot.CoverType < Slots(neighbor).CoverType; };
            if (!bLooped && !bCircular && (slotIdx == 0 || isOpen(slotIdx - 1)) && canLean(CA_LeanLeft))
                slot.bLeanLeft = 1;
            if (!bLooped && !bCircular && (slotIdx == Slots.Num() - 1 || isOpen(slotIdx + 1)) && canLean(CA_LeanRight))
                slot.bLeanRight = 1;
        } else {
            const FVector first = GetSlotLocation(0), second = GetSlotLocation(1);
            CircularOrigin = (first + second) * 0.5f;
            CircularRadius = Size(first - second) * 0.5f;
            slot.RotationOffset = VectorRotation(CircularOrigin - GetSlotLocation(slotIdx)) - Rotation;
            slot.bLeanLeft = 1;
            slot.bLeanRight = 1;
        }
        if (GIsGame && slot.bEnabled)
            BuildSlotInfo(slotIdx);
    }
    if (GIsGame)
        DestroyScout();
    return bChanged;
}

// 823abcd0: the actions a slot can fire at an other slot with. links that move are tested again
UBOOL ACoverLink::GetFireLinkTo(INT slotIdx, const FCoverInfo& chkCover, BYTE type, TArray<BYTE>& actions)
{
    FCoverSlot& slot = Slots(slotIdx);
    for (INT i = 0; i < slot.RejectedFireLinks.Num(); i++)
        if (slot.RejectedFireLinks(i).Link == chkCover.Link && slot.RejectedFireLinks(i).SlotIdx == chkCover.SlotIdx)
            return 0;

    INT newLinkIdx = 0;
    for (INT i = 0; i < slot.FireLinks.Num(); i++) {
        FFireLink& fireLink = slot.FireLinks(i);
        if (fireLink.TargetLink.Nav != chkCover.Link || fireLink.TargetSlotIdx != chkCover.SlotIdx || fireLink.CoverType != type)
            continue;
        if (chkCover.Link->IsFireLinkValid(fireLink.LastLinkLocation)) {
            actions = fireLink.CoverActions;
            return actions.Num() > 0;
        }
        fireLink.LastLinkLocation = chkCover.Link->Location;
        fireLink.CoverActions.Empty();
        FFireLinkSource source(this, slotIdx, type, &newLinkIdx);
        if (FindFireActions(this, source, chkCover)) {
            actions = slot.FireLinks(newLinkIdx).CoverActions;
            slot.FireLinks.Remove(i);
        }
        return actions.Num() > 0;
    }

    // two links that stay in place were tested when the paths were built
    if (!bDynamicCover && !chkCover.Link->bDynamicCover)
        return 0;
    FFireLinkSource source(this, slotIdx, type, &newLinkIdx);
    if (FindFireActions(this, source, chkCover)) {
        actions = slot.FireLinks(newLinkIdx).CoverActions;
        return actions.Num() > 0;
    }
    if (bDynamicCover) {
        slot.RejectedFireLinks.AddItem(chkCover);
    } else {
        // an empty link tells that this place was tested
        FFireLink& fireLink = slot.FireLinks(slot.FireLinks.AddZeroed());
        fireLink.TargetLink.Nav = chkCover.Link;
        fireLink.TargetSlotIdx = chkCover.SlotIdx;
        fireLink.LastLinkLocation = chkCover.Link->Location;
        fireLink.CoverType = type;
    }
    return 0;
}

// 823ac208
UBOOL ACoverLink::HasFireLinkTo(INT slotIdx, const FCoverInfo& chkCover)
{
    const TArray<FFireLink>& links = Slots(slotIdx).FireLinks;
    for (INT i = 0; i < links.Num(); i++)
        if (links(i).TargetLink.Nav == chkCover.Link && links(i).TargetSlotIdx == chkCover.SlotIdx)
            return links(i).CoverActions.Num() > 0;
    return 0;
}

// 823ac358: whether the other slot has this one in its list of open targets
UBOOL ACoverLink::IsExposedTo(INT slotIdx, FCoverInfo chkSlot)
{
    if (!chkSlot.Link || chkSlot.SlotIdx < 0 || chkSlot.SlotIdx >= chkSlot.Link->Slots.Num())
        return 0;
    const TArray<FCoverReference>& exposed = chkSlot.Link->Slots(chkSlot.SlotIdx).ExposedFireLinks;
    for (INT i = 0; i < exposed.Num(); i++)
        if (exposed(i).Nav == this && exposed(i).SlotIdx == slotIdx)
            return 1;
    return 0;
}

// 823ac3e0
void ACoverLink::GetSlotActions(INT slotIdx, TArray<BYTE>& actions)
{
    if (slotIdx < 0 || slotIdx >= Slots.Num())
        return;
    const FCoverSlot& slot = Slots(slotIdx);
    if (slot.bLeanRight)
        actions.AddItem(static_cast<BYTE>(CA_PeekRight));
    if (slot.bLeanLeft)
        actions.AddItem(static_cast<BYTE>(CA_PeekLeft));
    if (slot.CoverType == CT_MidLevel && slot.bAllowPopup)
        actions.AddItem(static_cast<BYTE>(CA_PeekUp));
}

// 823ac4a8: whether a controller may take a slot. a player can take one from a pawn that no player controls
UBOOL ACoverLink::IsValidClaim(AController* chkClaim, INT slotIdx, UBOOL bSkipTeamCheck, UBOOL bSkipOverlapCheck)
{
    if (!IsEnabled() || !chkClaim || slotIdx >= Slots.Num() || !Slots(slotIdx).bEnabled)
        return 0;
    const FCoverSlot& slot = Slots(slotIdx);
    AController* const owner = slot.SlotOwner;
    if ((owner != chkClaim && owner && !owner->bDeleteMe) || (slot.SlotMarker && slot.SlotMarker->bBlocked)) {
        if (!chkClaim->GetAPlayerController() || (owner && owner->GetAPlayerController()))
            return 0;
    }

    // no slot of the link when the other team is in it
    if (chkClaim->Pawn && !bSkipTeamCheck) {
        for (INT i = 0; i < Claims.Num(); i++) {
            if (!Claims(i)) {
                Claims.Remove(i--);
                continue;
            }
            const APawn* const pawn = Claims(i)->Pawn;
            const APlayerReplicationInfo* const info = chkClaim->Pawn->PlayerReplicationInfo;
            if (pawn && !pawn->bDeleteMe && info && pawn->PlayerReplicationInfo && pawn->PlayerReplicationInfo->Team != info->Team)
                return 0;
        }
    }
    if (bSkipOverlapCheck)
        return 1;
    // the overlapping links are asked for the index of this slot, their own index is not used
    for (INT i = 0; i < slot.OverlapClaims.Num(); i++)
        if (ACoverLink* const other = Cast<ACoverLink>(slot.OverlapClaims(i).Nav))
            if (!other->IsValidClaim(chkClaim, slotIdx, bSkipTeamCheck, 1))
                return 0;
    return 1;
}

// 823ab140: tries every slot against every other slot of the level
void ACoverLink::BuildFireLinks(AScout*)
{
    for (INT i = 0; i < Slots.Num(); i++) {
        FCoverSlot& slot = Slots(i);
        slot.FireLinks.Empty();
        slot.ExposedFireLinks.Empty();
        if (!slot.bLeanLeft && !slot.bLeanRight && slot.CoverType != CT_MidLevel)
            continue;
        // a pawn can crouch in standing cover too
        TArray<BYTE> types;
        types.AddItem(slot.CoverType);
        if (slot.CoverType == CT_Standing)
            types.AddItem(static_cast<BYTE>(CT_MidLevel));
        for (INT t = 0; t < types.Num(); t++) {
            FFireLinkSource source(this, i, types(t), nullptr);
            for (ANavigationPoint* nav = GWorld->GetWorldInfo()->NavigationPointList; nav; nav = nav->nextNavigationPoint) {
                ACoverLink* const other = Cast<ACoverLink>(nav);
                for (INT j = 0; other && j < other->Slots.Num(); j++)
                    if (other != this || j != i)
                        FindFireActions(this, source, FCoverInfo{other, j});
            }
        }
    }
}

// 823a6588
static FCoverSlot* ResolveSlot(const FCoverReference& reference)
{
    ACoverLink* const link = Cast<ACoverLink>(reference.Nav);
    return link && reference.SlotIdx >= 0 && reference.SlotIdx < link->Slots.Num() ? &link->Slots(reference.SlotIdx) : nullptr;
}

// 823a6278: the mantle and swat turn paths are made again from what the slot can do
void ACoverSlotMarker::AddForcedSpecs(AScout* scout)
{
    ACoverLink* const link = OwningSlot.Link;
    if (!link || OwningSlot.SlotIdx < 0 || OwningSlot.SlotIdx >= link->Slots.Num())
        return;
    const FCoverSlot& slot = link->Slots(OwningSlot.SlotIdx);
    for (INT i = 0; i < PathList.Num(); i++)
        if (Cast<UMantleReachSpec>(PathList(i)) || Cast<USwatTurnReachSpec>(PathList(i)))
            PathList.Remove(i--);

    // the new path takes the place of any other one to that marker
    const auto force = [&](const FCoverReference& reference, UClass* specClass) {
        const FCoverSlot* const target = ResolveSlot(reference);
        if (!target || !target->SlotMarker)
            return;
        for (INT i = 0; i < PathList.Num(); i++)
            if (PathList(i) && PathList(i)->End.Nav == target->SlotMarker)
                PathList.Remove(i--);
        ForcePathTo(target->SlotMarker, scout, specClass);
    };
    force(slot.MantleTarget, UMantleReachSpec::StaticClass());
    for (INT i = 0; i < slot.TurnTarget.Num(); i++)
        force(slot.TurnTarget(i), USwatTurnReachSpec::StaticClass());
}
