// the natives and classes of WarfareGame. written by tools/gen_registrants.py, do not edit.
#include "UnClass.h"
#include "WarContent.h"
#include "WarfareGameClasses.h"

static const FNativeFunction WarfareGameNatives[] = {
    { "intACoverLink_DynamicexecUpdateCoverLink", -1, static_cast<Native>(&ACoverLink_Dynamic::execUpdateCoverLink) },
    { "intAEmit_CameraBloodexecUpdateLocation", -1, static_cast<Native>(&AEmit_CameraBlood::execUpdateLocation) },
    { "intAHammerOfDawnBeamManagerBaseexecIsAValidHODTarget", -1, static_cast<Native>(&AHammerOfDawnBeamManagerBase::execIsAValidHODTarget) },
    { "intAKryllRepulsorexecUpdateFearCost", -1, static_cast<Native>(&AKryllRepulsor::execUpdateFearCost) },
    { "intAKryllRepulsorexecEncompasses", -1, static_cast<Native>(&AKryllRepulsor::execEncompasses) },
    { "intAKryllRepulsorConeexecEncompasses", -1, static_cast<Native>(&AKryllRepulsorCone::execEncompasses) },
    { "intAProj_GrenadeexecRunPhysicsSimulationTilEnd", -1, static_cast<Native>(&AProj_Grenade::execRunPhysicsSimulationTilEnd) },
    { "intATurretexecUpdateDriver", -1, static_cast<Native>(&ATurret::execUpdateDriver) },
    { "intUVinceexecTerminate", -1, static_cast<Native>(&UVince::execTerminate) },
    { "intUVinceexecCycleLog", -1, static_cast<Native>(&UVince::execCycleLog) },
    { "intUVinceexecCloseLog", -1, static_cast<Native>(&UVince::execCloseLog) },
    { "intUVinceexecOpenLog", -1, static_cast<Native>(&UVince::execOpenLog) },
    { "intUVinceEventsexecPlayersScore", -1, static_cast<Native>(&UVinceEvents::execPlayersScore) },
    { "intUVinceEventsexecTargetInRange", -1, static_cast<Native>(&UVinceEvents::execTargetInRange) },
    { "intUVinceEventsexecWeaponAmmoLevel", -1, static_cast<Native>(&UVinceEvents::execWeaponAmmoLevel) },
    { "intUVinceEventsexecInALoadedLevel", -1, static_cast<Native>(&UVinceEvents::execInALoadedLevel) },
    { "intUVinceEventsexecSpeechPlayed", -1, static_cast<Native>(&UVinceEvents::execSpeechPlayed) },
    { "intUVinceEventsexecSetVinceOn", -1, static_cast<Native>(&UVinceEvents::execSetVinceOn) },
    { "intUVinceEventsexecIsVinceOn", -1, static_cast<Native>(&UVinceEvents::execIsVinceOn) },
    { "intUVinceEventsexecRoundEnd", -1, static_cast<Native>(&UVinceEvents::execRoundEnd) },
    { "intUVinceEventsexecRoundStart", -1, static_cast<Native>(&UVinceEvents::execRoundStart) },
    { "intUVinceEventsexecVinceTagEvent", -1, static_cast<Native>(&UVinceEvents::execVinceTagEvent) },
    { "intUVinceEventsexecObjectUseEvent", -1, static_cast<Native>(&UVinceEvents::execObjectUseEvent) },
    { "intUVinceEventsexecCOGPickupEvent", -1, static_cast<Native>(&UVinceEvents::execCOGPickupEvent) },
    { "intUVinceEventsexecItemPickupEvent", -1, static_cast<Native>(&UVinceEvents::execItemPickupEvent) },
    { "intUVinceEventsexecYLookAtStartEvent", -1, static_cast<Native>(&UVinceEvents::execYLookAtStartEvent) },
    { "intUVinceEventsexecYLookAtEndEvent", -1, static_cast<Native>(&UVinceEvents::execYLookAtEndEvent) },
    { "intUVinceEventsexecMGSDebugMsg", -1, static_cast<Native>(&UVinceEvents::execMGSDebugMsg) },
    { "intUVinceEventsexecEvadeFromCoverEvent", -1, static_cast<Native>(&UVinceEvents::execEvadeFromCoverEvent) },
    { "intUVinceEventsexecSwatTurnEvent", -1, static_cast<Native>(&UVinceEvents::execSwatTurnEvent) },
    { "intUVinceEventsexecCoverSlipEvent", -1, static_cast<Native>(&UVinceEvents::execCoverSlipEvent) },
    { "intUVinceEventsexecMantleEvent", -1, static_cast<Native>(&UVinceEvents::execMantleEvent) },
    { "intUVinceEventsexecRoadieRunEndEvent", -1, static_cast<Native>(&UVinceEvents::execRoadieRunEndEvent) },
    { "intUVinceEventsexecRoadieRunStartEvent", -1, static_cast<Native>(&UVinceEvents::execRoadieRunStartEvent) },
    { "intUVinceEventsexecExitVehicleEvent", -1, static_cast<Native>(&UVinceEvents::execExitVehicleEvent) },
    { "intUVinceEventsexecEnterVehicleEvent", -1, static_cast<Native>(&UVinceEvents::execEnterVehicleEvent) },
    { "intUVinceEventsexecExitAimModeEvent", -1, static_cast<Native>(&UVinceEvents::execExitAimModeEvent) },
    { "intUVinceEventsexecEnterAimModeEvent", -1, static_cast<Native>(&UVinceEvents::execEnterAimModeEvent) },
    { "intUVinceEventsexecReloadFailureEvent", -1, static_cast<Native>(&UVinceEvents::execReloadFailureEvent) },
    { "intUVinceEventsexecReloadSuperSweetSpotSuccessEvent", -1, static_cast<Native>(&UVinceEvents::execReloadSuperSweetSpotSuccessEvent) },
    { "intUVinceEventsexecReloadSweetSpotSuccessEvent", -1, static_cast<Native>(&UVinceEvents::execReloadSweetSpotSuccessEvent) },
    { "intUVinceEventsexecReloadNormalSuccessEvent", -1, static_cast<Native>(&UVinceEvents::execReloadNormalSuccessEvent) },
    { "intUVinceEventsexecReloadAttemptEvent", -1, static_cast<Native>(&UVinceEvents::execReloadAttemptEvent) },
    { "intUVinceEventsexecThrowGrenadeEvent", -1, static_cast<Native>(&UVinceEvents::execThrowGrenadeEvent) },
    { "intUVinceEventsexecIssueSquadCommandEvent", -1, static_cast<Native>(&UVinceEvents::execIssueSquadCommandEvent) },
    { "intUVinceEventsexecCreateCoverEvent", -1, static_cast<Native>(&UVinceEvents::execCreateCoverEvent) },
    { "intUVinceEventsexecExitCoverEvent", -1, static_cast<Native>(&UVinceEvents::execExitCoverEvent) },
    { "intUVinceEventsexecEnterCoverEvent", -1, static_cast<Native>(&UVinceEvents::execEnterCoverEvent) },
    { "intUVinceEventsexecAchievementGained", -1, static_cast<Native>(&UVinceEvents::execAchievementGained) },
    { "intUVinceEventsexecStartCoop", -1, static_cast<Native>(&UVinceEvents::execStartCoop) },
    { "intUVinceEventsexecExecutionEvent", -1, static_cast<Native>(&UVinceEvents::execExecutionEvent) },
    { "intUVinceEventsexecAttackEvent", -1, static_cast<Native>(&UVinceEvents::execAttackEvent) },
    { "intUVinceEventsexecWeaponChangeEvent", -1, static_cast<Native>(&UVinceEvents::execWeaponChangeEvent) },
    { "intUVinceEventsexecPlayerExitedRevivingStateEvent", -1, static_cast<Native>(&UVinceEvents::execPlayerExitedRevivingStateEvent) },
    { "intUVinceEventsexecPlayerEnteredRevivingStateEvent", -1, static_cast<Native>(&UVinceEvents::execPlayerEnteredRevivingStateEvent) },
    { "intUVinceEventsexecCameraInversionSet", -1, static_cast<Native>(&UVinceEvents::execCameraInversionSet) },
    { "intUVinceEventsexecDifficultySettingSet", -1, static_cast<Native>(&UVinceEvents::execDifficultySettingSet) },
    { "intUVinceEventsexecCutSceneInterruptEvent", -1, static_cast<Native>(&UVinceEvents::execCutSceneInterruptEvent) },
    { "intUVinceEventsexecChoosePathEvent", -1, static_cast<Native>(&UVinceEvents::execChoosePathEvent) },
    { "intUVinceEventsexecCheckpointEvent", -1, static_cast<Native>(&UVinceEvents::execCheckpointEvent) },
    { "intUWarAnim_BlendPerBoneexecSetMaskWeight", -1, static_cast<Native>(&UWarAnim_BlendPerBone::execSetMaskWeight) },
    { "intUWarAnim_Corpser_BlendClawexecPlayAttackAnim", -1, static_cast<Native>(&UWarAnim_Corpser_BlendClaw::execPlayAttackAnim) },
    { "intUWarAnim_Mirror_MasterexecMirrorBodyStanceNode", -1, static_cast<Native>(&UWarAnim_Mirror_Master::execMirrorBodyStanceNode) },
    { "intUWarAnim_SlotexecAddToSynchGroup", -1, static_cast<Native>(&UWarAnim_Slot::execAddToSynchGroup) },
    { "intUWarAnim_SlotexecSetRootBoneAxisOption", -1, static_cast<Native>(&UWarAnim_Slot::execSetRootBoneAxisOption) },
    { "intUWarAnim_SlotexecGetCustomAnimNodeSeq", -1, static_cast<Native>(&UWarAnim_Slot::execGetCustomAnimNodeSeq) },
    { "intUWarAnim_SlotexecSetActorAnimEndNotification", -1, static_cast<Native>(&UWarAnim_Slot::execSetActorAnimEndNotification) },
    { "intUWarAnim_SlotexecSetCustomAnim", -1, static_cast<Native>(&UWarAnim_Slot::execSetCustomAnim) },
    { "intUWarAnim_SlotexecStopCustomAnim", -1, static_cast<Native>(&UWarAnim_Slot::execStopCustomAnim) },
    { "intUWarAnim_SlotexecGetPlayedAnimation", -1, static_cast<Native>(&UWarAnim_Slot::execGetPlayedAnimation) },
    { "intUWarAnim_SlotexecPlayCustomAnimByDuration", -1, static_cast<Native>(&UWarAnim_Slot::execPlayCustomAnimByDuration) },
    { "intUWarAnim_SlotexecPlayCustomAnim", -1, static_cast<Native>(&UWarAnim_Slot::execPlayCustomAnim) },
    { "intUWarCamMod_ScreenShakeexecUpdateScreenShake", -1, static_cast<Native>(&UWarCamMod_ScreenShake::execUpdateScreenShake) },
    { "intAWarCheckpointManagerexecMEMDEBUG_StreamNextChapter", -1, static_cast<Native>(&AWarCheckpointManager::execMEMDEBUG_StreamNextChapter) },
    { "intAWarCheckpointManagerexecGetChapterNumberFromLinearOrder", -1, static_cast<Native>(&AWarCheckpointManager::execGetChapterNumberFromLinearOrder) },
    { "intAWarCheckpointManagerexecGetLinearOrderFromChapterNumber", -1, static_cast<Native>(&AWarCheckpointManager::execGetLinearOrderFromChapterNumber) },
    { "intAWarCheckpointManagerexecIsCheckpointInCurrentPMap", -1, static_cast<Native>(&AWarCheckpointManager::execIsCheckpointInCurrentPMap) },
    { "intAWarCheckpointManagerexecToggleCheckpointMethod", -1, static_cast<Native>(&AWarCheckpointManager::execToggleCheckpointMethod) },
    { "intAWarCheckpointManagerexecHasCheckpoint", -1, static_cast<Native>(&AWarCheckpointManager::execHasCheckpoint) },
    { "intAWarCheckpointManagerexecDelayedLoadCheckpoint", -1, static_cast<Native>(&AWarCheckpointManager::execDelayedLoadCheckpoint) },
    { "intAWarCheckpointManagerexecLoadCheckpointData", -1, static_cast<Native>(&AWarCheckpointManager::execLoadCheckpointData) },
    { "intAWarCheckpointManagerexecSaveCheckpointData", -1, static_cast<Native>(&AWarCheckpointManager::execSaveCheckpointData) },
    { "intAWarCheckpointManagerexecGenerateCheckpointData", -1, static_cast<Native>(&AWarCheckpointManager::execGenerateCheckpointData) },
    { "intAWarDestructibleObjectexecDamageSubObject", -1, static_cast<Native>(&AWarDestructibleObject::execDamageSubObject) },
    { "intAWarDestructibleObjectexecOneTimeInit", -1, static_cast<Native>(&AWarDestructibleObject::execOneTimeInit) },
    { "intAWarDestructibleObjectexecApplyDamageMod", -1, static_cast<Native>(&AWarDestructibleObject::execApplyDamageMod) },
    { "intAWarDestructibleObjectexecSetSubObjectStaticMesh", -1, static_cast<Native>(&AWarDestructibleObject::execSetSubObjectStaticMesh) },
    { "intAWarDestructibleObjectexecSetupComponents", -1, static_cast<Native>(&AWarDestructibleObject::execSetupComponents) },
    { "intAWarDestructibleObjectexecUnDestroy", -1, static_cast<Native>(&AWarDestructibleObject::execUnDestroy) },
    { "intAWarGameexecProtectedByRepulsor", -1, static_cast<Native>(&AWarGame::execProtectedByRepulsor) },
    { "intAWarGameexecLoadMultiPlayerSettings", -1, static_cast<Native>(&AWarGame::execLoadMultiPlayerSettings) },
    { "intAWarGameexecRegisterGameWithLive", -1, static_cast<Native>(&AWarGame::execRegisterGameWithLive) },
    { "intUWarGameSettingsexecSaveInvertLook", -1, static_cast<Native>(&UWarGameSettings::execSaveInvertLook) },
    { "intAWarGameSPexecResetActorChannel", -1, static_cast<Native>(&AWarGameSP::execResetActorChannel) },
    { "intAWarHUDexecRetrieveObjectiveString", -1, static_cast<Native>(&AWarHUD::execRetrieveObjectiveString) },
    { "intUWarLeaderboardWriteBaseexecUpdateFromPRI", -1, static_cast<Native>(&UWarLeaderboardWriteBase::execUpdateFromPRI) },
    { "intAWarPawnexecGetCameraNoRenderCylinder", -1, static_cast<Native>(&AWarPawn::execGetCameraNoRenderCylinder) },
    { "intAWarPawnexecMAT_FinishAnimControl", -1, static_cast<Native>(&AWarPawn::execMAT_FinishAnimControl) },
    { "intAWarPawnexecMAT_SetAnimWeights", -1, static_cast<Native>(&AWarPawn::execMAT_SetAnimWeights) },
    { "intAWarPawnexecMAT_SetAnimPosition", -1, static_cast<Native>(&AWarPawn::execMAT_SetAnimPosition) },
    { "intAWarPawnexecMAT_BeginAnimControl", -1, static_cast<Native>(&AWarPawn::execMAT_BeginAnimControl) },
    { "intAWarPawnexecIsReloadingWeapon", -1, static_cast<Native>(&AWarPawn::execIsReloadingWeapon) },
    { "intAWarPawnexecSetCoverInfoFromSlotInfo", -1, static_cast<Native>(&AWarPawn::execSetCoverInfoFromSlotInfo) },
    { "intAWarPawnexecIsDoingMove2IdleTransition", -1, static_cast<Native>(&AWarPawn::execIsDoingMove2IdleTransition) },
    { "intAWarPawnexecIsEvading", -1, static_cast<Native>(&AWarPawn::execIsEvading) },
    { "intAWarPawnexecCanPerformMantleDown", -1, static_cast<Native>(&AWarPawn::execCanPerformMantleDown) },
    { "intAWarPawnexecFitCollision", -1, static_cast<Native>(&AWarPawn::execFitCollision) },
    { "intAWarPawnexecIsPoppingUp", -1, static_cast<Native>(&AWarPawn::execIsPoppingUp) },
    { "intAWarPawnexecIsLeaning", -1, static_cast<Native>(&AWarPawn::execIsLeaning) },
    { "intAWarPawnexecReduceConstraintLimits", -1, static_cast<Native>(&AWarPawn::execReduceConstraintLimits) },
    { "intAWarPawnexecSimulate360Aiming", -1, static_cast<Native>(&AWarPawn::execSimulate360Aiming) },
    { "intAWarPawnexecUpdateAimOffset", -1, static_cast<Native>(&AWarPawn::execUpdateAimOffset) },
    { "intAWarPawnexecGetStreamingInfo", -1, static_cast<Native>(&AWarPawn::execGetStreamingInfo) },
    { "intAWarPawnexecGetCoverInfo", -1, static_cast<Native>(&AWarPawn::execGetCoverInfo) },
    { "intAWarPawnexecFillCoverPosInfo", -1, static_cast<Native>(&AWarPawn::execFillCoverPosInfo) },
    { "intAWarPawnexecValidatePotentialCover", -1, static_cast<Native>(&AWarPawn::execValidatePotentialCover) },
    { "intAWarPawnexecFindCoverFromLocAndDir", -1, static_cast<Native>(&AWarPawn::execFindCoverFromLocAndDir) },
    { "intAWarPawnexecGuessAtCover", -1, static_cast<Native>(&AWarPawn::execGuessAtCover) },
    { "intAWarPawnexecIsInCover", -1, static_cast<Native>(&AWarPawn::execIsInCover) },
    { "intAWarPawnexecGetCurrentSlotPct", -1, static_cast<Native>(&AWarPawn::execGetCurrentSlotPct) },
    { "intAWarPCexecSetShowCreditsOnWarstartOpen", -1, static_cast<Native>(&AWarPC::execSetShowCreditsOnWarstartOpen) },
    { "intAWarPCexecClientProcessCheckpointLevels", -1, static_cast<Native>(&AWarPC::execClientProcessCheckpointLevels) },
    { "intAWarPCexecShowLoadingMovie", -1, static_cast<Native>(&AWarPC::execShowLoadingMovie) },
    { "intAWarPCexecGetChapterStrings", -1, static_cast<Native>(&AWarPC::execGetChapterStrings) },
    { "intAWarPCexecConeHurt", -1, static_cast<Native>(&AWarPC::execConeHurt) },
    { "intAWarPCexecChooseCameraAnim", -1, static_cast<Native>(&AWarPC::execChooseCameraAnim) },
    { "intAWarPCexecOnMenuLinkStatusChanged", -1, static_cast<Native>(&AWarPC::execOnMenuLinkStatusChanged) },
    { "intAWarPCexecOnMenuConnectionStatusChanged", -1, static_cast<Native>(&AWarPC::execOnMenuConnectionStatusChanged) },
    { "intAWarPCexecOnLoginChanged", -1, static_cast<Native>(&AWarPC::execOnLoginChanged) },
    { "intAWarPCexecGetUIPlayerIndex", -1, static_cast<Native>(&AWarPC::execGetUIPlayerIndex) },
    { "intAWarPCexecSetPostProcessValues", -1, static_cast<Native>(&AWarPC::execSetPostProcessValues) },
    { "intAWarPCexecSetGamma", -1, static_cast<Native>(&AWarPC::execSetGamma) },
    { "intAWarPCexecGetCurrentMovie", -1, static_cast<Native>(&AWarPC::execGetCurrentMovie) },
    { "intAWarPCexecClientStopMovie", -1, static_cast<Native>(&AWarPC::execClientStopMovie) },
    { "intAWarPCexecClientPlayMovie", -1, static_cast<Native>(&AWarPC::execClientPlayMovie) },
    { "intAWarPCexecShot_360", -1, static_cast<Native>(&AWarPC::execShot_360) },
    { "intAWarPCexecSetDifficultyLevelInsane_Worker", -1, static_cast<Native>(&AWarPC::execSetDifficultyLevelInsane_Worker) },
    { "intAWarPCexecSetDifficultyLevelHardcore_Worker", -1, static_cast<Native>(&AWarPC::execSetDifficultyLevelHardcore_Worker) },
    { "intAWarPCexecSetDifficultyLevelCasual_Worker", -1, static_cast<Native>(&AWarPC::execSetDifficultyLevelCasual_Worker) },
    { "intAWarPCexecTestIniReload", -1, static_cast<Native>(&AWarPC::execTestIniReload) },
    { "intAWarPCexecGetMaskedMacAddress", -1, static_cast<Native>(&AWarPC::execGetMaskedMacAddress) },
    { "intAWarPCexecMaskMacAddress", -1, static_cast<Native>(&AWarPC::execMaskMacAddress) },
    { "intAWarPCexecGetMacAddress", -1, static_cast<Native>(&AWarPC::execGetMacAddress) },
    { "intAWarPCexecInitWaterMark", -1, static_cast<Native>(&AWarPC::execInitWaterMark) },
    { "intAWarPCexecGetFPS", -1, static_cast<Native>(&AWarPC::execGetFPS) },
    { "intAWarPCexecGetPlayerLoc", -1, static_cast<Native>(&AWarPC::execGetPlayerLoc) },
    { "intAWarPCexecAutomatedTesting_TouchActor", -1, static_cast<Native>(&AWarPC::execAutomatedTesting_TouchActor) },
    { "intAWarPCexecDumpChapterpoint", -1, static_cast<Native>(&AWarPC::execDumpChapterpoint) },
    { "intAWarPCexecCleanupBeforeCheckpointOrTransitionNative", -1, static_cast<Native>(&AWarPC::execCleanupBeforeCheckpointOrTransitionNative) },
    { "intAWarPCexecGetCurrMapName", -1, static_cast<Native>(&AWarPC::execGetCurrMapName) },
    { "intAWarPCexecZoomToMap", -1, static_cast<Native>(&AWarPC::execZoomToMap) },
    { "intAWarPCexecGetFrictionTarget", -1, static_cast<Native>(&AWarPC::execGetFrictionTarget) },
    { "intAWarPCexecMaintainEnemyList", -1, static_cast<Native>(&AWarPC::execMaintainEnemyList) },
    { "intAWarPCexecPickBestTargetByDot", -1, static_cast<Native>(&AWarPC::execPickBestTargetByDot) },
    { "intAWarPCexecInitializeSplitscreen", -1, static_cast<Native>(&AWarPC::execInitializeSplitscreen) },
    { "intAWarPCexecPreCacheAnimations", -1, static_cast<Native>(&AWarPC::execPreCacheAnimations) },
    { "intAWarPointOfInterestexecRetrievePOIString", -1, static_cast<Native>(&AWarPointOfInterest::execRetrievePOIString) },
    { "intUWarProfileSettingsexecSetToDefaults", -1, static_cast<Native>(&UWarProfileSettings::execSetToDefaults) },
    { "intUWarProfileSettingsexecDumpAchievementProgress", -1, static_cast<Native>(&UWarProfileSettings::execDumpAchievementProgress) },
    { "intUWarProfileSettingsexecUpdateCoopChapter", -1, static_cast<Native>(&UWarProfileSettings::execUpdateCoopChapter) },
    { "intUWarProfileSettingsexecResetActiveReloadInARowCount", -1, static_cast<Native>(&UWarProfileSettings::execResetActiveReloadInARowCount) },
    { "intUWarProfileSettingsexecIncrementActiveReloadInARowCount", -1, static_cast<Native>(&UWarProfileSettings::execIncrementActiveReloadInARowCount) },
    { "intUWarProfileSettingsexecIncrementActiveReloadCount", -1, static_cast<Native>(&UWarProfileSettings::execIncrementActiveReloadCount) },
    { "intUWarProfileSettingsexecUpdateAroundTheWorld", -1, static_cast<Native>(&UWarProfileSettings::execUpdateAroundTheWorld) },
    { "intUWarProfileSettingsexecIncrementMixItUp", -1, static_cast<Native>(&UWarProfileSettings::execIncrementMixItUp) },
    { "intUWarProfileSettingsexecResetCantTouchUs", -1, static_cast<Native>(&UWarProfileSettings::execResetCantTouchUs) },
    { "intUWarProfileSettingsexecIncrementCantTouchUs", -1, static_cast<Native>(&UWarProfileSettings::execIncrementCantTouchUs) },
    { "intUWarProfileSettingsexecUpdateSeriously", -1, static_cast<Native>(&UWarProfileSettings::execUpdateSeriously) },
    { "intUWarProfileSettingsexecUpdateRankedStat100", -1, static_cast<Native>(&UWarProfileSettings::execUpdateRankedStat100) },
    { "intUWarProfileSettingsexecHasCompletedGame", -1, static_cast<Native>(&UWarProfileSettings::execHasCompletedGame) },
    { "intUWarProfileSettingsexecHasCompletedAct", -1, static_cast<Native>(&UWarProfileSettings::execHasCompletedAct) },
    { "intUWarProfileSettingsexecUnlockChapterByDifficulty", -1, static_cast<Native>(&UWarProfileSettings::execUnlockChapterByDifficulty) },
    { "intUWarProfileSettingsexecGetNumCycleMaps", -1, static_cast<Native>(&UWarProfileSettings::execGetNumCycleMaps) },
    { "intUWarProfileSettingsexecGetCycleMapIndex", -1, static_cast<Native>(&UWarProfileSettings::execGetCycleMapIndex) },
    { "intUWarProfileSettingsexecGetCycleMap", -1, static_cast<Native>(&UWarProfileSettings::execGetCycleMap) },
    { "intUWarProfileSettingsexecGetNumCogTagsCollected", -1, static_cast<Native>(&UWarProfileSettings::execGetNumCogTagsCollected) },
    { "intUWarProfileSettingsexecGiveCogTag", -1, static_cast<Native>(&UWarProfileSettings::execGiveCogTag) },
    { "intUWarProfileSettingsexecHasAllCogTagsInGroup", -1, static_cast<Native>(&UWarProfileSettings::execHasAllCogTagsInGroup) },
    { "intUWarProfileSettingsexecHasCogTag", -1, static_cast<Native>(&UWarProfileSettings::execHasCogTag) },
    { "intUWarProfileSettingsexecIsChapterUnlocked", -1, static_cast<Native>(&UWarProfileSettings::execIsChapterUnlocked) },
    { "intUWarProfileSettingsexecReallyUnlockChapter", -1, static_cast<Native>(&UWarProfileSettings::execReallyUnlockChapter) },
    { "intUWarProfileSettingsexecGetProfileSettingValueMappingIndex", -1, static_cast<Native>(&UWarProfileSettings::execGetProfileSettingValueMappingIndex) },
    { "intUWarProfileSettingsexecGetProfileSettingMappings", -1, static_cast<Native>(&UWarProfileSettings::execGetProfileSettingMappings) },
    { "intAWarSpawner_EmergenceHoleexecApplySourceMaterial", -1, static_cast<Native>(&AWarSpawner_EmergenceHole::execApplySourceMaterial) },
    { "intAWarSpectatorPointexecRetrieveDisplayString", -1, static_cast<Native>(&AWarSpectatorPoint::execRetrieveDisplayString) },
    { "intAWarWeaponexecGetActiveReloadValues", -1, static_cast<Native>(&AWarWeapon::execGetActiveReloadValues) },
    { "intAWarWeaponexecDetermineActiveReloadSuccessOrFailure", -1, static_cast<Native>(&AWarWeapon::execDetermineActiveReloadSuccessOrFailure) },
    { "intUWarCam_CoverTargetingexecGetCameraOriginOffset", -1, static_cast<Native>(&UWarCam_CoverTargeting::execGetCameraOriginOffset) },
    { "intUWarCam_TurretexecGetBaseViewOffsets", -1, static_cast<Native>(&UWarCam_Turret::execGetBaseViewOffsets) },
    { "intUWarCam_TurretTargetingexecGetBaseViewOffsets", -1, static_cast<Native>(&UWarCam_TurretTargeting::execGetBaseViewOffsets) },
    { "intUWarCam_VehicleexecShouldFollowTarget", -1, static_cast<Native>(&UWarCam_Vehicle::execShouldFollowTarget) },
    { "intUWarCam_VehicleexecLockedToViewTarget", -1, static_cast<Native>(&UWarCam_Vehicle::execLockedToViewTarget) },
    { "intUWarCam_VehicleexecUseDirectLookMode", -1, static_cast<Native>(&UWarCam_Vehicle::execUseDirectLookMode) },
    { "intUWarCam_VehicleexecGetBaseViewOffsets", -1, static_cast<Native>(&UWarCam_Vehicle::execGetBaseViewOffsets) },
    { "intUWarCam_VehicleTurretexecGetBaseViewOffsets", -1, static_cast<Native>(&UWarCam_VehicleTurret::execGetBaseViewOffsets) },
    { "intUWarCam_VehicleTurretTargetingexecGetBaseViewOffsets", -1, static_cast<Native>(&UWarCam_VehicleTurretTargeting::execGetBaseViewOffsets) },
    { "intUWarCameraModeexecGetCameraOriginOffset", -1, static_cast<Native>(&UWarCameraMode::execGetCameraOriginOffset) },
    { "intUWarCameraModeexecShouldFollowTarget", -1, static_cast<Native>(&UWarCameraMode::execShouldFollowTarget) },
    { "intUWarCameraModeexecLockedToViewTarget", -1, static_cast<Native>(&UWarCameraMode::execLockedToViewTarget) },
    { "intUWarCameraModeexecUseDirectLookMode", -1, static_cast<Native>(&UWarCameraMode::execUseDirectLookMode) },
    { "intUWarCameraModeexecGetBaseViewOffsets", -1, static_cast<Native>(&UWarCameraMode::execGetBaseViewOffsets) },
    { "intUWarCameraModeexecGetViewOffset", -1, static_cast<Native>(&UWarCameraMode::execGetViewOffset) },
    { "intUWarCamMod_CameraBoneexecCalcDeltaRot", -1, static_cast<Native>(&UWarCamMod_CameraBone::execCalcDeltaRot) },
    { "intAWarPlayerCameraexecPreventCameraPenetration", -1, static_cast<Native>(&AWarPlayerCamera::execPreventCameraPenetration) },
    { "intAWarPlayerCameraexecAdjustFOVForViewport", -1, static_cast<Native>(&AWarPlayerCamera::execAdjustFOVForViewport) },
    { "intAWarPlayerCameraexecGetWarCamFOV", -1, static_cast<Native>(&AWarPlayerCamera::execGetWarCamFOV) },
    { "intAWarPlayerCameraexecAdjustToFocusPoint", -1, static_cast<Native>(&AWarPlayerCamera::execAdjustToFocusPoint) },
    { "intAWarPlayerCameraexecAdjustToFocusPointKeepingTargetInView", -1, static_cast<Native>(&AWarPlayerCamera::execAdjustToFocusPointKeepingTargetInView) },
    { "intAWarPlayerCameraexecGetEffectiveFocusLoc", -1, static_cast<Native>(&AWarPlayerCamera::execGetEffectiveFocusLoc) },
    { "intAWarPlayerCameraexecEndTurn", -1, static_cast<Native>(&AWarPlayerCamera::execEndTurn) },
    { "intAWarPlayerCameraexecPlayerUpdateCameraNative", -1, static_cast<Native>(&AWarPlayerCamera::execPlayerUpdateCameraNative) },
    { "intUSeqAct_AIFactoryexecCanSpawnAtLocation", -1, static_cast<Native>(&USeqAct_AIFactory::execCanSpawnAtLocation) },
    { "intUSeqAct_AIFactoryexecNotifySpawnerDisabled", -1, static_cast<Native>(&USeqAct_AIFactory::execNotifySpawnerDisabled) },
    { "intUSeqAct_AIMoveexecReachedGoal", -1, static_cast<Native>(&USeqAct_AIMove::execReachedGoal) },
    { "intUSeqAct_ChapterCompleteexecCanFire", -1, static_cast<Native>(&USeqAct_ChapterComplete::execCanFire) },
    { "intUSeqAct_DummyWeaponFireexecAlignWeaponMuzzleToActor", -1, static_cast<Native>(&USeqAct_DummyWeaponFire::execAlignWeaponMuzzleToActor) },
    { "intUSeqAct_DummyWeaponFireexecSpawnDummyWeapon", -1, static_cast<Native>(&USeqAct_DummyWeaponFire::execSpawnDummyWeapon) },
    { "intUSeqEvt_InputexecCheckInputActivate", -1, static_cast<Native>(&USeqEvt_Input::execCheckInputActivate) },
    { "intUWarSpecialMoveexecSetFacePreciseRotation", -1, static_cast<Native>(&UWarSpecialMove::execSetFacePreciseRotation) },
    { "intUWarSpecialMoveexecSetReachPreciseDestination", -1, static_cast<Native>(&UWarSpecialMove::execSetReachPreciseDestination) },
    { "intUWarSpecialMove_MantleOverGearsexecGetIdealCameraOrigin", -1, static_cast<Native>(&UWarSpecialMove_MantleOverGears::execGetIdealCameraOrigin) },
    { "intUWarSpecialMove_MantleOverLocustexecGetIdealCameraOrigin", -1, static_cast<Native>(&UWarSpecialMove_MantleOverLocust::execGetIdealCameraOrigin) },
    { "intUWarSpecialMove_MidLvlJumpOverexecGetIdealCameraOrigin", -1, static_cast<Native>(&UWarSpecialMove_MidLvlJumpOver::execGetIdealCameraOrigin) },
    { "intAWarVehicleexecApplyMorphDamage", -1, static_cast<Native>(&AWarVehicle::execApplyMorphDamage) },
    { "intAWarVehicleexecUpdateDamageMaterial", -1, static_cast<Native>(&AWarVehicle::execUpdateDamageMaterial) },
    { "intAWarVehicleexecGetBarrelIndex", -1, static_cast<Native>(&AWarVehicle::execGetBarrelIndex) },
    { "intAWarVehicleexecGetSeatPivotPoint", -1, static_cast<Native>(&AWarVehicle::execGetSeatPivotPoint) },
    { "intAWarVehicleexecForceWeaponRotation", -1, static_cast<Native>(&AWarVehicle::execForceWeaponRotation) },
    { "intAWarVehicleexecSeatFiringMode", -1, static_cast<Native>(&AWarVehicle::execSeatFiringMode) },
    { "intAWarVehicleexecSeatFlashCount", -1, static_cast<Native>(&AWarVehicle::execSeatFlashCount) },
    { "intAWarVehicleexecSeatFlashLocation", -1, static_cast<Native>(&AWarVehicle::execSeatFlashLocation) },
    { "intAWarVehicleexecSeatWeaponRotation", -1, static_cast<Native>(&AWarVehicle::execSeatWeaponRotation) },
    { "intAGUDManagerexecChooseLineToPlay", -1, static_cast<Native>(&AGUDManager::execChooseLineToPlay) },
    { "intAWarAI_DroneexecIsWithinTether", -1, static_cast<Native>(&AWarAI_Drone::execIsWithinTether) },
    { "intAWarAI_DroneexecAdjustToSlot", -1, static_cast<Native>(&AWarAI_Drone::execAdjustToSlot) },
    { "intAWarAI_DroneexecGetPlayerCover", -1, static_cast<Native>(&AWarAI_Drone::execGetPlayerCover) },
    { "intAWarAI_DroneexecReduceCoverRating", -1, static_cast<Native>(&AWarAI_Drone::execReduceCoverRating) },
    { "intAWarAI_DroneexecIsCoverExposedToAnEnemy", -1, static_cast<Native>(&AWarAI_Drone::execIsCoverExposedToAnEnemy) },
    { "intAWarAI_DroneexecAdjustMarkerRating", -1, static_cast<Native>(&AWarAI_Drone::execAdjustMarkerRating) },
    { "intAWarAI_DroneexecFindSquadPosition", -1, static_cast<Native>(&AWarAI_Drone::execFindSquadPosition) },
    { "intAWarAI_DroneexecFindCover", -1, static_cast<Native>(&AWarAI_Drone::execFindCover) },
    { "intAWarAI_DroneexecIsWithinCoverGroup", -1, static_cast<Native>(&AWarAI_Drone::execIsWithinCoverGroup) },
    { "intAWarAI_DroneexecHasValidCover", -1, static_cast<Native>(&AWarAI_Drone::execHasValidCover) },
    { "intAWarAI_DroneexecIsValidCover", -1, static_cast<Native>(&AWarAI_Drone::execIsValidCover) },
    { "intAWarAI_DroneexecIsMeleeRange", -1, static_cast<Native>(&AWarAI_Drone::execIsMeleeRange) },
    { "intAWarAI_DroneexecGetEnemyLocationByIndex", -1, static_cast<Native>(&AWarAI_Drone::execGetEnemyLocationByIndex) },
    { "intAWarAI_DroneexecGetEnemyLocation", -1, static_cast<Native>(&AWarAI_Drone::execGetEnemyLocation) },
    { "intAWarAI_DroneexecGetFireTargetLocation", -1, static_cast<Native>(&AWarAI_Drone::execGetFireTargetLocation) },
    { "intAWarAI_DroneexecSetKnownEnemyInfo", -1, static_cast<Native>(&AWarAI_Drone::execSetKnownEnemyInfo) },
    { "intAWarAI_DroneexecUpdateEnemyInfo", -1, static_cast<Native>(&AWarAI_Drone::execUpdateEnemyInfo) },
    { "intAWarAI_DroneexecInterpEnemyLocation", -1, static_cast<Native>(&AWarAI_Drone::execInterpEnemyLocation) },
    { "intAWarAI_DroneexecCheckToSeeEnemy", -1, static_cast<Native>(&AWarAI_Drone::execCheckToSeeEnemy) },
    { "intAWarAI_DroneexecHasEnemyWithinDistance", -1, static_cast<Native>(&AWarAI_Drone::execHasEnemyWithinDistance) },
    { "intAWarAI_DroneexecIsEnemyVisibleByIndex", -1, static_cast<Native>(&AWarAI_Drone::execIsEnemyVisibleByIndex) },
    { "intAWarAI_DroneexecGetNavigationPointsNear", -1, static_cast<Native>(&AWarAI_Drone::execGetNavigationPointsNear) },
    { "intAWarSquadFormationexecGetSquadLeaderPosition", -1, static_cast<Native>(&AWarSquadFormation::execGetSquadLeaderPosition) },
    { "intUUIScene_CreditsexecFinishScene", -1, static_cast<Native>(&UUIScene_Credits::execFinishScene) },
    { "intUUIScene_CreditsexecSetupScene", -1, static_cast<Native>(&UUIScene_Credits::execSetupScene) },
    { "intUUIFadeImageexecRefreshSubscriberValue", -1, static_cast<Native>(&UUIFadeImage::execRefreshSubscriberValue) },
    { "intUUIFadeImageexecSetDataStoreBinding", -1, static_cast<Native>(&UUIFadeImage::execSetDataStoreBinding) },
    { "intUUIOptionButtonexecSaveSubscriberValue", -1, static_cast<Native>(&UUIOptionButton::execSaveSubscriberValue) },
    { "intUUIOptionButtonexecGetBoundDataStores", -1, static_cast<Native>(&UUIOptionButton::execGetBoundDataStores) },
    { "intUUIOptionButtonexecRefreshSubscriberValue", -1, static_cast<Native>(&UUIOptionButton::execRefreshSubscriberValue) },
    { "intUUIDataStore_WarfareGameResourceexecTriggerLoginChangedEvent", -1, static_cast<Native>(&UUIDataStore_WarfareGameResource::execTriggerLoginChangedEvent) },
    { "intUUIDataStore_WarfareGameResourceexecTriggerSearchCompleteEvent", -1, static_cast<Native>(&UUIDataStore_WarfareGameResource::execTriggerSearchCompleteEvent) },
    { "intUUIDataProvider_WarGameSavesexecGetCurrentDeviceID", -1, static_cast<Native>(&UUIDataProvider_WarGameSaves::execGetCurrentDeviceID) },
    { "intUUIDataProvider_WarGameSavesexecGetSaveGames", -1, static_cast<Native>(&UUIDataProvider_WarGameSaves::execGetSaveGames) },
    { "intUUITextSliderexecRefreshSubscriberValue", -1, static_cast<Native>(&UUITextSlider::execRefreshSubscriberValue) },
    { "intUUIScene_AttractLauncherexecUpdateMovieStatus", -1, static_cast<Native>(&UUIScene_AttractLauncher::execUpdateMovieStatus) },
    { "intUUIScene_AttractLauncherexecStopMovie", -1, static_cast<Native>(&UUIScene_AttractLauncher::execStopMovie) },
    { "intUUIScene_AttractLauncherexecStartMovie", -1, static_cast<Native>(&UUIScene_AttractLauncher::execStartMovie) },
    { "", 701, static_cast<Native>(&AWarAI_Drone::execPollAdjustToSlot) },
    {}, // the end
};

