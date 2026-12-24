// kismet actions of the menus.
#include "Crt.h"
#include "EngineNames.h"
#include "UnAnimUnwritten.h"
#include "UnFullScreenMovie.h"
#include "UnOutputDevices.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "UnWorld.h"
#include "WarContent.h"
#include "WarUIScene.h"
#include "WarfareGameClasses.h"

#include <iterator>

namespace {

constexpr INT MaxLocalPlayers = 4;
constexpr INT MaxPrivateSlots = 8;
constexpr const TCHAR* StartupMovie = TEXT("Startup.sfd");

// settings of a versus game
enum {
    CONTEXT_FriendlyFire = 5,
    CONTEXT_Customized = 6,
    CONTEXT_Dedicated = 7,
    CONTEXT_BleedOutTime = 10,
    CONTEXT_RoundTime = 11,
    CONTEXT_VersusModes = 13,
    CONTEXT_GameMode = 0x800b,
    PROPERTY_SearchedVersusMode = 0x10000004,
    PROPERTY_SearchedMap = 0x10000005,
    PROPERTY_RoundsToWin = 0x10000006,
};
enum { CONTEXT_Yes = 1, CONTEXT_No = 2 };

// settings of the profile
enum {
    PROFILE_ControllerVibration = 1,
    PROFILE_YInversion = 2,
    PROFILE_ControllerSensitivity = 13,
    PROFILE_AutoLaunchDedicated = 131,
    PROFILE_NumPrivateSlots = 140,
    PROFILE_NumPublicSlots = 141,
    PROFILE_Dedicated = 142,
    PROFILE_FriendlyFire = 143,
    PROFILE_GameType = 144,
    PROFILE_RoundsToWin = 145,
    PROFILE_BleedOutDuration = 146,
    PROFILE_RoundDuration = 147,
    PROFILE_StartingMap = 148,
    PROFILE_ReplaceBoomShot = 300,
    PROFILE_ReplacePistol = 306,
    PROFILE_SelectedVersusMap = 307,
    PROFILE_SelectedDeviceId = 308,
};

void ActivateOutput(USequenceOp* op, INT index)
{
    if (!op->OutputLinks(index).bDisabled)
        op->OutputLinks(index).bHasImpulse = 1;
}

UBOOL IsYes(INT yes) { return yes ? CONTEXT_Yes : CONTEXT_No; }

AWorldInfo* GetWorldInfo() { return static_cast<AWorldInfo*>(GWorld->CurrentLevel->Actors(0)); }

UDataStoreClient* GetDataStores()
{
    const UGameUISceneClient* const scenes = GetSceneClient();
    return scenes ? scenes->DataStoreManager : nullptr;
}

template <class T>
T* FindStore(const TCHAR* name, ULocalPlayer* player = nullptr)
{
    UDataStoreClient* const stores = GetDataStores();
    return stores ? Cast<T>(stores->FindDataStore(FName(name), player)) : nullptr;
}

UUIDataStore_OnlinePlayerData* FindPlayerStore(INT playerIndex = 0)
{
    return FindStore<UUIDataStore_OnlinePlayerData>(TEXT("OnlinePlayerData"), GEngine->GamePlayers(playerIndex));
}

UWarProfileSettings* GetProfile(const UUIDataStore_OnlinePlayerData* store)
{
    return store ? Cast<UWarProfileSettings>(store->ProfileProvider->Profile) : nullptr;
}

UWarProfileSettings* FindProfile(INT playerIndex = 0) { return GetDataStores() ? GetProfile(FindPlayerStore(playerIndex)) : nullptr; }

ULocalPlayer* FindPlayerByControllerId(INT controllerId)
{
    struct {
        INT ControllerId;
        ULocalPlayer* Result;
    } parms = {controllerId, nullptr};
    CallEvent(GEngine->GameViewport, TEXT("FindPlayerByControllerId"), parms);
    return parms.Result;
}

UBOOL RemovePlayer(ULocalPlayer* player)
{
    struct {
        ULocalPlayer* Player;
        UBOOL Result;
    } parms = {player, 0};
    CallEvent(GEngine->GameViewport, TEXT("RemovePlayer"), parms);
    return parms.Result;
}

UBOOL IsPlayingCoop(AWarPC* player)
{
    UBOOL isCoop = 0;
    CallEvent(player, TEXT("IsActuallyPlayingCoop"), isCoop);
    return isCoop;
}

UBOOL IsClientOfCoopGame(const AWorldInfo* info, const AWarGRI* game) { return game && game->bIsCoop && info->NetMode == NM_Client; }

UBOOL IsSameId(const FUniqueNetId& a, const FUniqueNetId& b) { return memcmp(a.Uid, b.Uid, sizeof(a.Uid)) == 0; }

INT GetFirstControllerId() { return GEngine->GamePlayers.Num() > 0 ? GEngine->GamePlayers(0)->ControllerId : -1; }

BYTE GetLoginStatus(UUIAction_CheckPermission* action, INT controllerId)
{
    struct {
        INT ControllerId;
        BYTE Result;
    } parms = {controllerId, 0};
    CallEvent(action, TEXT("GetLoginStatus"), parms);
    return parms.Result;
}

} // namespace

