// kismet actions of the menus: chapters, the map cycle, message boxes, leaderboards and search results.
#include <algorithm>
#include <cstdio>
#include <string>
#include "UnFullScreenMovie.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "WarUIScene.h"

namespace {

constexpr INT MaxCycleMaps = 64;
constexpr INT MapsPerSetting = 4;
constexpr INT PROFILE_MapCycle1 = 200;
constexpr INT PROFILE_MapCycleEnd = 216;
constexpr INT PROFILE_SelectedVersusMap = 307;
constexpr INT PROFILE_ChapterDifficulty = 301; // plus the number of the chapter
constexpr INT CONTEXT_Difficulty = 2;
constexpr INT CONTEXT_Act = 4;
constexpr INT CONTEXT_LeaderboardFilter = 3;
constexpr const TCHAR* StartupMovie = TEXT("Startup.sfd");

void ActivateOutput(USequenceOp* op, INT index)
{
    if (!op->OutputLinks(index).bDisabled)
        op->OutputLinks(index).bHasImpulse = 1;
}

template <class T>
T* FindStore(const TCHAR* name, ULocalPlayer* player = nullptr)
{
    const UGameUISceneClient* const scenes = GetSceneClient();
    return scenes ? Cast<T>(scenes->DataStoreManager->FindDataStore(FName(name), player)) : nullptr;
}

UUIDataStore_WarfareGameResource* FindResources() { return FindStore<UUIDataStore_WarfareGameResource>(TEXT("WarfareGameResources")); }

UWarProfileSettings* FindProfile(INT playerIndex, UUIDataProvider_OnlineProfileSettings** provider = nullptr)
{
    if (!GetSceneClient())
        return nullptr;
    const auto* const store = FindStore<UUIDataStore_OnlinePlayerData>(TEXT("OnlinePlayerData"), GEngine->GamePlayers(playerIndex));
    if (!store || !store->ProfileProvider)
        return nullptr;
    if (provider)
        *provider = store->ProfileProvider;
    return Cast<UWarProfileSettings>(store->ProfileProvider->Profile);
}

template <class T>
T* FindTarget(const USequenceAction* action)
{
    for (INT i = 0; i < action->Targets.Num(); i++)
        if (T* const target = Cast<T>(action->Targets(i)))
            return target;
    return nullptr;
}

INT GetControllerId(INT playerIndex)
{
    return GEngine && playerIndex >= 0 && playerIndex < GEngine->GamePlayers.Num() ? GEngine->GamePlayers(playerIndex)->ControllerId : -1;
}

UUIScene* FindScene(const TCHAR* name) { return GetSceneClient()->FindSceneByTag(FName(name), nullptr); }

void SetInputBlocked(UBOOL bBlock)
{
    if (GEngine && GEngine->GameViewport)
        if (UWarUIInteraction* const controller = Cast<UWarUIInteraction>(GEngine->GameViewport->UIController))
            controller->eventBlockUIInput(bBlock);
}

UBOOL ParseChapter(const TCHAR* text, INT& chapter)
{
    std::string narrow;
    for (; *text; text++)
        narrow += static_cast<char>(*text);
    return std::sscanf(narrow.c_str(), "LoadChapter=%i", &chapter) == 1;
}

// calls the function for all maps of the campaign, whatever the filter of the store is, until it gives 1
template <class F>
UBOOL ForEachCampaignMap(UUIDataStore_WarfareGameResource* resources, F&& function)
{
    const FName tag(TEXT("WarfareMaps"));
    const INT filter = resources->CurrentFilter;
    resources->CurrentFilter = -1;
    const INT count = resources->GetElementCount(tag);
    UBOOL isDone = 0;
    for (INT i = 0; i < count && !isDone; i++) {
        const FScriptInterface element = resources->GetElementCellValueProvider(tag, i);
        if (element.Object)
            if (UUIDataProvider_WarfareMaps* const map = Cast<UUIDataProvider_WarfareMaps>(element.Object))
                isDone = function(map, i);
    }
    resources->CurrentFilter = filter;
    return isDone;
}

struct FLabelField {
    const TCHAR* Label;
    const TCHAR* Field;
};

// fills the labels of a scene from the selected row of a list
template <INT N>
void SetLabelsFromList(const TCHAR* sceneName, UUIList* list, const FLabelField (&fields)[N])
{
    UUIScene* const scene = GetSceneClient() ? FindScene(sceneName) : nullptr;
    if (!scene || !list || !list->DataProvider.Object || !list->DataProvider.Interface || list->Index == -1)
        return;
    auto* const provider = static_cast<IUIListElementProvider*>(list->DataProvider.Interface);
    const FScriptInterface row = provider->GetElementCellValueProvider(list->DataSource.DataStoreField, list->Index);
    if (!row.Object || !row.Interface)
        return;
    auto* const cells = static_cast<IUIListElementCellProvider*>(row.Interface);
    for (const FLabelField& field : fields) {
        UUILabel* const label = Cast<UUILabel>(scene->FindChild(FName(field.Label), 1));
        if (!label)
            continue;
        FUIProviderFieldValue value = {};
        if (cells->GetCellFieldValue(FName(field.Field), list->Index, value, -1) == 1)
            label->SetDataStoreBinding(value.StringValue, -1);
    }
}

} // namespace

