// script natives: they read their parameters and call the method.
#include "EngineClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 82298c88
void UActorComponent::execSetComponentRBFixed(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bFixed);
    P_FINISH;
    SetComponentRBFixed(bFixed);
}

// 822a46d8
void UAdvancedReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822e6018
void UAudioComponent::execSetWaveParameter(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(inName);
    P_GET_OBJECT(USoundNodeWave, inWave);
    P_FINISH;
    SetWaveParameter(inName, inWave);
}

// 822e5f38
void UAudioComponent::execSetFloatParameter(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(inName);
    P_GET_FLOAT(inFloat);
    P_FINISH;
    SetFloatParameter(inName, inFloat);
}

// 822e5ec8
void UAudioComponent::execStop(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Stop();
}

// 822e5e58
void UAudioComponent::execPlay(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Play();
}

// 822a43a8
void UCeilingReachSpec::execAdjustedCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_OBJECT(ANavigationPoint, anchor);
    P_GET_OBJECT(ANavigationPoint, goal);
    P_GET_INT(cost);
    P_FINISH;
    *static_cast<INT*>(Result) = AdjustedCostFor(p, anchor, goal, cost);
}

// 822a46d8
void UCeilingReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a46d8
void UCoverSlipReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a1f00
void UFaceFXAsset::execUnmountFaceFXAnimSet(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UFaceFXAnimSet, animSet);
    P_FINISH;
    UnmountFaceFXAnimSet(animSet);
}

// 822a1e60
void UFaceFXAsset::execMountFaceFXAnimSet(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UFaceFXAnimSet, animSet);
    P_FINISH;
    MountFaceFXAnimSet(animSet);
}

// 822a43a8
void UFloorToCeilingReachSpec::execAdjustedCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_OBJECT(ANavigationPoint, anchor);
    P_GET_OBJECT(ANavigationPoint, goal);
    P_GET_INT(cost);
    P_FINISH;
    *static_cast<INT*>(Result) = AdjustedCostFor(p, anchor, goal, cost);
}

// 822a46d8
void UFloorToCeilingReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a1b88
void UFont::execGetScalingFactor(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(heightTest);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetScalingFactor(heightTest);
}

// 822a1ad0
void UFont::execGetResolutionPageIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(heightTest);
    P_FINISH;
    *static_cast<INT*>(Result) = GetResolutionPageIndex(heightTest);
}

// 822a46d8
void UForcedReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a46d8
void ULadderReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a46d8
void UMantleReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 82298b20
void UMeshComponent::execSetMaterial(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(skinIndex);
    P_GET_OBJECT(UMaterialInstance, material);
    P_FINISH;
    SetMaterial(skinIndex, material);
}

// 823ffbf8
void UMeshComponent::execGetMaterial(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(skinIndex);
    P_FINISH;
    *static_cast<class UMaterialInstance**>(Result) = GetElementMaterial(skinIndex);
}

// 822a0b08
void UMultiFont::execGetResolutionTestTableIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(heightTest);
    P_FINISH;
    *static_cast<INT*>(Result) = GetResolutionTestTableIndex(heightTest);
}

// 822a0690
void UOnlineProfileSettings::execSetDefaultVersionNumber(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetDefaultVersionNumber();
}

// 822a0600
void UOnlineProfileSettings::execGetVersionNumber(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetVersionNumber();
}

// 822a0580
void UOnlineProfileSettings::execAppendVersionToSettings(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    AppendVersionToSettings();
}

// 8224ac20
void UOnlineProfileSettings::execAppendVersionToReadIds(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    AppendVersionToReadIds();
}

// 8224aba0
void UOnlineProfileSettings::execSetToDefaults(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SetToDefaults();
}

// 822a0498
void UOnlineProfileSettings::execSetProfileSettingValueInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_INT(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetProfileSettingValueInt(profileSettingId, value);
}

// 822a03b0
void UOnlineProfileSettings::execSetProfileSettingValueId(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_INT(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetProfileSettingValueId(profileSettingId, value);
}

// 822a0278
void UOnlineProfileSettings::execGetProfileSettingValueFloat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_FLOAT_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValueFloat(profileSettingId, *value);
}

// 822a0148
void UOnlineProfileSettings::execGetProfileSettingValueInt(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_INT_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValueInt(profileSettingId, *value);
}

