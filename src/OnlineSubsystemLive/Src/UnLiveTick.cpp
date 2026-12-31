// starts the online subsystem, takes the notices of the system and ends the calls that are over.
#include "UnLiveBeacon.h"
#include "EngineNames.h"
#include "UnTcpNet.h"
#include "UnUI.h"
#include "UnWorld.h"
#include <cstdlib>


// 824a6f08
APlayerController* GetPlayerController(DWORD user)
{
    if (!GEngine)
        return nullptr;
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
        if (GEngine->GamePlayers(i) && GEngine->GamePlayers(i)->ControllerId == static_cast<INT>(user))
            return GEngine->GamePlayers(i)->Actor;
    return nullptr;
}

static void SendInterface(UOnlineSubsystemLive* live, FName event)
{
    struct { UObject* NewInterface; UBOOL ReturnValue; } parms = { live, 0 };
    live->ProcessEvent(live->FindFunctionChecked(event), &parms);
}

// tells everyone on the list
static void SendToAll(UOnlineSubsystemLive* live, TArray<FScriptDelegate>& delegates, void* parms)
{
    for (INT i = 0; i < delegates.Num(); i++)
        live->ProcessDelegate(NAME_None, &delegates(i), parms);
}

static void SendIfSet(UOnlineSubsystemLive* live, TArray<FScriptDelegate>& delegates, FName name)
{
    for (INT i = 0; i < delegates.Num(); i++)
        if (IsDelegateSet(delegates(i)))
            live->ProcessDelegate(name, &delegates(i), nullptr);
}

// remembers who is signed in and reads what they downloaded
static void UpdateSignin(UOnlineSubsystemLive* live, DWORD user)
{
    live->LastXuids[user] = {};
    XUserGetXUID(user, live->LastXuids[user]);
    if (XUserGetSigninState(user) != SIGNIN_None) {
        live->LastSignInMask |= 1 << user;
        live->ReadContentList(static_cast<BYTE>(user));
    }
}

static INT GetInputDevices()
{
    INT mask = 0;
    BYTE capabilities[20];
    for (DWORD user = 0; user < MAX_LocalUsers; user++)
        if (XInputGetCapabilities(user, 1, capabilities) == 0)
            mask |= 1 << user;
    return mask;
}

// 824a7fd8
UBOOL UOnlineSubsystemLive::Init()
{
    SendInterface(this, ENGINE_SetPlayerInterface);
    SendInterface(this, ENGINE_SetPlayerInterfaceEx);
    SendInterface(this, ENGINE_SetSystemInterface);
    SendInterface(this, ENGINE_SetGameInterface);
    SendInterface(this, ENGINE_SetContentInterface);
    SendInterface(this, ENGINE_SetStatsInterface);
    if (CreateVoice())
        SendInterface(this, ENGINE_SetVoiceInterface);
    for (DWORD user = 0; user < MAX_LocalUsers; user++) {
        ProfileCache[user].Profile = nullptr;
        UpdateSignin(this, user);
    }
    LastInputDeviceConnectedMask |= GetInputDevices();
    NotificationHandle = XNotifyCreateListener(7);
    return NotificationHandle != nullptr;
}

// 824a8290
UBOOL UOnlineSubsystemLive::CreateVoice()
{
#if defined(__vita__)
    // no headset is ever found here, and the library keeps a thread that wakes a hundred times a second and a silent voice in the
    // mix for one. EDAY_VOICE=1: started all the same
    if (!std::getenv("EDAY_VOICE"))
        return 0;
#endif
    static constexpr XeVoice::Mode chat = XeVoice::ChatMode; // 8205a810
    XeVoice::EngineSettings settings = {};
    settings.MaxLocalTalkers = std::min(MaxLocalTalkers, 4);
    settings.MaxRemoteTalkers = std::min(MaxRemoteTalkers, 30);
    settings.LocalModes = &chat;
    settings.NumLocalModes = 1;
    settings.RemoteModes = &chat;
    settings.NumRemoteModes = 1;
    void* thread = nullptr;
    XeVoice::IEngine* engine = nullptr;
    const INT result = XeVoice::CreateEngine(settings, &thread, engine);
    VoiceEngine = engine;
    if (result < 0)
        return 0;
    if (XSetThreadProcessor(thread, 4) != -1)
        return 1;
    engine->Release();
    VoiceEngine = nullptr;
    return 0;
}