// 82188030
void UUIAction_SetAct::Activated()
{
    if (const auto* const store = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("COOP_GameSettings")))
        if (store->GameSettings)
            store->GameSettings->SetStringSettingValue(CONTEXT_Act, Act + 1, 0);
}

// 82188100: a chapter shows the medal of the hardest difficulty it was done on
void UUIAction_UpdateUnlockedChapters::Activated()
{
    UWarProfileSettings* const profile = FindProfile(0);
    UUIDataStore_WarfareGameResource* const resources = profile ? FindResources() : nullptr;
    if (!resources)
        return;
    ForEachCampaignMap(resources, [&](UUIDataProvider_WarfareMaps* map, INT index) -> UBOOL {
        map->bUnlocked = profile->IsChapterUnlocked(index);
        INT chapter;
        if (!ParseChapter(*map->ChapterPointID, chapter))
            return 0;
        // each difficulty has its own byte
        INT completed = 0;
        profile->GetProfileSettingValueInt(PROFILE_ChapterDifficulty + chapter, completed);
        map->CompleteImage = nullptr;
        for (INT difficulty = 2; difficulty >= 0; difficulty--) {
            if (0xff << (difficulty * 8) & completed) {
                map->CompleteImage = CompletedImages[difficulty];
                break;
            }
        }
        return 0;
    });
}

// 821883b0
void UUIAction_AddMapToCycle::Activated()
{
    UUIList* const list = FindTarget<UUIList>(this);
    UUIDataStore_WarfareGameResource* const resources = list ? FindResources() : nullptr;
    if (!resources || resources->MapCycle.Num() >= MaxCycleMaps)
        return;
    const INT index = list->Index;
    TArray<INT> elements;
    resources->GetListElements(FName(TEXT("WarfareVersusMaps")), elements);
    if (index < 0 || index >= elements.Num())
        return;
    resources->MapCycle.AddItem(elements(index));
    CallEvent(resources, TEXT("RefreshSubscribers"));
    if (elements.Num() > 1)
        list->SetIndex(index, 1, 0);
}

// 82188570
void UUIAction_RemoveMapFromCycle::Activated()
{
    UUIList* const list = FindTarget<UUIList>(this);
    UUIDataStore_WarfareGameResource* const resources = list ? FindResources() : nullptr;
    if (!resources)
        return;
    const INT index = list->Index;
    if (index < 0 || index >= resources->MapCycle.Num())
        return;
    if (bRemoveAll) {
        resources->MapCycle.Empty();
        list->RefreshSubscriberValue(-1);
        return;
    }
    resources->MapCycle.Remove(index);
    list->RefreshSubscriberValue(-1);
    list->SetIndex(index, 1, 0);
}

