// what controllers do every frame: sight checks, the input of local players and what a server checks about remote ones.
#include "PortStages.h"
#include "PortCensus.h"
#include "UnNavigation.h"

FLOAT DistributionRand();

constexpr INT TICK_PlayersOnly = 1; // the game stands still but for the players
constexpr INT TICK_All = 2;
constexpr FLOAT KickWarningTime = 10.f; // 82bb8440, a player is warned this long before the kick
constexpr FLOAT KickRetryTime = 3.f;

void AController::eventEnemyNotVisible()
{
    if (IsProbing(ENGINE_EnemyNotVisible))
        ProcessEvent(FindFunctionChecked(ENGINE_EnemyNotVisible), nullptr);
}

void APlayerController::eventInitInputSystem() { ProcessEvent(FindFunctionChecked(ENGINE_InitInputSystem), nullptr); }

void APlayerController::eventPlayerTick(FLOAT DeltaTime)
{
    if (IsProbing(ENGINE_PlayerTick))
        ProcessEvent(FindFunctionChecked(ENGINE_PlayerTick), &DeltaTime);
}

void APlayerController::eventKickWarning() { ProcessEvent(FindFunctionChecked(ENGINE_KickWarning), nullptr); }
void APlayerController::eventSendClientAdjustment() { ProcessEvent(FindFunctionChecked(ENGINE_SendClientAdjustment), nullptr); }
void AGameInfo::eventKickIdler(APlayerController* PC) { ProcessEvent(FindFunctionChecked(ENGINE_KickIdler), &PC); }

// 823d04c0
void UInteraction::Tick(FLOAT deltaTime)
{
    if (IsProbing(ENGINE_Tick))
        ProcessEvent(FindFunctionChecked(ENGINE_Tick), &deltaTime);
}

// 823cb2d8
UBOOL AController::Tick(FLOAT deltaSeconds, INT tickType)
{
    CENSUS_SCOPE("game/actors", "controllers ticked");
    STAGE_SCOPE("tick: controllers");
    bTicked = GWorld->Ticked;
    if (tickType == TICK_PlayersOnly || (Pawn && Pawn->bStasis && Pawn->InStasis()) || (bStasis && InStasis()))
        return 1;

    if (Role != ROLE_None)
        TickAuthoritative(deltaSeconds);
    if (Role == ROLE_Authority && tickType == TICK_All) {
        if (SightCounter < 0.f) {
            if (IsProbing(ENGINE_EnemyNotVisible) && Enemy && !LineOfSightTo(Enemy))
                eventEnemyNotVisible();
            // spreads the checks of the controllers over the frames
            SightCounter += 0.15f + 0.1f * DistributionRand();
        }
        SightCounter -= deltaSeconds;
        if (Pawn && !Pawn->bHidden && !Pawn->bAmbientCreature)
            ShowSelf();
    }
    if (Pawn)
        UpdatePawnRotation();
    return 1;
}

// whether the server lets the player stand around without an input
static UBOOL MayBeIdle(const APlayerController* player)
{
    const AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    const AGameInfo* const game = worldInfo->Game;
    const APlayerReplicationInfo* const info = player->PlayerReplicationInfo;
    if (player->Pawn && !(game && game->bKickLiveIdlers && player->Pawn->Physics == PHYS_Walking))
        return 1;
    if (!player->bShortConnectTimeOut || (info->bOnlySpectator && player->ViewTarget != player) || info->bOutOfLives || worldInfo->Pauser)
        return 1;
    if (game && (game->bWaitingToStartMatch || game->bGameEnded || game->NumPlayers < 2))
        return 1;
    return info->bAdmin;
}

// warns and kicks a player that did nothing for too long
static void CheckIdle(APlayerController* player)
{
    const AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    if (MayBeIdle(player)) {
        player->LastActiveTime = worldInfo->TimeSeconds;
        return;
    }
    AGameInfo* const game = worldInfo->Game;
    if (!(game->MaxIdleTime > 0.f) || !(worldInfo->TimeSeconds - player->LastActiveTime > game->MaxIdleTime - KickWarningTime))
        return;
    if (worldInfo->TimeSeconds - player->LastActiveTime > game->MaxIdleTime) {
        game->eventKickIdler(player);
        player->LastActiveTime = worldInfo->TimeSeconds - game->MaxIdleTime + KickRetryTime;
    } else {
        player->eventKickWarning();
    }
}

// moves the pawn on when no move came from the client for a while
static void CheckLostMoves(APlayerController* player, FLOAT deltaSeconds)
{
    APawn* const pawn = player->Pawn;
    if (!pawn || pawn->bDeleteMe || pawn->Physics == PHYS_None || pawn->Physics == PHYS_RigidBody)
        return;
    const AWorldInfo* const worldInfo = GWorld->GetWorldInfo();
    const FLOAT maxDelay = deltaSeconds + 0.06f >= 0.25f ? deltaSeconds + 0.06f : 0.25f;
    if (!(worldInfo->TimeSeconds - player->ServerTimeStamp > maxDelay) || player->ServerTimeStamp == 0.f)
        return;
    if (pawn->Velocity.X != 0.f || pawn->Velocity.Y != 0.f || pawn->Velocity.Z != 0.f)
        pawn->performPhysics(worldInfo->TimeSeconds - player->ServerTimeStamp);
    player->ServerTimeStamp = worldInfo->TimeSeconds;
    player->TimeMargin = 0.f;
    player->MaxTimeMargin = static_cast<AGameInfo*>(AGameInfo::StaticClass()->GetDefaultObject())->MaxTimeMargin;
}

