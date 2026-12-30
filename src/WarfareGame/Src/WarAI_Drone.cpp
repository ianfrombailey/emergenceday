// the ai controller of the locust and the squad mates: enemies, route costs and movement.
#include <cmath>
#include <cstdlib>

#include "CoreEnums.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "UnNavigation.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

namespace {

constexpr INT LATENT_AdjustToSlot = 701;

FVector RowY(const FMatrix& m) { return MakeVector(m.YPlane.X, m.YPlane.Y, m.YPlane.Z); }

}

// 821a8968
UBOOL AWarAI_Drone::WantsLedgeCheck() { return bWantsLedgeCheck; }

// 821aa970
UBOOL AWarAI_Drone::Tick(FLOAT deltaSeconds, INT tickType)
{
    if (FearActor)
        FearLocation = FearActor->Location;
    if (Pawn && WorldInfo) {
        for (INT i = 0; i < EnemyList.Num(); i++)
            InterpEnemyLocation(i);
    }
    return Super::Tick(deltaSeconds, tickType);
}

// 821aaa18: lets the place shots go to follow the known place of an enemy
void AWarAI_Drone::InterpEnemyLocation(INT idx)
{
    FPlayerInfo& info = EnemyList(idx);
    if (info.InterpTime == WorldInfo->TimeSeconds)
        return;
    FVector location = info.KnownLocation;
    if (bWeaponIsFiring) {
        const FVector difference = info.KnownLocation - info.InterpLocation;
        if (SizeSquared(difference) > 2500.f) {
            const FVector toKnown = SafeNormal(info.KnownLocation - Pawn->Location);
            const FVector toInterp = SafeNormal(info.InterpLocation - Pawn->Location);
            if (Dot(toKnown, toInterp) > 0.2f) {
                FLOAT speed = InterpEnemyLocSpeed;
                AWarPawn* enemy = Cast<AWarPawn>(info.Pawn);
                if (enemy && enemy->SpecialMove == SM_RoadieRun && enemy->IsHumanControlled())
                    speed *= 2.f;
                // the share is meant for a thirtieth of a second. EDAY_STEP_BY_FRAME=1: the same at every frame rate
                static const bool byFrame = std::getenv("EDAY_STEP_BY_FRAME") != nullptr;
                if (!byFrame && speed > 0.f && speed < 1.f)
                    speed = 1.f - std::pow(1.f - speed, 30.f * WorldInfo->DeltaSeconds);
                location = info.InterpLocation + difference * speed;
            }
        }
    }
    info.InterpLocation = location;
    info.InterpTime = WorldInfo->TimeSeconds;
}

// 821aa740: the known location is relative to the cover or the mover the enemy is at
void AWarAI_Drone::SetKnownEnemyInfo(INT enemyIdx, AWarPawn* enemy, FVector enemyLocation)
{
    FPlayerInfo& info = EnemyList(enemyIdx);
    info.KnownLocation = enemyLocation;
    info.Base = enemy->Base;
    if (enemy->CoverType != CT_None && enemy->CurrentLink && enemy->CurrentSlotIdx >= 0) {
        info.Cover.Link = enemy->CurrentLink;
        info.Cover.SlotIdx = enemy->CurrentSlotIdx;
        info.KnownLocation = enemyLocation - enemy->CurrentLink->GetSlotLocation(enemy->CurrentSlotIdx);
    } else {
        info.Cover.Link = nullptr;
        info.Cover.SlotIdx = -1;
        if (Cast<AInterpActor>(enemy->Base))
            info.KnownLocation = enemyLocation - enemy->Base->Location;
    }
}

// 821aaec8
FVector AWarAI_Drone::GetEnemyLocationByIndex(INT idx, BYTE locationType)
{
    const FPlayerInfo& info = EnemyList(idx);
    if (locationType == LT_Exact)
        return info.Pawn->Location;
    FVector base = {};
    if (info.Cover.Link) {
        // the original reads an unset vector when the slot is negative
        if (info.Cover.SlotIdx >= 0)
            base = info.Cover.Link->GetSlotLocation(info.Cover.SlotIdx);
    } else if (Cast<AInterpActor>(info.Base)) {
        base = info.Base->Location;
    }
    return (locationType == LT_Interp ? info.InterpLocation : info.KnownLocation) + base;
}

