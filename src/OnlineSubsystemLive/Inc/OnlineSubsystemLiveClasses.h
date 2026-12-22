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
};

struct FLoginDelegates
{
    TArray<FScriptDelegate> Delegates;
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
};

struct FDeviceIdCache
{
    INT DeviceID;
    FScriptDelegate DeviceSelectionMulticast;
    TArray<FScriptDelegate> DeviceSelectionDelegates;
};

struct FProfileSettingsCache
{
    class UOnlineProfileSettings* Profile;
    FScriptDelegate ReadDelegate;
    TArray<FScriptDelegate> ReadDelegates;
    FScriptDelegate WriteDelegate;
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
};

class UOnlineSubsystemLive : public UOnlineSubsystem
{
public:
    void* NotificationHandle;
    void* SessionInfo;
    INT NumLogins;
    BYTE CurrentNotificationPosition;
    BYTE CurrentGameState;
    BYTE SystemLinkState;
    BYTE SystemLinkNonce[8];
    BYTE QoSPacket[512];
    TArray<void*> AsyncTasks;
    class UOnlineGameSettings* GameSettings;
    class UOnlineGameSearch* GameSearch;
    FFriendsListCache FriendsCache[4];
    FLoginDelegates PlayerLoginDelegates[4];
    FLoginDelegates AllLoginDelegates;
    INT LastSignInMask;
    FUniqueNetId LastXuids[4];
    FContentListCache ContentCache[4];
    INT SystemLinkAnnouncePort;
    void* SysLinkSocket;
    FLOAT SystemLinkQueryTimeLeft;
    FLOAT SystemLinkQueryTimeout;
    FString KeyboardInputResults;
    FDeviceIdCache DeviceCache[4];
    FProfileSettingsCache ProfileCache[4];
    void* VoiceEngine;
    INT MaxLocalTalkers;
    INT MaxRemoteTalkers;
    FLocalTalker LocalTalkers[4];
    TArray<FRemoteTalker> RemoteTalkers;
    TArray<FScriptDelegate> TalkingDelegates;
    FScriptDelegate AchievementDelegates[4];
    class UOnlineStatsRead* CurrentStatsRead;
    BITFIELD bIsInSignInUI : 1;
    BITFIELD bShouldLogArbitrationData : 1;
    BITFIELD bShouldLogStatsData : 1;
    BITFIELD bShouldPerformBandwidthEstimate : 1;
    TArray<FScriptDelegate> LoginCancelledDelegates;
    TArray<FScriptDelegate> FindOnlineGamesCompleteDelegates;
    TArray<FScriptDelegate> ReadOnlineStatsCompleteDelegates;
    TArray<FScriptDelegate> ExternalUIChangeDelegates;
    TArray<FScriptDelegate> ControllerChangeDelegates;
    INT LastInputDeviceConnectedMask;
    TArray<FScriptDelegate> ConnectionStatusChangeDelegates;
    TArray<FScriptDelegate> LinkStatusChangeDelegates;
    TArray<FOnlineArbitrationRegistrant> ArbitrationList;
    FInviteData InviteCache[4];
    FScriptDelegate ProfileDataChangedDelegates[4];
    INT UpstreamBandwidthEstimate;
    FScriptDelegate __OnLoginChange__Delegate;
    FScriptDelegate __OnLoginCancelled__Delegate;
    FScriptDelegate __OnMutingChange__Delegate;
    FScriptDelegate __OnFriendsChange__Delegate;
    FScriptDelegate __OnKeyboardInputComplete__Delegate;
    FScriptDelegate __OnLinkStatusChange__Delegate;
    FScriptDelegate __OnExternalUIChange__Delegate;
    FScriptDelegate __OnControllerChange__Delegate;
    FScriptDelegate __OnConnectionStatusChange__Delegate;
    FScriptDelegate __OnCreateOnlineGameComplete__Delegate;
    FScriptDelegate __OnDestroyOnlineGameComplete__Delegate;
    FScriptDelegate __OnFindOnlineGamesComplete__Delegate;
    FScriptDelegate __OnJoinOnlineGameComplete__Delegate;
    FScriptDelegate __OnRegisterPlayerComplete__Delegate;
    FScriptDelegate __OnUnregisterPlayerComplete__Delegate;
    FScriptDelegate __OnReadProfileSettingsComplete__Delegate;
    FScriptDelegate __OnWriteProfileSettingsComplete__Delegate;
    FScriptDelegate __OnDeviceSelectionComplete__Delegate;
    FScriptDelegate __OnUnlockAchievementComplete__Delegate;
    FScriptDelegate __OnProfileDataChanged__Delegate;
    FScriptDelegate __OnStartOnlineGameComplete__Delegate;
    FScriptDelegate __OnEndOnlineGameComplete__Delegate;
    FScriptDelegate __OnArbitrationRegistrationComplete__Delegate;
    FScriptDelegate __OnReadFriendsComplete__Delegate;
    FScriptDelegate __OnGameInviteAccepted__Delegate;
    FScriptDelegate __OnContentChange__Delegate;
    FScriptDelegate __OnReadContentComplete__Delegate;
    FScriptDelegate __OnQueryAvailableDownloadsComplete__Delegate;
    FScriptDelegate __OnPlayerTalking__Delegate;
    FScriptDelegate __OnReadOnlineStatsComplete__Delegate;
    FScriptDelegate __OnFlushOnlineStatsComplete__Delegate;
};
