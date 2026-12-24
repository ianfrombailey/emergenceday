// online games: making, finding, joining and ending them, on the service and on the local network.
#include "UnLiveBeacon.h"
#include "EngineClasses.h"
#include "UnWorld.h"

// 824aaee0
static DWORD GetSessionFlags(const UOnlineGameSettings* settings)
{
    DWORD flags = SESSION_PeerNetwork;
    if (!settings->bIsLanMatch)
        flags |= SESSION_Host;
    if (settings->bShouldAdvertise)
        flags |= SESSION_Matchmaking;
    if (settings->bUsesStats)
        flags |= SESSION_Stats;
    if (!settings->bAllowJoinInProgress)
        flags |= SESSION_NoJoinInProgress;
    if (!settings->bAllowInvites)
        flags |= SESSION_NoInvites;
    if (settings->bUsesArbitration)
        flags |= SESSION_Arbitration;
    if (settings->bUsesPresence)
        flags |= SESSION_Presence;
    if (!settings->bAllowJoinViaPresence)
        flags |= SESSION_NoJoinByPresence;
    return flags;
}

// 824aaf80
void SetLiveProperties(DWORD user, const TArray<FSettingsProperty>& properties)
{
    for (INT i = 0; i < properties.Num(); i++) {
        const FSettingsData& data = properties(i).Data;
        DWORD size = sizeof(INT);
        const void* value = nullptr;
        switch (data.Type) {
        case SDT_Int32:
        case SDT_Float: value = &data.Value1; break;
        case SDT_Int64:
        case SDT_Double:
            size = sizeof(QWORD);
            value = data.Get64Bits();
            break;
        case SDT_String:
            size = data.Value1 + 1;
            value = data.Value2;
            break;
        case SDT_Blob:
            size = data.Value1;
            value = data.Value2;
            break;
        }
        XUserSetProperty(user, properties(i).PropertyId, size, value, nullptr);
    }
}

// 824ab088
static void SetContexts(DWORD user, const UOnlineGameSettings* settings)
{
    XUserSetContext(user, CONTEXT_GameType, !settings->bUsesArbitration, nullptr);
    for (INT i = 0; i < settings->LocalizedSettings.Num(); i++)
        XUserSetContext(user, settings->LocalizedSettings(i).Id, settings->LocalizedSettings(i).ValueIndex, nullptr);
    SetLiveProperties(user, settings->Properties);
}

static void DropSession(UOnlineSubsystemLive* live)
{
    delete GetSession(live);
    live->SessionInfo = nullptr;
    live->GameSettings = nullptr;
}

static void RegisterLocalTalkers(UOnlineSubsystemLive* live)
{
    for (DWORD user = 0; user < MAX_LocalUsers; user++)
        live->RegisterLocalTalker(static_cast<BYTE>(user));
}

static DWORD StartCreate(UOnlineSubsystemLive* live, FLiveCreateSessionTask* task, DWORD flags, DWORD user)
{
    FLiveSession* const session = GetSession(live);
    const DWORD error = XSessionCreate(flags, user, live->GameSettings->NumPublicConnections, live->GameSettings->NumPrivateConnections,
        &session->Nonce, &session->Info, &task->Overlapped, &session->Handle);
    if (!AddOrFail(live, task, error))
        DropSession(live);
    return error;
}

// 824ab4f8
static DWORD CreateLiveGame(UOnlineSubsystemLive* live, DWORD hostUser)
{
    for (DWORD user = 0; user < MAX_LocalUsers; user++)
        if (XUserGetSigninState(user) == SIGNIN_Live)
            SetContexts(user, live->GameSettings);
    return StartCreate(live, new FLiveCreateSessionTask(&live->__OnCreateOnlineGameComplete__Delegate, 1, 0),
        GetSessionFlags(live->GameSettings), hostUser);
}

