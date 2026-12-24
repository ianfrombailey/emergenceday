// script structs and native classes of OnlineSubsystemLive. written by tools/gen_classes.py, do not edit.
#pragma once

#include "UnrealScriptTestClasses.h"

class APlayerController;
class FLiveSearchData;
class UOnlineGameSearch;
class UOnlineGameSettings;
class UOnlineProfileSettings;
class UOnlineStatsRead;
class UOnlineStatsWrite;
class UOnlineSubsystemLive;

struct FFriendsListCache
{
    TArray<FOnlineFriend> Friends;
    BYTE ReadState;
    FScriptDelegate ReadCompleteDelegate;

    FFriendsListCache() = default;
    FFriendsListCache(ENoInit) : Friends(NoInit), ReadCompleteDelegate(NoInit) {}
};

struct FLoginDelegates
{
    TArray<FScriptDelegate> Delegates;

    FLoginDelegates() = default;
    FLoginDelegates(ENoInit) : Delegates(NoInit) {}
};

struct FContentListCache
{
    TArray<FOnlineContent> Content;
    BYTE ReadState;
    FScriptDelegate ContentChangeDelegate;
    FScriptDelegate ReadCompleteDelegate;
    INT NewDownloadCount;
    INT TotalDownloadCount;
    FScriptDelegate QueryDownloadsDelegate;

    FContentListCache() = default;
    FContentListCache(ENoInit) : Content(NoInit), ContentChangeDelegate(NoInit), ReadCompleteDelegate(NoInit), QueryDownloadsDelegate(NoInit) {}
};

struct FDeviceIdCache
{
    INT DeviceID;
    FScriptDelegate DeviceSelectionMulticast;
    TArray<FScriptDelegate> DeviceSelectionDelegates;

    FDeviceIdCache() = default;
    FDeviceIdCache(ENoInit) : DeviceSelectionMulticast(NoInit), DeviceSelectionDelegates(NoInit) {}
};

struct FProfileSettingsCache
{
    class UOnlineProfileSettings* Profile;
    FScriptDelegate ReadDelegate;
    TArray<FScriptDelegate> ReadDelegates;
    FScriptDelegate WriteDelegate;

    FProfileSettingsCache() = default;
    FProfileSettingsCache(ENoInit) : ReadDelegate(NoInit), ReadDelegates(NoInit), WriteDelegate(NoInit) {}
};

struct FTalkerPriority
{
    INT CurrentPriority;
    INT LastPriority;
};

struct FLocalTalker
{
    BITFIELD bHasVoice : 1;
    BITFIELD bUseLoopback : 1;
    BITFIELD bWasTalking : 1;
};

struct FRemoteTalker
{
    FTalkerPriority LocalPriorities[4];
    FUniqueNetId TalkerId;
    INT NumberOfMutes;
    BITFIELD bWasTalking : 1;
};

struct FInviteData
{
    FScriptDelegate InviteDelegate;
    void* InviteData;
    class UOnlineGameSearch* InviteSearch;

    FInviteData() = default;
    FInviteData(ENoInit) : InviteDelegate(NoInit) {}
};

class UOnlineSubsystemLive : public UOnlineSubsystem
{
    DECLARE_CLASS(UOnlineSubsystemLive, UOnlineSubsystem, UObject, 0x4, "OnlineSubsystemLive", "Engine")

