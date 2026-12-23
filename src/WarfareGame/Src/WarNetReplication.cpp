// which native properties of the game's actors changed since the other end got them.
#include "UnNetReplication.h"

#include "UnNavigation.h"
#include "WarfareGameClasses.h"

using namespace NetReplication;

// 8220be18
INT* AWarPawn::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (!bNetDirty)
        return list;

    if (!bNetOwner) {
        REP_OBJECT(AttachClass_RightHand);
        REP_OBJECT(AttachSlotClass_Holster);
        REP_OBJECT(AttachSlotClass_Belt);
        REP_OBJECT(AttachSlotClass_LeftShoulder);
        REP_OBJECT(AttachSlotClass_RightShoulder);
        REP(CoverType);
        REP(CoverAction);
        REP(ReplicatedSpecialMove);
        if (AcquiredCoverInfo.Link != old->AcquiredCoverInfo.Link || AcquiredCoverInfo.LtSlotIdx != old->AcquiredCoverInfo.LtSlotIdx
            || AcquiredCoverInfo.RtSlotIdx != old->AcquiredCoverInfo.RtSlotIdx || Differs(AcquiredCoverInfo.LtToRtPct, old->AcquiredCoverInfo.LtToRtPct))
            REP_ADD(AcquiredCoverInfo);
        REP_FLAG(bWantsToBeMirrored);
        REP_FLAG(bIsTargeting);
        REP_FLAG(bIsInStationaryCover);
        REP(ReplicatedAimOffsetPct);
        REP_FLAG(bIsCrawling);
    } else {
        REP(LastMeleeInterruptTime);
    }
    REP_FLAG(bChainsawing);
    REP_FLAG(bChargingBow);
    REP_OBJECT(KilledByPawn);
    REP(ReplicatedForcedAimTime);
    REP(bSpawnABloodPool);
    REP_FLAG(bInStateReviving);
    REP_FLAG(bBledOut);
    REP(SpecialMoveLocation);
    REP_FLAG(bActiveReloadBonusActive);
    REP_FLAG(bWantsToMelee);
    REP_FLAG(bCanPickupFactoryWeapons);
    REP(TimeTilDeath);
    if (Differs(LastTakeHitInfo.HitTime, old->LastTakeHitInfo.HitTime))
        REP_ADD(LastTakeHitInfo);
    REP_FLAG(bKnockedDownFromExplosion);
    REP_FLAG(bKnockedDownFromCloseRangeShot);
    REP_FLAG(bCringeFromExplosion);
    REP_FLAG(bWantToConverse);
    REP_FLAG(bWantToUseCommLink);
    const auto &line = DelayedSpeakLineParams, &oldLine = old->DelayedSpeakLineParams;
    if (line.Addressee != oldLine.Addressee || line.Audio != oldLine.Audio || line.Priority != oldLine.Priority || line.BroadcastFilter != oldLine.BroadcastFilter
        || line.bNoHeadTrack != oldLine.bNoHeadTrack || line.bSuppressSubtitle != oldLine.bSuppressSubtitle)
        REP_ADD(DelayedSpeakLineParams);
    REP_FLAG(bCannotRoadieRun);
    REP_FLAG(bCoveringHead);
    REP(DisplayName);
    REP_OBJECT(WheelTrigger);
    REP_OBJECT(LadderTrigger);
    REP_FLAG(bUseIniCharacterName);
    if (bNetInitial) {
        REP(HelmetType);
        REP(DefaultHealth);
        REP(DefaultGroundSpeed);
    }
    if (bTearOff) {
        REP(DurationBeforeDestroyingDueToNotBeingSeen);
        REP_FLAG(bEnableEncroachCheckOnRagdoll);
    }
    return list;
}

// 8220d3b0
INT* APawn_Infantry::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty) {
        REP(RemoveHelmet);
        REP(RemoveHelmet2);
        REP_FLAG(bHasHelmetOn);
    }
    return list;
}

// 8220d538
INT* AWarPC::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty && bNetOwner) {
        REP_OBJECT(ServerViewTarget);
        REP_FLAG(CachedbIsInCombat);
        REP_OBJECT(InteractEvent);
    }
    return list;
}