// 821aad08
FVector AWarAI_Drone::GetFireTargetLocation(BYTE locationType)
{
    if (FireTarget == Enemy && !TargetList.Num())
        return GetEnemyLocation(nullptr, locationType);
    return FireTarget ? FireTarget->Location : FVector{};
}

// 821aae08
FVector AWarAI_Drone::GetEnemyLocation(APawn* testPawn, BYTE locationType)
{
    if (!testPawn)
        testPawn = Enemy;
    if (!testPawn)
        return FVector{};
    if (locationType != LT_Exact) {
        for (INT i = 0; i < EnemyList.Num(); i++) {
            if (EnemyList(i).Pawn == testPawn)
                return GetEnemyLocationByIndex(i, locationType);
        }
    }
    return testPawn->Location;
}

// 821aba20
UBOOL AWarAI_Drone::HasEnemyWithinDistance(FLOAT distance, INT& outIdx, UBOOL exact)
{
    if (!Pawn)
        return 0;
    for (INT i = 0; i < EnemyList.Num(); i++) {
        APawn* enemy = EnemyList(i).Pawn;
        if (!enemy || !enemy->IsValidTargetFor(this))
            continue;
        const FVector location = exact ? enemy->Location : GetEnemyLocationByIndex(i, LT_Known);
        if (!(SizeSquared(location - Pawn->Location) > distance * distance)) {
            outIdx = i;
            return 1;
        }
    }
    return 0;
}

// 821aa908: an enemy stays visible for two seconds
UBOOL AWarAI_Drone::IsEnemyVisibleByIndex(INT idx)
{
    if (idx < 0 || idx >= EnemyList.Num())
        return 0;
    const FPlayerInfo& info = EnemyList(idx);
    return info.bVisible || !(WorldInfo->TimeSeconds - info.LastSeenTime > 2.f);
}

// 821aa150: false when the enemy is gone and was removed from the list
UBOOL AWarAI_Drone::UpdateEnemyInfo(INT idx, BYTE type, FName eventName)
{
    if (idx < 0 || idx >= EnemyList.Num())
        return 0;
    if (!EnemyList(idx).Pawn || !EnemyList(idx).Pawn->IsValidTargetFor(this)) {
        EnemyList.Remove(idx);
        return 0;
    }
    const FVector knownLocation = GetEnemyLocationByIndex(idx, LT_Known);
    AWarPawn* enemy = Cast<AWarPawn>(EnemyList(idx).Pawn);
    if (!enemy) {
        FPlayerInfo& info = EnemyList(idx);
        info.KnownLocation = info.Pawn->Location;
        info.InitialSeenTime = WorldInfo->TimeSeconds;
        info.LastSeenTime = WorldInfo->TimeSeconds;
        info.bVisible = 1;
        return 1;
    }

    TimeLastHadContactWithEnemy = WorldInfo->TimeSeconds;
    FVector location = enemy->eventGetPawnViewLocation();
    if (type == PT_Force && enemy->CoverType != CT_None && enemy->CurrentLink && enemy->CurrentSlotIdx >= 0) {
        // seen where it looks out of its cover
        TArray<BYTE> actions;
        enemy->CurrentLink->GetSlotActions(enemy->CurrentSlotIdx, actions);
        if (actions.Num() > 0)
            location = enemy->CurrentLink->GetSlotViewPoint(enemy->CurrentSlotIdx, 0, actions(0));
    }

    if (type == PT_Heard) {
        if (!bAlwaysHear && IsEnemyVisibleByIndex(idx))
            return 1;
        if (SizeSquared(knownLocation - location) > 4096.f) {
            AddNoiseError(location);
            SetKnownEnemyInfo(idx, enemy, location);
        }
        eventNotifyEnemyHeard(idx, eventName);
        return 1;
    }
    if (type > PT_Force)
        return 1;
    if (type == PT_Sight) {
        SetKnownEnemyInfo(idx, enemy, location);
        if (!IsEnemyVisibleByIndex(idx)) {
            EnemyList(idx).InitialSeenTime = WorldInfo->TimeSeconds;
            eventNotifyEnemyBecameVisible(idx, WorldInfo->TimeSeconds - EnemyList(idx).LastSeenTime);
        }
        EnemyList(idx).LastSeenTime = WorldInfo->TimeSeconds;
        EnemyList(idx).bVisible = 1;
        eventNotifyEnemySeen(idx);
        if (WorldInfo->TimeSeconds - EnemyList(idx).InitialSeenTime < Response_MinEnemySeenTime)
            return 1;
    }
    SetKnownEnemyInfo(idx, enemy, location);
    if (type != PT_HurtBy)
        return 1;

    // tells the friends that are near
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController) {
        AWarAI_Drone* friendly = Cast<AWarAI_Drone>(controller);
        if (!friendly || friendly == this || !friendly->PlayerReplicationInfo
            || friendly->PlayerReplicationInfo->Team != PlayerReplicationInfo->Team)
            continue;
        if (!friendly->eventAddEnemy(enemy, FName(), 0, 0))
            continue;
        if (!(SizeSquared(friendly->Pawn->Location - Pawn->Location) < 262144.f))
            continue;
        for (INT i = 0; i < friendly->EnemyList.Num(); i++) {
            if (friendly->EnemyList(i).Pawn == enemy) {
                friendly->UpdateEnemyInfo(i, PT_NotifySight, FName(TEXT("NotifyFriends")));
                break;
            }
        }
    }
    return 1;
}