// 821887a0
void UUIAction_MoveCycleMap::Activated()
{
    UUIList* const list = FindTarget<UUIList>(this);
    UUIDataStore_WarfareGameResource* const resources = list ? FindResources() : nullptr;
    if (!resources)
        return;
    const INT index = list->Index;
    TArray<INT>& maps = resources->MapCycle;
    if (index < 0 || index >= maps.Num())
        return;
    const INT map = maps(index);
    INT target = index + MoveAmount;
    if (MoveAmount < 1) {
        target = std::max(target, 0);
        for (INT i = index - 1; i >= target; i--)
            maps(i + 1) = maps(i);
    } else {
        target = std::min(target, maps.Num() - 1);
        for (INT i = index + 1; i <= target; i++)
            maps(i - 1) = maps(i);
    }
    maps(target) = map;
    list->RefreshSubscriberValue(-1);
    list->SetIndex(index + MoveAmount, 1, 0);
}

// 82188988: a ranked match always has a map, the first of the cycle when none was chosen
void UUIAction_TransferVersusMap::Activated()
{
    Super::Activated();
    if (!GetSceneClient())
        return;
    UUIDataStore_WarfareGameResource* const resources = FindResources();
    UWarProfileSettings* const profile = FindProfile(PlayerIndex);
    const auto* const store = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings"));
    const UWarTDMSettings* const settings = store ? Cast<UWarTDMSettings>(store->GameSettings) : nullptr;
    if (!resources || !profile || !settings)
        return;
    if (bTransferToProfile) {
        profile->SetProfileSettingValueInt(PROFILE_SelectedVersusMap, resources->CurrentVersusMap);
        return;
    }
    INT& map = resources->CurrentVersusMap;
    profile->GetProfileSettingValueInt(PROFILE_SelectedVersusMap, map);
    if (map == -1 && settings->bUsesArbitration) {
        map = 0;
        if (profile->GetNumCycleMaps()) {
            const INT first = profile->GetCycleMapIndex(0);
            if (first != -1)
                map = first;
        }
    }
}

// 82188b80: the profile keeps four maps in a setting, a byte each. 0 is the end of the cycle.
void UUIAction_TransferMapCycle::Activated()
{
    UUIDataStore_WarfareGameResource* const resources = FindResources();
    UUIDataProvider_OnlineProfileSettings* provider = nullptr;
    UWarProfileSettings* const profile = resources ? FindProfile(PlayerIndex, &provider) : nullptr;
    if (!profile)
        return;
    TArray<INT>& maps = resources->MapCycle;
    if (!bTransferToProfile) {
        maps.Empty();
        for (INT id = PROFILE_MapCycle1; id < PROFILE_MapCycleEnd; id++) {
            INT packed = 0;
            if (!profile->GetProfileSettingValueInt(id, packed))
                return;
            for (INT shift = 0; shift < MapsPerSetting * 8; shift += 8) {
                const INT map = packed >> shift & 0xff;
                if (!map)
                    break;
                maps.AddItem(map - 1);
            }
        }
        return;
    }

    INT id = PROFILE_MapCycle1;
    INT packed = 0;
    for (INT i = 0; i < maps.Num(); i++) {
        const INT place = i % MapsPerSetting;
        packed |= static_cast<INT>((static_cast<DWORD>(maps(i) + 1) & 0xff) << (place * 8));
        if (place == MapsPerSetting - 1) {
            profile->SetProfileSettingValueInt(id++, packed);
            packed = 0;
        }
    }
    if (packed)
        profile->SetProfileSettingValueInt(id++, packed);
    while (id < PROFILE_MapCycleEnd)
        profile->SetProfileSettingValueInt(id++, 0);
    UBOOL isSaved = 0;
    CallEvent(provider, TEXT("SaveProfileData"), isSaved);
}

// 82188e50
void UUIAction_GetLoginStatus::Activated()
{
    INT output = 0;
    const INT controllerId = GetControllerId(PlayerID == -1 ? PlayerIndex : PlayerID);
    if (controllerId != -1) {
        struct {
            INT ControllerId;
            BYTE Result;
        } parms = {controllerId, LS_NotLoggedIn};
        CallEvent(this, TEXT("GetLoginStatus"), parms);
        if (parms.Result == LS_UsingLocalProfile)
            output = 1;
        else if (parms.Result == LS_LoggedIn)
            output = 2;
    }
    ActivateOutput(this, output);
    Super::Activated();
}