// 824ab6f0
static DWORD CreateLanGame(UOnlineSubsystemLive* live)
{
    DWORD error = LIVE_Ok;
    if (live->GameSettings->bShouldAdvertise) {
        FLiveHostInfo& info = GetSession(live)->Info;
        while (XNetGetTitleXnAddr(&info.Address) == 0)
            XSleep(0);
        error = XNetCreateKey(&info.SessionId, &info.Key);
        if (error == LIVE_Ok)
            error = XNetRegisterKey(&info.SessionId, &info.Key);
        if (error == LIVE_Ok) {
            auto* const beacon = new FLiveBeacon();
            live->SysLinkSocket = beacon;
            if (beacon->Init(live->SystemLinkAnnouncePort))
                live->SystemLinkState = SLS_Hosting;
            else
                error = 3;
        }
    }
    if (error == LIVE_Ok) {
        RegisterLocalTalkers(live);
        live->CurrentGameState = OGS_Pending;
    } else {
        DropSession(live);
    }
    SendResult(live, live->__OnCreateOnlineGameComplete__Delegate, error == LIVE_Ok);
    return error;
}

// 824ab130
UBOOL UOnlineSubsystemLive::CreateOnlineGame(BYTE hostingPlayerNum, UOnlineGameSettings* newGameSettings)
{
    if (GameSettings || !newGameSettings)
        return 0;
    GameSettings = newGameSettings;
    SessionInfo = new FLiveSession();
    GameSettings->NumOpenPrivateConnections = GameSettings->NumPrivateConnections;
    GameSettings->NumOpenPublicConnections = GameSettings->NumPublicConnections;
    XUserGetXUID(hostingPlayerNum, GameSettings->OwningPlayerId);
    char name[32] = {};
    XUserGetName(hostingPlayerNum, name, sizeof(name));
    GameSettings->OwningPlayerName = FromAnsi(name);
    return WasStarted(GameSettings->bIsLanMatch ? CreateLanGame(this) : CreateLiveGame(this, hostingPlayerNum));
}

// 824ae958: a player who was invited takes a private place while there are any
void UOnlineSubsystemLive::JoinLocalPlayers(UBOOL bFromInvite)
{
    auto* const data = new FLiveJoinLocalData();
    for (DWORD user = 0; user < MAX_LocalUsers; user++)
        if (XUserGetSigninState(user) == SIGNIN_Live) {
            data->Users[data->Count++] = user;
            RegisterLocalTalker(static_cast<BYTE>(user));
        }
    if (data->Count == 0) {
        delete data;
        return;
    }
    if (bFromInvite || GameSettings->NumPublicConnections == 0)
        for (INT i = 0; i < std::min<INT>(data->Count, GameSettings->NumOpenPrivateConnections); i++)
            data->bPrivate[i] = 1;
    auto* const task = new FLiveTask(nullptr, TEXT("XSessionJoinLocal()"), data);
    AddOrFail(this, task, XSessionJoinLocal(GetSession(this)->Handle, data->Count, data->Users, data->bPrivate, &task->Overlapped));
}

// 824b0a90
void UOnlineSubsystemLive::ModifySession(INT publicSlots, INT privateSlots)
{
    const DWORD flags = GetSessionFlags(GameSettings);
    GameSettings->NumPublicConnections = publicSlots;
    GameSettings->NumOpenPublicConnections = publicSlots - 1;
    GameSettings->NumPrivateConnections = privateSlots;
    GameSettings->NumOpenPrivateConnections = privateSlots;
    auto* const task = new FLiveTask(nullptr, TEXT("XSessionModify()"));
    AddOrFail(this, task, XSessionModify(GetSession(this)->Handle, flags, publicSlots, privateSlots, &task->Overlapped));
}

// 824aba98
static DWORD DestroyLiveGame(UOnlineSubsystemLive* live)
{
    void* const session = GetSession(live)->Handle;
    auto* const task = new FLiveDeleteSessionTask(&live->__OnDestroyOnlineGameComplete__Delegate, session);
    const DWORD error = XSessionDelete(session, &task->Overlapped);
    AddOrFail(live, task, error); // the task closes the session in either case
    DropSession(live);
    return error;
}