// 821a9e90
void AWarAI_Drone::AddNoiseError(FVector& location)
{
    location.X = appRand() * 0.003906369209289551f + location.X - 64.f;
    location.Y = appRand() * 0.003906369209289551f + location.Y - 64.f;
}

// 821a9f28: the error of the berserker grows with the distance, and the place must be on open ground
void AWarAI_Berzerker::AddNoiseError(FVector& location)
{
    const FVector start = location;
    const FLOAT error = std::sqrt(SizeSquared(location - Pawn->Location)) / (Pawn->HearingThreshold * 0.25f) * 128.f;
    const FLOAT range = error - -error;
    FVector place = location;
    place.X = (appRand() * range * 3.0518509447574615e-05f - error) + place.X;
    place.Y = (appRand() * range * 3.0518509447574615e-05f - error) + place.Y;

    FCheckResult hit;
    GWorld->SingleLineCheck(hit, this, place, start, 0x42086);
    if (hit.Actor) {
        place.X = hit.Location.X;
        place.Y = hit.Location.Y;
    } else {
        GWorld->SingleLineCheck(hit, this, place - MakeVector(0.f, 0.f, 100.f), place, 0x2086);
        if (!hit.Actor)
            return;
    }
    location = place;
}

// 821ab7c0
void AWarAI_Drone::ClearCrossLevelPaths(ULevel* level)
{
    Super::ClearCrossLevelPaths(level);
    const UObject* outer = level;
    if (MoveGoal && MoveGoal->Outer == outer)
        MoveGoal = nullptr;
    for (INT i = 0; i < CoverGroupList.Num(); i++) {
        if (CoverGroupList(i) && CoverGroupList(i)->Outer == outer)
            CoverGroupList.Remove(i--);
    }
    if (CoverGoal.Link && CoverGoal.Link->Outer == outer) {
        CoverGoal.Link = nullptr;
        CoverGoal.SlotIdx = -1;
    }
    if (Cover.Link && Cover.Link->Outer == outer) {
        Cover.Link = nullptr;
        Cover.SlotIdx = -1;
    }
}

// the points of a drone's route cost more, so that others take an other way

// 821abeb0
void AWarAI_Drone::RouteCache_Empty()
{
    for (INT i = 0; i < RouteCache.Num(); i++) {
        if (RouteCache(i))
            RouteCache(i)->ExtraCost = appTrunc(RouteCache(i)->ExtraCost - ExtraPathCost);
    }
    RouteCache.Empty();
}