// 8218e8d8: fades to the opacity that was asked for, and keeps the widgets up to date while they can be seen
void UUIScene_BaseHudScene::Tick(FLOAT deltaTime)
{
    if (!GIsGame) {
        Opacity = 1.f;
    } else {
        if (FadeTime > 0.f) {
            const FLOAT remaining = FadeTime - deltaTime;
            Opacity = (FadeDestination - Opacity) * (deltaTime / FadeTime) + Opacity;
            FadeTime = remaining;
            if (!(remaining > 0.f)) {
                Opacity = FadeDestination;
                FadeTime = 0.f;
                CallEvent(this, TEXT("FadeCompleted"));
            }
        }
        if (!bSceneReady)
            CallEvent(this, TEXT("InitScene"));
        if (bSceneReady && (Opacity > 0.f || bTickWhenHidden)) {
            struct {
                FLOAT DeltaTime;
                AWorldInfo* WorldInfo;
            } parms = {deltaTime, ::GetWorldInfo()};
            CallEvent(this, TEXT("UpdateScene"), parms);
        }
    }
    UpdateScene();
}

// 821850a8
void UUIScene_CoopLobby::Tick(FLOAT deltaTime)
{
    if (GIsGame) {
        if (!bSceneReady)
            CallEvent(this, TEXT("InitScene"));
        struct {
            FLOAT DeltaTime;
            AWorldInfo* WorldInfo;
        } parms = {deltaTime, ::GetWorldInfo()};
        CallEvent(this, TEXT("UpdateScene"), parms);
    }
    Super::Tick(deltaTime);
}

// 82185180: the first output is for players who may go on, each of the others for one reason why not
void UUIAction_CheckPermission::Activated()
{
    enum { OUT_Allowed, OUT_NotLoggedIn, OUT_NotOnline, OUT_NoPrivilege, OUT_TooFewPlayers, OUT_TooManyPlayers, OUT_NoConnection };
    Super::Activated();
    const auto check = [this]() -> INT {
        if (!GEngine)
            return OUT_Allowed;
        UBOOL hasConnection = 0;
        CallEvent(this, TEXT("HasLinkConnection"), hasConnection);
        if (!hasConnection && bRequireLinkConnection)
            return OUT_NoConnection;
        INT players = 0;
        for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
            const INT controllerId = GEngine->GamePlayers(i)->ControllerId;
            const BYTE status = GetLoginStatus(this, controllerId);
            if (RequiredLoginStatus == LS_LoggedIn && status == LS_UsingLocalProfile)
                return OUT_NotOnline;
            if (RequiredLoginStatus != LS_NotLoggedIn && status == LS_NotLoggedIn)
                return OUT_NotLoggedIn;
            if (++players > MaxPlayersPossible)
                return OUT_TooManyPlayers;
            if (bRequireOnlinePriviledge && RequiredLoginStatus == LS_LoggedIn) {
                struct {
                    INT ControllerId;
                    BYTE Result;
                } parms = {controllerId, 0};
                CallEvent(this, TEXT("GetPrivilegeLevel"), parms);
                if (parms.Result != FPL_Enabled)
                    return OUT_NoPrivilege;
            }
        }
        if (players < NumPlayersRequired)
            return OUT_TooFewPlayers;
        INT result = OUT_Allowed;
        if (RequiredLoginStatus != LS_NotLoggedIn) {
            INT loggedIn = 0;
            for (INT i = 0; i < MaxLocalPlayers; i++)
                if (GetLoginStatus(this, i) != LS_NotLoggedIn && ++loggedIn > MaxPlayersPossible)
                    result = OUT_TooManyPlayers;
        }
        return result;
    };
    ActivateOutput(this, check());
}

// 82185418
void UUIAction_ServerTravel::Activated()
{
    Super::Activated();
    if (GWorld) {
        FString url = MapName;
        CallEvent(::GetWorldInfo(), TEXT("ServerTravel"), url);
    }
}