// 824a8388
void UOnlineSubsystemLive::Tick(FLOAT deltaTime)
{
    DWORD id = 0, parameter = 0;
    while (XNotifyGetNext(NotificationHandle, 0, &id, &parameter))
        ProcessNotification(id, parameter);
    FinishTasks();
    TickBeacon(this, deltaTime);
    if (VoiceEngine) {
        TickVoice();
        return;
    }
    // nobody plays what the others say: it would pile up
    for (INT i = 0; i < GVoiceData.RemotePackets.Num(); i++)
        GVoiceData.RemotePackets(i)->Release();
    GVoiceData.RemotePackets.Empty();
}

enum ELiveNotice : DWORD {
    NOTICE_SystemScreen = 0x9,
    NOTICE_SigninChanged = 0xa,
    NOTICE_ProfileChanged = 0xe,
    NOTICE_MuteListChanged = 0x11,
    NOTICE_InputDevicesChanged = 0x12,
    NOTICE_ConnectionChanged = 0x2000001,
    NOTICE_InviteAccepted = 0x2000002,
    NOTICE_LinkStateChanged = 0x2000003,
    NOTICE_ContentInstalled = 0x2000007,
    NOTICE_FriendPresenceChanged = 0x4000002,
    NOTICE_FriendAdded = 0x4000003,
};

// 824a8458
void UOnlineSubsystemLive::ProcessNotification(DWORD id, DWORD parameter)
{
    switch (id) {
    case NOTICE_SystemScreen: OnSystemScreen(parameter != 0); break;
    case NOTICE_SigninChanged: OnSigninChanged(); break;
    case NOTICE_ProfileChanged:
        for (DWORD user = 0; user < MAX_LocalUsers; user++)
            if (parameter & 1 << user)
                ProcessDelegate(NAME_None, &ProfileDataChangedDelegates[user], nullptr);
        break;
    case NOTICE_MuteListChanged:
        if (IsDelegateSet(__OnMutingChange__Delegate))
            ProcessDelegate(ONLINESUBSYSTEMLIVE_OnMutingChange, &__OnMutingChange__Delegate, nullptr);
        UpdateMuteLists();
        break;
    case NOTICE_InputDevicesChanged: OnInputDevicesChanged(); break;
    case NOTICE_ConnectionChanged: OnConnectionChanged(parameter); break;
    case NOTICE_InviteAccepted: OnInviteAccepted(parameter); break;
    case NOTICE_LinkStateChanged: {
        struct { BITFIELD bIsConnected : 1; } parms = {};
        parms.bIsConnected = parameter != 0;
        SendToAll(this, LinkStatusChangeDelegates, &parms);
        break;
    }
    case NOTICE_ContentInstalled:
        RemoveContent(MAX_LocalUsers);
        for (DWORD user = 0; user < MAX_LocalUsers; user++)
            if (XUserGetSigninState(user) != SIGNIN_None)
                ReadContentList(static_cast<BYTE>(user));
        break;
    case NOTICE_FriendPresenceChanged:
    case NOTICE_FriendAdded:
        if (IsDelegateSet(__OnFriendsChange__Delegate))
            ProcessDelegate(ONLINESUBSYSTEMLIVE_OnFriendsChange, &__OnFriendsChange__Delegate, nullptr);
        break;
    }
}