// 824ab898
UBOOL UOnlineSubsystemLive::DestroyOnlineGame()
{
    if (!GameSettings || !SessionInfo)
        return 0;
    for (DWORD user = 0; user < MAX_LocalUsers; user++)
        UnregisterLocalTalker(static_cast<BYTE>(user));
    for (INT i = RemoteTalkers.Num() - 1; i >= 0; i--)
        GetVoice(this)->UnregisterRemoteTalker(ToVoicePlayer(RemoteTalkers(i).TalkerId));
    RemoteTalkers.Empty();
    FLiveSession* const session = GetSession(this);
    if (!GameSettings->bIsLanMatch) {
        XNetQosListen(&session->Info.SessionId, nullptr, 0, 0, QOS_Release | QOS_SetData);
        return WasStarted(DestroyLiveGame(this));
    }
    DWORD error = LIVE_Ok;
    if (GameSettings->bShouldAdvertise) {
        CloseBeacon(this);
        error = XNetUnregisterKey(&session->Info.SessionId);
    }
    DropSession(this);
    SendResult(this, __OnDestroyOnlineGameComplete__Delegate, error == LIVE_Ok);
    return WasStarted(error);
}

// 824abec0
static DWORD FindLiveGames(UOnlineSubsystemLive* live, DWORD user, UOnlineGameSearch* search)
{
    const DWORD maxResults = std::clamp(search->MaxSearchResults, 0, FLiveSearchData::MAX_HOSTS);
    const DWORD query = search->Query.ValueIndex;
    // 824abbc0: the first call only says how much room the answer needs
    DWORD size = 0;
    if (XSessionSearch(query, user, maxResults, 0, 0, nullptr, nullptr, &size, nullptr, nullptr) != LIVE_InsufficientBuffer || size == 0)
        return LIVE_LogicError;
    auto* const data = new FLiveSearchData(size);
    search->SetStringSettingValue(CONTEXT_GameType, !search->bUsesArbitration, 1);
    CopyToLive(data->Properties, search->Properties);
    for (INT i = 0; i < search->LocalizedSettings.Num(); i++) {
        const FLocalizedStringSetting& setting = search->LocalizedSettings(i);
        if (!search->IsWildcardStringSetting(setting.Id))
            data->Contexts.AddItem({ static_cast<DWORD>(setting.Id), static_cast<DWORD>(setting.ValueIndex) });
    }
    auto* const task = new FLiveSearchTask(&live->__OnFindOnlineGamesComplete__Delegate, data);
    const DWORD error = XSessionSearch(query, user, maxResults, static_cast<WORD>(data->Properties.Num()),
        static_cast<WORD>(data->Contexts.Num()), data->Properties.GetData(), data->Contexts.GetData(), &size,
        reinterpret_cast<FLiveSearchResults*>(data->Results), &task->Overlapped);
    if (AddOrFail(live, task, error)) {
        search->bIsSearchInProgress = 1;
        live->GameSearch = search;
    }
    return error;
}

// 824ac1a0
static DWORD FindLanGames(UOnlineSubsystemLive* live, UOnlineGameSearch* search)
{
    DWORD error = XNetRandom(live->SystemLinkNonce, sizeof(live->SystemLinkNonce));
    if (!live->SysLinkSocket) {
        auto* const beacon = new FLiveBeacon();
        live->SysLinkSocket = beacon;
        if (!beacon->Init(live->SystemLinkAnnouncePort))
            error = 3;
    }
    if (error == LIVE_Ok) {
        TLivePacketWriter<512> packet;
        packet.WriteByte('S');
        packet.WriteByte('Q');
        packet.WriteBytes(live->SystemLinkNonce, sizeof(live->SystemLinkNonce));
        if (GetBeacon(live)->Send(packet.Data, packet.NumBytes)) {
            live->SystemLinkState = SLS_Searching;
            live->SystemLinkQueryTimeLeft = live->SystemLinkQueryTimeout;
            live->GameSearch = search;
            return error;
        }
        error = 3;
    }
    CloseBeacon(live);
    return error;
}