// 822a0018
void UOnlineProfileSettings::execGetProfileSettingValueId(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_INT_REF(valueId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValueId(profileSettingId, *valueId);
}

// 8229faa8
void UOnlineProfileSettings::execGetProfileSettingValues(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_REF(TArray<FName>, values, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValues(profileSettingId, *values);
}

// 8229f9e8
void UOnlineProfileSettings::execGetProfileSettingValueName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_FINISH;
    *static_cast<FName*>(Result) = GetProfileSettingValueName(profileSettingId);
}

// 821da340
void UOnlineProfileSettings::execIsProfileSettingIdMapped(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsProfileSettingIdMapped(profileSettingId);
}

// 8229f7c8
void UOnlineProfileSettings::execGetProfileSettingName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_FINISH;
    *static_cast<FName*>(Result) = GetProfileSettingName(profileSettingId);
}

// 8229f698
void UOnlineProfileSettings::execGetProfileSettingId(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(profileSettingName);
    P_GET_INT_REF(profileSettingId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingId(profileSettingName, *profileSettingId);
}

// 8229f7c8
void UOnlineStats::execGetViewName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(viewId);
    P_FINISH;
    *static_cast<FName*>(Result) = GetViewName(viewId);
}

// 8229f698
void UOnlineStats::execGetViewId(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(viewName);
    P_GET_INT_REF(viewId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetViewId(viewName, *viewId);
}

// 8229f5a8
void UOnlineStatsWrite::execDecrementIntStat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_GET_OPTX(INT, decBy, 1);
    P_FINISH;
    DecrementIntStat(statId, decBy);
}

// 8229f4b0
void UOnlineStatsWrite::execDecrementFloatStat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_GET_OPTX(FLOAT, decBy, 1.0f);
    P_FINISH;
    DecrementFloatStat(statId, decBy);
}

// 8229f3c0
void UOnlineStatsWrite::execIncrementIntStat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_GET_OPTX(INT, incBy, 1);
    P_FINISH;
    IncrementIntStat(statId, incBy);
}

// 8229f2c8
void UOnlineStatsWrite::execIncrementFloatStat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_GET_OPTX(FLOAT, incBy, 1.0f);
    P_FINISH;
    IncrementFloatStat(statId, incBy);
}

// 8229f1e8
void UOnlineStatsWrite::execSetIntStat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_GET_INT(value);
    P_FINISH;
    SetIntStat(statId, value);
}

// 8229f100
void UOnlineStatsWrite::execSetFloatStat(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_GET_FLOAT(value);
    P_FINISH;
    SetFloatStat(statId, value);
}

// 8229f040
void UOnlineStatsWrite::execGetStatName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(statId);
    P_FINISH;
    *static_cast<FName*>(Result) = GetStatName(statId);
}

// 8229ef10
void UOnlineStatsWrite::execGetStatId(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(statName);
    P_GET_INT_REF(statId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetStatId(statName, *statId);
}

// 823fee88
void UPrimitiveComponent::execSetViewOwnerDepthPriorityGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewUseViewOwnerDepthPriorityGroup);
    P_GET_BYTE(newViewOwnerDepthPriorityGroup);
    P_FINISH;
    SetViewOwnerDepthPriorityGroup(bNewUseViewOwnerDepthPriorityGroup, newViewOwnerDepthPriorityGroup);
}

// 823fedc8
void UPrimitiveComponent::execSetDepthPriorityGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(newDepthPriorityGroup);
    P_FINISH;
    SetDepthPriorityGroup(newDepthPriorityGroup);
}

// 823fecd8
void UPrimitiveComponent::execSetLightingChannels(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FLightingChannelContainer, newLightingChannels);
    P_FINISH;
    SetLightingChannels(newLightingChannels);
}

// 823febe0
void UPrimitiveComponent::execSetLightEnvironment(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ULightEnvironmentComponent, newLightEnvironment);
    P_FINISH;
    SetLightEnvironment(newLightEnvironment);
}

// 823feae8
void UPrimitiveComponent::execSetShadowParent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UPrimitiveComponent, newShadowParent);
    P_FINISH;
    SetShadowParent(newShadowParent);
}

// 823fe870
void UPrimitiveComponent::execSetOnlyOwnerSee(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewOnlyOwnerSee);
    P_FINISH;
    SetOnlyOwnerSee(bNewOnlyOwnerSee);
}

// 823fe788
void UPrimitiveComponent::execSetOwnerNoSee(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewOwnerNoSee);
    P_FINISH;
    SetOwnerNoSee(bNewOwnerNoSee);
}

// 823fe958
void UPrimitiveComponent::execSetHidden(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(newHidden);
    P_FINISH;
    SetHidden(newHidden);
}

// 82414b88
void UPrimitiveComponent::execGetRootBodyInstance(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<class URB_BodyInstance**>(Result) = GetRootBodyInstance();
}

// 82414a68
void UPrimitiveComponent::execSetNotifyRigidBodyCollision(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewNotifyRigidBodyCollision);
    P_FINISH;
    SetNotifyRigidBodyCollision(bNewNotifyRigidBodyCollision);
}

