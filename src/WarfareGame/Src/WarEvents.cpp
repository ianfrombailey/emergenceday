// calls of the script events that native code of the game sends.
#include "WarfareGameClasses.h"
#include "WarfareGameNames.h"

FVector APawn::eventGetPawnViewLocation()
{
    struct {
        FVector ReturnValue;
    } parms = {{}};
    static const FName event(TEXT("GetPawnViewLocation"));
    ProcessEvent(FindFunctionChecked(event), &parms);
    return parms.ReturnValue;
}

UBOOL AWarAI_Drone::eventAddEnemy(APawn* NewEnemy, FName BroadcastSquad, UBOOL bForceNotice, UBOOL bSkipBroadcast)
{
    struct {
        APawn* NewEnemy;
        FName BroadcastSquad;
        UBOOL bForceNotice;
        UBOOL bSkipBroadcast;
        UBOOL ReturnValue;
    } parms = {NewEnemy, BroadcastSquad, bForceNotice, bSkipBroadcast, {}};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_AddEnemy), &parms);
    return parms.ReturnValue;
}

UBOOL AWarAI_Drone::eventCanRun2Cover()
{
    struct {
        UBOOL ReturnValue;
    } parms = {{}};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_CanRun2Cover), &parms);
    return parms.ReturnValue;
}

UBOOL AWarAI_Drone::eventGetCoverAction(const FCoverInfo& ChkCover, AActor* ChkTarget, BYTE Type, UBOOL bAnyAction, UBOOL bTest, FName DebugTag)
{
    struct {
        FCoverInfo ChkCover;
        AActor* ChkTarget;
        BYTE Type;
        UBOOL bAnyAction;
        UBOOL bTest;
        FName DebugTag;
        UBOOL ReturnValue;
    } parms = {ChkCover, ChkTarget, Type, bAnyAction, bTest, DebugTag, {}};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_GetCoverAction), &parms);
    return parms.ReturnValue;
}

FLOAT AWarAI_Drone::eventGetDistanceFromSquadLeader(const FVector& TestLocation)
{
    struct {
        FVector TestLocation;
        FLOAT ReturnValue;
    } parms = {TestLocation, {}};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_GetDistanceFromSquadLeader), &parms);
    return parms.ReturnValue;
}

void AWarAI_Drone::eventNotifyEnemyBecameVisible(INT EnemyIdx, FLOAT TimeSinceSeen)
{
    struct {
        INT EnemyIdx;
        FLOAT TimeSinceSeen;
    } parms = {EnemyIdx, TimeSinceSeen};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_NotifyEnemyBecameVisible), &parms);
}

void AWarAI_Drone::eventNotifyEnemyHeard(INT EnemyIdx, FName NoiseType)
{
    struct {
        INT EnemyIdx;
        FName NoiseType;
    } parms = {EnemyIdx, NoiseType};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_NotifyEnemyHeard), &parms);
}

void AWarAI_Drone::eventNotifyEnemySeen(INT EnemyIdx)
{
    struct {
        INT EnemyIdx;
    } parms = {EnemyIdx};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_NotifyEnemySeen), &parms);
}

void AWarAI_Drone::eventNotifyLostEnemyVisibility(INT EnemyIdx)
{
    struct {
        INT EnemyIdx;
    } parms = {EnemyIdx};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_NotifyLostEnemyVisibility), &parms);
}

FVector AWarPawn::eventGetPhysicalFireStartLoc(const FVector& FireOffset)
{
    struct {
        FVector FireOffset;
        FVector ReturnValue;
    } parms = {FireOffset, {}};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_GetPhysicalFireStartLoc), &parms);
    return parms.ReturnValue;
}

void AWarPawn::eventOn360AimingChangeNotify()
{
    ProcessEvent(FindFunctionChecked(WARFAREGAME_On360AimingChangeNotify), nullptr);
}

void AWarPawn::eventSetMirroredSide(UBOOL bDesiredMirrored)
{
    struct {
        UBOOL bDesiredMirrored;
    } parms = {bDesiredMirrored};
    ProcessEvent(FindFunctionChecked(WARFAREGAME_SetMirroredSide), &parms);
}
