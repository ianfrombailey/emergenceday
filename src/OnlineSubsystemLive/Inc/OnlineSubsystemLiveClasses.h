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
};