// 82414810
void UPrimitiveComponent::execSetRigidBodyIgnorePawns(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewRigidBodyIgnorePawns);
    P_FINISH;
    SetRigidBodyIgnorePawns(bNewRigidBodyIgnorePawns);
}

// 82414580
void UPrimitiveComponent::execSetBlockRigidBody(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewBlockRigidBody);
    P_FINISH;
    SetBlockRigidBody(bNewBlockRigidBody);
}

// 82414410
void UPrimitiveComponent::execWakeRigidBody(FFrame& Stack, RESULT_DECL)
{
    P_GET_OPTX(FName, boneName, {});
    P_FINISH;
    WakeRigidBody(boneName);
}

// 82415120
void UPrimitiveComponent::execSetRBPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newPos);
    P_GET_OPTX(FName, boneName, {});
    P_FINISH;
    SetRBPosition(newPos, boneName);
}

// 82414ec8
void UPrimitiveComponent::execSetRBAngularVelocity(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newAngVel);
    P_GET_UBOOL_OPTX(bAddToCurrent, 0);
    P_FINISH;
    SetRBAngularVelocity(newAngVel, bAddToCurrent);
}

// 82414cf8
void UPrimitiveComponent::execSetRBLinearVelocity(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newVel);
    P_GET_UBOOL_OPTX(bAddToCurrent, 0);
    P_FINISH;
    SetRBLinearVelocity(newVel, bAddToCurrent);
}

// 82415a98
void UPrimitiveComponent::execAddRadialForce(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, origin);
    P_GET_FLOAT(radius);
    P_GET_FLOAT(strength);
    P_GET_BYTE(falloff);
    P_FINISH;
    AddRadialForce(origin, radius, strength, falloff);
}

// 82415828
void UPrimitiveComponent::execAddRadialImpulse(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, origin);
    P_GET_FLOAT(radius);
    P_GET_FLOAT(strength);
    P_GET_BYTE(falloff);
    P_GET_UBOOL_OPTX(bVelChange, 0);
    P_FINISH;
    AddRadialImpulse(origin, radius, strength, falloff, bVelChange);
}

// 822a46d8
void UProscribedReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a43a8
void UReachSpec::execAdjustedCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_GET_OBJECT(ANavigationPoint, anchor);
    P_GET_OBJECT(ANavigationPoint, goal);
    P_GET_INT(cost);
    P_FINISH;
    *static_cast<INT*>(Result) = AdjustedCostFor(p, anchor, goal, cost);
}

// 822a46d8
void UReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 8229c5d0
void USettings::execUpdateProperties(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<FSettingsProperty>, props, {});
    P_GET_UBOOL_OPTX(bShouldAddIfMissing, 1);
    P_FINISH;
    UpdateProperties(*props, bShouldAddIfMissing);
}

// 8229c478
void USettings::execUpdateStringSettings(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<FLocalizedStringSetting>, settings, {});
    P_GET_UBOOL_OPTX(bShouldAddIfMissing, 1);
    P_FINISH;
    UpdateStringSettings(*settings, bShouldAddIfMissing);
}

// 8229c3c8
void USettings::execGetPropertyType(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_FINISH;
    *static_cast<BYTE*>(Result) = GetPropertyType(propertyId);
}

// 8229c028
void USettings::execGetIntProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_GET_INT_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetIntProperty(propertyId, *value);
}

// 8229bf48
void USettings::execSetIntProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_GET_INT(value);
    P_FINISH;
    SetIntProperty(propertyId, value);
}

// 8229be10
void USettings::execGetFloatProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_GET_FLOAT_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetFloatProperty(propertyId, *value);
}

// 8229bd28
void USettings::execSetFloatProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_GET_FLOAT(value);
    P_FINISH;
    SetFloatProperty(propertyId, value);
}

// 8229b928
void USettings::execGetPropertyName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_FINISH;
    *static_cast<FName*>(Result) = GetPropertyName(propertyId);
}

// 8229b7f8
void USettings::execGetPropertyId(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(propertyName);
    P_GET_INT_REF(propertyId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetPropertyId(propertyName, *propertyId);
}

// 8229b5c8
void USettings::execGetStringSettingValueNameByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(stringSettingName);
    P_FINISH;
    *static_cast<FName*>(Result) = GetStringSettingValueNameByName(stringSettingName);
}

// 8229b4d0
void USettings::execGetStringSettingValueName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(stringSettingId);
    P_GET_INT(valueIndex);
    P_FINISH;
    *static_cast<FName*>(Result) = GetStringSettingValueName(stringSettingId, valueIndex);
}

