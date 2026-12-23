// what the scripts of a player ask for: travelling, streaming levels and the view.
#include "EngineNames.h"
#include "UnConfig.h"
#include "UnNavigation.h"

// 82395db0: false when a client moves faster than its clock allows
UBOOL APlayerController::CheckSpeedHack(FLOAT deltaTime)
{
    const AGameInfo* const game = static_cast<const AGameInfo*>(AGameInfo::StaticClass()->GetDefaultObject());
    constexpr FLOAT closeWatch = 0.1f; // the margin while somebody is suspected
    const FLOAT maxMargin = game->MaxTimeMargin;
    if (ServerTimeStamp <= 0.f || maxMargin <= 0.f)
        return 1;
    const FLOAT elapsed = GWorld->GetTimeSeconds() - ServerTimeStamp;
    if (elapsed > 0.3f) {
        TimeMargin = 0.f;
        MaxTimeMargin = maxMargin;
        return 1;
    }
    if (TimeMargin > MaxTimeMargin && MaxTimeMargin < 0.2f) {
        if (MaxTimeMargin == 0.f) {
            MaxTimeMargin = maxMargin;
            return 1;
        }
        if (Pawn)
            Pawn->Velocity = MakeVector(0.f, 0.f, 0.f);
        TimeMargin -= elapsed * 0.5f;
        MaxTimeMargin = MaxTimeMargin <= TimeMargin ? closeWatch : maxMargin;
        return 0;
    }

    if (TimeMargin < game->MinTimeMargin) {
        TimeMargin = game->MinTimeMargin * 0.7f;
    } else if (TimeMargin < -0.3f) {
        TimeMargin = TimeMargin + deltaTime - elapsed - 0.002f;
    } else {
        TimeMargin = TimeMargin + deltaTime - elapsed * game->TimeMarginSlack;
        if (TimeMargin > 0.f)
            TimeMargin -= 0.002f;
    }
    if (elapsed != 0.f)
        MaxTimeMargin = TimeMargin > MaxTimeMargin ? closeWatch : maxMargin;
    return 1;
}

// 82396620
void APlayerController::ClientUpdateLevelStreamingStatus(FName packageName, UBOOL bNewShouldBeLoaded, UBOOL bNewShouldBeVisible, UBOOL bNewShouldBlockOnLoad)
{
    UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    if (engine && engine->bShouldCommitPendingMapChange) {
        // it waits until the new map is there
        FLevelStreamingStatus status;
        status.PackageName = packageName;
        status.bShouldBeLoaded = bNewShouldBeLoaded;
        status.bShouldBeVisible = bNewShouldBeVisible;
        engine->PendingLevelStreamingStatusUpdates.AddItem(status);
        return;
    }
    if (packageName == NAME_None)
        return;
    TArray<ULevelStreaming*>& levels = GWorld->GetWorldInfo()->StreamingLevels;
    for (INT i = 0; i < levels.Num(); i++) {
        if (!levels(i) || levels(i)->PackageName != packageName)
            continue;
        ULevelStreamingKismet* const level = Cast<ULevelStreamingKismet>(levels(i));
        if (!level)
            return;
        level->bShouldBlockOnLoad = bNewShouldBlockOnLoad;
        level->bShouldBeLoaded = bNewShouldBeLoaded;
        level->bShouldBeVisible = bNewShouldBeVisible;
    }
}

// 82396980
FString APlayerController::GetDefaultURL(const FString& option)
{
    FURL url = DefaultURL();
    LoadURLConfig(url, TEXT("DefaultPlayer"), GGameIni);
    return FString(GetURLOption(url, *(option + TEXT("=")), TEXT("")));
}

// 823968a0
void APlayerController::UpdateURL(const FString& newOption, const FString& newValue, UBOOL bSave1Default)
{
    UGameEngine* const engine = Cast<UGameEngine>(GEngine);
    if (!engine)
        return;
    AddURLOption(engine->LastURL, *(newOption + TEXT("=") + *newValue));
    if (bSave1Default)
        SaveURLConfig(engine->LastURL, TEXT("DefaultPlayer"), *newOption, GGameIni);
}

void APlayerController::eventPreClientTravel()
{
    ProcessEvent(FindFunctionChecked(ENGINE_PreClientTravel), nullptr);
}

// 8236a1a0
void APlayerController::ClientTravel(const FString& URL, BYTE travelType, UBOOL bSeamless)
{
    eventPreClientTravel();
    if (bSeamless && travelType == TRAVEL_Relative)
        WorldInfo->SeamlessTravel(URL);
    else
        GEngine->SetClientTravel(*URL, travelType);
}

// 823967d8
void APlayerController::SetAllowMatureLanguage(UBOOL bAllowMatureLanguge)
{
    GEngine->bAllowMatureLanguage = bAllowMatureLanguge;
}

// 8239a800
void APlayerController::SetViewTarget(AActor* newViewTarget, FLOAT transitionTime)
{
    if (PlayerCamera) {
        PlayerCamera->SetViewTarget(newViewTarget, transitionTime);
        return;
    }
    if (!newViewTarget)
        newViewTarget = this;
    // the player behind it, to find the next pawn of the same one
    RealViewTarget = nullptr;
    if (newViewTarget != this && !(newViewTarget->GetAPawn() && newViewTarget == Pawn)) {
        if (AController* const controller = newViewTarget->GetAController())
            RealViewTarget = controller->PlayerReplicationInfo;
        else if (APawn* const pawn = newViewTarget->GetAPawn())
            RealViewTarget = pawn->PlayerReplicationInfo;
        else
            RealViewTarget = Cast<APlayerReplicationInfo>(newViewTarget);
    }
    ChangeViewTarget(newViewTarget);
    if (GWorld->GetWorldInfo()->NetMode != NM_Client)
        GetViewTarget();
    if (ViewTarget == this)
        RealViewTarget = nullptr;
}