    virtual UBOOL Init(); // 0xd0, 824a7fd8
    virtual UBOOL ShowLoginUI(UBOOL bShowOnlineOnly); // 0xd4, 824aa1a0
    virtual BYTE GetLoginStatus(BYTE localUserNum); // 0xd8, 824aa220
    virtual UBOOL GetUniquePlayerId(BYTE localUserNum, FUniqueNetId& playerId); // 0xdc, 824aa2a8
    virtual FString GetPlayerNickname(BYTE localUserNum); // 0xe0, 824aa300
    virtual BYTE CanPlayOnline(BYTE localUserNum); // 0xe4, 824aa390
    virtual BYTE CanCommunicate(BYTE localUserNum); // 0xe8, 824aa420
    virtual BYTE CanDownloadUserContent(BYTE localUserNum); // 0xec, 824aa4d0
    virtual BYTE CanPurchaseContent(BYTE localUserNum); // 0xf0, 824aa6e0
    virtual BYTE CanViewPlayerProfiles(BYTE localUserNum); // 0xf4, 824aa580
    virtual BYTE CanShowPresenceInformation(BYTE localUserNum); // 0xf8, 824aa630
    virtual UBOOL IsFriend(BYTE localUserNum, FUniqueNetId playerId); // 0xfc, 824aa770
    virtual UBOOL AreAnyFriends(BYTE localUserNum, TArray<FFriendsQuery>& query); // 0x100, 824aa7d0
    virtual UBOOL IsMuted(BYTE localUserNum, FUniqueNetId playerId); // 0x104, 824aa8a8
    virtual UBOOL ShowFriendsUI(BYTE localUserNum); // 0x108, 824aa8f0
    virtual UBOOL ShowFriendsInviteUI(BYTE localUserNum, FUniqueNetId playerId); // 0x10c, 824aa948
    virtual UBOOL ShowFeedbackUI(BYTE localUserNum, FUniqueNetId playerId); // 0x110, 824aa9a0
    virtual UBOOL ShowGamerCardUI(BYTE localUserNum, FUniqueNetId playerId); // 0x114, 824aa9f8
    virtual UBOOL ShowMessagesUI(BYTE localUserNum); // 0x118, 824aaa50
    virtual UBOOL ShowAchievementsUI(BYTE localUserNum); // 0x11c, 824aaaa8
    virtual UBOOL ShowPlayersUI(BYTE localUserNum); // 0x120, 824aab00
    virtual UBOOL ShowKeyboardUI(BYTE localUserNum, const FString& titleText, const FString& descriptionText, UBOOL bShouldValidate, const FString& defaultText, INT maxResultLength); // 0x124, 824aab58
    virtual UBOOL HasLinkConnection(); // 0x128, 824aad60
    virtual void SetNetworkNotificationPosition(BYTE newPos); // 0x12c, 824aad88
    virtual UBOOL IsControllerConnected(INT controllerId); // 0x130, 824aae20
    virtual BYTE GetNATType(); // 0x134, 824aae40
    virtual UBOOL CreateOnlineGame(BYTE hostingPlayerNum, class UOnlineGameSettings* newGameSettings); // 0x138, 824ab130
    virtual UBOOL DestroyOnlineGame(); // 0x13c, 824ab898
    virtual UBOOL FindOnlineGames(BYTE searchingPlayerNum, class UOnlineGameSearch* searchSettings); // 0x140, 824abca0
    virtual void FreeSearchResults(); // 0x144, 824ac600
    virtual UBOOL JoinOnlineGame(BYTE playerNum, FOnlineGameSearchResult& desiredGame); // 0x148, 824ac6b0
    virtual UBOOL GetResolvedConnectString(FString& connectInfo); // 0x14c, 824ac988
    virtual UBOOL RegisterPlayer(FUniqueNetId playerId, UBOOL bWasInvited); // 0x150, 824aca28
    virtual UBOOL UnregisterPlayer(FUniqueNetId playerId); // 0x154, 824acc18
    virtual UBOOL ReadProfileSettings(BYTE localUserNum, class UOnlineProfileSettings* profileSettings); // 0x158, 824acdb0
    virtual UBOOL WriteProfileSettings(BYTE localUserNum, class UOnlineProfileSettings* profileSettings); // 0x15c, 824ad5c0
    virtual void SetRichPresence(BYTE localUserNum, INT presenceMode, TArray<FLocalizedStringSetting>& localizedStringSettings, TArray<FSettingsProperty>& properties); // 0x160, 824ad888
    virtual UBOOL ShowInviteUI(BYTE localUserNum, const FString& inviteText); // 0x164, 824ad970
    virtual UBOOL ShowContentMarketplaceUI(BYTE localUserNum); // 0x168, 824ada10
    virtual UBOOL ShowMembershipMarketplaceUI(BYTE localUserNum); // 0x16c, 824ada70
    virtual UBOOL ShowDeviceSelectionUI(BYTE localUserNum, INT sizeNeeded, UBOOL bForceShowUI); // 0x170, 824adad0
    virtual INT GetDeviceSelectionResults(BYTE localPlayerNum, FString& deviceName); // 0x174, 824adc38
    virtual UBOOL IsDeviceValid(INT deviceId); // 0x178, 824add00
    virtual UBOOL UnlockAchievement(BYTE localUserNum, INT achievementId); // 0x17c, 824add50
    virtual UBOOL UnlockGamerPicture(BYTE localUserNum, INT pictureId); // 0x180, 824aded0
    virtual UBOOL StartOnlineGame(); // 0x184, 824adfc8
    virtual UBOOL EndOnlineGame(); // 0x188, 824ae1e0
    virtual UBOOL RegisterForArbitration(); // 0x18c, 824ae6d8
    virtual UBOOL WriteArbitrationData(); // 0x190, 824ae898
    virtual UBOOL AcceptGameInvite(BYTE localUserNum); // 0x194, 824ae8a0
    virtual UBOOL ReadFriendsList(BYTE localUserNum, INT count, INT startingAt); // 0x198, 824aeb50
    virtual BYTE GetFriendsList(BYTE localUserNum, TArray<FOnlineFriend>& friends, INT count, INT startingAt); // 0x19c, 824aed70
    virtual UBOOL ReadContentList(BYTE localUserNum); // 0x1a0, 824aef88
    virtual BYTE GetContentList(BYTE localUserNum, TArray<FOnlineContent>& contentList); // 0x1a4, 824af1d8
    virtual UBOOL QueryAvailableDownloads(BYTE localUserNum); // 0x1a8, 824af228
    virtual UBOOL RegisterLocalTalker(BYTE localUserNum); // 0x1ac, 824af398
    virtual UBOOL UnregisterLocalTalker(BYTE localUserNum); // 0x1b0, 824af488
    virtual UBOOL RegisterRemoteTalker(FUniqueNetId playerId); // 0x1b4, 824af518
    virtual UBOOL UnregisterRemoteTalker(FUniqueNetId playerId); // 0x1b8, 824af600
    virtual UBOOL IsLocalPlayerTalking(BYTE localUserNum); // 0x1bc, 824af6b8
    virtual UBOOL IsRemotePlayerTalking(FUniqueNetId playerId); // 0x1c0, 824af6d0
    virtual UBOOL IsHeadsetPresent(BYTE localUserNum); // 0x1c4, 824af6f8
    virtual UBOOL SetRemoteTalkerPriority(BYTE localUserNum, FUniqueNetId playerId, INT priority); // 0x1c8, 824af710
    virtual UBOOL MuteRemoteTalker(BYTE localUserNum, FUniqueNetId playerId); // 0x1cc, 824af7a8
    virtual UBOOL UnmuteRemoteTalker(BYTE localUserNum, FUniqueNetId playerId); // 0x1d0, 824af848
    virtual UBOOL ReadOnlineStats(TArray<FUniqueNetId>& players, class UOnlineStatsRead* statsRead); // 0x1d4, 824afdb8
    virtual UBOOL ReadOnlineStatsForFriends(BYTE localUserNum, class UOnlineStatsRead* statsRead); // 0x1d8, 824b0080
    virtual UBOOL ReadOnlineStatsByRank(class UOnlineStatsRead* statsRead, INT startIndex, INT numToRead); // 0x1dc, 824b01b0
    virtual UBOOL ReadOnlineStatsByRankAroundPlayer(BYTE localUserNum, class UOnlineStatsRead* statsRead, INT numRows); // 0x1e0, 824b03e0
    virtual void FreeStats(class UOnlineStatsRead* statsRead); // 0x1e4, 824b0768
    virtual UBOOL WriteOnlineStats(FUniqueNetId player, class UOnlineStatsWrite* statsWrite); // 0x1e8, 824b0778
    virtual UBOOL FlushOnlineStats(); // 0x1ec, 824b0940
    virtual void WriteTrueSkillForDroppedPlayer(FUniqueNetId netId); // 0x1f0, 824b0a80
    void UpdateMuteList(DWORD user, class APlayerController* controller); // 824af988
    void UpdateMuteLists(); // 824af918
    virtual void ProcessNotification(DWORD id, DWORD parameter); // 0x1f4, 824a8458
    void Tick(FLOAT deltaTime) override; // 824a8388
    UBOOL CreateVoice(); // 824a8290
    void FinishTasks(); // 824a8f58
    void TickVoice(); // 824a91a8
    void OnSigninChanged(); // 824a8748
    void OnInviteAccepted(DWORD user); // 824a8a28
    void OnSystemScreen(UBOOL bIsOpening); // 824a8be8
    void OnInputDevicesChanged(); // 824a8d40
    void OnConnectionChanged(DWORD status); // 824a8e30
    void JoinLocalPlayers(UBOOL bFromInvite); // 824ae958
    void ModifySession(INT publicSlots, INT privateSlots); // 824b0a90
    void ParseSearchResults(class UOnlineGameSearch* search, const struct FLiveSearchResults* results); // 824ac488
    UBOOL AskHosts(class FLiveSearchData* data); // 824ab240
    void ParseHostReplies(const struct FLiveHostReplies* replies); // 824ab318
    void ParseArbitrationResults(const struct FLiveRegistrants* results); // 824ae568
    void ParseStatsResults(const struct FLiveStatsResults* results); // 824afad0
    void AddFriend(DWORD user, const struct FLiveFriend* from); // 824aee68
    void* NotificationHandle;
    void* SessionInfo;
    INT NumLogins;
    BYTE CurrentNotificationPosition;
    BYTE CurrentGameState;
    BYTE SystemLinkState;
    BYTE SystemLinkNonce[8];
    BYTE QoSPacket[512];
    TArray<void*> AsyncTasks{NoInit};
    class UOnlineGameSettings* GameSettings;
    class UOnlineGameSearch* GameSearch;
    FFriendsListCache FriendsCache[4]{NoInit, NoInit, NoInit, NoInit};
    FLoginDelegates PlayerLoginDelegates[4]{NoInit, NoInit, NoInit, NoInit};
    FLoginDelegates AllLoginDelegates{NoInit};
    INT LastSignInMask;
    FUniqueNetId LastXuids[4];
    FContentListCache ContentCache[4]{NoInit, NoInit, NoInit, NoInit};
    INT SystemLinkAnnouncePort;
    void* SysLinkSocket;
    FLOAT SystemLinkQueryTimeLeft;
    FLOAT SystemLinkQueryTimeout;
    FString KeyboardInputResults{NoInit};
    FDeviceIdCache DeviceCache[4]{NoInit, NoInit, NoInit, NoInit};
    FProfileSettingsCache ProfileCache[4]{NoInit, NoInit, NoInit, NoInit};
    void* VoiceEngine;
    INT MaxLocalTalkers;
    INT MaxRemoteTalkers;
    FLocalTalker LocalTalkers[4];
    TArray<FRemoteTalker> RemoteTalkers{NoInit};
    TArray<FScriptDelegate> TalkingDelegates{NoInit};
    FScriptDelegate AchievementDelegates[4]{NoInit, NoInit, NoInit, NoInit};
    class UOnlineStatsRead* CurrentStatsRead;
    BITFIELD bIsInSignInUI : 1;
    BITFIELD bShouldLogArbitrationData : 1;
    BITFIELD bShouldLogStatsData : 1;
    BITFIELD bShouldPerformBandwidthEstimate : 1;
    TArray<FScriptDelegate> LoginCancelledDelegates{NoInit};
    TArray<FScriptDelegate> FindOnlineGamesCompleteDelegates{NoInit};
    TArray<FScriptDelegate> ReadOnlineStatsCompleteDelegates{NoInit};
    TArray<FScriptDelegate> ExternalUIChangeDelegates{NoInit};
    TArray<FScriptDelegate> ControllerChangeDelegates{NoInit};
    INT LastInputDeviceConnectedMask;
    TArray<FScriptDelegate> ConnectionStatusChangeDelegates{NoInit};
    TArray<FScriptDelegate> LinkStatusChangeDelegates{NoInit};
    TArray<FOnlineArbitrationRegistrant> ArbitrationList{NoInit};
    FInviteData InviteCache[4]{NoInit, NoInit, NoInit, NoInit};
    FScriptDelegate ProfileDataChangedDelegates[4]{NoInit, NoInit, NoInit, NoInit};
    INT UpstreamBandwidthEstimate;
    FScriptDelegate __OnLoginChange__Delegate{NoInit};
    FScriptDelegate __OnLoginCancelled__Delegate{NoInit};
    FScriptDelegate __OnMutingChange__Delegate{NoInit};
    FScriptDelegate __OnFriendsChange__Delegate{NoInit};
    FScriptDelegate __OnKeyboardInputComplete__Delegate{NoInit};
    FScriptDelegate __OnLinkStatusChange__Delegate{NoInit};
    FScriptDelegate __OnExternalUIChange__Delegate{NoInit};
    FScriptDelegate __OnControllerChange__Delegate{NoInit};
    FScriptDelegate __OnConnectionStatusChange__Delegate{NoInit};
    FScriptDelegate __OnCreateOnlineGameComplete__Delegate{NoInit};
    FScriptDelegate __OnDestroyOnlineGameComplete__Delegate{NoInit};
    FScriptDelegate __OnFindOnlineGamesComplete__Delegate{NoInit};
    FScriptDelegate __OnJoinOnlineGameComplete__Delegate{NoInit};
    FScriptDelegate __OnRegisterPlayerComplete__Delegate{NoInit};
    FScriptDelegate __OnUnregisterPlayerComplete__Delegate{NoInit};
    FScriptDelegate __OnReadProfileSettingsComplete__Delegate{NoInit};
    FScriptDelegate __OnWriteProfileSettingsComplete__Delegate{NoInit};
    FScriptDelegate __OnDeviceSelectionComplete__Delegate{NoInit};
    FScriptDelegate __OnUnlockAchievementComplete__Delegate{NoInit};
    FScriptDelegate __OnProfileDataChanged__Delegate{NoInit};
    FScriptDelegate __OnStartOnlineGameComplete__Delegate{NoInit};
    FScriptDelegate __OnEndOnlineGameComplete__Delegate{NoInit};
    FScriptDelegate __OnArbitrationRegistrationComplete__Delegate{NoInit};
    FScriptDelegate __OnReadFriendsComplete__Delegate{NoInit};
    FScriptDelegate __OnGameInviteAccepted__Delegate{NoInit};
    FScriptDelegate __OnContentChange__Delegate{NoInit};
    FScriptDelegate __OnReadContentComplete__Delegate{NoInit};
    FScriptDelegate __OnQueryAvailableDownloadsComplete__Delegate{NoInit};
    FScriptDelegate __OnPlayerTalking__Delegate{NoInit};
    FScriptDelegate __OnReadOnlineStatsComplete__Delegate{NoInit};
    FScriptDelegate __OnFlushOnlineStatsComplete__Delegate{NoInit};

