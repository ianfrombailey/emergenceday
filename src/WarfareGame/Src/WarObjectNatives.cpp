// script natives: they read their parameters and call the method.
#include <algorithm>
#include "UnOutputDevices.h"
#include "WarfareGameClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 821d2730
void UWarAnim_BlendPerBone::execSetMaskWeight(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(maskIndex);
    P_GET_FLOAT(desiredWeight);
    P_GET_FLOAT(blendTime);
    P_FINISH;
    SetMaskWeight(maskIndex, desiredWeight, blendTime);
}

// 821d1928
void UWarAnim_Corpser_BlendClaw::execPlayAttackAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(legIdx);
    P_GET_FLOAT(inTargetWeight);
    P_GET_OPTX(FName, animSeqName, {});
    P_FINISH;
    *static_cast<class UAnimNodeSequence**>(Result) = PlayAttackAnim(legIdx, inTargetWeight, animSeqName);
}

// 821d2988
void UWarAnim_Mirror_Master::execMirrorBodyStanceNode(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UWarAnim_Slot, slotNode);
    P_GET_UBOOL(bBeginTransition);
    P_GET_UBOOL(bMirrorAnimation);
    P_FINISH;
    MirrorBodyStanceNode(slotNode, bBeginTransition, bMirrorAnimation);
}

// 821d2550
void UWarAnim_Slot::execAddToSynchGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(groupName);
    P_FINISH;
    AddToSynchGroup(groupName);
}

// 821d22a8
void UWarAnim_Slot::execSetActorAnimEndNotification(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewStatus);
    P_FINISH;
    SetActorAnimEndNotification(bNewStatus);
}

// 821d3548
void UWarLeaderboardWriteBase::execUpdateFromPRI(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarPRI, PRI);
    P_FINISH;
    UpdateFromPRI(PRI);
}

// 821c8470
void UWarProfileSettings::execDumpAchievementProgress(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    DumpAchievementProgress();
}

// 821c83c0
void UWarProfileSettings::execUpdateCoopChapter(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(chapter);
    P_FINISH;
    *static_cast<INT*>(Result) = UpdateCoopChapter(chapter);
}

// 821c8340
void UWarProfileSettings::execResetActiveReloadInARowCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ResetActiveReloadInARowCount();
}

// 821c82b0
void UWarProfileSettings::execIncrementActiveReloadInARowCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IncrementActiveReloadInARowCount();
}

// 821c8220
void UWarProfileSettings::execIncrementActiveReloadCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IncrementActiveReloadCount();
}

// 821c8170
void UWarProfileSettings::execUpdateAroundTheWorld(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(mapContextId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UpdateAroundTheWorld(mapContextId);
}

// 821c80c0
void UWarProfileSettings::execIncrementMixItUp(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(netGameType);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IncrementMixItUp(netGameType);
}

// 821c8040
void UWarProfileSettings::execResetCantTouchUs(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ResetCantTouchUs();
}

// 821c7fb0
void UWarProfileSettings::execIncrementCantTouchUs(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IncrementCantTouchUs();
}

// 821c7f00
void UWarProfileSettings::execUpdateSeriously(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(amount);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UpdateSeriously(amount);
}

// 821c7e18
void UWarProfileSettings::execUpdateRankedStat100(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(rankedStat);
    P_GET_INT(amount);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UpdateRankedStat100(rankedStat, amount);
}

// 821c7d88
void UWarProfileSettings::execHasCompletedGame(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasCompletedGame();
}

// 821c7ca0
void UWarProfileSettings::execHasCompletedAct(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(actNum);
    P_GET_INT(difficulty);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasCompletedAct(actNum, difficulty);
}

// 821c7bc0
void UWarProfileSettings::execUnlockChapterByDifficulty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(chapterNum);
    P_GET_INT(difficulty);
    P_FINISH;
    UnlockChapterByDifficulty(chapterNum, difficulty);
}

// 821c7b30
void UWarProfileSettings::execGetNumCycleMaps(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetNumCycleMaps();
}

// 821c7a80
void UWarProfileSettings::execGetCycleMapIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(cycleIdx);
    P_FINISH;
    *static_cast<INT*>(Result) = GetCycleMapIndex(cycleIdx);
}

