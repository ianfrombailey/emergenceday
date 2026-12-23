// script natives: they read their parameters and call the method.
#include "EngineClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 822a78a0
void AActor::execGetTargetLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(class AActor*, requestedBy, {});
    P_FINISH;
    *static_cast<FVector*>(Result) = GetTargetLocation(requestedBy);
}

// 822a7820
void AActor::execIsPlayerOwned(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsControlledByPlayer();
}

// 822a7790
void AActor::execGetGravityZ(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetGravityZ();
}

// 821da610
void AActor::execGetDestination(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AController, c);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetDestination(c);
}

// 822a69e8
void AActor::execGetBoundingCylinder(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT_REF(collisionRadius);
    P_GET_FLOAT_REF(collisionHeight);
    P_FINISH;
    GetBoundingCylinder(*collisionRadius, *collisionHeight);
}

// 822a6790
void AActor::execContainsPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, spot);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ContainsPoint(spot);
}

// 822a63e8
void AActor::execAttachComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UActorComponent, newComponent);
    P_FINISH;
    AttachComponent(newComponent);
}

// 822a52d8
void AActor::execSetForcedInitialReplicatedProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UProperty, propToReplicate);
    P_GET_UBOOL(bAdd);
    P_FINISH;
    SetForcedInitialReplicatedProperty(propToReplicate, bAdd);
}

// 822a5258
void AActor::execFindBase(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    FindBase();
}

// 822a51b8
void AActor::execSetOwner(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, newOwner);
    P_FINISH;
    SetOwner(newOwner);
}

// 822a5128
void AActor::execGetTerminalVelocity(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetTerminalVelocity();
}

// 822a5088
void AActor::execAutonomousPhysics(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(deltaSeconds);
    P_FINISH;
    AutonomousPhysics(deltaSeconds);
}

// 822a4fe0
void AActor::execSetRelativeLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newLocation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetRelativeLocation(newLocation);
}

// 822a4a50
void AActor::execSetCollisionSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newRadius);
    P_GET_FLOAT(newHeight);
    P_FINISH;
    SetCollisionSize(newRadius, newHeight);
}

// 822a45f0
void ACamera::execSetViewTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, newViewTarget);
    P_GET_OPTX(FLOAT, transitionTime, 0.f);
    P_FINISH;
    SetViewTarget(newViewTarget, transitionTime);
}

// 822a2e10
void ACoverGroup::execToggleGroup(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ToggleGroup();
}

// 822a2e90
void ACoverGroup::execDisableGroup(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    DisableGroup();
}

// 822a2d90
void ACoverGroup::execEnableGroup(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    EnableGroup();
}

// 822a2d10
void ACoverLink::execIsEnabled(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsEnabled();
}

// 822a2c20
void ACoverLink::execAutoAdjustSlot(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_UBOOL(bOnlyCheckLeans);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AutoAdjustSlot(slotIdx, bOnlyCheckLeans);
}

// 822a2af8
void ACoverLink::execGetSlotActions(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_REF(TArray<BYTE>, actions, {});
    P_FINISH;
    GetSlotActions(slotIdx, *actions);
}

// 823ac278
void ACoverLink::execHasFireLinkTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_STRUCT(FCoverInfo, chkCover);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasFireLinkTo(slotIdx, chkCover);
}

// 823ac068
void ACoverLink::execGetFireLinkTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_STRUCT(FCoverInfo, chkCover);
    P_GET_BYTE(type);
    P_GET_REF(TArray<BYTE>, actions, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetFireLinkTo(slotIdx, chkCover, type, *actions);
}

// 822a2a08
void ACoverLink::execIsRightEdgeSlot(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_UBOOL(bIgnoreLeans);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsRightEdgeSlot(slotIdx, bIgnoreLeans);
}

// 822a2918
void ACoverLink::execIsLeftEdgeSlot(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_UBOOL(bIgnoreLeans);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsLeftEdgeSlot(slotIdx, bIgnoreLeans);
}

// 822a2608
void ACoverLink::execFindSlots(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, checkLocation);
    P_GET_FLOAT(maxDistance);
    P_GET_INT_REF(leftSlotIdx);
    P_GET_INT_REF(rightSlotIdx);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = FindSlots(checkLocation, maxDistance, *leftSlotIdx, *rightSlotIdx);
}