// 824abca0
UBOOL UOnlineSubsystemLive::FindOnlineGames(BYTE searchingPlayerNum, UOnlineGameSearch* searchSettings)
{
    if (!searchSettings)
        return 0;
    if (searchSettings->bIsSearchInProgress)
        return 1;
    FreeSearchResults();
    return WasStarted(searchSettings->bIsLanQuery ? FindLanGames(this, searchSettings) : FindLiveGames(this, searchingPlayerNum, searchSettings));
}

// 824ac320
static void CopySettings(UOnlineGameSettings* settings, const FLiveSearchResult& result)
{
    settings->LocalizedSettings.Empty();
    settings->LocalizedSettings.AddZeroed(result.NumContexts);
    for (DWORD i = 0; i < result.NumContexts; i++) {
        settings->LocalizedSettings(i).Id = result.Contexts[i].Id;
        settings->LocalizedSettings(i).ValueIndex = result.Contexts[i].Value;
    }
    settings->Properties.Empty();
    settings->Properties.AddZeroed(result.NumProperties);
    for (DWORD i = 0; i < result.NumProperties; i++) {
        settings->Properties(i).PropertyId = result.Properties[i].Id;
        CopyFromLive(settings->Properties(i).Data, result.Properties[i].Value);
    }
}

// 824ac488
void UOnlineSubsystemLive::ParseSearchResults(UOnlineGameSearch* search, const FLiveSearchResults* results)
{
    if (!search)
        return;
    for (DWORD i = 0; i < results->NumResults; i++) {
        const FLiveSearchResult& from = results->Results[i];
        if (from.OpenPrivateSlots == 0 && from.OpenPublicSlots == 0)
            continue;
        auto* const settings = static_cast<UOnlineGameSettings*>(StaticConstructObject(search->GameSettingsClass, GObjTransientPkg));
        if (!settings)
            continue;
        FOnlineGameSearchResult& to = search->Results(search->Results.AddZeroed());
        to.GameSettings = settings;
        settings->bUsesArbitration = search->bUsesArbitration;
        settings->NumOpenPrivateConnections = from.OpenPrivateSlots;
        settings->NumOpenPublicConnections = from.OpenPublicSlots;
        settings->NumPrivateConnections = from.FilledPrivateSlots + from.OpenPrivateSlots;
        settings->NumPublicConnections = from.FilledPublicSlots + from.OpenPublicSlots;
        CopySettings(settings, from);
        to.PlatformData = new FLiveHostInfo(from.Info);
    }
}

// 824ab240
UBOOL UOnlineSubsystemLive::AskHosts(FLiveSearchData* data)
{
    if (!GameSearch || GameSearch->Results.Num() == 0)
        return 0;
    for (INT i = 0; i < GameSearch->Results.Num(); i++) {
        const auto* const info = static_cast<const FLiveHostInfo*>(GameSearch->Results(i).PlatformData);
        data->Addresses[i] = &info->Address;
        data->Sessions[i] = &info->SessionId;
        data->Keys[i] = &info->Key;
    }
    return XNetQosLookup(GameSearch->Results.Num(), data->Addresses, data->Sessions, data->Keys, 8, 0, 0, nullptr, &data->Replies) == 0;
}

// 824ab318: games whose host did not say who it is are taken off the list
void UOnlineSubsystemLive::ParseHostReplies(const FLiveHostReplies* replies)
{
    TArray<FOnlineGameSearchResult>& results = GameSearch->Results;
    if (static_cast<DWORD>(results.Num()) != replies->NumHosts)
        return;
    for (DWORD i = 0; i < replies->NumHosts; i++) {
        const FLiveHostReply& reply = replies->Hosts[i];
        UOnlineGameSettings* const settings = results(i).GameSettings;
        if (reply.DataSize && reply.Data) {
            FLivePacketReader reader(reply.Data, reply.DataSize);
            reader.ReadId(settings->OwningPlayerId);
            reader.ReadString(settings->OwningPlayerName);
            reader.ReadBytes(settings->ServerNonce, sizeof(settings->ServerNonce));
        }
        settings->PingInMs = reply.MedianPing;
    }
    const BYTE none[8] = {};
    for (INT i = 0; i < results.Num(); i++) {
        const UOnlineGameSettings* const settings = results(i).GameSettings;
        if (memcmp(settings->ServerNonce, none, sizeof(none)) == 0 || settings->OwningPlayerName.Len() == 0
            || memcmp(&settings->OwningPlayerId, none, sizeof(none)) == 0) {
            delete static_cast<FLiveHostInfo*>(results(i).PlatformData);
            results.Remove(i--);
        }
    }
}