// 82185468
void UUIAction_CheckStorageDevice::Activated()
{
    enum { OUT_Valid, OUT_NotSelected, OUT_Invalid };
    Super::Activated();
    INT output = OUT_NotSelected;
    if (GetDataStores() && GEngine->GamePlayers.Num()) {
        PlayerIndex = 0;
        INT deviceId;
        UWarProfileSettings* const profile = FindProfile();
        if (profile && profile->GetProfileSettingValueInt(PROFILE_SelectedDeviceId, deviceId) && deviceId != -1) {
            struct {
                INT DeviceId;
                UBOOL Result;
            } parms = {deviceId, 0};
            CallEvent(this, TEXT("CheckDeviceId"), parms);
            output = parms.Result ? OUT_Valid : OUT_Invalid;
        }
    }
    ActivateOutput(this, output);
}

// 821855c0
void UUIAction_CheckDeviceSpace::Activated()
{
    Super::Activated();
    UBOOL hasSpace = 0;
    if (GetDataStores() && GEngine->GamePlayers.Num()) {
        PlayerIndex = 0;
        INT deviceId;
        UWarProfileSettings* const profile = FindProfile();
        if (profile && profile->GetProfileSettingValueInt(PROFILE_SelectedDeviceId, deviceId) && deviceId != -1) {
            FContentDeviceData data;
            hasSpace = XContentGetDeviceData(deviceId, data) == 0 && XContentCalculateSize(RequiredSpace, 0) < data.DeviceFreeBytes;
        }
    }
    ActivateOutput(this, hasSpace ? 0 : 1);
}

// 821856f8: on the start map there is one local player for each gamepad that is signed in, two at most
void UUIAction_UpdatePlayers::Activated()
{
    Super::Activated();
    struct {
        INT ControllerIdMask;
        INT Result;
    } logins = {0, 0};
    CallEvent(this, TEXT("GetNumLoggedInPlayers"), logins);
    const auto isLoggedIn = [&logins](INT controllerId) { return (1 << controllerId & logins.ControllerIdMask) != 0; };
    if (!GEngine || !GWorld || !::GetWorldInfo() || !IsMap(TEXT("warstart")))
        return;

    if (bForceOnePC) {
        while (GEngine->GamePlayers.Num() > 1)
            RemovePlayer(GEngine->GamePlayers(1));
        return;
    }
    if (GEngine->GamePlayers.Num() > 1) {
        for (INT i = 0; i < MaxLocalPlayers && GEngine->GamePlayers.Num() >= 2; i++) {
            ULocalPlayer* const player = FindPlayerByControllerId(i);
            if (player && !isLoggedIn(i) && (UUIInteraction::GetPlayerIndex(player) != 0 || bRemovePrimaryPC))
                RemovePlayer(player);
        }
    }

    INT players = GEngine->GamePlayers.Num();
    if (players < logins.Result && players < 2 && IsMap(TEXT("WarStart"))) {
        FString error;
        for (INT i = 0; i < MaxLocalPlayers; i++) {
            if (FindPlayerByControllerId(i) || !isLoggedIn(i))
                continue;
            struct {
                INT ControllerId;
                FString OutError;
                BITFIELD bSpawnActor : 1;
                ULocalPlayer* Result;
            } parms = {i, error, 1, nullptr};
            CallEvent(GEngine->GameViewport, TEXT("CreatePlayer"), parms);
            error = parms.OutError;
            if (parms.Result) {
                players++;
                break;
            }
        }
    }

    if (players != logins.Result || !(bResetControllerId || bCreateSecondPC) || GEngine->GamePlayers.Num() >= 2)
        return;
    for (INT i = 0; i < MaxLocalPlayers; i++) {
        if (FindPlayerByControllerId(i) || !isLoggedIn(i))
            continue;
        if (bResetControllerId) {
            struct {
                ULocalPlayer* Player;
                INT ControllerId;
            } parms = {GEngine->GamePlayers(0), i};
            CallEvent(this, TEXT("SetPlayerController"), parms);
        }
        return;
    }
}

// 82185c40
void UUIEvent_OptionChanged::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    TArray<INT*> oldIndices, newIndices;
    GetIntVars(oldIndices, TEXT("Old Index"));
    GetIntVars(newIndices, TEXT("New Index"));
    for (INT i = 0; i < oldIndices.Num(); i++)
        *oldIndices(i) = PreviousIndex;
    for (INT i = 0; i < newIndices.Num(); i++)
        *newIndices(i) = CurrentIndex;
}