// 8220d760
INT* AWarPRI::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (!bNetDirty)
        return list;
    REP(PlayerStatus);
    REP(EndOfRoundPlayerStatus);
    REP_FLAG(bIsDead);
    REP_FLAG(bIsLeader);
    REP_OBJECT(PawnClass);
    REP(Stats_TakeDowns);
    REP(Stats_Kills);
    REP(Stats_Chainsaws);
    REP(Stats_HeadShots);
    REP(Stats_CurbStomps);
    REP(Stats_Executions);
    REP(Stats_Revives);
    REP(Stats_ActiveReloads);
    REP(Stats_Melee);
    REP(Stats_GrenadeTags);
    REP(Stats_BoomshotKills);
    REP(Stats_PistolKills);
    REP(Stats_TorquebowKills);
    REP(Stats_SniperKills);
    REP(Stats_HammerKills);
    return list;
}

// 8220e498
INT* AWarGRI::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (!bNetDirty)
        return list;
    if (bNetInitial) {
        REP(AutoStartDelay);
        REP(RoundDuration);
        REP(EndOfRoundDelay);
        REP(EndOfGameDelay);
        REP(InitialRevivalTime);
    }
    REP_OBJECT(HODBeamManager);
    REP(GameStatus);
    REP(RoundCount);
    REP(RoundTime);
    REP_FLAG(bIsCoop);
    REP_FLAG(bHasEnoughPlayers);
    REP_OBJECT(FinalKiller);
    REP(EndTimeForDeathCountdown);
    REP(TheChapterPointToStartAt);
    REP(LastCOGStandingOnTeam);
    REP(LastLocustStandingOnTeam);
    REP_FLAG(bFinalFriendlyKill);
    REP_FLAG(bAllowFriendlyFire);
    return list;
}

// 8220dfe0
INT* AWarWeapon::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (!bNetDirty)
        return list;
    if (bNetOwner) {
        REP(AmmoUsedCount);
        REP(SpareAmmoCount);
        REP(CharacterSlot);
        REP_FLAG(bInfiniteSpareAmmo);
        REP(ActiveReload_NumBonusShots);
        if (bNetInitial) {
            REP(InitialMagazines);
            REP(MagSize);
            REP(MaxSpareAmmo);
        }
    }
    REP(DebugShotStartLoc);
    REP(DebugShotAimRot);
    return list;
}

// 82211f00
INT* AWarVehicleWeapon::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetOwner) {
        REP(SeatIndex);
        REP_OBJECT(MyVehicle);
    }
    return list;
}

// 82212068
INT* AWarWeaponPawn::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty) {
        REP(MySeatIndex);
        REP_OBJECT(MyVehicle);
        REP_OBJECT(MyVehicleWeapon);
    }
    return list;
}

// 82212298
INT* AWarVehicle::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (bNetDirty) {
        REP(WeaponRotation);
        REP_FLAG(bTeamLocked);
        REP(Team);
        REP(VehicleDamagePct);
        REP_FLAG(bDeadVehicle);
        REP_FLAG(bPlayingSpawnEffect);
        if (bNetInitial)
            REP_FLAG(bInitialDamageReplicated);
    }
    return list;
}

// 8220ecc0
INT* AWarPointOfInterest::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (!bNetDirty)
        return list;
    REP_FLAG(bEnabled);
    REP_OBJECT(AttachedToActor);
    REP(IconDuration);
    REP_OBJECT(PlacerWarPawn);
    REP_OBJECT(TargetWarPawn);
    if (bNetInitial) {
        REP(DisplayName);
        REP_FLAG(bForceLook);
        REP(DesiredFOV);
        REP(FOVCount);
        REP_FLAG(bDoTraceForFOV);
        REP(ForceLookDuration);
        REP(LookAtPriority);
        REP_FLAG(bForceLookCheckLineOfSight);
    }
    return list;
}

// 8220f330
INT* AWarDroppedPickup::GetOptimizedRepList(BYTE* recent, void* retirement, INT* list, UPackageMap* map, UActorChannel* channel)
{
    const ThisClass* const old = reinterpret_cast<const ThisClass*>(recent);
    list = Super::GetOptimizedRepList(recent, retirement, list, map, channel);
    if (StateDiffers(RBState, old->RBState))
        REP_ADD(RBState);
    return list;
}

// 821fbc60
void ShowUnableToConnect()
{
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->UIController || !GEngine->GameViewport->UIController->DataStoreManager)
        return;
    if (UUIDataStore_WarfareGameResource* const store = Cast<UUIDataStore_WarfareGameResource>(
            GEngine->GameViewport->UIController->DataStoreManager->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr))) {
        store->GlobalMessage_MessageMarkup = TEXT("<Strings:WarfareGame.ErrorMessages.UnableToConnect_Message>");
        store->GlobalMessage_TitleMarkup = TEXT("<Strings:WarfareGame.ErrorMessages.UnableToConnect_Title>");
        store->DisplayGlobalMessage = 1;
    }
}