// 824a8748
void UOnlineSubsystemLive::OnSigninChanged()
{
    SendIfSet(this, AllLoginDelegates.Delegates, ONLINESUBSYSTEMLIVE_OnLoginChange);
    RemoveContent(MAX_LocalUsers);
    for (DWORD user = 0; user < MAX_LocalUsers; user++) {
        FUniqueNetId player = {};
        const UBOOL isSignedIn = XUserGetSigninState(user) != SIGNIN_None;
        XUserGetXUID(user, player);
        const UBOOL wasSignedIn = (LastSignInMask & 1 << user) != 0;
        if (isSignedIn != wasSignedIn || memcmp(&player, &LastXuids[user], sizeof(player)) != 0) {
            ProfileCache[user].Profile = nullptr;
            SendIfSet(this, PlayerLoginDelegates[user].Delegates, ONLINESUBSYSTEMLIVE_OnLoginChange);
        }
    }
    LastSignInMask = 0;
    for (DWORD user = 0; user < MAX_LocalUsers; user++)
        UpdateSignin(this, user);
    if (GameSettings)
        for (DWORD user = 0; user < MAX_LocalUsers; user++) {
            const UBOOL isOnline = XUserGetSigninState(user) == SIGNIN_Live;
            if (LocalTalkers[user].bHasVoice && !isOnline)
                UnregisterLocalTalker(static_cast<BYTE>(user));
            else if (!LocalTalkers[user].bHasVoice && isOnline)
                RegisterLocalTalker(static_cast<BYTE>(user));
        }
    bIsInSignInUI = 0;
}

// 824a8a28: looks for the game the player was invited to
void UOnlineSubsystemLive::OnInviteAccepted(DWORD user)
{
    FInviteData& cache = InviteCache[user];
    if (!cache.InviteData)
        cache.InviteData = new FLiveInvite;
    if (cache.InviteSearch && cache.InviteSearch->Results.Num() > 0) {
        delete static_cast<FLiveHostInfo*>(cache.InviteSearch->Results(0).PlatformData);
        cache.InviteSearch->Results(0).PlatformData = nullptr;
        cache.InviteSearch = nullptr;
    }
    auto* const invite = static_cast<FLiveInvite*>(cache.InviteData);
    *invite = {};
    if (XInviteGetAcceptedInfo(user, invite) != 0)
        return;
    const FLiveSessionId& id = invite->Host.SessionId;
    if (SessionInfo && memcmp(&GetSession(this)->Info.SessionId, &id, sizeof(id)) == 0)
        return;
    DWORD size = 0;
    if (XSessionSearchByID(id, user, &size, nullptr, nullptr) != LIVE_InsufficientBuffer || !size)
        return;
    auto* const task = new FLiveInviteTask(&cache.InviteDelegate, user, size);
    if (WasStarted(XSessionSearchByID(id, user, &size, reinterpret_cast<FLiveSearchResults*>(task->Results), &task->Overlapped)))
        AddTask(this, task);
    else
        delete task;
}

// 824a8be8
void UOnlineSubsystemLive::OnSystemScreen(UBOOL bIsOpening)
{
    struct { BITFIELD bIsOpening : 1; } parms = {};
    parms.bIsOpening = bIsOpening ? 1 : 0;
    SendToAll(this, ExternalUIChangeDelegates, &parms);
    // the screen went away and nobody signed in
    if (!bIsOpening && bIsInSignInUI) {
        SendIfSet(this, LoginCancelledDelegates, ONLINESUBSYSTEMLIVE_OnLoginCancelled);
        bIsInSignInUI = 0;
    }
}

// 824a8d40
void UOnlineSubsystemLive::OnInputDevicesChanged()
{
    const INT mask = GetInputDevices();
    for (DWORD user = 0; user < MAX_LocalUsers; user++) {
        if (!((mask ^ LastInputDeviceConnectedMask) & 1 << user))
            continue;
        struct { INT ControllerId; BITFIELD bIsConnected : 1; } parms = {};
        parms.ControllerId = user;
        parms.bIsConnected = (mask & 1 << user) != 0;
        SendToAll(this, ControllerChangeDelegates, &parms);
    }
    LastInputDeviceConnectedMask = mask;
}

// 824a8e30
void UOnlineSubsystemLive::OnConnectionChanged(DWORD status)
{
    struct { BYTE ConnectionStatus; } parms;
    switch (status) {
    case 0x001510f0: parms.ConnectionStatus = OSCS_Connected; break;
    case 0x001510f1: parms.ConnectionStatus = OSCS_NotConnected; break;
    case 0x80151000: parms.ConnectionStatus = OSCS_NoNetworkConnection; break;
    case 0x80151001: parms.ConnectionStatus = OSCS_ServiceUnavailable; break;
    case 0x80151002: parms.ConnectionStatus = OSCS_UpdateRequired; break;
    case 0x80151003: parms.ConnectionStatus = OSCS_ServersTooBusy; break;
    case 0x80151005: parms.ConnectionStatus = OSCS_DuplicateLoginDetected; break;
    case 0x80151006: parms.ConnectionStatus = OSCS_InvalidUser; break;
    default: parms.ConnectionStatus = OSCS_ConnectionDropped; break;
    }
    SendToAll(this, ConnectionStatusChangeDelegates, &parms);
}

