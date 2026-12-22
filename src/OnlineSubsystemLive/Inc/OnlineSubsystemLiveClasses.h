// script structs and native classes of OnlineSubsystemLive. written by tools/gen_classes.py, do not edit.
#pragma once

#include "GameFrameworkClasses.h"

class UOnlineGameSearch;
class UOnlineGameSettings;
class UOnlineProfileSettings;
class UOnlineStatsRead;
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