// 821abb40
void AWarAI_Drone::RouteCache_AddItem(ANavigationPoint* nav)
{
    if (nav) {
        nav->ExtraCost = appTrunc(ExtraPathCost + nav->ExtraCost);
        RouteCache.AddItem(nav);
    }
}

// 821abba8
void AWarAI_Drone::RouteCache_InsertItem(ANavigationPoint* nav, INT idx)
{
    if (nav) {
        nav->ExtraCost = appTrunc(ExtraPathCost + nav->ExtraCost);
        RouteCache.AddItem(nullptr);
        for (INT i = RouteCache.Num() - 1; i > idx; i--)
            RouteCache(i) = RouteCache(i - 1);
        RouteCache(idx) = nav;
    }
}

// 821abc98
void AWarAI_Drone::RouteCache_RemoveIndex(INT idx, INT count)
{
    if (idx < 0 || idx >= RouteCache.Num())
        return;
    for (INT i = idx; i < idx + count && i < RouteCache.Num(); i++) {
        if (RouteCache(i))
            RouteCache(i)->ExtraCost = appTrunc(RouteCache(i)->ExtraCost - ExtraPathCost);
    }
    RouteCache.Remove(idx, count);
}

// 821abc30
void AWarAI_Drone::RouteCache_RemoveItem(ANavigationPoint* nav)
{
    if (nav) {
        nav->ExtraCost = appTrunc(nav->ExtraCost - ExtraPathCost);
        RemoveItem(RouteCache, nav);
    }
}

// 821abf88
void AWarAI_Drone::rePollMoveToward()
{
    if (Cast<ACoverSlotMarker>(MoveTarget) && !bPreparingMove && eventCanRun2Cover()) {
        bShouldRun2Cover = 1;
        StateFrame->LatentAction = 0;
        return;
    }
    Super::rePollMoveToward();
}

// 821acb50
UBOOL AWarAI_Drone::CanSee(APawn* other, UBOOL bMaySkipChecks)
{
    if (!other || !Pawn)
        return 0;
    AWarPawn* otherPawn = Cast<AWarPawn>(other);
    const UBOOL seen = otherPawn ? CheckToSeeEnemy(otherPawn) : Super::CanSee(other, bMaySkipChecks);
    if (seen)
        return seen;
    for (INT i = 0; i < EnemyList.Num(); i++) {
        const FPlayerInfo& info = EnemyList(i);
        if (info.Pawn != other)
            continue;
        const AWarPawn* self = Cast<AWarPawn>(Pawn);
        if (self && otherPawn && otherPawn == Enemy) {
            const FLOAT now = GWorld->GetTimeSeconds();
            if (self->CoverAction != CA_Default && now - self->LastCoverActionTime > 1.f && now - info.LastNotifyTime > 10.f
                && info.LastSeenTime - info.InitialSeenTime > Response_MinEnemySeenTime && now - info.LastSeenTime > 4.f)
                eventNotifyLostEnemyVisibility(i);
        }
        EnemyList(i).bVisible = 0;
        break;
    }
    return seen;
}