// 82188f48
void UUIAction_DisplayMessageBox::Activated()
{
    UGameUISceneClient* const scenes = GetSceneClient();
    bIsDone = 1;
    bMessageResult = 0;
    if (scenes && GetOwner() && scenes->OpenScene(MessageBoxScene, GetOwner()->GetPlayerOwner(PlayerIndex), &OpenedScene)) {
        if (UUIScene_Confirmation* scene = Cast<UUIScene_Confirmation>(OpenedScene)) {
            CallEvent(this, TEXT("SetupScene"), scene);
            bIsDone = 0;
        }
    }
    Super::Activated();
}

// 82189088: while the box is open the scene under it, the buttons and the game over picture are dimmed
UBOOL UUIAction_DisplayMessageBox::UpdateOp(FLOAT deltaTime)
{
    UGameUISceneClient* const scenes = GetSceneClient();
    const auto setOpacity = [scenes](INT index, FLOAT opacity) {
        for (INT i = 0; i < scenes->ActiveScenes.Num(); i++) {
            UUIScene* const scene = scenes->ActiveScenes(i);
            if (i == index || scene->SceneTag == FName(TEXT("ButtonBar")) || scene->SceneTag == FName(TEXT("GameoverBG")))
                scene->Opacity = opacity;
        }
    };
    if (!bIsDone) {
        if (scenes) {
            if (const UUIScene* const box = FindScene(TEXT("WarfareConfirmation"))) {
                const FLOAT shown = box->Opacity >= 0.f ? std::min(box->Opacity, 1.f) : 0.f;
                setOpacity(scenes->ActiveScenes.Num() - 2, (1.f - MinOpacity) * (1.f - shown) + MinOpacity);
            }
        }
        return bIsDone;
    }
    if (scenes) {
        if (OpenedScene) {
            scenes->CloseScene(OpenedScene);
            OpenedScene = nullptr;
        }
        setOpacity(scenes->ActiveScenes.Num() - 1, 1.f);
    }
    ActivateOutput(this, bMessageResult ? 1 : 0);
    return bIsDone;
}

// 821893b8: the button is there for players who are online when there is something to download, and pulses when that is new
void UUIAction_UpdateContentButton::Activated()
{
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->UIController)
        return;
    UDataStoreClient* const stores = GEngine->GameViewport->UIController->DataStoreManager;
    if (!stores || !GEngine->GamePlayers.Num())
        return;
    struct {
        INT ControllerId;
        BYTE Result;
    } parms = {GetControllerId(0), LS_NotLoggedIn};
    CallEvent(this, TEXT("GetLoginStatus"), parms);
    UUIScene* const bar = FindScene(TEXT("ButtonBar"));
    UUIPulseLabel* const label = bar ? Cast<UUIPulseLabel>(bar->FindChild(FName(TEXT("lblNewContent")), 1)) : nullptr;
    if (!label)
        return;
    if (parms.Result == LS_LoggedIn) {
        const auto* const store = Cast<UUIDataStore_OnlinePlayerData>(stores->FindDataStore(FName(TEXT("OnlinePlayerData")), GEngine->GamePlayers(0)));
        if (!store)
            return;
        if (store->NumTotalDownloads) {
            label->bPulse = store->NumNewDownloads > 0;
            label->bHidden = 0;
            return;
        }
    }
    label->bHidden = 1;
}

// 821895a8
void UUIAction_GetCharacterImage::Activated()
{
    Super::Activated();
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->UIController)
        return;
    UDataStoreClient* const stores = GEngine->GameViewport->UIController->DataStoreManager;
    const auto* const resources = stores
        ? Cast<UUIDataStore_WarfareGameResource>(stores->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr))
        : nullptr;
    if (!resources)
        return;
    TArray<UUIResourceDataProvider*> providers;
    resources->ListElementProviders.MultiFind(FName(TEXT("VersusCharacters")), providers);
    for (INT i = 0; i < providers.Num(); i++) {
        const auto* const character = Cast<UUIDataProvider_VersusCharacters>(providers(i));
        if (character && character->bCogCharacter == bCogCharacter && character->CharacterIndex == CharacterIndex) {
            ImageMarkup = character->ImageMarkup;
            DescriptionMarkup = character->DescriptionMarkup;
            break;
        }
    }
}

