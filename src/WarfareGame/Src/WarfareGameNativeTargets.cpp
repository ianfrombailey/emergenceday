// methods the script natives call that are not written yet.
#include "WarfareGameClasses.h"

FLOAT AWarPlayerCamera::AdjustFOVForViewport(FLOAT inHorizFOV, class APawn* cameraTargetPawn) { NOT_DECOMPILED(0x821af3a8); }
FLOAT AWarPlayerCamera::GetWarCamFOV(class APawn* cameraTargetPawn) { NOT_DECOMPILED(0x821b1568); }
FVector AWarPlayerCamera::GetEffectiveFocusLoc(FVector& camLoc, FVector& focusLoc, FVector& viewOffset) { NOT_DECOMPILED(0x821aecc0); }
FVector UWarCam_CoverTargeting::GetCameraOriginOffset(class APawn* targetPawn) { NOT_DECOMPILED(0x821b2058); }
FVector UWarSpecialMove_MantleOverGears::GetIdealCameraOrigin() { NOT_DECOMPILED(0x82208f50); }
FVector UWarSpecialMove_MantleOverLocust::GetIdealCameraOrigin() { NOT_DECOMPILED(0x82208fb8); }
FVector UWarSpecialMove_MidLvlJumpOver::GetIdealCameraOrigin() { NOT_DECOMPILED(0x82208f10); }
UBOOL AHammerOfDawnBeamManagerBase::IsAValidHODTarget(FVector& loc) { NOT_DECOMPILED(0x821fa400); }
UBOOL AKryllRepulsor::Encompasses(FVector testLoc) { NOT_DECOMPILED(0x821f9090); }
UBOOL AWarCheckpointManager::GenerateCheckpointData() { NOT_DECOMPILED(0x821b8a18); }
UBOOL AWarCheckpointManager::IsCheckpointInCurrentPMap() { NOT_DECOMPILED(0x821ba838); }
UBOOL AWarCheckpointManager::MEMDEBUG_StreamNextChapter() { NOT_DECOMPILED(0x821bab98); }
UBOOL AWarGame::ProtectedByRepulsor(FVector testLocation) { NOT_DECOMPILED(0x821ee0b0); }
UBOOL USeqAct_AIFactory::CanSpawnAtLocation(FVector& chkLocation, FVector chkExtent, class AActor* spawnPointActor) { NOT_DECOMPILED(0x82203188); }
UBOOL USeqAct_ChapterComplete::CanFire() { NOT_DECOMPILED(0x82208270); }
UBOOL USeqEvt_Input::CheckInputActivate(FName checkButtonName, BYTE checkButtonAction) { NOT_DECOMPILED(0x82200888); }
UBOOL UWarCam_Vehicle::LockedToViewTarget(class APawn* cameraTarget) { NOT_DECOMPILED(0x821b1618); }
UBOOL UWarCam_Vehicle::ShouldFollowTarget(class APawn* cameraTarget, FLOAT& pitchInterpSpeed, FLOAT& yawInterpSpeed, FLOAT& rollInterpSpeed) { NOT_DECOMPILED(0x821b1728); }
UBOOL UWarCam_Vehicle::UseDirectLookMode(class APawn* cameraTarget) { NOT_DECOMPILED(0x821b1698); }
UBOOL UWarCameraMode::LockedToViewTarget(class APawn* cameraTarget) { NOT_DECOMPILED(0x821b1608); }
UBOOL UWarCameraMode::ShouldFollowTarget(class APawn* cameraTarget, FLOAT& pitchInterpSpeed, FLOAT& yawInterpSpeed, FLOAT& rollInterpSpeed) { NOT_DECOMPILED(0x821b1708); }
UBOOL UWarCameraMode::UseDirectLookMode(class APawn* cameraTarget) { NOT_DECOMPILED(0x821b1688); }
class AWarPawn* AWarPC::GetFrictionTarget(FLOAT maxDistance) { NOT_DECOMPILED(0x821f5028); }
class UAnimNodeSequence* UWarAnim_Corpser_BlendClaw::PlayAttackAnim(INT legIdx, FLOAT inTargetWeight, FName animSeqName) { NOT_DECOMPILED(0x8219b6f8); }
void ACoverLink_Dynamic::UpdateCoverLink() { NOT_DECOMPILED(0x82192f98); }
void AKryllRepulsor::UpdateFearCost() { NOT_DECOMPILED(0x821f90e8); }
void AProj_Grenade::RunPhysicsSimulationTilEnd(FLOAT grenadeLifeSpan) { NOT_DECOMPILED(0x821f1f88); }
void AWarCheckpointManager::DelayedLoadCheckpoint(class AWarPC* caller) { NOT_DECOMPILED(0x821b95b0); }
void AWarDestructibleObject::ApplyDamageMod(INT objIdx, INT modIdx, UBOOL bPartial, class AController* damageInstigator) { NOT_DECOMPILED(0x821f78a8); }
void AWarDestructibleObject::DamageSubObject(INT objIdx, INT damage, class AController* eventInstigator, class UClass* damType) { NOT_DECOMPILED(0x821f7960); }
void AWarDestructibleObject::OneTimeInit() { NOT_DECOMPILED(0x821f54a0); }
void AWarDestructibleObject::SetSubObjectStaticMesh(FDestructibleSubobject& subObj, class UStaticMesh* SM) { NOT_DECOMPILED(0x821f5640); }
void AWarDestructibleObject::SetupComponents() { NOT_DECOMPILED(0x821f5350); }
void AWarDestructibleObject::UnDestroy() { NOT_DECOMPILED(0x821f5f30); }
void AWarGame::RegisterGameWithLive() { NOT_DECOMPILED(0x821ee140); }
void AWarPC::InitializeSplitscreen() { NOT_DECOMPILED(0x821f23b0); }
void AWarPC::MaintainEnemyList() { NOT_DECOMPILED(0x821f4cd8); }
void AWarPC::ShowLoadingMovie(UBOOL bShowMovie, UBOOL bPauseAfterHide, FLOAT pauseDuration) { NOT_DECOMPILED(0x821fb228); }
void AWarPlayerCamera::EndTurn() { NOT_DECOMPILED(0x821b14f8); }
void AWarPlayerCamera::PreventCameraPenetration(class APawn* p, FVector& worstLocation, FVector& desiredLocation, FLOAT deltaTime, FLOAT& distBlockedPct, FLOAT cameraExtentScale, UBOOL bSingleRayOnly) { NOT_DECOMPILED(0x821ae828); }
void AWarSpawner_EmergenceHole::ApplySourceMaterial() { NOT_DECOMPILED(0x821addf8); }
void AWarWeapon::DetermineActiveReloadSuccessOrFailure() { NOT_DECOMPILED(0x821f4a88); }
void AWarWeapon::GetActiveReloadValues(FLOAT& activeReloadStartTime, FLOAT& preReactionWindowDuration, FLOAT& superSweetSpotDuration, FLOAT& sweetSpotDuration) { NOT_DECOMPILED(0x821f49c0); }
void USeqAct_AIFactory::NotifySpawnerDisabled(class AWarSpawner* spawner) { NOT_DECOMPILED(0x82205088); }
void USeqAct_DummyWeaponFire::AlignWeaponMuzzleToActor(class AActor* alignTo, class AActor* aimAt) { NOT_DECOMPILED(0x82205b80); }
void USeqAct_DummyWeaponFire::SpawnDummyWeapon(class AActor* originActor, class AActor* targetActor) { NOT_DECOMPILED(0x82205df0); }
void UWarAnim_BlendPerBone::SetMaskWeight(INT maskIndex, FLOAT desiredWeight, FLOAT blendTime) { NOT_DECOMPILED(0x821a3ae8); }
void UWarAnim_Mirror_Master::MirrorBodyStanceNode(class UWarAnim_Slot* slotNode, UBOOL bBeginTransition, UBOOL bMirrorAnimation) { NOT_DECOMPILED(0x8219a4f8); }
void UWarAnim_Slot::AddToSynchGroup(FName groupName) { NOT_DECOMPILED(0x821a26e0); }
void UWarAnim_Slot::SetActorAnimEndNotification(UBOOL bNewStatus) { NOT_DECOMPILED(0x821a2650); }
void UWarCam_Turret::GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) { NOT_DECOMPILED(0x821b1cc0); }
void UWarCam_Vehicle::GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) { NOT_DECOMPILED(0x821b1d58); }
void UWarCam_VehicleTurret::GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) { NOT_DECOMPILED(0x821b1f08); }
void UWarCameraMode::GetBaseViewOffsets(class APawn* viewedPawn, BYTE viewportConfig, FLOAT deltaTime, FVector& out_Low, FVector& out_Mid, FVector& out_High) { NOT_DECOMPILED(0x821b17c0); }
void UWarLeaderboardWriteBase::UpdateFromPRI(class AWarPRI* PRI) { NOT_DECOMPILED(0x821fab98); }
FRotator AWarVehicle::SeatWeaponRotation(INT seatIndex, FRotator newRot, UBOOL bReadValue) { NOT_DECOMPILED(0x822106e8); }
FRotator UWarCamMod_CameraBone::CalcDeltaRot(FRotator cameraRootRot, FRotator cameraBoneRot, FRotator pawnRot) { NOT_DECOMPILED(0x821ae708); }
FString AWarHUD::RetrieveObjectiveString(const FString& tagName) { NOT_DECOMPILED(0x821f95c8); }
FString AWarPC::GetCurrMapName() { NOT_DECOMPILED(0x821f8dd8); }
FString AWarPC::GetMaskedMacAddress() { NOT_DECOMPILED(0x821bdda0); }
FString AWarPointOfInterest::RetrievePOIString(const FString& tagName) { NOT_DECOMPILED(0x821f9560); }
FString AWarSpectatorPoint::RetrieveDisplayString(const FString& tagName) { NOT_DECOMPILED(0x821f9630); }
FVector AWarVehicle::GetSeatPivotPoint(INT seatIndex) { NOT_DECOMPILED(0x82211870); }
FVector AWarVehicle::SeatFlashLocation(INT seatIndex, FVector newLoc, UBOOL bReadValue) { NOT_DECOMPILED(0x822107b8); }
FVector UWarCameraMode::GetViewOffset(class APawn* viewedPawn, FLOAT deltaTime, FRotator& viewRotation) { NOT_DECOMPILED(0x821ae3f8); }
INT AWarPC::ChooseCameraAnim(TArray<FCameraAnimation>& anims) { NOT_DECOMPILED(0x821fb6b0); }
INT AWarPC::GetUIPlayerIndex() { NOT_DECOMPILED(0x821f5240); }
INT AWarVehicle::GetBarrelIndex(INT seatIndex) { NOT_DECOMPILED(0x82211920); }
INT AWarVehicle::SeatFiringMode(INT seatIndex, INT newFireMode, UBOOL bReadValue) { NOT_DECOMPILED(0x82210950); }
INT AWarVehicle::SeatFlashCount(INT seatIndex, INT newCount, UBOOL bReadValue) { NOT_DECOMPILED(0x82210888); }
class AActor* AWarPC::PickBestTargetByDot(FVector2D& outTargetDotDist, FLOAT& outBestDist, const FVector2D& FOVLimits, const FRotator& orientation, const FVector& origin, FLOAT maxRange) { NOT_DECOMPILED(0x82190248); }
void AEmit_CameraBlood::UpdateLocation(FVector& camLoc, FRotator& camRot, FLOAT camFOVDeg) { NOT_DECOMPILED(0x821fb518); }
void AGUDManager::ChooseLineToPlay(FGUDEvent event, FGUDLine& line, class AActor*& speaker, class AWarPawn*& addressee, BYTE& action) { NOT_DECOMPILED(0x8220fb08); }
void ATurret::UpdateDriver(FLOAT deltaTime) { NOT_DECOMPILED(0x821fae18); }
void AWarGame::LoadMultiPlayerSettings(const FString& gameTypeExtension) { NOT_DECOMPILED(0x821bd778); }
void AWarPC::AutomatedTesting_TouchActor(const FString& actorName, const FString& mapName) { NOT_DECOMPILED(0x821be158); }
void AWarPC::CleanupBeforeCheckpointOrTransitionNative() { NOT_DECOMPILED(0x821f8e88); }
void AWarPC::ClientProcessCheckpointLevels(const FString& checkpointPackageName, const FString& persistentLevelName, const FString& checkpointPathname) { NOT_DECOMPILED(0x821fb3f8); }
void AWarPC::ConeHurt(class AWarPawn* targetPawn, FVector camLoc, FVector hitNormal, FLOAT aimError) { NOT_DECOMPILED(0x821f9520); }
void AWarPC::DumpChapterpoint() { NOT_DECOMPILED(0x821f9698); }
void AWarPC::GetChapterStrings(BYTE eChapter, FString& chapterName, FString& actName) { NOT_DECOMPILED(0x821f26f0); }
void AWarPC::GetFPS(const FString& pingpong) { NOT_DECOMPILED(0x821bde48); }
void AWarPC::GetPlayerLoc() { NOT_DECOMPILED(0x821bddd8); }
void AWarPC::InitWaterMark() { NOT_DECOMPILED(0x821bdb60); }
void AWarPC::OnLoginChanged(BYTE newStatus) { NOT_DECOMPILED(0x821f82b8); }
void AWarPC::OnMenuConnectionStatusChanged(BYTE connectionStatus) { NOT_DECOMPILED(0x821f8930); }
void AWarPC::OnMenuLinkStatusChanged(UBOOL bHasLinkConnection) { NOT_DECOMPILED(0x821f8b78); }
void AWarPC::SetDifficultyLevelCasual_Worker() { NOT_DECOMPILED(0x821bd5d8); }
void AWarPC::SetDifficultyLevelHardcore_Worker() { NOT_DECOMPILED(0x821bd640); }
void AWarPC::SetDifficultyLevelInsane_Worker() { NOT_DECOMPILED(0x821bd6a8); }
void AWarPC::SetGamma(FLOAT gammaValue) { NOT_DECOMPILED(0x821f5298); }
void AWarPC::SetPostProcessValues(BYTE preset) { NOT_DECOMPILED(0x821f52b0); }
void AWarPC::SetShowCreditsOnWarstartOpen() { NOT_DECOMPILED(0x821fbbc0); }
void AWarPC::Shot_360() { NOT_DECOMPILED(0x821f2218); }
void AWarPC::TestIniReload() { NOT_DECOMPILED(0x821bd710); }
void AWarPC::ZoomToMap(const FString& mapName) { NOT_DECOMPILED(0x821f8da0); }
void AWarPlayerCamera::AdjustToFocusPoint(class APawn* p, FLOAT deltaTime, FVector& camLoc, FRotator& camRot) { NOT_DECOMPILED(0x821b07d8); }
void AWarPlayerCamera::AdjustToFocusPointKeepingTargetInView(class APawn* p, FLOAT deltaTime, FVector& camLoc, FRotator& camRot, FVector& viewOffset) { NOT_DECOMPILED(0x821b0ee8); }
void AWarPlayerCamera::PlayerUpdateCameraNative(class APawn* p, FLOAT deltaTime, FTViewTarget& outVT) { NOT_DECOMPILED(0x821af800); }
void AWarVehicle::ApplyMorphDamage(FVector hitLocation, INT damage) { NOT_DECOMPILED(0x82210a18); }
void AWarVehicle::ForceWeaponRotation(INT seatIndex, FRotator newRotation) { NOT_DECOMPILED(0x82211978); }
void AWarVehicle::UpdateDamageMaterial() { NOT_DECOMPILED(0x82210d18); }
void UWarCamMod_ScreenShake::UpdateScreenShake(FLOAT deltaTime, FScreenShakeStruct& shake, FTPOV& outPOV) { NOT_DECOMPILED(0x821af000); }
UBOOL UUIDataStore_WarfareGameResource::GetMapName(INT index, FString& name) { NOT_DECOMPILED(0x82180188); }