// 821accf8: a drone in cover sees to the side the cover is open to
UBOOL AWarAI_Drone::CheckToSeeEnemy(AWarPawn* enemy)
{
    Debug_ViewLoc = FVector{};
    Debug_EnemyViewLoc = FVector{};
    Debug_ViewRot = MakeRotator(0, 0, 0);
    if (!Pawn || !enemy || !enemy->IsValidTargetFor(this) || SizeSquared(enemy->Location - Pawn->Location) > Square(Pawn->SightRadius))
        return 0;

    const FVector up = MakeVector(0.f, 0.f, 10.f); // 82bb8440
    const FVector enemyLocation = enemy->eventGetPhysicalFireStartLoc(FVector{}) + up;
    const FVector viewLocation = Pawn->eventGetPawnViewLocation() + up;
    const FVector toEnemy = SafeNormal(enemyLocation - Pawn->Location);
    AWarPawn* self = Cast<AWarPawn>(Pawn);
    const bool leaning = self && self->CoverType != CT_None && self->CurrentLink && self->CurrentSlotIdx >= 0 && self->CoverAction == CA_Default;

    FVector view = RotatorVector(Pawn->Rotation);
    if (self) {
        if (self->Mesh && self->SightBoneName != FName()) {
            view = -self->Mesh->GetBoneAxis(self->SightBoneName, AXIS_Y);
        } else if (leaning) {
            view = RowY(MakeRotationMatrix(Pawn->Rotation));
            if (self->bIsMirrored)
                view = -view;
        }
    }
    view = SafeNormal2D(view);

    UBOOL inView;
    if (leaning) {
        view = RowY(MakeRotationMatrix(VectorRotation(view)));
        if (self->bIsMirrored)
            view = -view;
        inView = Dot(view, toEnemy) > self->PeripheralVision
            && Dot(RotatorVector(self->CurrentLink->GetSlotRotation(self->CurrentSlotIdx)), toEnemy) > -0.1f;
    } else {
        inView = Dot(view, toEnemy) > Pawn->PeripheralVision;
    }
    UBOOL seen = 0;
    if (inView)
        seen = CanSeeByPoints(viewLocation, enemyLocation, VectorRotation(view));

    Debug_ViewLoc = viewLocation;
    Debug_EnemyViewLoc = enemyLocation;
    Debug_ViewRot = VectorRotation(view);
    return seen;
}

// 821ac040
void AWarAI_Drone::UpdatePawnRotation()
{
    AWarPawn* self = Cast<AWarPawn>(Pawn);
    if (self) {
        if (self->CoverType != CT_None && self->CurrentLink && self->CurrentSlotIdx >= 0) {
            const FMatrix rotation = MakeRotationMatrix(self->CurrentLink->GetSlotRotation(self->CurrentSlotIdx));
            Pawn->rotateToward(TransformNormal(rotation, MakeVector(256.f, 0.f, 0.f)) + Pawn->Location);
            Rotation = Pawn->Rotation;
            return;
        }
        const AActor* target = self->SpecialMove == SM_RoadieRun ? MoveTarget : nullptr;
        if (!target && bWeaponIsFiring && self->SpecialMove == SM_None)
            target = FireTarget;
        if (target) {
            Pawn->rotateToward(target->Location);
            Rotation = Pawn->Rotation;
            return;
        }
    }
    Super::UpdatePawnRotation();
}

// 821ac310: on a wall the wretch looks where it runs, with its feet to the wall
void AWarAI_Wretch::UpdatePawnRotation()
{
    if (!Pawn || Pawn->Physics != PHYS_Spider) {
        Super::UpdatePawnRotation();
        return;
    }
    const FVector up = Pawn->Floor;
    const FVector forward = SafeNormal(Pawn->Velocity);
    const FVector right = Cross(forward, up);
    FMatrix axes = {};
    axes.XPlane.X = forward.X, axes.XPlane.Y = forward.Y, axes.XPlane.Z = forward.Z;
    axes.YPlane.X = right.X, axes.YPlane.Y = right.Y, axes.YPlane.Z = right.Z;
    axes.ZPlane.X = up.X, axes.ZPlane.Y = up.Y, axes.ZPlane.Z = up.Z;
    Pawn->DesiredRotation = MatrixRotator(axes);
}

// 821ac5f0
void AWarAI_Drone::execAdjustToSlot(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(targetSlotIdx);
    P_FINISH;
    AWarPawn* self = Cast<AWarPawn>(Pawn);
    if (self && self->RightSlotIdx >= 0 && self->LeftSlotIdx >= 0) {
        self->CurrentSlotIdx = self->RightSlotIdx;
        self->TargetSlotIdx = targetSlotIdx;
        AdjustToSlotTime = 0.f;
        bReachedCover = 0;
        StateFrame->LatentAction = LATENT_AdjustToSlot;
    } else {
        bReachedCover = 1;
    }
}