// 82185d98
void UUIAction_GetOptionIndex::Activated()
{
    Super::Activated();
    for (INT i = 0; i < Targets.Num(); i++) {
        if (const UUIOptionButton* const button = Cast<UUIOptionButton>(Targets(i))) {
            CurrentIndex = button->CurrentIndex;
            return;
        }
    }
}

// 82185e30: puts the command together that opens the map. an online game is made first, the command waits for it.
void UUIAction_WarfareCreateOnlineGame::Activated()
{
    bIsDone = 1;
    bSuccess = 0;
    ExecCmd = TEXT("");
    UBOOL isOnline = 0;
    if (const UUIDataStore_OnlineGameSettings* const store = GetDataStores()
            ? Cast<UUIDataStore_OnlineGameSettings>(GetDataStores()->FindDataStore(DataStoreName, nullptr))
            : nullptr) {
        UOnlineGameSettings* const settings = store->GameSettings;
        if (bCoopGame) {
            ExecCmd = TEXT("open wargame_p?listen?LoadSaveGame");
            isOnline = 1;
        } else {
            if (MapName.Len()) {
                ExecCmd = Printf(TEXT("open %s?listen"), *MapName);
                INT value;
                if (settings->GetStringSettingValueByName(FName(TEXT("GameMode")), value))
                    ExecCmd += value == 1 ? TEXT("?game=WarfareGameContent.WarGameKillTheLeader")
                        : value == 2      ? TEXT("?game=WarfareGameContent.WarGameResurrection")
                                          : TEXT("?game=WarfareGameContent.WarGameTDM");
                if (settings->GetStringSettingValueByName(FName(TEXT("Dedicated")), value) && value == CONTEXT_Yes)
                    ExecCmd += TEXT("?dedicated");
                if (settings->GetStringSettingValueByName(FName(TEXT("FriendlyFire")), value) && value == CONTEXT_Yes)
                    ExecCmd += TEXT("?FriendlyFire=1");
                if (settings->GetStringSettingValueByName(FName(TEXT("RoundTime")), value))
                    ExecCmd += *Printf(TEXT("?RoundDuration=%i"), (value + 1) * 60);
                if (settings->GetStringSettingValueByName(FName(TEXT("BleedoutTime")), value)) {
                    static constexpr INT Seconds[] = {0, 5, 10, 20, 30, 60};
                    ExecCmd += *Printf(TEXT("?BleedOutTime=%i"), value >= 0 && value < 6 ? Seconds[value] : 20);
                }
                if (settings->GetIntProperty(PROPERTY_RoundsToWin, value))
                    ExecCmd += *Printf(TEXT("?GoalScore=%i"), value);
            }
            if (UWarProfileSettings* const profile = FindProfile()) {
                for (INT id = PROFILE_ReplaceBoomShot; id <= PROFILE_ReplacePistol; id++) {
                    INT weapon = -1;
                    if (profile->GetProfileSettingValueId(id, weapon) && --weapon >= 0 && weapon < WeaponAliases.Num())
                        ExecCmd += *Printf(TEXT("?%s=%s"), *WeaponAliases(id - PROFILE_ReplaceBoomShot + 1), *WeaponAliases(weapon));
                }
            }
            if (const auto* const resources = FindStore<UUIDataStore_WarfareGameResource>(TEXT("WarfareGameResources"))) {
                isOnline = appAtoi(*resources->ConnectionType) != 0;
                bSuccess = !isOnline;
            }
        }
        if (settings->bIsLanMatch)
            ExecCmd += TEXT("?bIsLanMatch");
    }
    if (Parameters.Len()) {
        ExecCmd += TEXT("?");
        ExecCmd += *Parameters;
    }

    if (!GFullScreenMovie->GameThreadIsMoviePlaying(StartupMovie))
        GFullScreenMovie->GameThreadPlayMovie(MF_LoopedLoading, StartupMovie, 0);
    if (!isOnline) {
        bIsDone = 1;
        return;
    }

    if (GEngine && GEngine->GameViewport)
        if (UWarUIInteraction* const controller = Cast<UWarUIInteraction>(GEngine->GameViewport->UIController))
            controller->eventBlockUIInput(1);
    auto* const store = GetDataStores() ? Cast<UUIDataStore_OnlineGameSettings>(GetDataStores()->FindDataStore(DataStoreName, nullptr)) : nullptr;
    if (!store)
        return;
    CallEvent(this, TEXT("SetCreateDelegate"));
    bIsDone = 0;
    struct {
        AWorldInfo* WorldInfo;
        BYTE ControllerId;
        UBOOL Result;
    } parms = {::GetWorldInfo(), static_cast<BYTE>(GetFirstControllerId()), 0};
    CallEvent(store, TEXT("CreateGame"), parms);
    if (!parms.Result) {
        bIsDone = 1;
        CallEvent(this, TEXT("ClearCreateDelegate"));
    }
}

