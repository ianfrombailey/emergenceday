// script natives: they read their parameters and call the method.
#include "WarfareGameClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 821c6aa0
void ACoverLink_Dynamic::execUpdateCoverLink(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateCoverLink();
}

// 821cc4c8
void AHammerOfDawnBeamManagerBase::execIsAValidHODTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector, loc, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsAValidHODTarget(*loc);
}

// 822a2e90
void AKryllRepulsor::execUpdateFearCost(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateFearCost();
}

// 821ce890
void AKryllRepulsor::execEncompasses(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, testLoc);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Encompasses(testLoc);
}

// 821cef28
void AProj_Grenade::execRunPhysicsSimulationTilEnd(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(grenadeLifeSpan);
    P_FINISH;
    RunPhysicsSimulationTilEnd(grenadeLifeSpan);
}

// 821cfb08
void AWarCheckpointManager::execMEMDEBUG_StreamNextChapter(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = MEMDEBUG_StreamNextChapter();
}

// 821cfa78
void AWarCheckpointManager::execIsCheckpointInCurrentPMap(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsCheckpointInCurrentPMap();
}

// 821cf9f8
void AWarCheckpointManager::execToggleCheckpointMethod(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ToggleCheckpointMethod();
}

// 821cf968
void AWarCheckpointManager::execHasCheckpoint(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasCheckpoint();
}

// 8229e630
void AWarCheckpointManager::execDelayedLoadCheckpoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarPC, caller);
    P_FINISH;
    DelayedLoadCheckpoint(caller);
}

// 821cf6d8
void AWarCheckpointManager::execGenerateCheckpointData(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GenerateCheckpointData();
}

// 821d0078
void AWarDestructibleObject::execDamageSubObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(objIdx);
    P_GET_INT(damage);
    P_GET_OBJECT(AController, eventInstigator);
    P_GET_OBJECT(UClass, damType);
    P_FINISH;
    DamageSubObject(objIdx, damage, eventInstigator, damType);
}

// 821cfff8
void AWarDestructibleObject::execOneTimeInit(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    OneTimeInit();
}

// 821cfe90
void AWarDestructibleObject::execApplyDamageMod(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(objIdx);
    P_GET_INT(modIdx);
    P_GET_UBOOL(bPartial);
    P_GET_OPTX(class AController*, damageInstigator, {});
    P_FINISH;
    ApplyDamageMod(objIdx, modIdx, bPartial, damageInstigator);
}

// 821cfd48
void AWarDestructibleObject::execSetSubObjectStaticMesh(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FDestructibleSubobject, subObj, {});
    P_GET_OBJECT(UStaticMesh, SM);
    P_FINISH;
    SetSubObjectStaticMesh(*subObj, SM);
}

// 822a2e90
void AWarDestructibleObject::execSetupComponents(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetupComponents();
}

// 822a2d90
void AWarDestructibleObject::execUnDestroy(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UnDestroy();
}

// 821cd0f0
void AWarGame::execProtectedByRepulsor(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, testLocation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ProtectedByRepulsor(testLocation);
}

// 822a2e90
void AWarGame::execRegisterGameWithLive(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    RegisterGameWithLive();
}

// 821cae38
void AWarPC::execShowLoadingMovie(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bShowMovie);
    P_GET_UBOOL_OPTX(bPauseAfterHide, 0);
    P_GET_OPTX(FLOAT, pauseDuration, 0.f);
    P_FINISH;
    ShowLoadingMovie(bShowMovie, bPauseAfterHide, pauseDuration);
}

// 821c9730
void AWarPC::execGetFrictionTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(maxDistance);
    P_FINISH;
    *static_cast<class AWarPawn**>(Result) = GetFrictionTarget(maxDistance);
}

// 821c96c0
void AWarPC::execMaintainEnemyList(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    MaintainEnemyList();
}

// 821c93e8
void AWarPC::execInitializeSplitscreen(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    InitializeSplitscreen();
}