// 821c74b0
void UWarProfileSettings::execIsChapterUnlocked(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(chapterNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsChapterUnlocked(chapterNum);
}

// 821c7400
void UWarProfileSettings::execReallyUnlockChapter(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(chapterNum);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReallyUnlockChapter(chapterNum);
}

// 821c72d0
void UWarProfileSettings::execGetProfileSettingValueMappingIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_INT_REF(valueIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValueMappingIndex(profileSettingId, *valueIndex);
}

// 821c7190
void UWarProfileSettings::execGetProfileSettingMappings(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_REF(TArray<FIdToStringMapping>, values, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingMappings(profileSettingId, *values);
}

// 821da610
void UWarCam_CoverTargeting::execGetCameraOriginOffset(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, targetPawn);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetCameraOriginOffset(targetPawn);
}

// 821da0d8
void UWarCam_Turret::execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_BYTE(viewportConfig);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, out_Low, {});
    P_GET_REF(FVector, out_Mid, {});
    P_GET_REF(FVector, out_High, {});
    P_FINISH;
    GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, *out_Low, *out_Mid, *out_High);
}

// 821da3f0
void UWarCam_Vehicle::execShouldFollowTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTarget);
    P_GET_FLOAT_REF(pitchInterpSpeed);
    P_GET_FLOAT_REF(yawInterpSpeed);
    P_GET_FLOAT_REF(rollInterpSpeed);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShouldFollowTarget(cameraTarget, *pitchInterpSpeed, *yawInterpSpeed, *rollInterpSpeed);
}

// 821da340
void UWarCam_Vehicle::execLockedToViewTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTarget);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = LockedToViewTarget(cameraTarget);
}

// 82266708
void UWarCam_Vehicle::execUseDirectLookMode(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTarget);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UseDirectLookMode(cameraTarget);
}

// 821da0d8
void UWarCam_Vehicle::execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_BYTE(viewportConfig);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, out_Low, {});
    P_GET_REF(FVector, out_Mid, {});
    P_GET_REF(FVector, out_High, {});
    P_FINISH;
    GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, *out_Low, *out_Mid, *out_High);
}

// 821da0d8
void UWarCam_VehicleTurret::execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_BYTE(viewportConfig);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, out_Low, {});
    P_GET_REF(FVector, out_Mid, {});
    P_GET_REF(FVector, out_High, {});
    P_FINISH;
    GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, *out_Low, *out_Mid, *out_High);
}

// 821da610
void UWarCameraMode::execGetCameraOriginOffset(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, targetPawn);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetCameraOriginOffset(targetPawn);
}

// 821da3f0
void UWarCameraMode::execShouldFollowTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTarget);
    P_GET_FLOAT_REF(pitchInterpSpeed);
    P_GET_FLOAT_REF(yawInterpSpeed);
    P_GET_FLOAT_REF(rollInterpSpeed);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ShouldFollowTarget(cameraTarget, *pitchInterpSpeed, *yawInterpSpeed, *rollInterpSpeed);
}

// 821da340
void UWarCameraMode::execLockedToViewTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTarget);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = LockedToViewTarget(cameraTarget);
}

// 82266708
void UWarCameraMode::execUseDirectLookMode(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTarget);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UseDirectLookMode(cameraTarget);
}

// 821da0d8
void UWarCameraMode::execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_BYTE(viewportConfig);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, out_Low, {});
    P_GET_REF(FVector, out_Mid, {});
    P_GET_REF(FVector, out_High, {});
    P_FINISH;
    GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, *out_Low, *out_Mid, *out_High);
}

// 821dafa0
void USeqAct_AIFactory::execCanSpawnAtLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector, chkLocation, {});
    P_GET_STRUCT(FVector, chkExtent);
    P_GET_OBJECT(AActor, spawnPointActor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanSpawnAtLocation(*chkLocation, chkExtent, spawnPointActor);
}