// 824ac600
void UOnlineSubsystemLive::FreeSearchResults()
{
    if (!GameSearch || GameSearch->bIsSearchInProgress)
        return;
    for (INT i = 0; i < GameSearch->Results.Num(); i++)
        delete static_cast<FLiveHostInfo*>(GameSearch->Results(i).PlatformData);
    GameSearch->Results.Empty();
    GameSearch = nullptr;
}

// 824ac828
static DWORD JoinLiveGame(UOnlineSubsystemLive* live, DWORD user, UBOOL fromInvite)
{
    SetContexts(user, live->GameSettings);
    return StartCreate(live, new FLiveCreateSessionTask(&live->__OnJoinOnlineGameComplete__Delegate, 0, fromInvite),
        GetSessionFlags(live->GameSettings) & ~SESSION_Host, user);
}

// 824ac6b0
UBOOL UOnlineSubsystemLive::JoinOnlineGame(BYTE playerNum, FOnlineGameSearchResult& desiredGame)
{
    if (SessionInfo)
        return 0;
    GameSettings = desiredGame.GameSettings;
    auto* const session = new FLiveSession();
    SessionInfo = session;
    session->Info = *static_cast<const FLiveHostInfo*>(desiredGame.PlatformData);
    if (!GameSettings->bIsLanMatch)
        return WasStarted(JoinLiveGame(this, playerNum, GameSettings->bWasFromInvite));
    const DWORD error = XNetRegisterKey(&session->Info.SessionId, &session->Info.Key);
    if (error == LIVE_Ok) {
        RegisterLocalTalkers(this);
        CurrentGameState = OGS_Pending;
    }
    SendResult(this, __OnJoinOnlineGameComplete__Delegate, error == LIVE_Ok, ONLINESUBSYSTEMLIVE_OnJoinOnlineGameComplete);
    if (WasStarted(error))
        return 1;
    DropSession(this);
    return 0;
}

// 824ac988
UBOOL UOnlineSubsystemLive::GetResolvedConnectString(FString& connectInfo)
{
    const FLiveSession* const session = GetSession(this);
    BYTE ip[4];
    if (!session || XNetXnAddrToInAddr(&session->Info.Address, &session->Info.SessionId, ip) != 0)
        return 0;
    connectInfo = Printf(TEXT("%d.%d.%d.%d"), ip[0], ip[1], ip[2], ip[3]);
    return 1;
}

static UBOOL IsSamePlayer(const FUniqueNetId& a, const FUniqueNetId& b) { return memcmp(&a, &b, sizeof(a)) == 0; }

// 824aca28
UBOOL UOnlineSubsystemLive::RegisterPlayer(FUniqueNetId playerId, UBOOL bWasInvited)
{
    if (!GameSettings || !SessionInfo)
        return 0;
    for (DWORD user = 0; user < MAX_LocalUsers; user++) {
        FUniqueNetId local = {};
        if (XUserGetXUID(user, local) == 0 && IsSamePlayer(local, playerId))
            return 0;
    }
    if (GameSettings->bIsLanMatch) {
        RegisterRemoteTalker(playerId);
        SendResult(this, __OnRegisterPlayerComplete__Delegate, 1, ONLINESUBSYSTEMLIVE_OnRegisterPlayerComplete);
        return 1;
    }
    auto* const task = new FLiveJoinRemoteTask(&__OnRegisterPlayerComplete__Delegate, playerId, bWasInvited);
    const DWORD error = XSessionJoinRemote(GetSession(this)->Handle, 1, &task->PlayerId, &task->bPrivate, &task->Overlapped);
    if (!WasStarted(error)) {
        SendResult(this, __OnRegisterPlayerComplete__Delegate, 0, ONLINESUBSYSTEMLIVE_OnRegisterPlayerComplete);
        delete task;
        return 0;
    }
    RegisterRemoteTalker(playerId);
    AddTask(this, task);
    return 1;
}