// 821d0668
void AWarSpawner_EmergenceHole::execApplySourceMaterial(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ApplySourceMaterial();
}

// 821ce0c8
void AWarWeapon::execGetActiveReloadValues(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(activeReloadStartTime);
    P_GET_FLOAT_REF(preReactionWindowDuration);
    P_GET_FLOAT_REF(superSweetSpotDuration);
    P_GET_FLOAT_REF(sweetSpotDuration);
    P_FINISH;
    GetActiveReloadValues(*activeReloadStartTime, *preReactionWindowDuration, *superSweetSpotDuration, *sweetSpotDuration);
}

// 822a2d90
void AWarWeapon::execDetermineActiveReloadSuccessOrFailure(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    DetermineActiveReloadSuccessOrFailure();
}

// 821d9b60
void AWarPlayerCamera::execPreventCameraPenetration(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_REF(FVector, worstLocation, {});
    P_GET_REF(FVector, desiredLocation, {});
    P_GET_FLOAT(deltaTime);
    P_GET_FLOAT_REF(distBlockedPct);
    P_GET_FLOAT(cameraExtentScale);
    P_GET_UBOOL_OPTX(bSingleRayOnly, 0);
    P_FINISH;
    PreventCameraPenetration(p, *worstLocation, *desiredLocation, deltaTime, *distBlockedPct, cameraExtentScale, bSingleRayOnly);
}

// 821d9a80
void AWarPlayerCamera::execAdjustFOVForViewport(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(inHorizFOV);
    P_GET_OBJECT(APawn, cameraTargetPawn);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = AdjustFOVForViewport(inHorizFOV, cameraTargetPawn);
}

// 821d99d8
void AWarPlayerCamera::execGetWarCamFOV(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, cameraTargetPawn);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetWarCamFOV(cameraTargetPawn);
}

// 821d9408
void AWarPlayerCamera::execGetEffectiveFocusLoc(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector, camLoc, {});
    P_GET_REF(FVector, focusLoc, {});
    P_GET_REF(FVector, viewOffset, {});
    P_FINISH;
    *static_cast<FVector*>(Result) = GetEffectiveFocusLoc(*camLoc, *focusLoc, *viewOffset);
}

// 821d9398
void AWarPlayerCamera::execEndTurn(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    EndTurn();
}

// 821cc148
void AEmit_CameraBlood::execUpdateLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector, camLoc, {});
    P_GET_REF(FRotator, camRot, {});
    P_GET_FLOAT(camFOVDeg);
    P_FINISH;
    UpdateLocation(*camLoc, *camRot, camFOVDeg);
}

// 821ce890
void AKryllRepulsorCone::execEncompasses(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, testLoc);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Encompasses(testLoc);
}

// 821c9020
void ATurret::execUpdateDriver(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(deltaTime);
    P_FINISH;
    UpdateDriver(deltaTime);
}

// 821cd010
void AWarGame::execLoadMultiPlayerSettings(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(gameTypeExtension);
    P_FINISH;
    LoadMultiPlayerSettings(gameTypeExtension);
}

// 821cc988
void AWarHUD::execRetrieveObjectiveString(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(tagName);
    P_FINISH;
    *static_cast<FString*>(Result) = RetrieveObjectiveString(tagName);
}

// 821cb128
void AWarPC::execSetShowCreditsOnWarstartOpen(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetShowCreditsOnWarstartOpen();
}

// 821caf88
void AWarPC::execClientProcessCheckpointLevels(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(checkpointPackageName);
    P_GET_STR(persistentLevelName);
    P_GET_STR(checkpointPathname);
    P_FINISH;
    ClientProcessCheckpointLevels(checkpointPackageName, persistentLevelName, checkpointPathname);
}

// 821cac38
void AWarPC::execGetChapterStrings(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(eChapter);
    P_GET_STR_REF(chapterName);
    P_GET_STR_REF(actName);
    P_FINISH;
    GetChapterStrings(eChapter, *chapterName, *actName);
}

