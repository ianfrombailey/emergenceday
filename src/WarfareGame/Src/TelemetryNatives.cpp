// natives of the telemetry events. they read their parameters, the calls that sent them are empty in the shipped game.
#include "WarfareGameClasses.h"
#include "UnClass.h"
#include "UnScript.h"

// 821d8a18
void UVinceEvents::execPlayersScore(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_INT(deaths);
    P_GET_INT(score);
    P_FINISH;
}

// 821d8938
void UVinceEvents::execTargetInRange(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_FINISH;
}

// 821d8828
void UVinceEvents::execWeaponAmmoLevel(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_INT(ammo);
    P_FINISH;
}

// 821d8780
void UVinceEvents::execInALoadedLevel(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(levelloaded);
    P_FINISH;
}

// 821d7dc0
void UVinceEvents::execSpeechPlayed(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(cueName);
    P_FINISH;
}

// 821d85b0
void UVinceEvents::execRoundEnd(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STRUCT(FVinceMPDetails, details);
    P_GET_STRUCT(FVinceMPEndDetails, vend);
    P_FINISH;
}

// 821d8480
void UVinceEvents::execRoundStart(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STRUCT(FVinceMPDetails, details);
    P_FINISH;
}

// 821d8328
void UVinceEvents::execVinceTagEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(vinceTagID);
    P_GET_STR(vinceTagSummary);
    P_GET_INT(vinceTagType);
    P_FINISH;
}

// 821d8158
void UVinceEvents::execObjectUseEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(objName);
    P_GET_INT(success);
    P_FINISH;
}

// 821d7fb8
void UVinceEvents::execCOGPickupEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(cogID);
    P_FINISH;
}

// 821d7fb8
void UVinceEvents::execItemPickupEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(itemName);
    P_FINISH;
}

// 821d7dc0
void UVinceEvents::execYLookAtStartEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(itemName);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execYLookAtEndEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7dc0
void UVinceEvents::execMGSDebugMsg(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(msg);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execEvadeFromCoverEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execSwatTurnEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execCoverSlipEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execMantleEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execRoadieRunEndEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7fb8
void UVinceEvents::execExitVehicleEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(vehicle);
    P_FINISH;
}

// 821d7fb8
void UVinceEvents::execEnterVehicleEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(vehicle);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execExitAimModeEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execEnterAimModeEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d8158
void UVinceEvents::execReloadFailureEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(weapon_name);
    P_GET_INT(ammo);
    P_FINISH;
}

// 821d8158
void UVinceEvents::execReloadSuperSweetSpotSuccessEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(weapon_name);
    P_GET_INT(ammo);
    P_FINISH;
}

// 821d8158
void UVinceEvents::execReloadSweetSpotSuccessEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(weapon_name);
    P_GET_INT(ammo);
    P_FINISH;
}

// 821d8158
void UVinceEvents::execReloadNormalSuccessEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(weapon_name);
    P_GET_INT(ammo);
    P_FINISH;
}

// 821d8158
void UVinceEvents::execReloadAttemptEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(weapon_name);
    P_GET_INT(ammo);
    P_FINISH;
}

// 821d7e80
void UVinceEvents::execThrowGrenadeEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7c58
void UVinceEvents::execIssueSquadCommandEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_INT(squad_command);
    P_FINISH;
}

// 821d7c58
void UVinceEvents::execCreateCoverEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_INT(cover_type);
    P_FINISH;
}

// 821d7c58
void UVinceEvents::execExitCoverEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_INT(cover_type);
    P_FINISH;
}

// 821d7c58
void UVinceEvents::execEnterCoverEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_INT(cover_type);
    P_FINISH;
}

// 821d7a88
void UVinceEvents::execAchievementGained(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, playerInfo);
    P_GET_STRUCT(FVinceMPPlayerInfo, mp_playerInfo);
    P_GET_STRUCT(FVinceMPDetails, mp_details);
    P_GET_INT(achievement_id);
    P_FINISH;
}

// 821d7a88
void UVinceEvents::execStartCoop(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, playerInfo);
    P_GET_STRUCT(FVinceMPPlayerInfo, mp_playerInfo);
    P_GET_STRUCT(FVinceMPDetails, mp_details);
    P_GET_INT(is_host);
    P_FINISH;
}

// 821d76c0
void UVinceEvents::execExecutionEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, playerInfo);
    P_GET_STRUCT(FVinceMPPlayerInfo, mp_playerInfo);
    P_GET_STR(attacker_name);
    P_GET_STR(attacker_gamertag);
    P_GET_STR(target_name);
    P_GET_STR(target_gamertag);
    P_GET_STRUCT(FVincePlayerInfo, target_vpi);
    P_GET_STR(damage_type);
    P_GET_INT(death_type);
    P_FINISH;
}

// 821d7250
void UVinceEvents::execAttackEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(attacker_name);
    P_GET_STR(attacker_gamertag);
    P_GET_STR(target_name);
    P_GET_STR(target_gamertag);
    P_GET_UBOOL(target_dead);
    P_GET_STRUCT(FVincePlayerInfo, target_vpi);
    P_GET_INT(damage);
    P_GET_STR(damage_type);
    P_GET_STR(hit_location);
    P_FINISH;
}

// 821d7050
void UVinceEvents::execWeaponChangeEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(oldWeaponName);
    P_GET_STR(newWeaponName);
    P_FINISH;
}

// 821d6d88
void UVinceEvents::execPlayerExitedRevivingStateEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(reviver_name);
    P_GET_STR(reviver_gamertag);
    P_GET_STR(revivee_name);
    P_GET_STR(revivee_gamertag);
    P_FINISH;
}

// 821d6928
void UVinceEvents::execPlayerEnteredRevivingStateEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(attacker_name);
    P_GET_STR(attacker_gamertag);
    P_GET_FLOAT(attackerx);
    P_GET_FLOAT(attackery);
    P_GET_FLOAT(attackerz);
    P_GET_STR(target_name);
    P_GET_STR(target_gamertag);
    P_GET_INT(damage);
    P_GET_STR(damage_type);
    P_GET_STR(hit_location);
    P_FINISH;
}

// 821d8828
void UVinceEvents::execCameraInversionSet(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_INT(inverted);
    P_FINISH;
}

// 821d7fb8
void UVinceEvents::execDifficultySettingSet(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_STR(difficulty_setting);
    P_FINISH;
}

// 821d6790
void UVinceEvents::execCutSceneInterruptEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(cutscene_name);
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}

// 821d7c58
void UVinceEvents::execChoosePathEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_GET_INT(whichPath);
    P_FINISH;
}

// 821d6590
void UVinceEvents::execCheckpointEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(mapName);
    P_GET_STR(checkpoint_name);
    P_GET_STRUCT(FVincePlayerInfo, vpi);
    P_GET_STRUCT(FVinceMPPlayerInfo, vmpi);
    P_FINISH;
}