// 82189740
void UUIAction_FlashButton::Activated()
{
    Super::Activated();
    if (UUIScreenObject* const owner = GetOwner())
        owner->ActivateStateByClass(UUIState_Active::StaticClass(), PlayerIndex);
    WaitTime = FlashTime;
    SetInputBlocked(1);
}

// 82189810
UBOOL UUIAction_FlashButton::UpdateOp(FLOAT deltaTime)
{
    WaitTime -= deltaTime;
    if (WaitTime > 0.f)
        return 0;
    if (UUIScreenObject* const owner = GetOwner())
        owner->DeactivateStateByClass(UUIState_Active::StaticClass(), PlayerIndex);
    SetInputBlocked(0);
    return 1;
}

// 821898f0
void UUIAction_EnableOnFocus::Activated()
{
    Super::Activated();
    UUIScreenObject* const owner = GetOwner();
    UUIScene* const scene = owner ? owner->GetScene() : nullptr;
    if (!scene)
        return;
    const ULocalPlayer* player = scene->PlayerOwner;
    if (!player && GEngine && GEngine->GamePlayers.Num() > 0)
        player = GEngine->GamePlayers(0);
    if (UUIInteraction::GetPlayerIndex(player) != PlayerIndex)
        return;
    const UBOOL hasFocus = owner->HasActiveStateOfClass(UUIState_Focused::StaticClass(), PlayerIndex);
    for (INT i = 0; i < Targets.Num(); i++)
        if (UUIScreenObject* const target = Cast<UUIScreenObject>(Targets(i)))
            target->ActivateStateByClass(hasFocus ? UUIState_Enabled::StaticClass() : UUIState_Disabled::StaticClass(), 0);
}

// 82189a28
void UUIAction_ShowLeaderboardGamerCard::Activated()
{
    INT output = 0;
    const UUIList* const list = FindTarget<UUIList>(this);
    if (list && list->Index >= 0) {
        if (UUIDataStore_OnlineStats* const store = Cast<UUIDataStore_OnlineStats>(list->DataSource.ResolvedDataStore)) {
            struct {
                BYTE ControllerId;
                INT ListIndex;
                UBOOL Result;
            } parms = {static_cast<BYTE>(GetControllerId(PlayerIndex)), list->Index, 0};
            CallEvent(store, TEXT("ShowGamercard"), parms);
            output = parms.Result == 1 ? 1 : 0;
        }
    }
    ActivateOutput(this, output);
}

// 82189b60
void UUIAction_ActEnabled::Activated()
{
    Super::Activated();
    UWarProfileSettings* const profile = FindProfile(0);
    UUIDataStore_WarfareGameResource* const resources = profile ? FindResources() : nullptr;
    const UBOOL isEnabled = resources && ForEachCampaignMap(resources, [&](const UUIDataProvider_WarfareMaps* map, INT index) -> UBOOL {
        return map->Filter == ActNum && profile->IsChapterUnlocked(index);
    });
    ActivateOutput(this, isEnabled ? 0 : 1);
}

// 82189da8
void UUIAction_GoToHostMenu::Activated()
{
    Super::Activated();
    UGameUISceneClient* const scenes = GetSceneClient();
    if (!scenes || !GEngine->GamePlayers.Num())
        return;
    for (const TCHAR* const name : {TEXT("VersusQuickMatchResults"), TEXT("VersusFilter")})
        if (UUIScene* const scene = FindScene(name))
            scenes->CloseScene(scene);
    // lets what closing them started run at once
    if (GIsGame)
        for (INT i = 0; i < scenes->ActiveScenes.Num(); i++)
            if (const UUIComp_Event* const events = scenes->ActiveScenes(i)->EventProvider)
                if (events->EventContainer)
                    events->EventContainer->UpdateOp(0.f);
    if (GEngine->GamePlayers.Num())
        scenes->OpenScene(HostScene, GEngine->GamePlayers(0), nullptr);
}

// 82189f68
void UUIAction_FilterPlayerIndex::Activated()
{
    Super::Activated();
    ActivateOutput(this, PlayerIndex == PlayerIndexToMatch ? 0 : 1);
}