// 821caae0
void AWarPC::execConeHurt(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AWarPawn, targetPawn);
    P_GET_STRUCT(FVector, camLoc);
    P_GET_STRUCT(FVector, hitNormal);
    P_GET_FLOAT(aimError);
    P_FINISH;
    ConeHurt(targetPawn, camLoc, hitNormal, aimError);
}

// 821ca9d8
void AWarPC::execChooseCameraAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<FCameraAnimation>, anims, {});
    P_FINISH;
    *static_cast<INT*>(Result) = ChooseCameraAnim(*anims);
}

// 821ca918
void AWarPC::execOnMenuLinkStatusChanged(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bHasLinkConnection);
    P_FINISH;
    OnMenuLinkStatusChanged(bHasLinkConnection);
}

// 821ca870
void AWarPC::execOnMenuConnectionStatusChanged(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(connectionStatus);
    P_FINISH;
    OnMenuConnectionStatusChanged(connectionStatus);
}

// 821ca7c8
void AWarPC::execOnLoginChanged(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(newStatus);
    P_FINISH;
    OnLoginChanged(newStatus);
}

// 821ca738
void AWarPC::execGetUIPlayerIndex(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetUIPlayerIndex();
}

// 821ca690
void AWarPC::execSetPostProcessValues(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(preset);
    P_FINISH;
    SetPostProcessValues(preset);
}

// 821ca5e0
void AWarPC::execSetGamma(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(gammaValue);
    P_FINISH;
    SetGamma(gammaValue);
}

// 821ca178
void AWarPC::execShot_360(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Shot_360();
}

// 821ca0f8
void AWarPC::execSetDifficultyLevelInsane_Worker(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetDifficultyLevelInsane_Worker();
}

// 821ca078
void AWarPC::execSetDifficultyLevelHardcore_Worker(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetDifficultyLevelHardcore_Worker();
}

// 821c9ff8
void AWarPC::execSetDifficultyLevelCasual_Worker(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetDifficultyLevelCasual_Worker();
}

// 821c9f78
void AWarPC::execTestIniReload(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    TestIniReload();
}

// 821c9eb0
void AWarPC::execGetMaskedMacAddress(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = GetMaskedMacAddress();
}

// 821c9ca8
void AWarPC::execInitWaterMark(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    InitWaterMark();
}

// 821c9bc8
void AWarPC::execGetFPS(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(pingpong);
    P_FINISH;
    GetFPS(pingpong);
}

// 821c9b48
void AWarPC::execGetPlayerLoc(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    GetPlayerLoc();
}

// 821c9a00
void AWarPC::execAutomatedTesting_TouchActor(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(actorName);
    P_GET_STR(mapName);
    P_FINISH;
    AutomatedTesting_TouchActor(actorName, mapName);
}

// 821c9980
void AWarPC::execDumpChapterpoint(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    DumpChapterpoint();
}

// 821c5778
void AWarPC::execCleanupBeforeCheckpointOrTransitionNative(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    CleanupBeforeCheckpointOrTransitionNative();
}

// 821c98b8
void AWarPC::execGetCurrMapName(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = GetCurrMapName();
}

// 821c97d8
void AWarPC::execZoomToMap(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(mapName);
    P_FINISH;
    ZoomToMap(mapName);
}

// 821c9458
void AWarPC::execPickBestTargetByDot(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector2D, outTargetDotDist, {});
    P_GET_FLOAT_REF(outBestDist);
    P_GET_STRUCT(FVector2D, FOVLimits);
    P_GET_STRUCT(FRotator, orientation);
    P_GET_STRUCT(FVector, origin);
    P_GET_FLOAT(maxRange);
    P_FINISH;
    *static_cast<class AActor**>(Result) = PickBestTargetByDot(*outTargetDotDist, *outBestDist, FOVLimits, orientation, origin, maxRange);
}