// 824a8f58
void UOnlineSubsystemLive::FinishTasks()
{
    for (INT i = 0; i < AsyncTasks.Num(); i++) {
        auto* const task = static_cast<FLiveTask*>(AsyncTasks(i));
        if (task->Overlapped.Error == LIVE_Pending || !task->Finish(this))
            continue;
        if (task->Delegate)
            SendResult(this, *task->Delegate, task->GetError() == LIVE_Ok);
        delete task;
        AsyncTasks.Remove(i--);
    }
}

// 824a9360: what the players here said goes to the network
static void TakeLocalVoice(UOnlineSubsystemLive* live)
{
    DWORD ready = GetVoice(live)->GetDataReadyFlags();
    for (DWORD user = 0; ready; ready >>= 1, user++) {
        if (!(ready & 1))
            continue;
        live->LocalTalkers[user].bWasTalking = 1;
        FVoicePacket& packet = GVoiceData.LocalPackets[user];
        DWORD size = sizeof(packet.Data) - packet.Length;
        if (size == 0) {
            packet.Length = 0;
            continue;
        }
        DWORD packets = 0;
        FUniqueNetId sender = {};
        XUserGetXUID(user, sender);
        memcpy(&packet.Sender, &sender, sizeof(sender));
        if (GetVoice(live)->GetLocalChatData(user, packet.Data + packet.Length, &size, &packets) >= 0)
            packet.Length += static_cast<WORD>(size);
    }
}

// 824a9460: what came from the network is played
static void PlayRemoteVoice(UOnlineSubsystemLive* live)
{
    for (INT i = 0; i < GVoiceData.RemotePackets.Num(); i++) {
        FVoicePacket* const packet = GVoiceData.RemotePackets(i);
        if (!packet)
            continue;
        FUniqueNetId sender;
        memcpy(&sender, &packet->Sender, sizeof(sender));
        DWORD size = packet->Length;
        GetVoice(live)->SubmitIncomingChatData(ToVoicePlayer(sender), packet->Data, &size);
        if (live->TalkingDelegates.Num() > 0)
            for (INT t = 0; t < live->RemoteTalkers.Num(); t++)
                if (memcmp(&live->RemoteTalkers(t).TalkerId, &sender, sizeof(sender)) == 0)
                    live->RemoteTalkers(t).bWasTalking = 1;
        packet->Release();
    }
    GVoiceData.RemotePackets.Empty(GVoiceData.RemotePackets.Num());
}

static void SendTalking(UOnlineSubsystemLive* live, const FUniqueNetId& player)
{
    struct { FUniqueNetId Player; } parms = { player };
    for (INT i = 0; i < live->TalkingDelegates.Num(); i++)
        live->ProcessDelegate(ONLINESUBSYSTEMLIVE_OnPlayerTalking, &live->TalkingDelegates(i), &parms);
}

// 824a91a8
void UOnlineSubsystemLive::TickVoice()
{
    if (!GSocketSubsystem->RequiresChatDataBeSeparate() || !GameSettings)
        return;
    TakeLocalVoice(this);
    PlayRemoteVoice(this);
    if (TalkingDelegates.Num() < 1)
        return;
    for (DWORD user = 0; user < MAX_LocalUsers; user++) {
        FLocalTalker& talker = LocalTalkers[user];
        if (!talker.bHasVoice || !talker.bWasTalking)
            continue;
        FUniqueNetId player = {};
        if (XUserGetXUID(user, player) == 0)
            SendTalking(this, player);
        talker.bWasTalking = 0;
    }
    for (INT i = 0; i < RemoteTalkers.Num(); i++)
        if (RemoteTalkers(i).bWasTalking && RemoteTalkers(i).NumberOfMutes == 0) {
            SendTalking(this, RemoteTalkers(i).TalkerId);
            RemoteTalkers(i).bWasTalking = 0;
        }
}
