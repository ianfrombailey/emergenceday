// names of the events and functions the engine calls in script. they are made once, before the classes are registered.
#pragma once

#include "UnNames.h"

#define ENGINE_NAMES(X) \
    X(Accept) X(AcceptInventory) X(ActorEnteredVolume) X(ActorLeavingVolume) X(AddDefaultInventory) X(AllowDetourTo) \
    X(ApplyCameraModifiers) X(Attach) X(BaseChange) X(BecomeViewTarget) X(BeginAnimControl) X(BreathTimer) X(Broadcast) \
    X(BroadcastLocalized) X(BroadcastLocalizedMessage) X(Bump) X(CameraLookAtFinished) X(CanUnpause) X(Claim) \
    X(ClientAdjustMusicTrackVolume) X(ClientCommitMapChange) X(ClientCrossFadeMusicTrack) X(ClientFadeOutMusicTrack) \
    X(ClientFlushLevelStreaming) X(ClientForceGarbageCollection) X(ClientHearSound) X(ClientMessage) X(ClientMutePlayer) \
    X(ClientPlaySound) X(ClientPrepareMapChange) X(ClientSetBlockOnAsyncLoading) X(ClientSetProgressMessage) \
    X(ClientSetProgressTime) X(ClientSetViewTarget) X(ClientTravel) X(ClientUnmutePlayer) X(ClientValidate) X(ClientWasKicked) \
    X(CollisionChanged) X(ConditionalPause) X(ConnectFailure) X(ConstraintBrokenNotify) X(ContinueOnFoot) X(CreateInventory) \
    X(CreatePlayer) X(CurrentLevelUnloaded) X(Destroyed) X(Detach) X(DetourWeight) X(Died) X(DiscardInventory) X(DriverLeave) \
    X(EncroachedBy) X(EncroachingOn) X(EndCrouch) X(EndViewTarget) X(EnemyNotVisible) X(Falling) X(FellOutOfWorld) \
    X(FindInventoryType) X(FindPlayerByControllerId) X(FinishAnimControl) X(GainedChild) X(GameEnding) X(GameSessionEnded) \
    X(GetActorEyesViewPoint) X(GetActorFaceFXAsset) X(GetBeaconText) X(GetFaceFXAudioComponent) X(GetFOVAngle) X(GetMuzzleLoc) \
    X(GetPawnViewLocation) X(GetPlayerViewPoint) X(GetSeamlessTravelActorList) X(GetSubtitleRegion) X(GetTeamNum) \
    X(HandlePathObstruction) X(HandleSeamlessTravelPlayer) X(HandleStandbyCheat) X(HeadVolumeChange) X(HearNoise) X(HitWall) \
    X(HoldGameObject) X(InFreeCam) X(Init) X(InitGame) X(InitInputSystem) X(InitUniquePlayerId) X(InputAxis) X(InputChar) \
    X(InputKey) X(InsertInteraction) X(InterpolationChanged) X(InterpolationFinished) X(InterpolationStarted) X(IsFiring) \
    X(IsInCombat) X(IsSameTeam) X(KickIdler) X(KickWarning) X(KilledBy) X(Kismet_ClientPlaySound) X(Kismet_ClientStopSound) \
    X(Landed) X(LayoutPlayers) X(LevelStreamingStatusChanged) X(LimitViewRotation) X(Login) X(LongFall) X(LostChild) \
    X(MatineeCancelled) X(MayFall) X(MessagePlayer) X(ModifyVelocity) X(MoverFinished) X(MoveUnreachable) X(NotifyBump) \
    X(NotifyConnectionLost) X(NotifyCoverAdjusted) X(NotifyDirectorControl) X(NotifyFallingHitWall) X(NotifyHeadVolumeChange) \
    X(NotifyHitWall) X(NotifyJumpApex) X(NotifyLanded) X(NotifyLoadedWorld) X(NotifyMissedJump) X(NotifyPhysicsVolumeChange) \
    X(NotifyPostLanded) X(NotReachableBy) X(OnAnimEnd) X(OnAnimPlay) X(OnlineSession_EndMatch) X(OnlineSession_EndSession) \
    X(OnlineSession_StartMatch) X(OnSetMaterial) X(OnStatsReadComplete) X(OnStatsWriteComplete) X(OutsideWorldBounds) \
    X(OverRotated) X(PawnEnteredVolume) X(PawnLeavingVolume) X(PhysicsChangedFor) X(PhysicsVolumeChange) X(PlayActorFaceFXAnim) \
    X(PlayerTick) X(PlayFootStepSound) X(Possess) X(PostBeginPlay) X(PostCommitMapChange) X(PostInitAnimTree) X(PostLogin) \
    X(PostRender) X(PostSeamlessTravel) X(PostTouch) X(PreBeginPlay) X(PreClientTravel) X(PreCommitMapChange) X(PreLogin) \
    X(PreRender) X(ProcessActorSetVolume) X(RanInto) X(RatePickup) X(ReceivedPlayer) X(ReceiveLocalizedMessage) \
    X(RecoverFromBadStateCode) X(RemovePlayer) X(ReplicatedEvent) X(ResetCameraMode) X(RigidBodyCollision) X(RootMotionExtracted) \
    X(RootMotionModeChanged) X(SeeMonster) X(SeePlayer) X(SendClientAdjustment) X(ServerMutePlayer) X(ServerNotifyLoadedWorld) \
    X(ServerTravel) X(ServerUnmutePlayer) X(ServerUpdateLevelVisibility) X(ServerValidationResponse) X(SetAnimPosition) \
    X(SetAnimWeights) X(SetContentInterface) X(SetDisabled) X(SetGameInterface) X(SetGameType) X(SetInitialState) X(SetPickupMesh) \
    X(SetPlayerInterface) X(SetPlayerInterfaceEx) X(SetPlayerName) X(SetProgressMessage) X(SetProgressTime) X(SetSlotEnabled) \
    X(SetStatsInterface) X(SetSystemInterface) X(SetupSpecialPathAbilities) X(SetVoiceInterface) X(SetWalking) X(SpawnedByKismet) \
    X(SpawnPlayerCamera) X(SpecialCost) X(SpecialHandling) X(StartCrouch) X(StartDriving) X(StopActorFaceFXAnim) X(StopDriving) \
    X(StopFiring) X(SuggestMovePreparation) X(TakeDamage) X(TeamMessage) X(Tick) X(Timer) X(TornOff) X(Touch) X(UnClaim) \
    X(UnClaimSlot) X(UnPossess) X(UnTouch) X(Update) X(UpdateCamera) X(SetTeam) X(Activated) X(CheckLogins) X(Deactivated) \
    X(IsValidLevelSequenceObject) X(IsValidUISequenceObject) X(RegisterEvent) X(Toggled) X(OnSystemFinished) X(SetTemplate) \
    X(Notify) X(OnBecomeRelevant) X(OnCeaseRelevant) X(OnInit) X(OnSetSkeletalMesh) X(ActivateState) X(AddedChild) \
    X(CalculateInputMask) X(DeactivateState) X(DisablePlayerInput) X(EnablePlayerInput) X(GetDefaultStyle) X(GetSceneInputMode) \
    X(Initialized) X(IsStateAllowed) X(LogDockingStack) X(NotifyActiveSkinChanged) X(NotifyPositionChanged) X(OnActivate) \
    X(OnCreate) X(OnDeactivate) X(OnInitialize) X(OnInputKey) X(OnSceneActivated) X(OnSceneDeactivated) X(OnValueChanged) \
    X(OutputText) X(PlayerInput) X(PostInitialize) X(RemovedChild) X(RemovedFromParent) X(SceneActivated) X(SceneDeactivated) \
    X(SetInputMask) X(SetVisibility) X(CreateGame) X(GenerateFillerData) X(GenerateScriptMarkupString) X(GetCustomPropertyValue) \
    X(GetSearchResultFromIndex) X(GetSupportedScriptFields) X(IsProviderDisabled) X(IsValidDataSourceClass) \
    X(NotifyPropertyChanged) X(OnButtonClicked) X(OnButtonDragged) X(OnButtonReleased) X(OnDataProviderPropertyChange) \
    X(OnProcessInputEvent) X(OnRefreshDataFieldValue) X(OnRefreshDataStore) X(OnRegister) X(OnScrollActivity) X(OnSubmitSelection) \
    X(OnSubmitText) X(OnUnregister) X(ProviderClientBound) X(ProviderClientUnbound) X(ProviderInstanceBound) \
    X(ProviderInstanceUnbound) X(RefreshStats) X(RefreshSubscribers) X(RegisterDelegates) X(Registered) X(SaveProfileData) \
    X(ShowGamercard) X(ShowHostGamercard) X(SubmitGameSearch) X(SubscriberAttached) X(SubscriberDetached) X(Unregistered) \
    X(ClearDelegate) X(GetLoginStatus) X(GetNATType) X(GetPrivilegeLevel) X(JoinOnlineGame) X(ReadKeyboardInput) \
    X(RegisterDelegate) X(SelectDevice) X(ShouldAlwaysInstance) X(ShowUI)

#define X(name) extern FName ENGINE_##name;
ENGINE_NAMES(X)
#undef X

void RegisterEngineNames();