// 82186690
UBOOL UUIAction_WarfareCreateOnlineGame::UpdateOp(FLOAT deltaTime)
{
    if (bIsDone) {
        if (GEngine && GEngine->GameViewport)
            if (UWarUIInteraction* const controller = Cast<UWarUIInteraction>(GEngine->GameViewport->UIController))
                controller->eventBlockUIInput(0);
        if (bSuccess) {
            GEngine->Exec(*ExecCmd, *GLog);
            ActivateOutput(this, 1);
        } else {
            if (GFullScreenMovie->GameThreadIsMoviePlaying(StartupMovie) == 1)
                GFullScreenMovie->GameThreadStopMovie(0.f);
            ActivateOutput(this, 0);
        }
    }
    return bIsDone;
}

// 82186808
void UUIAction_SetConnectionTypes::Activated()
{
    NumPrivateConnections = std::clamp(NumPrivateConnections, 0, MaxPrivateSlots);
    if (const auto* const store = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings"))) {
        store->GameSettings->NumPrivateConnections = NumPrivateConnections;
        store->GameSettings->NumPublicConnections = MaxPrivateSlots - NumPrivateConnections;
    }
}

// 821868e8: copies the settings of a versus game from the profile, or to it
void UUIAction_VersusSettingsTransfer::Activated()
{
    if (!GetDataStores())
        return;
    const auto* const settingsStore = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings"));
    const auto* const playerStore = FindPlayerStore();
    auto* const resources = FindStore<UUIDataStore_WarfareGameResource>(TEXT("WarfareGameResources"));
    if (!settingsStore || !playerStore || !resources)
        return;
    UWarTDMSettings* const settings = Cast<UWarTDMSettings>(settingsStore->GameSettings);
    UWarProfileSettings* const profile = GetProfile(playerStore);
    static constexpr struct {
        INT Profile, Setting;
    } Pairs[] = {
        {PROFILE_FriendlyFire, CONTEXT_FriendlyFire},
        {PROFILE_Dedicated, CONTEXT_Dedicated},
        {PROFILE_GameType, CONTEXT_VersusModes},
        {PROFILE_RoundsToWin, PROPERTY_RoundsToWin},
        {PROFILE_RoundDuration, CONTEXT_RoundTime},
        {PROFILE_BleedOutDuration, CONTEXT_BleedOutTime},
    };

    if (!bTransferToProfile) {
        INT value;
        for (const auto& pair : Pairs)
            if (profile->GetProfileSettingValueInt(pair.Profile, value))
                settings->SetStringSettingValue(pair.Setting, value, 0);
        profile->GetProfileSettingValueInt(PROFILE_NumPrivateSlots, settings->NumPrivateConnections);
        profile->GetProfileSettingValueInt(PROFILE_NumPublicSlots, settings->NumPublicConnections);
        INT mapIndex = -1;
        if (profile->GetProfileSettingValueInt(PROFILE_StartingMap, mapIndex)) {
            resources->CurrentMap = TEXT("");
            resources->GetMapName(mapIndex, resources->CurrentMap);
        }
        // holding B keeps a dedicated server from starting by itself
        if (GWorld)
            if (const APlayerController* const player = Cast<APlayerController>(::GetWorldInfo()->ControllerList))
                if (player->PlayerInput->PressedKeys.FindItem(FName(TEXT("XboxTypeS_B"))) != -1)
                    return;
        if (profile->GetProfileSettingValueId(PROFILE_AutoLaunchDedicated, value))
            bAutostartDedicated = value == 1;
        return;
    }

    INT value;
    for (const auto& pair : Pairs)
        if (settings->GetStringSettingValue(pair.Setting, value))
            profile->SetProfileSettingValueInt(pair.Profile, value);
    profile->SetProfileSettingValueInt(PROFILE_NumPrivateSlots, settings->NumPrivateConnections);
    profile->SetProfileSettingValueInt(PROFILE_NumPublicSlots, settings->NumPublicConnections);
    // the first map of the cycle is the one to start with
    TArray<INT> elements;
    const FName mapsTag(TEXT("WarfareVersusMaps"));
    if (!resources->GetListElements(mapsTag, elements))
        return;
    for (INT i = 0; i < elements.Num(); i++) {
        const auto* const map = Cast<UUIDataProvider_WarfareVersusMaps>(resources->GetElementCellValueProvider(mapsTag, elements(i)).Object);
        if (!map || !map->bIncludedInMapCycle)
            continue;
        const INT mapIndex = resources->FindMapIndex(map->MapName);
        if (mapIndex != -1) {
            profile->SetProfileSettingValueInt(PROFILE_StartingMap, mapIndex);
            return;
        }
    }
}