// 8224c320
void USeqAct_AIFactory::execNotifySpawnerDisabled(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarSpawner, spawner);
    P_FINISH;
    // event log: who shut the spawner, by the script functions that led here
    FString chain;
    INT depth = 0;
    for (const FFrame* frame = &Stack; frame && depth < 5; frame = frame->PreviousFrame, depth++)
        if (frame->Node) {
            if (depth)
                chain += TEXT(" < ");
            chain += *frame->Node->GetName();
        }
    INT left = 0, total = 0;
    for (INT i = 0; i < SpawnSets.Num(); i++) {
        total += SpawnSets(i).SpawnTotal;
        left += std::max(SpawnSets(i).SpawnTotal - SpawnSets(i).SpawnedCount - SpawnSets(i).CurrentSpawns.Num(), 0);
    }
    GLog->Logf(TEXT("spawner shut: %s told factory %s (active %d, %d of %d spawns still to come) by %s"), spawner ? *spawner->GetName() : TEXT("none"), *GetName(),
               static_cast<INT>(bActive), left, total, *chain);
    NotifySpawnerDisabled(spawner);
}

// 821c7b30
void USeqAct_ChapterComplete::execCanFire(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CanFire();
}

// 821dc6b8
void USeqAct_DummyWeaponFire::execAlignWeaponMuzzleToActor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, alignTo);
    P_GET_OBJECT(AActor, aimAt);
    P_FINISH;
    AlignWeaponMuzzleToActor(alignTo, aimAt);
}

// 821dc5e8
void USeqAct_DummyWeaponFire::execSpawnDummyWeapon(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, originActor);
    P_GET_OBJECT(AActor, targetActor);
    P_FINISH;
    SpawnDummyWeapon(originActor, targetActor);
}

// 821e27c8
void USeqEvt_Input::execCheckInputActivate(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(checkButtonName);
    P_GET_BYTE(checkButtonAction);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CheckInputActivate(checkButtonName, checkButtonAction);
}

// 821e35a0
void UWarSpecialMove_MantleOverGears::execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = GetIdealCameraOrigin();
}

// 821e35a0
void UWarSpecialMove_MantleOverLocust::execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = GetIdealCameraOrigin();
}

// 821e35a0
void UWarSpecialMove_MidLvlJumpOver::execGetIdealCameraOrigin(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = GetIdealCameraOrigin();
}

// 821c37b0
void UWarCamMod_ScreenShake::execUpdateScreenShake(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FScreenShakeStruct, shake, {});
    P_GET_REF(FTPOV, outPOV, {});
    P_FINISH;
    UpdateScreenShake(deltaTime, *shake, *outPOV);
}

// 8224aba0
void UWarProfileSettings::execSetToDefaults(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetToDefaults();
}

// 821c7920
void UWarProfileSettings::execGetCycleMap(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(cycleIdx);
    P_GET_STR_REF(mapName);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetCycleMap(cycleIdx, *mapName);
}

// 821da0d8
void UWarCam_TurretTargeting::execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_BYTE(viewportConfig);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, out_Low, {});
    P_GET_REF(FVector, out_Mid, {});
    P_GET_REF(FVector, out_High, {});
    P_FINISH;
    GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, *out_Low, *out_Mid, *out_High);
}

// 821da0d8
void UWarCam_VehicleTurretTargeting::execGetBaseViewOffsets(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_BYTE(viewportConfig);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, out_Low, {});
    P_GET_REF(FVector, out_Mid, {});
    P_GET_REF(FVector, out_High, {});
    P_FINISH;
    GetBaseViewOffsets(viewedPawn, viewportConfig, deltaTime, *out_Low, *out_Mid, *out_High);
}

// 821d9f60
void UWarCameraMode::execGetViewOffset(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, viewedPawn);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FRotator, viewRotation, {});
    P_FINISH;
    *static_cast<FVector*>(Result) = GetViewOffset(viewedPawn, deltaTime, *viewRotation);
}

// 821dabd8
void UWarCamMod_CameraBone::execCalcDeltaRot(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, cameraRootRot);
    P_GET_STRUCT(FRotator, cameraBoneRot);
    P_GET_STRUCT(FRotator, pawnRot);
    P_FINISH;
    *static_cast<FRotator*>(Result) = CalcDeltaRot(cameraRootRot, cameraBoneRot, pawnRot);
}