// 822a2480
void ACoverLink::execIsValidClaim(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AController, chkClaim);
    P_GET_INT(slotIdx);
    P_GET_UBOOL_OPTX(bSkipTeamCheck, 0);
    P_GET_UBOOL_OPTX(bSkipOverlapCheck, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsValidClaim(chkClaim, slotIdx, bSkipTeamCheck, bSkipOverlapCheck);
}

// 822a23a8
void ACoverLink::execIsExposedTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_STRUCT(FCoverInfo, chkSlot);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsExposedTo(slotIdx, chkSlot);
}

// 822a2268
void ACoverLink::execGetSlotViewPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(slotIdx);
    P_GET_OPTX(BYTE, type, 0);
    P_GET_OPTX(BYTE, action, 0);
    P_FINISH;
    *static_cast<FVector*>(Result) = GetSlotViewPoint(slotIdx, type, action);
}

// 822a1fa0
void ADroppedPickup::execAddToNavigation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    AddToNavigation();
}

// 822a0710
void ANavigationPoint::execGetReachSpecTo(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ANavigationPoint, nav);
    P_FINISH;
    *static_cast<class UReachSpec**>(Result) = GetReachSpecTo(nav);
}

// 8229ee80
void APawn::execGetVehicleBase(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<class AVehicle**>(Result) = GetVehicleBase();
}

// 8229edf0
void APawn::execIsPlayerPawn(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsPlayerOwned();
}

// 8229ed70
void APawn::execIsLocallyControlled(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsLocallyControlled();
}

// 8229eae8
void APawn::execSetPushesRigidBodies(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(newPush);
    P_FINISH;
    SetPushesRigidBodies(newPush);
}

// 8229ea68
void APawn::execForceCrouch(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ForceCrouch();
}

// 8229e980
void APawn::execReachedPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, point);
    P_GET_OBJECT(AActor, newAnchor);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReachedPoint(point, newAnchor);
}

// 8229e8d0
void APawn::execReachedDestination(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, goal);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ReachedDestination(goal);
}

// 8229e630
void APawn::execSetAnchor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ANavigationPoint, newAnchor);
    P_FINISH;
    SetAnchor(newAnchor);
}

// 8229e500
void APawn::execIsInvisible(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsInvisible();
}

// 8229e450
void APawn::execIsValidTargetFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AController, c);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsValidTargetFor(c);
}

// 8229e2f0
void APawn::execSuggestJumpVelocity(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector, jumpVelocity, {});
    P_GET_STRUCT(FVector, destination);
    P_GET_STRUCT(FVector, start);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SuggestJumpVelocity(*jumpVelocity, destination, start);
}

// 8229e270
void APawn::execValidAnchor(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ValidAnchor();
}

// 822a7790
void APhysicsVolume::execGetGravityZ(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetGravityZ();
}

// 8229e1e0
void APlayerController::execIsShowingSubtitles(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsShowingSubtitles();
}

// 8229e120
void APlayerController::execSetShowSubtitles(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bValue);
    P_FINISH;
    SetShowSubtitles(bValue);
}

// 8229dd60
void APlayerController::execServerUpdateLevelVisibility(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(packageName);
    P_GET_UBOOL(bIsVisible);
    P_FINISH;
    ServerUpdateLevelVisibility(packageName, bIsVisible);
}

// 8229dbe8
void APlayerController::execClientUpdateLevelStreamingStatus(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(packageName);
    P_GET_UBOOL(bNewShouldBeLoaded);
    P_GET_UBOOL(bNewShouldBeVisible);
    P_GET_UBOOL(bNewShouldBlockOnLoad);
    P_FINISH;
    ClientUpdateLevelStreamingStatus(packageName, bNewShouldBeLoaded, bNewShouldBeVisible, bNewShouldBlockOnLoad);
}

// 8229db58
void APlayerController::execGetViewTarget(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<class AActor**>(Result) = GetViewTarget();
}

// 8229d9e0
void APlayerController::execHasClientLoadedCurrentWorld(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasClientLoadedCurrentWorld();
}

// 8229d940
void APlayerController::execServerNotifyLoadedWorld(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(worldPackageName);
    P_FINISH;
    ServerNotifyLoadedWorld(worldPackageName);
}

// 8229d898
void APlayerController::execFindStairRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(deltaTime);
    P_FINISH;
    *static_cast<INT*>(Result) = FindStairRotation(deltaTime);
}