// 8229b420
void USettings::execIsWildcardStringSetting(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(stringSettingId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = IsWildcardStringSetting(stringSettingId);
}

// 8229b360
void USettings::execGetStringSettingName(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(stringSettingId);
    P_FINISH;
    *static_cast<FName*>(Result) = GetStringSettingName(stringSettingId);
}

// 8229b230
void USettings::execGetStringSettingId(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(stringSettingName);
    P_GET_INT_REF(stringSettingId);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetStringSettingId(stringSettingName, *stringSettingId);
}

// 8229b100
void USettings::execGetStringSettingValueByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(stringSettingName);
    P_GET_INT_REF(valueIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetStringSettingValueByName(stringSettingName, *valueIndex);
}

// 8229afd8
void USettings::execSetStringSettingValueByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(stringSettingName);
    P_GET_INT(valueIndex);
    P_GET_UBOOL(bShouldAutoAdd);
    P_FINISH;
    SetStringSettingValueByName(stringSettingName, valueIndex, bShouldAutoAdd);
}

// 8229ae98
void USettings::execGetStringSettingValueNames(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(stringSettingId);
    P_GET_REF(TArray<FName>, values, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetStringSettingValueNames(stringSettingId, *values);
}

// 8229ad68
void USettings::execGetStringSettingValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(stringSettingId);
    P_GET_INT_REF(valueIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetStringSettingValue(stringSettingId, *valueIndex);
}

// 8229ac40
void USettings::execSetStringSettingValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(stringSettingId);
    P_GET_INT(valueIndex);
    P_GET_UBOOL(bShouldAutoAdd);
    P_FINISH;
    SetStringSettingValue(stringSettingId, valueIndex, bShouldAutoAdd);
}

// 825108f8
void USkeletalMeshComponent::execUpdateRBBonesFromSpaceBases(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bMoveUnfixedBodies);
    P_GET_UBOOL(bTeleport);
    P_FINISH;
    UpdateRBBonesFromSpaceBases(bMoveUnfixedBodies, bTeleport);
}

// 82417550
void USkeletalMeshComponent::execSetHasPhysicsAssetInstance(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bHasInstance);
    P_FINISH;
    SetHasPhysicsAssetInstance(bHasInstance);
}

// 82417d48
void USkeletalMeshComponent::execSetClothExternalForce(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, inForce);
    P_FINISH;
    SetClothExternalForce(inForce);
}

// 82417c38
void USkeletalMeshComponent::execUpdateClothParams(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    UpdateClothParams();
}

// 82299b00
void USoundCue::execGetCueDuration(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetCueDuration();
}

// 82452330
void UStaticMeshComponent::execSetStaticMesh(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UStaticMesh, newMesh);
    P_FINISH;
    SetStaticMesh(newMesh);
}

// 822a46d8
void USwatTurnReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a46d8
void UTeleportReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822a46d8
void UWallTransReachSpec::execCostFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APawn, p);
    P_FINISH;
    *static_cast<INT*>(Result) = CostFor(p);
}

// 822477b0
void UPhysicsAssetInstance::execGetTotalMassBelowBone(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(inBoneName);
    P_GET_OBJECT(UPhysicsAsset, inAsset);
    P_GET_OBJECT(USkeletalMesh, inSkelMesh);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetTotalMassBelowBone(inBoneName, inAsset, inSkelMesh);
}

// 82248d08
void URB_BodyInstance::execSetBlockRigidBody(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewBlockRigidBody);
    P_FINISH;
    SetBlockRigidBody(bNewBlockRigidBody);
}

// 82248c28
void URB_BodyInstance::execSetBoneSpringTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FMatrix, inBoneTarget, {});
    P_FINISH;
    SetBoneSpringTarget(*inBoneTarget);
}

// 82248ae0
void URB_BodyInstance::execSetBoneSpringParams(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(inLinearSpring);
    P_GET_FLOAT(inLinearDamping);
    P_GET_FLOAT(inAngularSpring);
    P_GET_FLOAT(inAngularDamping);
    P_FINISH;
    SetBoneSpringParams(inLinearSpring, inLinearDamping, inAngularSpring, inAngularDamping);
}

// 82248970
void URB_BodyInstance::execEnableBoneSpring(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bInEnableLinear);
    P_GET_UBOOL(bInEnableAngular);
    P_GET_REF(FMatrix, inBoneTarget, {});
    P_FINISH;
    EnableBoneSpring(bInEnableLinear, bInEnableAngular, *inBoneTarget);
}

// 822488c0
void URB_BodyInstance::execSetOnlyCollideWithPawns(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewOnlyPawns);
    P_FINISH;
    SetOnlyCollideWithPawns(bNewOnlyPawns);
}