// 821cc988
void AWarPointOfInterest::execRetrievePOIString(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(tagName);
    P_FINISH;
    *static_cast<FString*>(Result) = RetrievePOIString(tagName);
}

// 821cc988
void AWarSpectatorPoint::execRetrieveDisplayString(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(tagName);
    P_FINISH;
    *static_cast<FString*>(Result) = RetrieveDisplayString(tagName);
}

// 821d9810
void AWarPlayerCamera::execAdjustToFocusPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, camLoc, {});
    P_GET_REF(FRotator, camRot, {});
    P_FINISH;
    AdjustToFocusPoint(p, deltaTime, *camLoc, *camRot);
}

// 821d95e0
void AWarPlayerCamera::execAdjustToFocusPointKeepingTargetInView(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FVector, camLoc, {});
    P_GET_REF(FRotator, camRot, {});
    P_GET_REF(FVector, viewOffset, {});
    P_FINISH;
    AdjustToFocusPointKeepingTargetInView(p, deltaTime, *camLoc, *camRot, *viewOffset);
}

// 821d9240
void AWarPlayerCamera::execPlayerUpdateCameraNative(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_FLOAT(deltaTime);
    P_GET_REF(FTViewTarget, outVT, {});
    P_FINISH;
    PlayerUpdateCameraNative(p, deltaTime, *outVT);
}

// 821e51a0
void AWarVehicle::execApplyMorphDamage(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, hitLocation);
    P_GET_INT(damage);
    P_FINISH;
    ApplyMorphDamage(hitLocation, damage);
}

// 821e5120
void AWarVehicle::execUpdateDamageMaterial(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateDamageMaterial();
}

// 821e5070
void AWarVehicle::execGetBarrelIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_FINISH;
    *static_cast<INT*>(Result) = GetBarrelIndex(seatIndex);
}

// 821e4fa8
void AWarVehicle::execGetSeatPivotPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetSeatPivotPoint(seatIndex);
}

// 821e4ec0
void AWarVehicle::execForceWeaponRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_GET_STRUCT(FRotator, newRotation);
    P_FINISH;
    ForceWeaponRotation(seatIndex, newRotation);
}

// 821e4d78
void AWarVehicle::execSeatFiringMode(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_GET_OPTX(INT, newFireMode, 0);
    P_GET_UBOOL_OPTX(bReadValue, 0);
    P_FINISH;
    *static_cast<INT*>(Result) = SeatFiringMode(seatIndex, newFireMode, bReadValue);
}

// 821e4c30
void AWarVehicle::execSeatFlashCount(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_GET_OPTX(INT, newCount, 0);
    P_GET_UBOOL_OPTX(bReadValue, 0);
    P_FINISH;
    *static_cast<INT*>(Result) = SeatFlashCount(seatIndex, newCount, bReadValue);
}

// 821e4aa8
void AWarVehicle::execSeatFlashLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_GET_OPTX(FVector, newLoc, {});
    P_GET_UBOOL_OPTX(bReadValue, 0);
    P_FINISH;
    *static_cast<FVector*>(Result) = SeatFlashLocation(seatIndex, newLoc, bReadValue);
}

// 821e4908
void AWarVehicle::execSeatWeaponRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(seatIndex);
    P_GET_OPTX(FRotator, newRot, {});
    P_GET_UBOOL_OPTX(bReadValue, 0);
    P_FINISH;
    *static_cast<FRotator*>(Result) = SeatWeaponRotation(seatIndex, newRot, bReadValue);
}

// 821e53c0
void AGUDManager::execChooseLineToPlay(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FGUDEvent, event);
    P_GET_REF(FGUDLine, line, {});
    P_GET_REF(class AActor*, speaker, {});
    P_GET_REF(class AWarPawn*, addressee, {});
    P_GET_BYTE_REF(action);
    P_FINISH;
    ChooseLineToPlay(event, *line, *speaker, *addressee, *action);
}