// 8218b578
void UUIAction_SetStatDetailLabels::Activated()
{
    static constexpr FLabelField Fields[] = {
        {TEXT("lblGamerTagValue"), TEXT("Player Nick")},
        {TEXT("lblKillsValue"), TEXT("Kills")},
        {TEXT("lblDeathsValue"), TEXT("Deaths")},
        {TEXT("lblMatchesPlayedValue"), TEXT("Matches Played")},
        {TEXT("lblMatchesWonValue"), TEXT("Matches Won")},
        {TEXT("lblMatchesLostValue"), TEXT("Matches Lost")},
        {TEXT("lblRoundsPlayedValue"), TEXT("Rounds Played")},
        {TEXT("lblRoundsWonValue"), TEXT("Rounds Won")},
        {TEXT("lblRoundsLostValue"), TEXT("Rounds Lost")},
        {TEXT("lblHeadshotsValue"), TEXT("Head Shots")},
        {TEXT("lblExecutionsValue"), TEXT("Executions")},
        {TEXT("lblChainsawKillsValue"), TEXT("Chainsaw Kills")},
        {TEXT("lblCurbstompKillsValue"), TEXT("Curb Stomp Kills")},
        {TEXT("lblRevivesValue"), TEXT("Revives")},
        {TEXT("lblKnockdownsValue"), TEXT("Knockdowns")},
        {TEXT("lblPointsValue"), TEXT("Points")},
        {TEXT("lblGrenadeTagsValue"), TEXT("Grenade Tag Kills")},
    };
    Super::Activated();
    SetLabelsFromList(TEXT("PlayerStatsDetails"), FindTarget<UUIList>(this), Fields);
}

// 8218b9b8
void UUIAction_SetQuickmatchLabels::Activated()
{
    static constexpr FLabelField Fields[] = {
        {TEXT("lblHostValue"), TEXT("OwningPlayerName")},
        {TEXT("lblPlayersValue"), TEXT("PlayerRatio")},
        {TEXT("lblMapValue"), TEXT("MapName")},
        {TEXT("lblMatchDurationValue"), TEXT("NumRoundsToWin")},
        {TEXT("lblGameModeValue"), TEXT("GameMode")},
        {TEXT("lblCustomizedValue"), TEXT("Customized")},
        {TEXT("lblFriendlyFireValue"), TEXT("FriendlyFire")},
    };
    Super::Activated();
    SetLabelsFromList(TEXT("VersusQuickMatchResults"), FindTarget<UUIList>(this), Fields);
}

// 8218bca0: selects the row of the player on a board that is centred on them
void UUIAction_SelectLeaderboardItem::Activated()
{
    constexpr INT FILTER_CenteredOnPlayer = 1;
    Super::Activated();
    UUIList* const list = FindTarget<UUIList>(this);
    if (!list || !list->DataProvider.Object || !list->DataProvider.Interface || list->Index == -1 || !GetSceneClient())
        return;
    auto* const store = FindStore<UWarLeaderboards_DataStore>(TEXT("WarLeaderboards"), GEngine->GamePlayers(0));
    INT filter;
    if (!store || !store->LeaderboardSettings || !store->LeaderboardSettings->GetStringSettingValue(CONTEXT_LeaderboardFilter, filter)
        || filter != FILTER_CenteredOnPlayer)
        return;
    struct {
        INT ControllerId;
        UWarLeaderboards_DataStore* Store;
        INT Result;
    } parms = {GetControllerId(PlayerIndex), store, 0};
    CallEvent(this, TEXT("FindPlayerResultIndex"), parms);
    if (parms.Result != -1)
        list->SetIndex(parms.Result, 1, 0);
}

// 8218be90
void UUIAction_SetDifficultyProperty::Activated()
{
    const auto* const store = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("COOP_GameSettings"));
    if (store && DifficultyLevel >= 0 && DifficultyLevel <= 2)
        Cast<UWarCoopGameSettings>(store->GameSettings)->SetStringSettingValue(CONTEXT_Difficulty, DifficultyLevel, 0);
}

// 8218bfc0
void UUIAction_StreamMap::Activated()
{
    if (!GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("")))
        GFullScreenMovie->GameThreadPlayMovie(MF_LoopedLoading, StartupMovie, 0);
    GEngine->SetClientTravel(*Printf(TEXT("WarGame_P?%s"), *Parameters), TRAVEL_Absolute);
}