    void execWriteTrueSkillForDroppedPlayer(FFrame& Stack, RESULT_DECL);
    void execFlushOnlineStats(FFrame& Stack, RESULT_DECL);
    void execWriteOnlineStats(FFrame& Stack, RESULT_DECL);
    void execFreeStats(FFrame& Stack, RESULT_DECL);
    void execReadOnlineStatsByRankAroundPlayer(FFrame& Stack, RESULT_DECL);
    void execReadOnlineStatsByRank(FFrame& Stack, RESULT_DECL);
    void execReadOnlineStatsForFriends(FFrame& Stack, RESULT_DECL);
    void execReadOnlineStats(FFrame& Stack, RESULT_DECL);
    void execUnmuteRemoteTalker(FFrame& Stack, RESULT_DECL);
    void execMuteRemoteTalker(FFrame& Stack, RESULT_DECL);
    void execSetRemoteTalkerPriority(FFrame& Stack, RESULT_DECL);
    void execIsHeadsetPresent(FFrame& Stack, RESULT_DECL);
    void execIsRemotePlayerTalking(FFrame& Stack, RESULT_DECL);
    void execIsLocalPlayerTalking(FFrame& Stack, RESULT_DECL);
    void execUnregisterRemoteTalker(FFrame& Stack, RESULT_DECL);
    void execRegisterRemoteTalker(FFrame& Stack, RESULT_DECL);
    void execUnregisterLocalTalker(FFrame& Stack, RESULT_DECL);
    void execRegisterLocalTalker(FFrame& Stack, RESULT_DECL);
    void execQueryAvailableDownloads(FFrame& Stack, RESULT_DECL);
    void execGetContentList(FFrame& Stack, RESULT_DECL);
    void execReadContentList(FFrame& Stack, RESULT_DECL);
    void execGetFriendsList(FFrame& Stack, RESULT_DECL);
    void execReadFriendsList(FFrame& Stack, RESULT_DECL);
    void execAcceptGameInvite(FFrame& Stack, RESULT_DECL);
    void execWriteArbitrationData(FFrame& Stack, RESULT_DECL);
    void execRegisterForArbitration(FFrame& Stack, RESULT_DECL);
    void execEndOnlineGame(FFrame& Stack, RESULT_DECL);
    void execStartOnlineGame(FFrame& Stack, RESULT_DECL);
    void execUnlockGamerPicture(FFrame& Stack, RESULT_DECL);
    void execUnlockAchievement(FFrame& Stack, RESULT_DECL);
    void execIsDeviceValid(FFrame& Stack, RESULT_DECL);
    void execGetDeviceSelectionResults(FFrame& Stack, RESULT_DECL);
    void execShowDeviceSelectionUI(FFrame& Stack, RESULT_DECL);
    void execShowMembershipMarketplaceUI(FFrame& Stack, RESULT_DECL);
    void execShowContentMarketplaceUI(FFrame& Stack, RESULT_DECL);
    void execShowInviteUI(FFrame& Stack, RESULT_DECL);
    void execSetRichPresence(FFrame& Stack, RESULT_DECL);
    void execWriteProfileSettings(FFrame& Stack, RESULT_DECL);
    void execReadProfileSettings(FFrame& Stack, RESULT_DECL);
    void execUnregisterPlayer(FFrame& Stack, RESULT_DECL);
    void execRegisterPlayer(FFrame& Stack, RESULT_DECL);
    void execGetResolvedConnectString(FFrame& Stack, RESULT_DECL);
    void execJoinOnlineGame(FFrame& Stack, RESULT_DECL);
    void execFreeSearchResults(FFrame& Stack, RESULT_DECL);
    void execFindOnlineGames(FFrame& Stack, RESULT_DECL);
    void execDestroyOnlineGame(FFrame& Stack, RESULT_DECL);
    void execCreateOnlineGame(FFrame& Stack, RESULT_DECL);
    void execGetNATType(FFrame& Stack, RESULT_DECL);
    void execIsControllerConnected(FFrame& Stack, RESULT_DECL);
    void execSetNetworkNotificationPosition(FFrame& Stack, RESULT_DECL);
    void execHasLinkConnection(FFrame& Stack, RESULT_DECL);
    void execShowKeyboardUI(FFrame& Stack, RESULT_DECL);
    void execShowPlayersUI(FFrame& Stack, RESULT_DECL);
    void execShowAchievementsUI(FFrame& Stack, RESULT_DECL);
    void execShowMessagesUI(FFrame& Stack, RESULT_DECL);
    void execShowGamerCardUI(FFrame& Stack, RESULT_DECL);
    void execShowFeedbackUI(FFrame& Stack, RESULT_DECL);
    void execShowFriendsInviteUI(FFrame& Stack, RESULT_DECL);
    void execShowFriendsUI(FFrame& Stack, RESULT_DECL);
    void execIsMuted(FFrame& Stack, RESULT_DECL);
    void execAreAnyFriends(FFrame& Stack, RESULT_DECL);
    void execIsFriend(FFrame& Stack, RESULT_DECL);
    void execCanShowPresenceInformation(FFrame& Stack, RESULT_DECL);
    void execCanViewPlayerProfiles(FFrame& Stack, RESULT_DECL);
    void execCanPurchaseContent(FFrame& Stack, RESULT_DECL);
    void execCanDownloadUserContent(FFrame& Stack, RESULT_DECL);
    void execCanCommunicate(FFrame& Stack, RESULT_DECL);
    void execCanPlayOnline(FFrame& Stack, RESULT_DECL);
    void execGetPlayerNickname(FFrame& Stack, RESULT_DECL);
    void execGetUniquePlayerId(FFrame& Stack, RESULT_DECL);
    void execGetLoginStatus(FFrame& Stack, RESULT_DECL);
    void execShowLoginUI(FFrame& Stack, RESULT_DECL);
    void execInit(FFrame& Stack, RESULT_DECL);
};