// 8229d7f0
void APlayerController::execCheckSpeedHack(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(deltaTime);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CheckSpeedHack(deltaTime);
}

// 8229cb38
void APlayerReplicationInfo::execUpdatePing(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(timeStamp);
    P_FINISH;
    UpdatePing(timeStamp);
}

// 82299718
void AWorldInfo::execSetStandbyCheatDetection(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bShouldEnable);
    P_GET_OPTX(FLOAT, standbyTimeout, 1.0f);
    P_FINISH;
    SetStandbyCheatDetection(bShouldEnable, standbyTimeout);
}

// 822994b8
void AWorldInfo::execCommitMapChange(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bShouldSkipLevelStartupEvent, 0);
    P_GET_UBOOL_OPTX(bShouldSkipLevelBeginningEvent, 0);
    P_FINISH;
    CommitMapChange(bShouldSkipLevelStartupEvent, bShouldSkipLevelBeginningEvent);
}

// 82299110
void AWorldInfo::execNotifyMatchStarted(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bShouldActivateLevelStartupEvents, 1);
    P_GET_UBOOL_OPTX(bShouldActivateLevelBeginningEvents, 1);
    P_GET_UBOOL_OPTX(bShouldActivateLevelLoadedEvents, 0);
    P_FINISH;
    NotifyMatchStarted(bShouldActivateLevelStartupEvents, bShouldActivateLevelBeginningEvents, bShouldActivateLevelLoadedEvents);
}

// 822a7790
void AWorldInfo::execGetGravityZ(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetGravityZ();
}

// 822440e8
void ATerrain::execCalcLayerBounds(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    CalcLayerBounds();
}

// 822a2d90
void AKActorSpawnable::execResetComponents(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ResetComponents();
}

// 82244f58
void AKAsset::execSetAssetPhysicsState(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bWakeBodies);
    P_FINISH;
    SetAssetPhysicsState(bWakeBodies);
}

// 822a2d90
void AKAsset::execGetAssetPhysicsState(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    GetAssetPhysicsState();
}

// 82245418
void ARB_ConstraintActor::execSetDisableCollision(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(newDisableCollision);
    P_FINISH;
    SetDisableCollision(newDisableCollision);
}

// 82245828
void ARB_LineImpulseActor::execFireLineImpulse(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    FireLineImpulse();
}

// 8225faf0
void ASkeletalMeshActorMAT::execMAT_FinishAnimControl(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    MAT_FinishAnimControl();
}

// 8225fa38
void ASkeletalMeshActorMAT::execMAT_SetAnimWeights(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(TArray<FAnimSlotInfo>, slotInfos);
    P_FINISH;
    MAT_SetAnimWeights(slotInfos);
}

// 8225f898
void ASkeletalMeshActorMAT::execMAT_SetAnimPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(slotName);
    P_GET_INT(channelIndex);
    P_GET_NAME(inAnimSeqName);
    P_GET_FLOAT(inPosition);
    P_GET_UBOOL(bFireNotifies);
    P_FINISH;
    MAT_SetAnimPosition(slotName, channelIndex, inAnimSeqName, inPosition, bFireNotifies);
}

// 8225f7e0
void ASkeletalMeshActorMAT::execMAT_BeginAnimControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(TArray<class UAnimSet*>, inAnimSets);
    P_FINISH;
    MAT_BeginAnimControl(inAnimSets);
}

// 822a65e0
void AActor::execClampRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FRotator, out_Rot, {});
    P_GET_STRUCT(FRotator, rBase);
    P_GET_STRUCT(FRotator, rUpperLimits);
    P_GET_STRUCT(FRotator, rLowerLimits);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ClampRotation(*out_Rot, rBase, rUpperLimits, rLowerLimits);
}

// 822a6008
void AActor::execChartData(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(dataName);
    P_GET_FLOAT(dataValue);
    P_FINISH;
    ChartData(dataName, dataValue);
}

// 822a57f0
void AActor::execDrawDebugCoordinateSystem(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, axisLoc);
    P_GET_STRUCT(FRotator, axisRot);
    P_GET_FLOAT(scale);
    P_GET_UBOOL_OPTX(bPersistentLines, 0);
    P_FINISH;
    DrawDebugCoordinateSystem(axisLoc, axisRot, scale, bPersistentLines);
}