// the server's side of a player on another machine
static void TickRemotePlayer(APlayerController* player, FLOAT deltaSeconds)
{
    if (player->PlayerReplicationInfo)
        CheckIdle(player);
    CheckLostMoves(player, deltaSeconds);

    if (player->ViewTarget != player->Pawn && player->ViewTarget) {
        if (APawn* const target = player->ViewTarget->GetAPawn()) {
            const AActor* source = target;
            if (target->Controller && target->Controller->GetAPlayerController())
                source = target->Controller;
            player->TargetViewRotation = source->Rotation;
            player->TargetEyeHeight = target->BaseEyeHeight;
        }
    }
    player->ProcessState(deltaSeconds);
    player->UpdateTimers(deltaSeconds);
    if (player->PendingAdjustment.TimeStamp > 0.f)
        player->eventSendClientAdjustment();
}

// gives 0 when the player was destroyed on the way
static UBOOL TickLocalPlayer(APlayerController* player, FLOAT deltaSeconds)
{
    if (!player->PlayerInput)
        player->eventInitInputSystem();
    for (INT i = 0; i < player->Interactions.Num(); i++)
        if (player->Interactions(i))
            player->Interactions(i)->Tick(deltaSeconds);
    if (player->PlayerInput)
        player->eventPlayerTick(deltaSeconds);
    // the second tick tells them that the input was used
    for (INT i = 0; i < player->Interactions.Num(); i++)
        if (player->Interactions(i))
            player->Interactions(i)->Tick(-1.f);

    player->ProcessState(deltaSeconds);
    player->UpdateTimers(deltaSeconds);
    if (player->bDeleteMe)
        return 0;
    if (player->Physics != PHYS_None && player->Role != ROLE_AutonomousProxy)
        player->performPhysics(deltaSeconds);
    if (player->ViewTarget != player->Pawn && player->ViewTarget)
        if (APawn* const target = player->ViewTarget->GetAPawn())
            player->SmoothTargetViewRotation(target, deltaSeconds);
    return 1;
}

// 823cb580
UBOOL APlayerController::Tick(FLOAT deltaSeconds, INT tickType)
{
    STAGE_SCOPE("tick: the player's controller");
    bTicked = GWorld->Ticked;
    GetViewTarget();
    if (RemoteRole == ROLE_AutonomousProxy && !IsLocalPlayerController())
        TickRemotePlayer(this, deltaSeconds);
    else if (Role != ROLE_None && !TickLocalPlayer(this, deltaSeconds))
        return 1;

    if (Role == ROLE_Authority && tickType == TICK_All) {
        if (SightCounter < 0.f)
            SightCounter += 0.2f;
        SightCounter -= deltaSeconds;
        if (Pawn && !Pawn->bHidden)
            ShowSelf();
    }
    return 1;
}

// follows the player that is watched: to its new pawn or to what it watches itself, and forgets it once it left
static void FollowRealViewTarget(APlayerController* player)
{
    const APlayerReplicationInfo* const watched = player->RealViewTarget;
    if (!watched || watched->bDeleteMe)
        return;
    AActor* const target = player->ViewTarget;
    if (target && !target->bDeleteMe && target->GetAPawn() && target->GetAPawn()->PlayerReplicationInfo == watched)
        return;
    AController* const controller = watched->Owner ? watched->Owner->GetAController() : nullptr;
    if (!controller) {
        player->RealViewTarget = nullptr;
        return;
    }
    const APlayerController* const other = controller->GetAPlayerController();
    if (other && other->ViewTarget && !other->ViewTarget->bDeleteMe)
        player->ChangeViewTarget(other->ViewTarget);
    else if (controller->Pawn)
        player->ChangeViewTarget(controller->Pawn);
}

// 8239a5c0: the target of the camera, the coming one first. without a camera a lost target is replaced by the pawn or the player
AActor* APlayerController::GetViewTarget()
{
    if (PlayerCamera) {
        if (PlayerCamera->PendingViewTarget.Target) {
            PlayerCamera->CheckViewTarget(PlayerCamera->PendingViewTarget);
            if (PlayerCamera->PendingViewTarget.Target)
                return PlayerCamera->PendingViewTarget.Target;
        }
        PlayerCamera->CheckViewTarget(PlayerCamera->ViewTarget);
        return PlayerCamera->ViewTarget.Target;
    }
    FollowRealViewTarget(this);
    if (!ViewTarget || ViewTarget->bDeleteMe) {
        const UBOOL bUsePawn = Pawn && !Pawn->bDeleteMe && !Pawn->bPendingDelete;
        ChangeViewTarget(bUsePawn ? static_cast<AActor*>(Pawn) : this);
    }
    return ViewTarget;
}