// 82180060
INT UUIDataStore_WarfareGameResource::FindMapIndex(const FString& name)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(FName(TEXT("WarfareVersusMaps")), providers);
    INT index = -1;
    for (INT i = 0; i < providers.Num(); i++)
        if (const auto* const map = Cast<UUIDataProvider_WarfareVersusMaps>(providers(i)))
            if (map->MapName == name)
                index = i;
    return index;
}

// 82186df8
void UUIAction_ToggleAutoDedicated::Activated()
{
    if (!GetDataStores())
        return;
    const auto* const settingsStore = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings"));
    auto* const playerStore = FindPlayerStore();
    if (!settingsStore || !playerStore)
        return;
    if (bClearAuto) {
        GetProfile(playerStore)->SetProfileSettingValueId(PROFILE_AutoLaunchDedicated, 0);
        playerStore->OnCommit();
    } else {
        Cast<UWarTDMSettings>(settingsStore->GameSettings)->SetStringSettingValue(CONTEXT_Dedicated, CONTEXT_Yes, 0);
    }
}

// 82186f48
void UUIAction_AllowedToCheckpoint::Activated()
{
    Super::Activated();
    const AWarPC* const player = GEngine && GEngine->GamePlayers.Num() ? Cast<AWarPC>(GEngine->GamePlayers(0)->Actor) : nullptr;
    ActivateOutput(this, player && player->WCM && player->WCM->IsCheckpointInCurrentPMap() ? 0 : 1);
}

// 82186ff8: all five acts have to be done, on either of the first two difficulties
void UUIAction_IsInsaneUnlocked::Activated()
{
    constexpr INT NumActs = 5;
    Super::Activated();
    UWarProfileSettings* const profile = FindProfile();
    UBOOL isUnlocked = profile != nullptr;
    for (INT act = 1; isUnlocked && act <= NumActs; act++)
        isUnlocked = profile->HasCompletedAct(act, 1) || profile->HasCompletedAct(act, 0);
    ActivateOutput(this, isUnlocked ? 0 : 1);
}

// 82187120: the first output says that the last one was selected already
void UUIAction_SelectNextMatchResult::Activated()
{
    Super::Activated();
    if (const auto* const store = FindStore<UUIDataStore_OnlineGameSearch>(TEXT("TDM_GameSearch"))) {
        if (store->Search->bIsSearchInProgress) {
            ActivateOutput(this, 1);
            return;
        }
    }
    for (INT i = 0; i < Targets.Num(); i++) {
        UUIList* const list = Cast<UUIList>(Targets(i));
        if (!list)
            continue;
        const INT item = list->Index >= 0 && list->Index < list->Items.Num() ? list->Items(list->Index) : -1;
        if (item != -1 && item < list->GetItemCount() - 1 && item < MaxResults - 1) {
            list->SetIndex(item + 1, 1, 0);
            ActivateOutput(this, 1);
            return;
        }
        break;
    }
    ActivateOutput(this, 0);
}

// 821872a8
void UUIAction_IsActuallyCoop::Activated()
{
    Super::Activated();
    UBOOL isCoop = 0;
    if (GEngine && GEngine->GamePlayers.Num()) {
        if (AWarPC* const player = Cast<AWarPC>(GEngine->GamePlayers(0)->Actor)) {
            isCoop = IsPlayingCoop(player);
            if (!isCoop && GWorld)
                if (const AWorldInfo* const info = ::GetWorldInfo())
                    isCoop = IsClientOfCoopGame(info, Cast<AWarGRI>(info->GRI));
        }
    }
    ActivateOutput(this, isCoop ? 0 : 1);
}