// 824acc18: kept from the console: without a task the delegate hears of a failure
UBOOL UOnlineSubsystemLive::UnregisterPlayer(FUniqueNetId playerId)
{
    if (!GameSettings || !SessionInfo)
        return 0;
    DWORD error = LIVE_Ok;
    if (!GameSettings->bIsLanMatch && !IsSamePlayer(playerId, GameSettings->OwningPlayerId)) {
        auto* const task = new FLiveLeaveRemoteTask(&__OnUnregisterPlayerComplete__Delegate, playerId);
        error = XSessionLeaveRemote(GetSession(this)->Handle, 1, &task->PlayerId, &task->Overlapped);
        if (WasStarted(error)) {
            AddTask(this, task);
            return 1;
        }
        delete task;
    }
    SendResult(this, __OnUnregisterPlayerComplete__Delegate, 0, ONLINESUBSYSTEMLIVE_OnUnregisterPlayerComplete);
    return error == LIVE_Ok;
}

// 824adfc8
UBOOL UOnlineSubsystemLive::StartOnlineGame()
{
    if (!GameSettings || !SessionInfo)
        return 0;
    if (GameSettings->bIsLanMatch) {
        if (!GameSettings->bAllowJoinInProgress)
            CloseBeacon(this);
        CurrentGameState = OGS_InProgress;
        SendResult(this, __OnStartOnlineGameComplete__Delegate, 1);
        return 1;
    }
    if (CurrentGameState != OGS_Pending)
        return 0;
    FLiveSession* const session = GetSession(this);
    if (!GameSettings->bAllowJoinInProgress || GameSettings->bUsesArbitration)
        XNetQosListen(&session->Info.SessionId, nullptr, 0, 0, QOS_Disable);
    auto* const task = new FLiveStartSessionTask(&__OnStartOnlineGameComplete__Delegate, GameSettings->bUsesArbitration);
    return AddOrFail(this, task, XSessionStart(session->Handle, 0, &task->Overlapped));
}

// 824ae498: the rating of a player is worked out from the score and the team
static UBOOL WriteTrueSkill(UOnlineSubsystemLive* live, FUniqueNetId player, INT score, INT team)
{
    const FLiveSession* const session = GetSession(live);
    if (!session || !session->Handle || live->CurrentGameState != OGS_InProgress)
        return 0;
    FLiveProperty properties[2] = {};
    properties[0].Id = 0x1000800a;
    properties[0].Value.Type = SDT_Int32;
    properties[0].Value.Int = score;
    properties[1].Id = 0x1000800b;
    properties[1].Value.Type = SDT_Int32;
    properties[1].Value.Int = team;
    const FLiveStatsWrite view = { 0xffff0000, 2, properties };
    return XSessionWriteStats(session->Handle, player, 1, &view, nullptr) == 0;
}

// 824ae3b0
static UBOOL WriteTrueSkills(UOnlineSubsystemLive* live)
{
    const AGameReplicationInfo* const game = GWorld->GetWorldInfo()->GRI;
    if (!game)
        return 1;
    const auto* const rules = game->GameClass ? static_cast<const AGameInfo*>(game->GameClass->GetDefaultObject()) : nullptr;
    const UBOOL isTeamGame = rules && rules->bTeamGame;
    UBOOL worked = 1;
    for (INT i = 0; i < game->PRIArray.Num() && worked; i++) {
        const APlayerReplicationInfo* const player = game->PRIArray(i);
        if (player->bIsInactive)
            continue;
        if (!isTeamGame)
            worked = WriteTrueSkill(live, player->UniqueId, appTrunc(player->Score), player->PlayerID);
        else if (player->Team)
            worked = WriteTrueSkill(live, player->UniqueId, appTrunc(player->Team->Score), player->Team->TeamIndex);
    }
    return worked;
}