// 822a4f30
void AActor::execSetRelativeRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, newRotation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetRelativeRotation(newRotation);
}

// 822a4e80
void AActor::execSetRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, newRotation);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetRotation(newRotation);
}

// 822a4788
void AActor::execConsoleCommand(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(command);
    P_GET_UBOOL_OPTX(bWriteToLog, 1);
    P_FINISH;
    *static_cast<FString*>(Result) = ConsoleCommand(command, bWriteToLog);
}

// 822a44f8
void ACamera::execCheckViewTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FTViewTarget, VT, {});
    P_FINISH;
    CheckViewTarget(*VT);
}

// 822a18f0
void AGameInfo::execParseKillMessage(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(killerName);
    P_GET_STR(victimName);
    P_GET_STR(deathMessage);
    P_FINISH;
    *static_cast<FString*>(Result) = ParseKillMessage(killerName, victimName, deathMessage);
}

// 822a1828
void AGameInfo::execGetNetworkNumber(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = GetNetworkNumber();
}

// 8229ec38
void APawn::execTermRagdoll(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = TermRagdoll();
}

// 8229eba8
void APawn::execInitRagdoll(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = InitRagdoll();
}

// 8229da60
void APlayerController::execSetViewTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, newViewTarget);
    P_GET_OPTX(FLOAT, transitionTime, 0.f);
    P_FINISH;
    SetViewTarget(newViewTarget, transitionTime);
}

// 8229d710
void APlayerController::execServerValidationResponse(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(response);
    P_FINISH;
    ServerValidationResponse(response);
}

// 8229d630
void APlayerController::execClientValidate(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(c);
    P_FINISH;
    ClientValidate(c);
}

// 8229d548
void APlayerController::execSetAudioGroupVolume(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(groupName);
    P_GET_FLOAT(volume);
    P_FINISH;
    SetAudioGroupVolume(groupName, volume);
}

// 8229d488
void APlayerController::execSetAllowMatureLanguage(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bAllowMatureLanguge);
    P_FINISH;
    SetAllowMatureLanguage(bAllowMatureLanguge);
}

// 8229d3c0
void APlayerController::execPasteFromClipboard(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = PasteFromClipboard();
}

// 8229d2e0
void APlayerController::execCopyToClipboard(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(text);
    P_FINISH;
    CopyToClipboard(text);
}

// 8229d1d0
void APlayerController::execGetDefaultURL(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(option);
    P_FINISH;
    *static_cast<FString*>(Result) = GetDefaultURL(option);
}

// 8229d050
void APlayerController::execUpdateURL(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(newOption);
    P_GET_STR(newValue);
    P_GET_UBOOL(bSave1Default);
    P_FINISH;
    UpdateURL(newOption, newValue, bSave1Default);
}

// 8229cee8
void APlayerController::execClientTravel(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(URL);
    P_GET_BYTE(travelType);
    P_GET_UBOOL_OPTX(bSeamless, 0);
    P_FINISH;
    ClientTravel(URL, travelType, bSeamless);
}

// 822a78a0
void AVehicle::execGetTargetLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(class AActor*, requestedBy, {});
    P_FINISH;
    *static_cast<FVector*>(Result) = GetTargetLocation(requestedBy);
}

// 822995d0
void AWorldInfo::execSeamlessTravel(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(URL);
    P_FINISH;
    SeamlessTravel(URL);
}

// 82299048
void AWorldInfo::execGetAddressURL(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = GetAddressURL();
}

// 822a1828
void AWorldInfo::execGetLocalURL(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FString*>(Result) = GetLocalURL();
}

// 82245388
void ASVehicle::execHasWheelsOnGround(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasWheelsOnGround();
}

// 82245270
void ASVehicle::execInitVehicleRagdoll(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USkeletalMesh, ragdollMesh);
    P_GET_OBJECT(UPhysicsAsset, ragdollPhysAsset);
    P_GET_STRUCT(FVector, actorMove);
    P_FINISH;
    InitVehicleRagdoll(ragdollMesh, ragdollPhysAsset, actorMove);
}

// 822a4788
void APlayerController::execConsoleCommand(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(command);
    P_GET_UBOOL_OPTX(bWriteToLog, 1);
    P_FINISH;
    *static_cast<FString*>(Result) = ConsoleCommand(command, bWriteToLog);
}