// 82248810
void URB_BodyInstance::execSetFixed(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewFixed);
    P_FINISH;
    SetFixed(bNewFixed);
}

// 82249898
void URB_ConstraintInstance::execSetAngularDOFLimitScale(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(inSwing1LimitScale);
    P_GET_FLOAT(inSwing2LimitScale);
    P_GET_FLOAT(inTwistLimitScale);
    P_GET_OBJECT(USkeletalMeshComponent, skelMeshComp);
    P_FINISH;
    SetAngularDOFLimitScale(inSwing1LimitScale, inSwing2LimitScale, inTwistLimitScale, skelMeshComp);
}

// 82249788
void URB_ConstraintInstance::execSetAngularDriveParams(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(inSpring);
    P_GET_FLOAT(inDamping);
    P_GET_FLOAT(inForceLimit);
    P_FINISH;
    SetAngularDriveParams(inSpring, inDamping, inForceLimit);
}

// 822496e8
void URB_ConstraintInstance::execSetAngularVelocityTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, inVelTarget);
    P_FINISH;
    SetAngularVelocityTarget(inVelTarget);
}

// 82249650
void URB_ConstraintInstance::execSetAngularPositionTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, inPosTarget);
    P_FINISH;
    SetAngularPositionTarget(inPosTarget);
}

// 82249540
void URB_ConstraintInstance::execSetLinearDriveParams(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(inSpring);
    P_GET_FLOAT(inDamping);
    P_GET_FLOAT(inForceLimit);
    P_FINISH;
    SetLinearDriveParams(inSpring, inDamping, inForceLimit);
}

// 822494a0
void URB_ConstraintInstance::execSetLinearVelocityTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, inVelTarget);
    P_FINISH;
    SetLinearVelocityTarget(inVelTarget);
}

// 82249400
void URB_ConstraintInstance::execSetLinearPositionTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, inPosTarget);
    P_FINISH;
    SetLinearPositionTarget(inPosTarget);
}

// 82249308
void URB_ConstraintInstance::execSetAngularVelocityDrive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnableSwingDrive);
    P_GET_UBOOL(bEnableTwistDrive);
    P_FINISH;
    SetAngularVelocityDrive(bEnableSwingDrive, bEnableTwistDrive);
}

// 82249210
void URB_ConstraintInstance::execSetAngularPositionDrive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnableSwingDrive);
    P_GET_UBOOL(bEnableTwistDrive);
    P_FINISH;
    SetAngularPositionDrive(bEnableSwingDrive, bEnableTwistDrive);
}

// 822490d0
void URB_ConstraintInstance::execSetLinearVelocityDrive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnableXDrive);
    P_GET_UBOOL(bEnableYDrive);
    P_GET_UBOOL(bEnableZDrive);
    P_FINISH;
    SetLinearVelocityDrive(bEnableXDrive, bEnableYDrive, bEnableZDrive);
}

// 82248f90
void URB_ConstraintInstance::execSetLinearPositionDrive(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bEnableXDrive);
    P_GET_UBOOL(bEnableYDrive);
    P_GET_UBOOL(bEnableZDrive);
    P_FINISH;
    SetLinearPositionDrive(bEnableXDrive, bEnableYDrive, bEnableZDrive);
}

// 82248ef8
void URB_ConstraintInstance::execGetConstraintLocation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FVector*>(Result) = GetConstraintLocation();
}

// 82246458
void URB_Handle::execGetOrientation(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FQuat*>(Result) = GetOrientation();
}

// 822463b0
void URB_Handle::execSetOrientation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FQuat, newOrientation);
    P_FINISH;
    SetOrientation(newOrientation);
}

// 822462c8
void URB_Handle::execSetSmoothLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newLocation);
    P_GET_FLOAT(moveTime);
    P_FINISH;
    SetSmoothLocation(newLocation, moveTime);
}

// 82246220
void URB_Handle::execSetLocation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, newLocation);
    P_FINISH;
    SetLocation(newLocation);
}

// 8224ac20
void URB_Handle::execReleaseComponent(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ReleaseComponent();
}

// 822460c0
void URB_Handle::execGrabComponent(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UPrimitiveComponent, component);
    P_GET_NAME(inBoneName);
    P_GET_STRUCT(FVector, grabLocation);
    P_GET_UBOOL(bConstrainRotation);
    P_FINISH;
    GrabComponent(component, inBoneName, grabLocation, bConstrainRotation);
}

// 82245ed8
void URB_RadialImpulseComponent::execFireImpulse(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, origin);
    P_FINISH;
    FireImpulse(origin);
}

// 8224ac20
void URB_Spring::execClear(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Clear();
}