// 821ac6f0: walks sideways along the cover until the pawn is at the slot
void AWarAI_Drone::execPollAdjustToSlot(FFrame& Stack, RESULT_DECL)
{
    AWarPawn* self = Cast<AWarPawn>(Pawn);
    if (!self)
        return;
    AdjustToSlotTime += Pawn->AvgPhysicsTime;
    if (AdjustToSlotTime > 5.f) {
        self->CurrentSlotDirection = CD_Default;
        self->Velocity = FVector{};
        StateFrame->LatentAction = 0;
        return;
    }
    if (self->bWantsToBeMirrored != self->bIsMirrored || self->bDoingMirrorTransition)
        return;

    const INT target = self->TargetSlotIdx;
    if ((self->RightSlotIdx == target && self->CurrentSlotPct == 1.f)
        || (self->LeftSlotIdx == target && self->CurrentSlotPct == 0.f)) {
        bReachedCover = 1;
        self->Velocity = FVector{};
        self->CurrentSlotDirection = CD_Default;
        StateFrame->LatentAction = 0;
        return;
    }

    UBOOL left;
    UBOOL mayMirror = 1;
    if (self->RightSlotIdx == target) {
        left = 0;
        mayMirror = self->CurrentSlotPct < 0.9f;
    } else if (self->LeftSlotIdx == target) {
        left = 1;
        mayMirror = self->CurrentSlotPct > 0.1f;
    } else if (self->CurrentLink && self->CurrentLink->bLooped) {
        // the shorter way around
        const INT current = self->CurrentSlotIdx;
        const INT slots = self->CurrentLink->Slots.Num();
        const INT stepsRight = current < target ? target - current : target - current + slots + 1;
        const INT stepsLeft = current < target ? current - target + slots + 1 : current - target;
        left = stepsRight >= stepsLeft;
    } else if (self->CurrentSlotIdx == target) {
        StateFrame->LatentAction = 0;
        return;
    } else {
        left = self->CurrentSlotIdx > target;
    }
    if (mayMirror && self->bIsMirrored != static_cast<BITFIELD>(left) && !self->bDoing360Aiming)
        self->eventSetMirroredSide(left);
    self->CurrentSlotDirection = left ? CD_Left : CD_Right;
}

// 821e6008
void AWarAI_Drone::execHasEnemyWithinDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(distance);
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
    P_GET_INT_REF(outIdx);
    P_GET_UBOOL_OPTX(exact, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasEnemyWithinDistance(distance, *outIdx, exact);
}

// 821e5f60
void AWarAI_Drone::execIsEnemyVisibleByIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(idx);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsEnemyVisibleByIndex(idx);
}

// 821e6198
void AWarAI_Drone::execCheckToSeeEnemy(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarPawn, enemy);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CheckToSeeEnemy(enemy);
}

// 821e6240
void AWarAI_Drone::execInterpEnemyLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(idx);
    P_FINISH;
    InterpEnemyLocation(idx);
}

// 821e62e0
void AWarAI_Drone::execUpdateEnemyInfo(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(idx);
    P_GET_BYTE(type);
    P_GET_NAME_OPTX(eventName, FName());
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UpdateEnemyInfo(idx, type, eventName);
}

// 821e6400
void AWarAI_Drone::execSetKnownEnemyInfo(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(enemyIdx);
    P_GET_OBJECT(AWarPawn, enemy);
    P_GET_STRUCT(FVector, enemyLocation);
    P_FINISH;
    SetKnownEnemyInfo(enemyIdx, enemy, enemyLocation);
}

// 821e6508
void AWarAI_Drone::execGetFireTargetLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(BYTE, locationType, LT_Known);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetFireTargetLocation(locationType);
}

// 821e65d8
void AWarAI_Drone::execGetEnemyLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(APawn*, testPawn, nullptr);
    P_GET_OPTX(BYTE, locationType, LT_Known);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetEnemyLocation(testPawn, locationType);
}

// 821e66e8
void AWarAI_Drone::execGetEnemyLocationByIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(idx);
    P_GET_OPTX(BYTE, locationType, LT_Known);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetEnemyLocationByIndex(idx, locationType);
}