static const void* FindWarfareGameNative(const char* name) { return FindNative(WarfareGameNatives, name); }

void AutoInitializeRegistrantsWarfareGame(INT& lookup)
{
    RegisterNatives(WarfareGameNatives);
    GNativeLookups[lookup++] = FindWarfareGameNative;
    UActorFactoryPushable::StaticClass();
    UCheckpointEditCommandlet::StaticClass();
    ACoverLink_Dynamic::StaticClass();
    ACoverLink_Stationary::StaticClass();
    ACoverSlotMarker_Dynamic::StaticClass();
    ADummyWeaponFireActor::StaticClass();
    UEmergenceHoleRenderingComponent::StaticClass();
    AEmit_CameraBlood::StaticClass();
    AHammerOfDawnBeamManagerBase::StaticClass();
    AHeadTrackTarget::StaticClass();
    AInterpActor_Pushable::StaticClass();
    AJumpPoint::StaticClass();
    AKryllFlockBase::StaticClass();
    AKryllRepulsor::StaticClass();
    AKryllRepulsorCone::StaticClass();
    APawn_COGDom::StaticClass();
    APawn_COGGear::StaticClass();
    APawn_COGMarcus::StaticClass();
    APawn_GeistCorpser::StaticClass();
    APawn_GeistReaver::StaticClass();
    APawn_GeistWretch::StaticClass();
    APawn_Infantry::StaticClass();
    AProj_Grenade::StaticClass();
    USeqAct_ModifyDifficulty::StaticClass();
    USeqAct_WarCheckPoint::StaticClass();
    USeqEvt_CheckpointActivated::StaticClass();
    USeqVar_WarCheckpoint::StaticClass();
    ASpawnedWarEmitter::StaticClass();
    ATrigger_LadderInteraction::StaticClass();
    ATrigger_WheelInteraction::StaticClass();
    ATurret::StaticClass();
    UUIAction_CheckDeviceSpace::StaticClass();
    UUIAction_CheckPermission::StaticClass();
    UUIAction_CheckStorageDevice::StaticClass();
    UUIAction_CycleLeaderboardType::StaticClass();
    UUIAction_PlayTestSound::StaticClass();
    UUIAction_SelectLeaderboardItem::StaticClass();
    UUIAction_SelectNextMatchResult::StaticClass();
    UUIAction_SetWarPCControllerId::StaticClass();
    UUIAction_ShowCoopGamerCard::StaticClass();
    UUIAction_ShowLeaderboardGamerCard::StaticClass();
    UUIDataProvider_VersusCharacters::StaticClass();
    UUIDataProvider_WarCoopSearchResult::StaticClass();
    UUIDataProvider_WarfareMaps::StaticClass();
    UUIDataProvider_WarfareResource::StaticClass();
    UUIDataProvider_WarfareSearchResult::StaticClass();
    UUIDataProvider_WarfareVersusMaps::StaticClass();
    UUIDataProvider_WarGameSaves::StaticClass();
    UUIDataProvider_WarTDMSearchResult::StaticClass();
    UUIDataStore_Warfare::StaticClass();
    UUIDataStore_WarfareGameResource::StaticClass();
    UUIEvent_LoginChanged::StaticClass();
    UUIEvent_MatchSearchComplete::StaticClass();
    UUIEvent_OptionChanged::StaticClass();
    UUIFadeImage::StaticClass();
    UUIHackyAutosizeContainer::StaticClass();
    UUIOptionButton::StaticClass();
    UUIPlayerObjectives::StaticClass();
    UUIPulseLabel::StaticClass();
    UUIScene_AttractLauncher::StaticClass();
    UUIScene_BaseHudScene::StaticClass();
    UUIScene_CheckDevice::StaticClass();
    UUIScene_Confirmation::StaticClass();
    UUIScene_CoopLobby::StaticClass();
    UUIScene_Credits::StaticClass();
    UUIScene_MPRoot::StaticClass();
    UUIScene_PathChoice::StaticClass();
    UUITextSlider::StaticClass();
    UUIWarfareBorder::StaticClass();
    UUIWarLabelButton::StaticClass();
    UUIWarSafeRegionPanel::StaticClass();
    UVince::StaticClass();
    UVinceEvents::StaticClass();
    AWalkVolume::StaticClass();
    AWarAI_Corpser_Encroacher::StaticClass();
    AWarAirPathNode::StaticClass();
    UWarAnim_AimOffset::StaticClass();
    UWarAnim_BaseBlendNode::StaticClass();
    UWarAnim_BlendAnimsByAim::StaticClass();
    UWarAnim_BlendAnimsByDirection::StaticClass();
    UWarAnim_BlendByBlindUpStance::StaticClass();
    UWarAnim_BlendByCoverDirection::StaticClass();
    UWarAnim_BlendByCoverType::StaticClass();
    UWarAnim_BlendBySpeed::StaticClass();
    UWarAnim_BlendBySpeedDirection::StaticClass();
    UWarAnim_BlendByTargetingMode::StaticClass();
    UWarAnim_BlendByTransition::StaticClass();
    UWarAnim_BlendByWeaponFire::StaticClass();
    UWarAnim_BlendByWeaponType::StaticClass();
    UWarAnim_BlendList::StaticClass();
    UWarAnim_BlendPerBone::StaticClass();
    UWarAnim_Corpser_BlendClaw::StaticClass();
    UWarAnim_CoverBlend::StaticClass();
    UWarAnim_DirectionalMove2Idle::StaticClass();
    UWarAnim_Mirror_Master::StaticClass();
    UWarAnim_Mirror_TransitionBlend::StaticClass();
    UWarAnim_MovementNode::StaticClass();
    UWarAnim_ReverseByDirection::StaticClass();
    UWarAnim_Slot::StaticClass();
    UWarAnim_TurnInPlace::StaticClass();
    UWarAnim_TurnInPlace_Player::StaticClass();
    UWarAnim_TurnInPlace_Rotator::StaticClass();
    UWarAnim_UpperBodyIKHack::StaticClass();
    UWarAnim_Wretch_BaseBlendNode::StaticClass();
    UWarAnim_Wretch_JumpAttack::StaticClass();
    UWarAnimNotify_ToggleSkelControl::StaticClass();
    UWarCameraModifier::StaticClass();
    UWarCamMod_ScreenShake::StaticClass();
    UWarCheatManager::StaticClass();
    AWarCheckpoint::StaticClass();
    AWarCheckpointManager::StaticClass();
    UWarCoopGameSearch_DataStore::StaticClass();
    UWarCoopGameSettings::StaticClass();
    AWarCountdownObj::StaticClass();
    AWarCrimsonOmenPickupFactory::StaticClass();
    UWarDamageType::StaticClass();
    AWarDestructibleObject::StaticClass();
    AWarDroppedPickup::StaticClass();
    AWarEmitter::StaticClass();
    AWarGame::StaticClass();
    UWarGameSettings::StaticClass();
    AWarGameSP::StaticClass();
    AWarGRI::StaticClass();
    AWarHUD::StaticClass();
    UWarLeaderboard_Settings::StaticClass();
    UWarLeaderboards_DataStore::StaticClass();
    UWarLeaderboardWriteBase::StaticClass();
    AWarPawn::StaticClass();
    AWarPC::StaticClass();
    AWarPickupFactory::StaticClass();
    AWarPointOfInterest::StaticClass();
    AWarPRI::StaticClass();
    UWarProfileSettings::StaticClass();
    AWarProjectile::StaticClass();
    AWarScout::StaticClass();
    UWarSkelCtrl_CorpserIK::StaticClass();
    UWarSkelCtrl_Recoil::StaticClass();
    UWarSkelCtrl_Trail::StaticClass();
    UWarSkelCtrl_TurretConstrained::StaticClass();
    AWarSpawner::StaticClass();
    AWarSpawner_EmergenceHole::StaticClass();
    AWarSpectatorPoint::StaticClass();
    UWarTDMGameSearch::StaticClass();
    UWarTDMSearch_DataStore::StaticClass();
    UWarTDMSettings::StaticClass();
    AWarTeamInfo::StaticClass();
    AWarTurret::StaticClass();
    UWarTypes::StaticClass();
    UWarUIInteraction::StaticClass();
    UWarVehicleSimCar::StaticClass();
    AWarVehicleWeapon::StaticClass();
    AWarWallPathNode::StaticClass();
    AWarWeapon::StaticClass();
    AWarWeaponPickupFactory::StaticClass();
    UWarCam_Cover::StaticClass();
    UWarCam_CoverTargeting::StaticClass();
    UWarCam_Turret::StaticClass();
    UWarCam_TurretTargeting::StaticClass();
    UWarCam_Vehicle::StaticClass();
    UWarCam_VehicleTurret::StaticClass();
    UWarCam_VehicleTurretTargeting::StaticClass();
    UWarCameraMode::StaticClass();
    UWarCamMod_CameraBone::StaticClass();
    AWarPlayerCamera::StaticClass();
    USeqAct_AddObjective::StaticClass();
    USeqAct_AIAssignRoute::StaticClass();
    USeqAct_AIFactory::StaticClass();
    USeqAct_AIMove::StaticClass();
    USeqAct_AISetTetherDist::StaticClass();
    USeqAct_AIShootAtTarget::StaticClass();
    USeqAct_ChapterComplete::StaticClass();
    USeqAct_ClearObjectives::StaticClass();
    USeqAct_CompleteObjective::StaticClass();
    USeqAct_CompleteWave::StaticClass();
    USeqAct_ControlBackupLoadingMovie::StaticClass();
    USeqAct_ControlGearsMovie::StaticClass();
    USeqAct_DisplayPathChoice::StaticClass();
    USeqAct_DummyWeaponFire::StaticClass();
    USeqAct_FailObjective::StaticClass();
    USeqAct_GetPlayerTeam::StaticClass();
    USeqAct_GetTeammate::StaticClass();
    USeqAct_KillPlayers::StaticClass();
    USeqAct_NotifyCoopSplit::StaticClass();
    USeqAct_PlayCinematic::StaticClass();
    USeqAct_PrecacheResources::StaticClass();
    USeqAct_RainCloudTurnOnOff::StaticClass();
    USeqAct_RainDropsGroundTurnOnOff::StaticClass();
    USeqAct_RainDropsSelfTurnOnOff::StaticClass();
    USeqAct_SetGUDSFrequency::StaticClass();
    USeqAct_Speak::StaticClass();
    USeqAct_StreamByURL::StaticClass();
    USeqAct_ToggleCountdown::StaticClass();
    USeqAct_ToggleHammerOfDawn::StaticClass();
    USeqAct_TravelMap::StaticClass();
    USeqAct_TriggerGUDSEvent::StaticClass();
    USeqAct_Tutorial::StaticClass();
    USeqAct_TutorialManual::StaticClass();
    USeqAct_VinceTag::StaticClass();
    USeqAct_WaitForGearsMovieComplete::StaticClass();
    USeqAct_WarChoosePath::StaticClass();
    USeqAct_WarUseCommLink::StaticClass();
    USeqCond_GetDifficulty::StaticClass();
    USeqCond_HasCOGTag::StaticClass();
    USeqCond_HasInventory::StaticClass();
    USeqCond_IsCoop::StaticClass();
    USeqCond_IsInKryllFlock::StaticClass();
    USeqCond_IsStunned::StaticClass();
    USeqCond_PawnType::StaticClass();
    USeqEvent_ReaverGunnerDied::StaticClass();
    USeqEvt_CoopTouch::StaticClass();
    USeqEvt_EnteredRevivalState::StaticClass();
    USeqEvt_Input::StaticClass();
    USeqEvt_Interaction::StaticClass();
    USeqEvt_WDODamageModApplied::StaticClass();
    USeqVar_Anya::StaticClass();
    USeqVar_Dom::StaticClass();
    USeqVar_GenericRemoteSpeaker::StaticClass();
    USeqVar_Marcus::StaticClass();
    UUIAction_ActEnabled::StaticClass();
    UUIAction_AddMapToCycle::StaticClass();
    UUIAction_AllowedToCheckpoint::StaticClass();
    UUIAction_AreWeaponsSwapped::StaticClass();
    UUIAction_DisplayMessageBox::StaticClass();
    UUIAction_EnableOnFocus::StaticClass();
    UUIAction_FilterPlayerIndex::StaticClass();
    UUIAction_FlashButton::StaticClass();
    UUIAction_GetCharacterImage::StaticClass();
    UUIAction_GetFirstMap::StaticClass();
    UUIAction_GetLoginStatus::StaticClass();
    UUIAction_GetNextValue::StaticClass();
    UUIAction_GetOptionIndex::StaticClass();
    UUIAction_GoToHostMenu::StaticClass();
    UUIAction_IsActuallyCoop::StaticClass();
    UUIAction_IsInsaneUnlocked::StaticClass();
    UUIAction_LoadSaveGame::StaticClass();
    UUIAction_LoadSettings::StaticClass();
    UUIAction_MoveCycleMap::StaticClass();
    UUIAction_RefreshSaveGames::StaticClass();
    UUIAction_RemoveMapFromCycle::StaticClass();
    UUIAction_ResetToDefault::StaticClass();
    UUIAction_SaveCheckpoint::StaticClass();
    UUIAction_SaveGameExists::StaticClass();
    UUIAction_SaveSettings::StaticClass();
    UUIAction_ServerTravel::StaticClass();
    UUIAction_SetAct::StaticClass();
    UUIAction_SetButtonBar::StaticClass();
    UUIAction_SetConnectionTypes::StaticClass();
    UUIAction_SetCustomized::StaticClass();
    UUIAction_SetDescription::StaticClass();
    UUIAction_SetDifficultyProperty::StaticClass();
    UUIAction_SetFriendlyFire::StaticClass();
    UUIAction_SetPauseTitles::StaticClass();
    UUIAction_SetQuickmatchLabels::StaticClass();
    UUIAction_SetStatDetailLabels::StaticClass();
    UUIAction_StreamMap::StaticClass();
    UUIAction_ToggleAutoDedicated::StaticClass();
    UUIAction_ToggleVersusMapEnable::StaticClass();
    UUIAction_TransferMapCycle::StaticClass();
    UUIAction_TransferVersusMap::StaticClass();
    UUIAction_UpdateContentButton::StaticClass();
    UUIAction_UpdatePlayers::StaticClass();
    UUIAction_UpdateUnlockedChapters::StaticClass();
    UUIAction_VersusSettingsTransfer::StaticClass();
    UUIAction_WarfareCreateOnlineGame::StaticClass();
    UUIAction_WarJoinOnlineGame::StaticClass();
    UUICond_CompareInt::StaticClass();
    UWarSpecialMove::StaticClass();
    UWarSpecialMove_BaseVariableFall::StaticClass();
    UWarSpecialMove_Berzerker_Charge::StaticClass();
    UWarSpecialMove_Berzerker_Smash::StaticClass();
    UWarSpecialMove_ChainsawVictim::StaticClass();
    UWarSpecialMove_DeathAnim::StaticClass();
    UWarSpecialMove_MantleOverGears::StaticClass();
    UWarSpecialMove_MantleOverLocust::StaticClass();
    UWarSpecialMove_MidLvlJumpOver::StaticClass();
    UWarSpecialMove_PushButton::StaticClass();
    UWarSpecialMove_PushObject::StaticClass();
    UWarSpecialMove_RoadieRun::StaticClass();
    UWarSpecialMove_Run2Cover::StaticClass();
    UWarSpecialMove_SpecialMeleeAttack_Victim::StaticClass();
    UWarSpecialMove_StdLvlSwatTurn::StaticClass();
    UWarSpecialMove_Valve::StaticClass();
    UWarSpecialMove_ValveGrab::StaticClass();
    AWarVehicle::StaticClass();
    AWarVehicleBase::StaticClass();
    AWarWeaponPawn::StaticClass();
    ABattleStatusMonitor::StaticClass();
    UGUDData::StaticClass();
    AGUDManager::StaticClass();
    ARemoteSpeaker_COGAnya::StaticClass();
    ARemoteSpeaker_Generic::StaticClass();
    AWarRemoteSpeaker::StaticClass();
    UWarSoundGroup::StaticClass();
    AWarAI_Berzerker::StaticClass();
    AWarAI_Corpser::StaticClass();
    AWarAI_Drone::StaticClass();
    AWarAI_Wretch::StaticClass();
    AWarSquadFormation::StaticClass();
}