// 82246648
void URB_Spring::execSetComponents(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UPrimitiveComponent, inComponent1);
    P_GET_NAME(inBoneName1);
    P_GET_STRUCT(FVector, position1);
    P_GET_OBJECT(UPrimitiveComponent, inComponent2);
    P_GET_NAME(inBoneName2);
    P_GET_STRUCT(FVector, position2);
    P_FINISH;
    SetComponents(inComponent1, inBoneName1, position1, inComponent2, inBoneName2, position2);
}

// 8224b8b0
void USeqAct_CrossFadeMusicTracks::execStopAllMusicManagerSounds(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    StopAllMusicManagerSounds();
}

// 8224cd88
void USeqAct_Interp::execAddPlayerToDirectorTracks(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(APlayerController, PC);
    P_FINISH;
    AddPlayerToDirectorTracks(PC);
}

// 8224cc88
void USeqAct_Interp::execSetPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newPosition);
    P_GET_UBOOL_OPTX(bJump, 0);
    P_FINISH;
    SetPosition(newPosition, bJump);
}

// 8224c320
void USeqAct_Latent::execAbortFor(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, latentActor);
    P_FINISH;
    AbortFor(latentActor);
}

// 8234e678
void USeqEvent_Touch::execCheckTouchActivate(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, inOriginator);
    P_GET_OBJECT(AActor, inInstigator);
    P_GET_UBOOL_OPTX(bTest, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = CheckTouchActivate(inOriginator, inInstigator, bTest);
}

// 8224ac20
void USequenceOp::execPublishLinkedVariableValues(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    PublishLinkedVariableValues();
}

// 8224aba0
void USequenceOp::execPopulateLinkedVariableValues(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    PopulateLinkedVariableValues();
}

// 8224aa10
void USequenceOp::execGetLinkedObjects(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<class USequenceObject*>, out_Objects, {});
    P_GET_OPTX(class UClass*, objectType, {});
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_FINISH;
    GetLinkedObjects(*out_Objects, objectType, bRecurse);
}

// 8224a948
void USequenceOp::execHasLinkedOps(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bConsiderInputLinks, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasLinkedOps(bConsiderInputLinks);
}

// 82256e20
void UParticleSystem::execSetLODDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(LODLevelIndex);
    P_GET_FLOAT(inDistance);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetLODDistance(LODLevelIndex, inDistance);
}

// 82256d78
void UParticleSystem::execSetCurrentLODMethod(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(inMethod);
    P_FINISH;
    SetCurrentLODMethod(inMethod);
}

// 82256cc8
void UParticleSystem::execGetLODDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(LODLevelIndex);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetLODDistance(LODLevelIndex);
}

// 82256c38
void UParticleSystem::execGetLODLevelCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetLODLevelCount();
}

// 82256ba8
void UParticleSystem::execGetCurrentLODMethod(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<BYTE*>(Result) = GetCurrentLODMethod();
}

// 82258540
void UParticleSystemComponent::execSetActorParameter(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_OBJECT(AActor, param);
    P_FINISH;
    SetActorParameter(parameterName, param);
}

// 82258460
void UParticleSystemComponent::execSetColorParameter(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_STRUCT(FColor, param);
    P_FINISH;
    SetColorParameter(parameterName, param);
}

// 82258378
void UParticleSystemComponent::execSetVectorParameter(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_STRUCT(FVector, param);
    P_FINISH;
    SetVectorParameter(parameterName, param);
}

// 82258290
void UParticleSystemComponent::execSetFloatParameter(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_FLOAT(param);
    P_FINISH;
    SetFloatParameter(parameterName, param);
}

// 82258200
void UParticleSystemComponent::execGetEditorLODLevel(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetEditorLODLevel();
}

// 82258170
void UParticleSystemComponent::execGetLODLevel(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetLODLevel();
}

// 822580c8
void UParticleSystemComponent::execSetEditorLODLevel(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(inLODLevel);
    P_FINISH;
    SetEditorLODLevel(inLODLevel);
}

// 82258020
void UParticleSystemComponent::execSetLODLevel(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(inLODLevel);
    P_FINISH;
    SetLODLevel(inLODLevel);
}

// 82257f08
void UParticleSystemComponent::execSetBeamTargetStrength(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_FLOAT(newTargetStrength);
    P_GET_INT(targetIndex);
    P_FINISH;
    SetBeamTargetStrength(emitterIndex, newTargetStrength, targetIndex);
}

// 82257df0
void UParticleSystemComponent::execSetBeamTargetTangent(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_STRUCT(FVector, newTangentPoint);
    P_GET_INT(targetIndex);
    P_FINISH;
    SetBeamTargetTangent(emitterIndex, newTangentPoint, targetIndex);
}