// 824b0a80
void UOnlineSubsystemLive::WriteTrueSkillForDroppedPlayer(FUniqueNetId netId) { WriteTrueSkill(this, netId, -1, 0xff); }

// 824ae1e0
UBOOL UOnlineSubsystemLive::EndOnlineGame()
{
    DWORD error = LIVE_LogicError;
    if (GameSettings && SessionInfo) {
        if (GameSettings->bIsLanMatch) {
            SendResult(this, __OnEndOnlineGameComplete__Delegate, 1);
            CurrentGameState = OGS_Ended;
            return 1;
        }
        if (CurrentGameState == OGS_InProgress) {
            if (!GameSettings->bUsesArbitration)
                WriteTrueSkills(this);
            CurrentGameState = OGS_Ending;
            auto* const task = new FLiveEndSessionTask(&__OnEndOnlineGameComplete__Delegate);
            error = XSessionEnd(GetSession(this)->Handle, &task->Overlapped);
            if (WasStarted(error)) {
                AddTask(this, task);
                return 1;
            }
            delete task;
        }
    }
    SendResult(this, __OnEndOnlineGameComplete__Delegate, 0);
    CurrentGameState = OGS_Ended;
    return 0;
}

// 824ae568
void UOnlineSubsystemLive::ParseArbitrationResults(const FLiveRegistrants* results)
{
    ArbitrationList.Empty();
    for (DWORD i = 0; i < results->NumRegistrants; i++) {
        const FLiveRegistrant& machine = results->Registrants[i];
        for (DWORD j = 0; j < machine.NumUsers; j++) {
            FOnlineArbitrationRegistrant& player = ArbitrationList(ArbitrationList.AddZeroed());
            player.MachineId = machine.MachineId;
            player.PlayerID = machine.Users[j];
            player.Trustworthiness = machine.Trustworthiness;
        }
    }
}

// 824ae6d8
UBOOL UOnlineSubsystemLive::RegisterForArbitration()
{
    if (GameSettings && SessionInfo && !GameSettings->bIsLanMatch && GameSettings->bUsesArbitration && CurrentGameState == OGS_Pending) {
        void* const session = GetSession(this)->Handle;
        QWORD nonce;
        memcpy(&nonce, GameSettings->ServerNonce, sizeof(nonce));
        DWORD size = 0;
        DWORD error = XSessionArbitrationRegister(session, 0, nonce, &size, nullptr, nullptr);
        if (error == LIVE_InsufficientBuffer && size) {
            auto* const task = new FLiveArbitrationTask(&__OnArbitrationRegistrationComplete__Delegate, size);
            error = XSessionArbitrationRegister(session, 0, nonce, &size, reinterpret_cast<FLiveRegistrants*>(task->Results), &task->Overlapped);
            if (WasStarted(error))
                AddTask(this, task);
            else
                delete task;
        }
        if (WasStarted(error))
            return 1;
    }
    SendResult(this, __OnArbitrationRegistrationComplete__Delegate, 0);
    return 0;
}

UBOOL UOnlineSubsystemLive::WriteArbitrationData() { return WriteTrueSkills(this); } // 824ae898

// 824ae8a0
UBOOL UOnlineSubsystemLive::AcceptGameInvite(BYTE localUserNum)
{
    FInviteData& invite = InviteCache[localUserNum];
    if (!invite.InviteData)
        return 0;
    // the invitation is used up whether joining works or not
    auto* const data = static_cast<FLiveInvite*>(invite.InviteData);
    invite.InviteData = nullptr;
    const UBOOL worked = JoinOnlineGame(localUserNum, invite.InviteSearch->Results(0));
    delete static_cast<FLiveHostInfo*>(invite.InviteSearch->Results(0).PlatformData);
    invite.InviteSearch->Results(0).PlatformData = nullptr;
    delete data;
    invite.InviteSearch = nullptr;
    return worked;
}