// 821873c0
void UUIAction_ShowCoopGamerCard::Activated()
{
    if (GWorld && GEngine && PlayerIndex >= 0 && PlayerIndex < GEngine->GamePlayers.Num()) {
        const AWorldInfo* const info = ::GetWorldInfo();
        AWarPC* const player = Cast<AWarPC>(GEngine->GamePlayers(PlayerIndex)->Actor);
        const AWarGRI* const game = info ? Cast<AWarGRI>(info->GRI) : nullptr;
        if (game && player && (IsPlayingCoop(player) || IsClientOfCoopGame(info, game))) {
            const FUniqueNetId& ownId = player->PlayerReplicationInfo->UniqueId;
            for (INT i = 0; i < game->PRIArray.Num(); i++) {
                APlayerReplicationInfo* const other = game->PRIArray(i);
                if (IsSameId(other->UniqueId, ownId) || IsSameId(other->UniqueId, FUniqueNetId{}))
                    continue;
                struct {
                    INT ControllerId;
                    APlayerReplicationInfo* Player;
                    UBOOL Result;
                } parms = {UUIInteraction::GetPlayerIndex(PlayerIndex), other, 0};
                CallEvent(this, TEXT("ShowGamercard"), parms);
            }
        }
    }
    ActivateOutput(this, 0);
}