// 82257cd8
void UParticleSystemComponent::execSetBeamTargetPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_STRUCT(FVector, newTargetPoint);
    P_GET_INT(targetIndex);
    P_FINISH;
    SetBeamTargetPoint(emitterIndex, newTargetPoint, targetIndex);
}

// 82257bc0
void UParticleSystemComponent::execSetBeamSourceStrength(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_FLOAT(newSourceStrength);
    P_GET_INT(sourceIndex);
    P_FINISH;
    SetBeamSourceStrength(emitterIndex, newSourceStrength, sourceIndex);
}

// 82257aa8
void UParticleSystemComponent::execSetBeamSourceTangent(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_STRUCT(FVector, newTangentPoint);
    P_GET_INT(sourceIndex);
    P_FINISH;
    SetBeamSourceTangent(emitterIndex, newTangentPoint, sourceIndex);
}

// 82257990
void UParticleSystemComponent::execSetBeamSourcePoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_STRUCT(FVector, newSourcePoint);
    P_GET_INT(sourceIndex);
    P_FINISH;
    SetBeamSourcePoint(emitterIndex, newSourcePoint, sourceIndex);
}

// 822578a8
void UParticleSystemComponent::execSetBeamDistance(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_FLOAT(distance);
    P_FINISH;
    SetBeamDistance(emitterIndex, distance);
}

// 822577c8
void UParticleSystemComponent::execSetBeamEndPoint(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_STRUCT(FVector, newEndPoint);
    P_FINISH;
    SetBeamEndPoint(emitterIndex, newEndPoint);
}

// 822576e0
void UParticleSystemComponent::execSetBeamTessellationFactor(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_FLOAT(newFactor);
    P_FINISH;
    SetBeamTessellationFactor(emitterIndex, newFactor);
}

// 82257600
void UParticleSystemComponent::execSetBeamType(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_INT(newMethod);
    P_FINISH;
    SetBeamType(emitterIndex, newMethod);
}

// 821d63d0
void UParticleSystemComponent::execRewindEmitterInstances(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    RewindEmitterInstances();
}

// 82257558
void UParticleSystemComponent::execRewindEmitterInstance(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_FINISH;
    RewindEmitterInstance(emitterIndex);
}

// 82257468
void UParticleSystemComponent::execSetKillOnCompleted(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_UBOOL(bKill);
    P_FINISH;
    SetKillOnCompleted(emitterIndex, bKill);
}

// 82257378
void UParticleSystemComponent::execSetKillOnDeactivate(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(emitterIndex);
    P_GET_UBOOL(bKill);
    P_FINISH;
    SetKillOnDeactivate(emitterIndex, bKill);
}

// 822571d0
void UParticleSystemComponent::execKillParticlesForced(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    KillParticlesForced();
}

// 82257160
void UParticleSystemComponent::execDeactivateSystem(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    DeactivateSystem();
}

// 822570f0
void UParticleSystemComponent::execActivateSystem(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ActivateSystem();
}

// 82257050
void UParticleSystemComponent::execSetTemplate(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UParticleSystem, newTemplate);
    P_FINISH;
    SetTemplate(newTemplate);
}

// 822647d8
void UDecalComponent::execDisconnectFromManager(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    DisconnectFromManager();
}

// 82264758
void UDecalComponent::execConnectToManager(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    ConnectToManager();
}

// 822646c8
void UDecalComponent::execGetManager(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<class UDecalManager**>(Result) = GetManager();
}

// 82264f40
void UDecalManager::execDisconnect(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UDecalComponent, inDecalComponent);
    P_FINISH;
    Disconnect(inDecalComponent);
}

// 82264e98
void UDecalManager::execConnect(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UDecalComponent, inDecalComponent);
    P_FINISH;
    Connect(inDecalComponent);
}

// 82265a78
void UDataStoreClient::execFindPlayerDataStoreIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(ULocalPlayer, playerOwner);
    P_FINISH;
    *static_cast<INT*>(Result) = FindPlayerDataStoreIndex(playerOwner);
}

// 82265950
void UDataStoreClient::execGetAvailableDataStores(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScene, currentScene);
    P_GET_REF(TArray<class UUIDataStore*>, out_DataStores, {});
    P_FINISH;
    GetAvailableDataStores(currentScene, *out_DataStores);
}

// 822658a8
void UDataStoreClient::execUnregisterDataStore(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIDataStore, dataStore);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = UnregisterDataStore(dataStore);
}

// 822657c0
void UDataStoreClient::execRegisterDataStore(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIDataStore, dataStore);
    P_GET_OPTX(class ULocalPlayer*, playerOwner, {});
    P_FINISH;
    *static_cast<UBOOL*>(Result) = RegisterDataStore(dataStore, playerOwner);
}

