// methods the script natives call that are not written yet.
#include "EngineClasses.h"

FLOAT UFont::GetScalingFactor(FLOAT heightTest) { NOT_DECOMPILED(0x82527448); }
FLOAT UPhysicsAssetInstance::GetTotalMassBelowBone(FName inBoneName, class UPhysicsAsset* inAsset, class USkeletalMesh* inSkelMesh) { NOT_DECOMPILED(0x8245c4e8); }
FLOAT USoundCue::GetCueDuration() { NOT_DECOMPILED(0x82471ef8); }
FLOAT UUIObject::GetPositionExtent(BYTE face) { NOT_DECOMPILED(0x822d42a0); }
FLOAT UUIScrollbar::GetScrollZoneExtent() { NOT_DECOMPILED(0x822db000); }
FName UOnlineStats::GetViewName(INT viewId) { NOT_DECOMPILED(0x82448ea8); }
FQuat URB_Handle::GetOrientation() { NOT_DECOMPILED(0x8241a600); }
FVector ACoverLink::GetSlotViewPoint(INT slotIdx, BYTE type, BYTE action) { NOT_DECOMPILED(0x823a79e8); }
FVector URB_ConstraintInstance::GetConstraintLocation() { NOT_DECOMPILED(0x82460278); }
INT UDataStoreClient::FindPlayerDataStoreIndex(class ULocalPlayer* playerOwner) { NOT_DECOMPILED(0x822bd1f0); }
INT UMultiFont::GetResolutionTestTableIndex(FLOAT heightTest) { NOT_DECOMPILED(0x82527520); }
INT UUIDynamicFieldProvider::FindFieldIndex(FName fieldName) { NOT_DECOMPILED(0x822c2c20); }
UBOOL ACoverLink::AutoAdjustSlot(INT slotIdx, UBOOL bOnlyCheckLeans) { NOT_DECOMPILED(0x823a9ea8); }
UBOOL ACoverLink::FindSlots(FVector checkLocation, FLOAT maxDistance, INT& leftSlotIdx, INT& rightSlotIdx) { NOT_DECOMPILED(0x823a71f0); }
UBOOL ACoverLink::GetFireLinkTo(INT slotIdx, const FCoverInfo& chkCover, BYTE type, TArray<BYTE>& actions) { NOT_DECOMPILED(0x823abcd0); }
UBOOL APlayerController::HasClientLoadedCurrentWorld() { NOT_DECOMPILED(0x8239c4a8); }
UBOOL UDataStoreClient::RegisterDataStore(class UUIDataStore* dataStore, class ULocalPlayer* playerOwner) { NOT_DECOMPILED(0x822bceb8); }
UBOOL UDataStoreClient::UnregisterDataStore(class UUIDataStore* dataStore) { NOT_DECOMPILED(0x822bd088); }
UBOOL UOnlineStats::GetViewId(FName viewName, INT& viewId) { NOT_DECOMPILED(0x82448e48); }
UBOOL USequenceOp::HasLinkedOps(UBOOL bConsiderInputLinks) { NOT_DECOMPILED(0x8234a110); }
UBOOL UUIDynamicDataProvider::BindProviderInstance(class UObject* dataSourceInstance) { NOT_DECOMPILED(0x822c1de0); }
UBOOL UUIDynamicFieldProvider::ClearFields(UBOOL bReinitializeRuntimeFields) { NOT_DECOMPILED(0x822c2c98); }
UBOOL UUIDynamicFieldProvider::RemoveField(FName fieldName) { NOT_DECOMPILED(0x822c2b80); }
UBOOL UUIObject::CanAcceptFocus(INT playerIndex) { NOT_DECOMPILED(0x822d3d90); }
UBOOL UUISkin::AddUISoundCue(FName soundCueName, class USoundCue* soundToPlay) { NOT_DECOMPILED(0x8235f530); }
UBOOL UUISkin::GetUISoundCue(FName soundCueName, class USoundCue*& out_UISoundCue) { NOT_DECOMPILED(0x8235f688); }
class UDecalManager* UDecalComponent::GetManager() { NOT_DECOMPILED(0x824f1b10); }
class URB_BodyInstance* UPrimitiveComponent::GetRootBodyInstance() { NOT_DECOMPILED(0x82414b28); }
class UUIDataStore* UDataStoreClient::CreateDataStore(class UClass* dataStoreClass) { NOT_DECOMPILED(0x822bcb60); }
class UUIDataStore* UDataStoreClient::FindDataStore(FName dataStoreTag, class ULocalPlayer* playerOwner) { NOT_DECOMPILED(0x822bcd70); }
class UUIStyle_Data* UUIStyle::GetStyleForStateByClass(class UClass* stateClass) { NOT_DECOMPILED(0x823608c0); }
class UUITexture* UUISkin::GetCursorResource(FName cursorName) { NOT_DECOMPILED(0x8235f420); }
void AActor::SetForcedInitialReplicatedProperty(class UProperty* propToReplicate, UBOOL bAdd) { NOT_DECOMPILED(0x82323988); }
void ACoverGroup::DisableGroup() { NOT_DECOMPILED(0x823ac968); }
void ACoverGroup::EnableGroup() { NOT_DECOMPILED(0x823ac8e0); }
void ACoverGroup::ToggleGroup() { NOT_DECOMPILED(0x823ac9f0); }
void ADroppedPickup::AddToNavigation() { NOT_DECOMPILED(0x82396ae0); }
void AKActorSpawnable::ResetComponents() { NOT_DECOMPILED(0x823bc5b8); }
void AKAsset::GetAssetPhysicsState() { NOT_DECOMPILED(0x823bc700); }
void AKAsset::SetAssetPhysicsState(UBOOL bWakeBodies) { NOT_DECOMPILED(0x823bc938); }
void APlayerController::ServerNotifyLoadedWorld(FName worldPackageName) { NOT_DECOMPILED(0x8239c360); }
void APlayerController::ServerUpdateLevelVisibility(FName packageName, UBOOL bIsVisible) { NOT_DECOMPILED(0x82396770); }
void ARB_ConstraintActor::SetDisableCollision(UBOOL newDisableCollision) { NOT_DECOMPILED(0x8245ece8); }
void ARB_LineImpulseActor::FireLineImpulse() { NOT_DECOMPILED(0x823bd1f8); }
void ASkeletalMeshActorMAT::MAT_BeginAnimControl(const TArray<class UAnimSet*>& inAnimSets) { NOT_DECOMPILED(0x82474498); }
void ASkeletalMeshActorMAT::MAT_FinishAnimControl() { NOT_DECOMPILED(0x82474770); }
void ASkeletalMeshActorMAT::MAT_SetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies) { NOT_DECOMPILED(0x82474608); }
void ASkeletalMeshActorMAT::MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos) { NOT_DECOMPILED(0x824746b8); }
void ATerrain::CalcLayerBounds() { NOT_DECOMPILED(0x824bdb18); }
void AWorldInfo::CommitMapChange(UBOOL bShouldSkipLevelStartupEvent, UBOOL bShouldSkipLevelBeginningEvent) { NOT_DECOMPILED(0x823783f8); }
void AWorldInfo::SetStandbyCheatDetection(UBOOL bShouldEnable, FLOAT standbyTimeout) { NOT_DECOMPILED(0x82379428); }
void UAudioComponent::Play() { NOT_DECOMPILED(0x822e5148); }
void UAudioComponent::SetFloatParameter(FName inName, FLOAT inFloat) { NOT_DECOMPILED(0x822e5bc0); }
void UAudioComponent::SetWaveParameter(FName inName, class USoundNodeWave* inWave) { NOT_DECOMPILED(0x822e5cb8); }
void UAudioComponent::Stop() { NOT_DECOMPILED(0x822e5258); }
void UDataStoreClient::GetAvailableDataStores(class UUIScene* currentScene, TArray<class UUIDataStore*>& out_DataStores) { NOT_DECOMPILED(0x822bcc08); }
void UDecalComponent::ConnectToManager() { NOT_DECOMPILED(0x824f1b40); }
void UDecalComponent::DisconnectFromManager() { NOT_DECOMPILED(0x824f1b98); }
void UDecalManager::Connect(class UDecalComponent* inDecalComponent) { NOT_DECOMPILED(0x824f2518); }
void UDecalManager::Disconnect(class UDecalComponent* inDecalComponent) { NOT_DECOMPILED(0x824f2570); }
void UFaceFXAsset::MountFaceFXAnimSet(class UFaceFXAnimSet* animSet) { NOT_DECOMPILED(0x824ffe08); }
void UFaceFXAsset::UnmountFaceFXAnimSet(class UFaceFXAnimSet* animSet) { NOT_DECOMPILED(0x824fff50); }
void UInteraction::Init() { NOT_DECOMPILED(0x822efd90); }
void UMeshComponent::SetMaterial(INT skinIndex, class UMaterialInstance* material) { NOT_DECOMPILED(0x823ffca8); }
void UPrimitiveComponent::AddRadialForce(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff) { NOT_DECOMPILED(0x824159d0); }
void UPrimitiveComponent::AddRadialImpulse(const FVector& origin, FLOAT radius, FLOAT strength, BYTE falloff, UBOOL bVelChange) { NOT_DECOMPILED(0x82415758); }
void UPrimitiveComponent::SetDepthPriorityGroup(BYTE newDepthPriorityGroup) { NOT_DECOMPILED(0x823fee70); }
void UPrimitiveComponent::SetHidden(UBOOL newHidden) { NOT_DECOMPILED(0x823fea18); }
void UPrimitiveComponent::SetLightEnvironment(class ULightEnvironmentComponent* newLightEnvironment) { NOT_DECOMPILED(0x823fec88); }
void UPrimitiveComponent::SetLightingChannels(FLightingChannelContainer newLightingChannels) { NOT_DECOMPILED(0x823fed78); }
void UPrimitiveComponent::SetNotifyRigidBodyCollision(UBOOL bNewNotifyRigidBodyCollision) { NOT_DECOMPILED(0x824149f0); }
void UPrimitiveComponent::SetOnlyOwnerSee(UBOOL bNewOnlyOwnerSee) { NOT_DECOMPILED(0x823fe930); }
void UPrimitiveComponent::SetOwnerNoSee(UBOOL bNewOwnerNoSee) { NOT_DECOMPILED(0x823fe848); }
void UPrimitiveComponent::SetRBAngularVelocity(const FVector& newAngVel, UBOOL bAddToCurrent) { NOT_DECOMPILED(0x82414df8); }
void UPrimitiveComponent::SetRBLinearVelocity(const FVector& newVel, UBOOL bAddToCurrent) { NOT_DECOMPILED(0x82414c18); }
void UPrimitiveComponent::SetRBPosition(const FVector& newPos, FName boneName) { NOT_DECOMPILED(0x82414fc8); }
void UPrimitiveComponent::SetRigidBodyIgnorePawns(UBOOL bNewRigidBodyIgnorePawns) { NOT_DECOMPILED(0x82414770); }
void UPrimitiveComponent::SetShadowParent(class UPrimitiveComponent* newShadowParent) { NOT_DECOMPILED(0x823feb90); }
void UPrimitiveComponent::SetViewOwnerDepthPriorityGroup(UBOOL bNewUseViewOwnerDepthPriorityGroup, BYTE newViewOwnerDepthPriorityGroup) { NOT_DECOMPILED(0x823fef78); }
void URB_BodyInstance::EnableBoneSpring(UBOOL bInEnableLinear, UBOOL bInEnableAngular, FMatrix& inBoneTarget) { NOT_DECOMPILED(0x8245b128); }
void URB_BodyInstance::SetBlockRigidBody(UBOOL bNewBlockRigidBody) { NOT_DECOMPILED(0x8245ad78); }
void URB_BodyInstance::SetBoneSpringParams(FLOAT inLinearSpring, FLOAT inLinearDamping, FLOAT inAngularSpring, FLOAT inAngularDamping) { NOT_DECOMPILED(0x8245b6b0); }
void URB_BodyInstance::SetBoneSpringTarget(FMatrix& inBoneTarget) { NOT_DECOMPILED(0x8245b988); }
void URB_BodyInstance::SetOnlyCollideWithPawns(UBOOL bNewOnlyPawns) { NOT_DECOMPILED(0x8245aca8); }
void URB_ConstraintInstance::SetAngularDOFLimitScale(FLOAT inSwing1LimitScale, FLOAT inSwing2LimitScale, FLOAT inTwistLimitScale, class USkeletalMeshComponent* skelMeshComp) { NOT_DECOMPILED(0x824618c8); }
void URB_ConstraintInstance::SetAngularDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit) { NOT_DECOMPILED(0x824615a8); }
void URB_ConstraintInstance::SetAngularPositionDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive) { NOT_DECOMPILED(0x82460938); }
void URB_ConstraintInstance::SetAngularPositionTarget(FQuat inPosTarget) { NOT_DECOMPILED(0x824613d8); }
void URB_ConstraintInstance::SetAngularVelocityDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive) { NOT_DECOMPILED(0x82460c38); }
void URB_ConstraintInstance::SetAngularVelocityTarget(FVector inVelTarget) { NOT_DECOMPILED(0x82461498); }
void URB_ConstraintInstance::SetLinearDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit) { NOT_DECOMPILED(0x824610b8); }
void URB_ConstraintInstance::SetLinearPositionDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive) { NOT_DECOMPILED(0x82460308); }
void URB_ConstraintInstance::SetLinearPositionTarget(FVector inPosTarget) { NOT_DECOMPILED(0x82460f38); }
void URB_ConstraintInstance::SetLinearVelocityDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive) { NOT_DECOMPILED(0x82460620); }
void URB_ConstraintInstance::SetLinearVelocityTarget(FVector inVelTarget) { NOT_DECOMPILED(0x82460ff8); }
void URB_Handle::GrabComponent(class UPrimitiveComponent* component, FName inBoneName, FVector grabLocation, UBOOL bConstrainRotation) { NOT_DECOMPILED(0x82419b18); }
void URB_Handle::ReleaseComponent() { NOT_DECOMPILED(0x8241a240); }
void URB_Handle::SetLocation(FVector newLocation) { NOT_DECOMPILED(0x8241a2e8); }
void URB_Handle::SetOrientation(FQuat newOrientation) { NOT_DECOMPILED(0x8241a508); }
void URB_Handle::SetSmoothLocation(FVector newLocation, FLOAT moveTime) { NOT_DECOMPILED(0x8241a378); }
void URB_RadialImpulseComponent::FireImpulse(FVector origin) { NOT_DECOMPILED(0x824198b8); }
void URB_Spring::Clear() { NOT_DECOMPILED(0x8241aa88); }
void URB_Spring::SetComponents(class UPrimitiveComponent* inComponent1, FName inBoneName1, FVector position1, class UPrimitiveComponent* inComponent2, FName inBoneName2, FVector position2) { NOT_DECOMPILED(0x8241a6b0); }
void USeqAct_CrossFadeMusicTracks::StopAllMusicManagerSounds() { NOT_DECOMPILED(0x824ce010); }
void USeqAct_Interp::AddPlayerToDirectorTracks(class APlayerController* PC) { NOT_DECOMPILED(0x824070b0); }
void USeqAct_Interp::SetPosition(FLOAT newPosition, UBOOL bJump) { NOT_DECOMPILED(0x82407610); }
void USeqAct_Latent::AbortFor(class AActor* latentActor) { NOT_DECOMPILED(0x8234ecf0); }
void USequenceOp::GetLinkedObjects(TArray<class USequenceObject*>& out_Objects, class UClass* objectType, UBOOL bRecurse) { NOT_DECOMPILED(0x8234a2b8); }
void USequenceOp::PublishLinkedVariableValues() { NOT_DECOMPILED(0x8234a560); }
void USkeletalMeshComponent::SetClothExternalForce(const FVector& inForce) { NOT_DECOMPILED(0x82417ca8); }
void USkeletalMeshComponent::SetHasPhysicsAssetInstance(UBOOL bHasInstance) { NOT_DECOMPILED(0x824174b0); }
void USkeletalMeshComponent::UpdateClothParams() { NOT_DECOMPILED(0x82417a88); }
void UStaticMeshComponent::SetStaticMesh(class UStaticMesh* newMesh) { NOT_DECOMPILED(0x82452270); }
void UUIAction_ShowDeviceSelectionUI::WriteToVariables() { NOT_DECOMPILED(0x8233c828); }
void UUIComp_DrawString::RefreshValue() { NOT_DECOMPILED(0x822fe8f8); }
void UUIComp_Event::RegisterInputEvents(class UUIState* inputEventOwner, INT playerIndex) { NOT_DECOMPILED(0x822fbc08); }
void UUIComp_Event::UnregisterInputEvents(class UUIState* inputEventOwner, INT playerIndex) { NOT_DECOMPILED(0x822fbe10); }
void UUIObject::GetPositionExtents(FLOAT& minX, FLOAT& maxX, FLOAT& minY, FLOAT& maxY, UBOOL rotated) { NOT_DECOMPILED(0x822d3db0); }
void UUIObject::SetWidgetRotation() { NOT_DECOMPILED(0x822d1380); }
void UUIObject::UpdateWidgetRotation() { NOT_DECOMPILED(0x822d0f38); }
void UUIScrollbar::SetMarkerPosition(FLOAT positionPercentage) { NOT_DECOMPILED(0x822dc968); }
void UUIScrollbar::SetNudgeSizePixels(INT nudgePixels) { NOT_DECOMPILED(0x822dc9f0); }
FString AActor::ConsoleCommand(const FString& command, UBOOL bWriteToLog) { NOT_DECOMPILED(0x8236a020); }
FString AGameInfo::GetNetworkNumber() { NOT_DECOMPILED(0x82370c88); }
FString AGameInfo::ParseKillMessage(const FString& killerName, const FString& victimName, const FString& deathMessage) { NOT_DECOMPILED(0x82370d48); }
FString AWorldInfo::GetAddressURL() { NOT_DECOMPILED(0x8236a2d0); }
FString AWorldInfo::GetLocalURL() { NOT_DECOMPILED(0x8236a290); }
FString UUIComp_DrawString::GetValue(UBOOL bReturnProcessedText) { NOT_DECOMPILED(0x822fe760); }
FString UUIString::GetValue(UBOOL bReturnProcessedText) { NOT_DECOMPILED(0x82388088); }
UBOOL UUIString::SetValue(const FString& inputString, UBOOL bIgnoreMarkup) { NOT_DECOMPILED(0x82388028); }
void AActor::ChartData(const FString& dataName, FLOAT dataValue) { NOT_DECOMPILED(0x82322878); }
void AActor::DrawDebugCoordinateSystem(FVector axisLoc, FRotator axisRot, FLOAT scale, UBOOL bPersistentLines) { NOT_DECOMPILED(0x82371628); }
void APlayerController::ServerValidationResponse(const FString& response) { NOT_DECOMPILED(0x823724f0); }
void APlayerController::SetAudioGroupVolume(FName groupName, FLOAT volume) { NOT_DECOMPILED(0x823967f0); }
void ASVehicle::InitVehicleRagdoll(class USkeletalMesh* ragdollMesh, class UPhysicsAsset* ragdollPhysAsset, FVector actorMove) { NOT_DECOMPILED(0x8247b380); }
void AWorldInfo::SeamlessTravel(const FString& URL) { NOT_DECOMPILED(0x823793a8); }
void UPrimitiveComponent::SetRBRotation(const FRotator& newRot, FName boneName) { NOT_DECOMPILED(0x82415078); }
void UUIComp_DrawString::SetValue(const FString& newText) { NOT_DECOMPILED(0x822fe808); }
void UUIObject::SetDataStoreMarkup(const FString& newMarkup) { NOT_DECOMPILED(0x822d1fd0); }