// 82187578
void UUIAction_SetCustomized::Activated()
{
    Super::Activated();
    if (const auto* const store = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings")))
        if (UWarTDMSettings* const settings = Cast<UWarTDMSettings>(store->GameSettings))
            settings->SetStringSettingValue(CONTEXT_Customized, IsYes(bCustomized), 0);
    const auto* const store = FindStore<UUIDataStore_OnlineGameSearch>(TEXT("TDM_GameSearch"));
    if (store && store->DesiredSettingsProvider)
        if (UOnlineGameSearch* const search = Cast<UOnlineGameSearch>(store->DesiredSettingsProvider->Settings))
            search->SetStringSettingValue(CONTEXT_Customized, IsYes(bCustomized), 0);
}

// 821876e8
void UUIAction_SetFriendlyFire::Activated()
{
    Super::Activated();
    if (const auto* const store = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings")))
        if (UWarTDMSettings* const settings = Cast<UWarTDMSettings>(store->GameSettings))
            settings->SetStringSettingValue(CONTEXT_FriendlyFire, IsYes(bFriendlyFire), 0);
    const auto* const store = FindStore<UWarTDMSearch_DataStore>(TEXT("TDM_GameSearch"));
    if (store && store->DesiredSettingsProvider)
        if (UOnlineGameSearch* const search = Cast<UOnlineGameSearch>(store->DesiredSettingsProvider->Settings))
            search->SetStringSettingValue(CONTEXT_FriendlyFire, IsYes(bFriendlyFire), 0);
}

// 82187888
void UUIAction_AreWeaponsSwapped::Activated()
{
    Super::Activated();
    UBOOL isSwapped = 0;
    if (UWarProfileSettings* const profile = FindProfile()) {
        INT value;
        for (INT id = PROFILE_ReplaceBoomShot; id <= PROFILE_ReplacePistol && !isSwapped; id++)
            isSwapped = profile->GetProfileSettingValueId(id, value) && value;
    }
    ActivateOutput(this, isSwapped ? 0 : 1);
}

// 82187998
void UUIAction_CycleLeaderboardType::Activated()
{
    static constexpr struct {
        INT Setting, First, Last;
    } Filters[] = {{0, 0, 2}, {3, 0, 3}, {1, 0, 2}}; // 82bb6520
    Super::Activated();
    const auto* const store = FindStore<UWarLeaderboards_DataStore>(TEXT("WarLeaderboards"));
    if (!store || !store->LeaderboardSettings || FilterType >= std::size(Filters))
        return;
    const auto& filter = Filters[FilterType];
    INT value;
    if (!store->LeaderboardSettings->GetStringSettingValue(filter.Setting, value))
        return;
    if (bCycleBackward)
        value = value == filter.First ? filter.Last : value - 1;
    else
        value = value == filter.Last ? filter.First : value + 1;
    store->LeaderboardSettings->SetStringSettingValue(filter.Setting, value, 0);
}

// 82187af8
void UUIAction_ResetToDefault::Activated()
{
    enum { GROUP_Game, GROUP_Controls, GROUP_Sticks, GROUP_Audio, GROUP_Versus, GROUP_Search, GROUP_Weapons };
    static constexpr INT Audio[] = {26, 27, 30, 36, 37, 149, -1};      // 82089d6c
    static constexpr INT Game[] = {309, 130, 31, 33, 32, -1};          // 82089d88
    static constexpr INT Controls[] = {1, 2, 13, 28, 29, -1};          // 82089da0
    static constexpr INT Sticks[] = {28, 29, -1};                      // 82089db8
    static constexpr INT Weapons[] = {300, 301, 302, 303, 304, 305, 306, -1}; // 82089dd8
    Super::Activated();
    if (!GetDataStores())
        return;
    const auto* const settingsStore = FindStore<UUIDataStore_OnlineGameSettings>(TEXT("TDM_GameSettings"));
    const auto* const playerStore = FindPlayerStore(PlayerIndex);
    if (!settingsStore || !playerStore)
        return;
    UWarProfileSettings* const profile = GetProfile(playerStore);
    UWarTDMSettings* const settings = Cast<UWarTDMSettings>(settingsStore->GameSettings);
    if (!profile || !settings)
        return;

    const INT* ids = nullptr;
    switch (OptionGroup) {
    case GROUP_Game: ids = Game; break;
    case GROUP_Controls: ids = Controls; break;
    case GROUP_Sticks: ids = Sticks; break;
    case GROUP_Audio: ids = Audio; break;
    case GROUP_Weapons: ids = Weapons; break;
    case GROUP_Versus: {
        UWarTDMSettings* const defaults = Cast<UWarTDMSettings>(settings->Class->GetDefaultObject());
        INT value;
        for (const INT id : {CONTEXT_FriendlyFire, CONTEXT_GameMode, CONTEXT_BleedOutTime, CONTEXT_RoundTime}) // 82089dc4
            if (defaults->GetStringSettingValue(id, value))
                settings->SetStringSettingValue(id, value, 0);
        if (defaults->GetIntProperty(PROPERTY_RoundsToWin, value))
            settings->SetIntProperty(PROPERTY_RoundsToWin, value);
        profile->SetProfileSettingValueInt(PROFILE_SelectedVersusMap, -1);
        return;
    }
    case GROUP_Search: {
        const auto* const store = FindStore<UUIDataStore_OnlineGameSearch>(TEXT("TDM_GameSearch"), GEngine->GamePlayers(PlayerIndex));
        if (UWarTDMGameSearch* const search = store ? Cast<UWarTDMGameSearch>(store->Search) : nullptr) {
            search->SetStringSettingValue(CONTEXT_FriendlyFire, 0, 0);
            search->SetStringSettingValue(CONTEXT_Customized, 0, 0);
            search->SetStringSettingValue(CONTEXT_VersusModes, 3, 0);
            search->SetIntProperty(PROPERTY_SearchedVersusMode, 1);
            search->SetIntProperty(PROPERTY_SearchedMap, 19);
        }
        return;
    }
    default: return;
    }

    // three settings of the controls have their defaults here, the others in the profile
    for (; *ids != -1; ids++) {
        for (INT i = 0; i < profile->ProfileSettings.Num(); i++) {
            if (profile->ProfileSettings(i).ProfileSetting.PropertyId != *ids)
                continue;
            if (*ids == PROFILE_ControllerVibration) {
                profile->SetProfileSettingValueId(PROFILE_ControllerVibration, 3);
            } else if (*ids == PROFILE_YInversion || *ids == PROFILE_ControllerSensitivity) {
                profile->SetProfileSettingValueId(*ids, 0);
            } else {
                for (INT j = 0; j < profile->DefaultSettings.Num(); j++) {
                    if (profile->DefaultSettings(j).ProfileSetting.PropertyId == *ids) {
                        profile->ProfileSettings(i) = profile->DefaultSettings(j);
                        break;
                    }
                }
                break;
            }
        }
    }
}

// 82187f98
void UUIAction_PlayTestSound::Activated()
{
    if (!GEngine || PlayerIndex < 0 || PlayerIndex >= GEngine->GamePlayers.Num())
        return;
    if (bCreateComponent) {
        CreateAudioComponent(PlaySound, GWorld->Scene, nullptr, 1, 0);
        return;
    }
    APlayerController* const player = GEngine->GamePlayers(PlayerIndex)->Actor;
    if (player && PlaySound)
        player->PlaySound(PlaySound, 1, 1, 1, nullptr);
}

// 8217b838
void UUICond_CompareInt::Activated()
{
    Super::Activated();
    const UBOOL results[] = {ValueA <= ValueB, ValueA > ValueB, ValueA == ValueB, ValueA < ValueB, ValueA >= ValueB};
    for (INT i = 0; i < 5; i++)
        if (results[i])
            OutputLinks(i).bHasImpulse = 1;
}

// 821763b8
void UUIAction_SetWarPCControllerId::Activated() { ProcessEvent(FindFunctionChecked(FName(TEXT("SetPlayerControllerId"))), nullptr); }