// 82265718
void UDataStoreClient::execCreateDataStore(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, dataStoreClass);
    P_FINISH;
    *static_cast<class UUIDataStore**>(Result) = CreateDataStore(dataStoreClass);
}

// 82265628
void UDataStoreClient::execFindDataStore(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(dataStoreTag);
    P_GET_OPTX(class ULocalPlayer*, playerOwner, {});
    P_FINISH;
    *static_cast<class UUIDataStore**>(Result) = FindDataStore(dataStoreTag, playerOwner);
}

// 822604f8
void UInteraction::execInit(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Init();
}

// 822eff20
void UInteraction::execInputAxis(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(controllerId);
    P_GET_NAME(key);
    P_GET_FLOAT(delta);
    P_GET_FLOAT(deltaTime);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = InputAxis(controllerId, key, delta, deltaTime);
}

// 822efdb8
void UInteraction::execInputKey(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(controllerId);
    P_GET_NAME(key);
    P_GET_BYTE(eventType);
    P_GET_OPTX(FLOAT, amountDepressed, 1.0f);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = InputKey(controllerId, key, eventType, amountDepressed);
}

// 8229feb8
void UOnlineProfileSettings::execSetProfileSettingValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_STR_REF(newValue);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetProfileSettingValue(profileSettingId, *newValue);
}

// 8229fd50
void UOnlineProfileSettings::execSetProfileSettingValueByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(profileSettingName);
    P_GET_STR_REF(newValue);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetProfileSettingValueByName(profileSettingName, *newValue);
}

// 8229fbe8
void UOnlineProfileSettings::execGetProfileSettingValueByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(profileSettingName);
    P_GET_STR_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValueByName(profileSettingName, *value);
}

// 8229f888
void UOnlineProfileSettings::execGetProfileSettingValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(profileSettingId);
    P_GET_STR_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetProfileSettingValue(profileSettingId, *value);
}

// 82415210
void UPrimitiveComponent::execSetRBRotation(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FRotator, newRot);
    P_GET_OPTX(FName, boneName, {});
    P_FINISH;
    SetRBRotation(newRot, boneName);
}

// 8229c268
void USettings::execGetStringProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_GET_STR_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetStringProperty(propertyId, *value);
}

// 8229c158
void USettings::execSetStringProperty(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_GET_STR(value);
    P_FINISH;
    SetStringProperty(propertyId, value);
}

// 8229bbc0
void USettings::execSetPropertyFromStringByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(propertyName);
    P_GET_STR_REF(newValue);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetPropertyFromStringByName(propertyName, *newValue);
}

// 8229bad0
void USettings::execGetPropertyAsStringByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(propertyName);
    P_FINISH;
    *static_cast<FString*>(Result) = GetPropertyAsStringByName(propertyName);
}

// 8229b9e8
void USettings::execGetPropertyAsString(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(propertyId);
    P_FINISH;
    *static_cast<FString*>(Result) = GetPropertyAsString(propertyId);
}

// 8229b690
void USettings::execSetStringSettingValueFromStringByName(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(stringSettingName);
    P_GET_STR_REF(newValue);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SetStringSettingValueFromStringByName(stringSettingName, *newValue);
}

// 822a1650
void UGameViewportClient::execGetViewportSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(FVector2D, out_ViewportSize, {});
    P_FINISH;
    GetViewportSize(*out_ViewportSize);
}

// 822a1530
void UGameViewportClient::execConsoleCommand(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(command);
    P_FINISH;
    *static_cast<FString*>(Result) = ConsoleCommand(command);
}

// 822a0fb0
void ULocalPlayer::execSendSplitJoin(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    SendSplitJoin();
}

// 822a0e28
void ULocalPlayer::execSpawnPlayActor(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(URL);
    P_GET_STR_REF(outError);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = SpawnPlayActor(URL, *outError);
}

// 82299920
void UTextureMovie::execStop(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Stop();
}

// 822998a0
void UTextureMovie::execPause(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Pause();
}

// 82299820
void UTextureMovie::execPlay(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    Play();
}

// 822700c0
void UGameUISceneClient::execFindSceneByTag(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(sceneTag);
    P_GET_OPTX(class ULocalPlayer*, sceneOwner, {});
    P_FINISH;
    *static_cast<class UUIScene**>(Result) = FindSceneByTag(sceneTag, sceneOwner);
}

// 8226ffa0
void UGameUISceneClient::execCreateTransientWidget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, widgetClass);
    P_GET_NAME(widgetTag);
    P_GET_OPTX(class UUIObject*, owner, {});
    P_FINISH;
    *static_cast<class UUIObject**>(Result) = CreateTransientWidget(widgetClass, widgetTag, owner);
}
