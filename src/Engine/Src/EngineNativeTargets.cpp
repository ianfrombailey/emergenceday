// methods the script natives call that are not written yet.
#include "EngineClasses.h"

FLOAT UFont::GetScalingFactor(FLOAT heightTest) { NOT_DECOMPILED(0x82527448); }
FLOAT UPhysicsAssetInstance::GetTotalMassBelowBone(FName inBoneName, class UPhysicsAsset* inAsset, class USkeletalMesh* inSkelMesh) { NOT_DECOMPILED(0x8245c4e8); }
FLOAT USoundCue::GetCueDuration() { NOT_DECOMPILED(0x82471ef8); }
FName UOnlineStats::GetViewName(INT viewId) { NOT_DECOMPILED(0x82448ea8); }
FQuat URB_Handle::GetOrientation() { NOT_DECOMPILED(0x8241a600); }
FVector URB_ConstraintInstance::GetConstraintLocation() { NOT_DECOMPILED(0x82460278); }
INT UMultiFont::GetResolutionTestTableIndex(FLOAT heightTest) { NOT_DECOMPILED(0x82527520); }
UBOOL UOnlineStats::GetViewId(FName viewName, INT& viewId) { NOT_DECOMPILED(0x82448e48); }
class UDecalManager* UDecalComponent::GetManager() { NOT_DECOMPILED(0x824f1b10); }
class URB_BodyInstance* UPrimitiveComponent::GetRootBodyInstance() { NOT_DECOMPILED(0x82414b28); }
void AKAsset::GetAssetPhysicsState() { NOT_DECOMPILED(0x823bc700); }
void AKAsset::SetAssetPhysicsState(UBOOL bWakeBodies) { NOT_DECOMPILED(0x823bc938); }
void ARB_ConstraintActor::SetDisableCollision(UBOOL newDisableCollision) { NOT_DECOMPILED(0x8245ece8); }
void ASkeletalMeshActorMAT::MAT_BeginAnimControl(const TArray<class UAnimSet*>& inAnimSets) { NOT_DECOMPILED(0x82474498); }
void ASkeletalMeshActorMAT::MAT_FinishAnimControl() { NOT_DECOMPILED(0x82474770); }
void ASkeletalMeshActorMAT::MAT_SetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies) { NOT_DECOMPILED(0x82474608); }
void ASkeletalMeshActorMAT::MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos) { NOT_DECOMPILED(0x824746b8); }
void ATerrain::CalcLayerBounds() { NOT_DECOMPILED(0x824bdb18); }
void AWorldInfo::SetStandbyCheatDetection(UBOOL bShouldEnable, FLOAT standbyTimeout) { NOT_DECOMPILED(0x82379428); }
void UAudioComponent::Play() { NOT_DECOMPILED(0x822e5148); }
void UAudioComponent::SetFloatParameter(FName inName, FLOAT inFloat) { NOT_DECOMPILED(0x822e5bc0); }
void UAudioComponent::SetWaveParameter(FName inName, class USoundNodeWave* inWave) { NOT_DECOMPILED(0x822e5cb8); }
void UAudioComponent::Stop() { NOT_DECOMPILED(0x822e5258); }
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
void USkeletalMeshComponent::SetClothExternalForce(const FVector& inForce) { NOT_DECOMPILED(0x82417ca8); }
void USkeletalMeshComponent::SetHasPhysicsAssetInstance(UBOOL bHasInstance) { NOT_DECOMPILED(0x824174b0); }
void USkeletalMeshComponent::UpdateClothParams() { NOT_DECOMPILED(0x82417a88); }
void UStaticMeshComponent::SetStaticMesh(class UStaticMesh* newMesh) { NOT_DECOMPILED(0x82452270); }
FString AGameInfo::GetNetworkNumber() { NOT_DECOMPILED(0x82370c88); }
FString AGameInfo::ParseKillMessage(const FString& killerName, const FString& victimName, const FString& deathMessage) { NOT_DECOMPILED(0x82370d48); }
FString AWorldInfo::GetAddressURL() { NOT_DECOMPILED(0x8236a2d0); }
FString AWorldInfo::GetLocalURL() { NOT_DECOMPILED(0x8236a290); }
void AWorldInfo::SeamlessTravel(const FString& URL) { NOT_DECOMPILED(0x823793a8); }
void UPrimitiveComponent::SetRBRotation(const FRotator& newRot, FName boneName) { NOT_DECOMPILED(0x82415078); }
FString UGameViewportClient::ConsoleCommand(const FString& command) { NOT_DECOMPILED(0x8237a748); }
UBOOL ULocalPlayer::SpawnPlayActor(const FString& URL, FString& outError) { NOT_DECOMPILED(0x8237e538); }
void UGameViewportClient::GetViewportSize(FVector2D& out_ViewportSize) { NOT_DECOMPILED(0x8237ac50); }
void ULocalPlayer::SendSplitJoin() { NOT_DECOMPILED(0x8237e658); }
