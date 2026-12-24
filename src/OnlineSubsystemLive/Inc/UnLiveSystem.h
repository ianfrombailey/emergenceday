// the online calls of the console's system, and the voice engine behind the talkers.
#pragma once

#include "OnlineSubsystemLiveClasses.h"
#include "OnlineSubsystemLiveEnums.h"
#include "OnlineSubsystemLiveNames.h"

#include <algorithm>

constexpr DWORD MAX_LocalUsers = 4;
constexpr DWORD SIGNIN_OnlineOnly = 2;
// what XUserGetSigninState gives
constexpr DWORD SIGNIN_None = 0;
constexpr DWORD SIGNIN_Live = 2;
constexpr DWORD MARKETPLACE_Content = 0;
constexpr DWORD MARKETPLACE_Membership = 2;

// what a player may do with everybody. the one below it is the same right for friends only
enum EUserPrivilege : DWORD {
    PRIVILEGE_PresenceFriends = 0xf3,
    PRIVILEGE_Presence = 0xf4,
    PRIVILEGE_PurchaseContent = 0xf5,
    PRIVILEGE_UserContentFriends = 0xf6,
    PRIVILEGE_UserContent = 0xf7,
    PRIVILEGE_ProfilesFriends = 0xf8,
    PRIVILEGE_Profiles = 0xf9,
    PRIVILEGE_CommunicationsFriends = 0xfb,
    PRIVILEGE_Communications = 0xfc,
    PRIVILEGE_Multiplayer = 0xfe,
};

// the results of a system call that runs on. the error is LIVE_Pending until it ends
constexpr DWORD LIVE_Ok = 0;
constexpr DWORD LIVE_NoMoreFiles = 0x12;
constexpr DWORD LIVE_InsufficientBuffer = 0x7a;
constexpr DWORD LIVE_Pending = 0x3e5;
constexpr DWORD LIVE_NoMoreFilesResult = 0x80070012;
constexpr DWORD LIVE_LogicError = 0x80155206;
inline UBOOL WasStarted(DWORD error) { return error == LIVE_Ok || error == LIVE_Pending; }

struct FLiveOverlapped { // 0x1c bytes
    DWORD Error = 0; // 0x00
    DWORD Length = 0;
    void* Context = nullptr;
    void* Event = nullptr;
    void* CompletionRoutine = nullptr;
    void* CompletionContext = nullptr;
    DWORD ExtendedError = 0; // 0x18
};

struct FLiveAddress { BYTE Data[0x24]; };
struct FLiveSessionId { BYTE Data[8]; };
struct FLiveSessionKey { BYTE Data[0x10]; };

// what another console needs to find and reach a game
struct FLiveHostInfo { // 0x3c bytes
    FLiveSessionId SessionId; // 0x00
    FLiveAddress Address;     // 0x08
    FLiveSessionKey Key;      // 0x2c
};

// a value of the system. the types are those of ESettingsDataType
struct FLiveData { // 0x10 bytes
    BYTE Type; // 0x0
    union {    // 0x8
        INT Int;
        QWORD Int64;
        DOUBLE Double;
        FLOAT Float;
        struct { DWORD Size; TCHAR* Text; } String;
        struct { DWORD Size; BYTE* Bytes; } Blob;
        struct { DWORD Low; DWORD High; } DateTime;
    };
};

struct FLiveProperty { DWORD Id; FLiveData Value; };
struct FLiveContext { DWORD Id; DWORD Value; };

struct FLiveSearchResult { // 0x5c bytes
    FLiveHostInfo Info;         // 0x00
    DWORD OpenPublicSlots;      // 0x3c
    DWORD OpenPrivateSlots;     // 0x40
    DWORD FilledPublicSlots;    // 0x44
    DWORD FilledPrivateSlots;   // 0x48
    DWORD NumProperties;        // 0x4c
    DWORD NumContexts;          // 0x50
    FLiveProperty* Properties;  // 0x54
    FLiveContext* Contexts;     // 0x58
};
struct FLiveSearchResults { DWORD NumResults; FLiveSearchResult* Results; };

// the answers of the hosts that were asked for their data and distance
struct FLiveHostReply { // 0x18 bytes
    BYTE Flags;
    BYTE Reserved;
    WORD ProbesSent;
    WORD ProbesReceived;
    WORD DataSize;     // 0x06
    BYTE* Data;        // 0x08
    WORD MinPing;      // 0x0c
    WORD MedianPing;   // 0x0e
    DWORD UpstreamBits;
    DWORD DownstreamBits;
};
struct FLiveHostReplies { DWORD NumHosts; DWORD NumPending; FLiveHostReply Hosts[1]; };

struct FLiveInvite { // 0x54 bytes
    FUniqueNetId Invited; // 0x00
    FUniqueNetId Inviter; // 0x08
    DWORD TitleId;        // 0x10
    FLiveHostInfo Host;   // 0x14
    UBOOL bFromInvite;    // 0x50
};

struct FLiveFriend { // 0xc4 bytes
    FUniqueNetId PlayerId; // 0x00
    char Name[16];         // 0x08
    DWORD State;           // 0x18, the lowest bit is set for a player who is online
    FLiveSessionId SessionId;
    DWORD TitleId;         // 0x24
    DWORD UserTime[2];
    FLiveSessionId InviteId;
    DWORD InviteTime[2];
    DWORD PresenceLength;
    TCHAR Presence[64];    // 0x44
};

struct FLiveContent { // 0x134 bytes
    DWORD DeviceId;
    DWORD Type;
    TCHAR DisplayName[128]; // 0x08
    char FileName[42];      // 0x108
};
struct FLiveOfferCounts { DWORD NewOffers; DWORD TotalOffers; };

struct FLiveProfileSetting { // 0x28 bytes
    DWORD Source;      // 0x00, 0 when it was never set
    QWORD User;        // 0x08
    DWORD Id;          // 0x10
    FLiveData Value;   // 0x18
};
struct FLiveProfileSettings { DWORD NumSettings; FLiveProfileSetting* Settings; };

struct FLiveStatsSpec { DWORD ViewId; DWORD NumColumns; WORD ColumnIds[64]; }; // 0x88 bytes
struct FLiveStatsColumn { WORD Id; FLiveData Value; };
struct FLiveStatsRow { // 0x30 bytes
    FUniqueNetId PlayerId; // 0x00
    DWORD Rank;            // 0x08, 0 for a player who is not in the view
    QWORD Rating;          // 0x10
    char Name[16];         // 0x18
    DWORD NumColumns;      // 0x28
    FLiveStatsColumn* Columns;
};
struct FLiveStatsView { DWORD ViewId; DWORD TotalRows; DWORD NumRows; FLiveStatsRow* Rows; };
struct FLiveStatsResults { DWORD NumViews; FLiveStatsView* Views; };
struct FLiveStatsWrite { DWORD ViewId; DWORD NumProperties; FLiveProperty* Properties; };

struct FLiveRegistrant { // 0x18 bytes
    QWORD MachineId;       // 0x00
    DWORD Trustworthiness; // 0x08
    DWORD NumUsers;        // 0x0c
    FUniqueNetId* Users;   // 0x10
};
struct FLiveRegistrants { DWORD NumRegistrants; FLiveRegistrant* Registrants; };

struct FLiveAchievement { DWORD User; DWORD Id; };
struct FLiveVerifyText { WORD Length; const TCHAR* Text; };
struct FLiveVerifyResult { WORD NumTexts; INT* Results; };

// each gives an error code, 0 when it worked
DWORD XShowSigninUI(DWORD numPanes, DWORD flags);                                                             // 827a8808
DWORD XShowFriendsUI(DWORD user);                                                                             // 827a8810
DWORD XShowPlayersUI(DWORD user);                                                                             // 827a8818
DWORD XShowMessagesUI(DWORD user);                                                                            // 827a8820
DWORD XShowGamerCardUI(DWORD user, FUniqueNetId player);                                                      // 827a8830
DWORD XShowAchievementsUI(DWORD user);                                                                        // 827a8838
DWORD XShowPlayerReviewUI(DWORD user, FUniqueNetId player);                                                   // 827a8840
DWORD XShowMarketplaceUI(DWORD user, DWORD entryPoint, QWORD offer, DWORD categories);                        // 827a8848
DWORD XShowFriendRequestUI(DWORD user, FUniqueNetId player);                                                  // 827a8868
DWORD XContentGetDeviceState(DWORD device, void* overlapped);                                                 // 82611870
DWORD XUserGetName(DWORD user, char* name, DWORD size);                                                       // 82611bd8
DWORD XUserAreUsersFriends(DWORD user, const FUniqueNetId* players, DWORD count, UBOOL* result, void* overlapped); // 82611be8
DWORD XUserCheckPrivilege(DWORD user, DWORD privilege, UBOOL* result);                                        // 82611bf0
DWORD XUserGetXUID(DWORD user, FUniqueNetId& player);                                                         // 82611e40
DWORD XUserGetSigninState(DWORD user);  // 82611be0: 0 is no profile, 1 a profile without online play and 2 an online one
DWORD XUserMuteListQuery(DWORD user, FUniqueNetId player, UBOOL* result);                                     // 828ce6d0
DWORD XNetGetEthernetLinkStatus();      // 826ba118
DWORD XOnlineGetNatType();              // 828cd3c0

DWORD XShowKeyboardUI(DWORD user, DWORD flags, const TCHAR* text, const TCHAR* title, const TCHAR* description, TCHAR* result,
    DWORD resultLength, FLiveOverlapped* overlapped);                                                         // 827a8828
DWORD XShowDeviceSelectorUI(DWORD user, DWORD contentType, DWORD flags, QWORD size, INT* device, FLiveOverlapped* overlapped); // 827a8858
DWORD XShowGameInviteUI(DWORD user, const FUniqueNetId* players, DWORD count, const TCHAR* text);             // 827a8860
DWORD XStringVerify(DWORD flags, const char* language, DWORD count, const FLiveVerifyText* texts, DWORD resultSize,
    FLiveVerifyResult* result, FLiveOverlapped* overlapped);                                                  // 828cda60
DWORD XGetLanguage();                                                                                         // 826125c8
void XNotifyPositionUI(DWORD position);                                                                       // 82ac6a04
void* XNotifyCreateListener(QWORD areas);                                                                     // 827a90a8
UBOOL XNotifyGetNext(void* listener, DWORD filter, DWORD* id, DWORD* parameter);
DWORD XInputGetCapabilities(DWORD user, DWORD flags, void* capabilities);                                     // 826127c0
DWORD XGetOverlappedExtendedError(FLiveOverlapped* overlapped);                                               // 827a9080
DWORD XEnumerate(void* enumerator, void* buffer, DWORD size, DWORD* count, FLiveOverlapped* overlapped);      // 826120b0
UBOOL XCloseHandle(void* handle);                                                                             // 82612078
void XSleep(DWORD milliseconds);                                                                              // 826128b8

// contexts and properties say what kind of game a player is in
constexpr DWORD CONTEXT_Presence = 0x8001;
constexpr DWORD CONTEXT_GameType = 0x800a;
DWORD XUserSetContext(DWORD user, DWORD context, DWORD value, FLiveOverlapped* overlapped);                   // 82611a98
DWORD XUserSetPresence(DWORD user, DWORD context, DWORD value);                                               // 82611b30
DWORD XUserSetProperty(DWORD user, DWORD property, DWORD size, const void* value, FLiveOverlapped* overlapped); // 82611b38
DWORD XUserAwardGamerPicture(DWORD user, DWORD picture, DWORD reserved, FLiveOverlapped* overlapped);         // 82611e28
DWORD XUserWriteAchievements(DWORD count, const FLiveAchievement* achievements, FLiveOverlapped* overlapped); // 82611a18
DWORD XUserReadProfileSettings(DWORD title, DWORD user, DWORD count, const DWORD* ids, DWORD* size, FLiveProfileSettings* results,
    FLiveOverlapped* overlapped);                                                                             // 828cd6f0
DWORD XUserWriteProfileSettings(DWORD user, DWORD count, const FLiveProfileSetting* settings, FLiveOverlapped* overlapped); // 828cd758
DWORD XUserReadStats(DWORD title, DWORD count, const FUniqueNetId* players, DWORD numSpecs, const FLiveStatsSpec* specs, DWORD* size,
    FLiveStatsResults* results, FLiveOverlapped* overlapped);                                                 // 82611c80
DWORD XUserCreateStatsEnumeratorByRank(DWORD title, DWORD firstRank, DWORD numRows, DWORD numSpecs, const FLiveStatsSpec* specs,
    DWORD* size, void** enumerator);                                                                          // 82611d68
DWORD XUserCreateStatsEnumeratorByPlayer(DWORD title, FUniqueNetId player, DWORD numRows, DWORD numSpecs, const FLiveStatsSpec* specs,
    DWORD* size, void** enumerator);                                                                          // 82611dc8

DWORD XFriendsCreateEnumerator(DWORD user, DWORD first, DWORD count, DWORD* size, void** enumerator);         // 828cd7d0
DWORD XContentCreateEnumerator(DWORD user, DWORD device, DWORD type, DWORD flags, DWORD count, DWORD* size, void** enumerator); // 82611868
DWORD XContentCreate(DWORD user, const char* root, const FLiveContent* content, DWORD flags, DWORD* disposition, DWORD* license,
    FLiveOverlapped* overlapped);                                                                             // 82611900
DWORD XContentGetMarketplaceCounts(DWORD user, DWORD categories, DWORD size, FLiveOfferCounts* counts, FLiveOverlapped* overlapped); // 828ce720

constexpr DWORD MaxDeviceName = 27;

struct FContentDeviceData {
    DWORD DeviceId;            // 0x00
    DWORD DeviceType;          // 0x04
    QWORD DeviceBytes;         // 0x08
    QWORD DeviceFreeBytes;     // 0x10
    TCHAR Name[MaxDeviceName]; // 0x18
};

DWORD XContentGetDeviceData(DWORD deviceId, FContentDeviceData& data);    // 82611878
QWORD XContentCalculateSize(QWORD contentSize, DWORD numberOfDirectories); // 82611880

constexpr DWORD SESSION_Host = 0x1;
constexpr DWORD SESSION_Presence = 0x2;
constexpr DWORD SESSION_Stats = 0x4;
constexpr DWORD SESSION_Matchmaking = 0x8;
constexpr DWORD SESSION_Arbitration = 0x10;
constexpr DWORD SESSION_PeerNetwork = 0x20;
constexpr DWORD SESSION_NoInvites = 0x100;
constexpr DWORD SESSION_NoJoinByPresence = 0x200;
constexpr DWORD SESSION_NoJoinInProgress = 0x400;
DWORD XSessionCreate(DWORD flags, DWORD user, DWORD publicSlots, DWORD privateSlots, QWORD* nonce, FLiveHostInfo* info,
    FLiveOverlapped* overlapped, void** session);                                                             // 828cdca0
DWORD XSessionModify(void* session, DWORD flags, DWORD publicSlots, DWORD privateSlots, FLiveOverlapped* overlapped); // 828cde30
DWORD XSessionDelete(void* session, FLiveOverlapped* overlapped);                                             // 828cded0
DWORD XSessionJoinLocal(void* session, DWORD count, const DWORD* users, const UBOOL* bPrivate, FLiveOverlapped* overlapped); // 828cdf80
DWORD XSessionJoinRemote(void* session, DWORD count, const FUniqueNetId* players, const UBOOL* bPrivate, FLiveOverlapped* overlapped); // 828ce028
DWORD XSessionLeaveRemote(void* session, DWORD count, const FUniqueNetId* players, FLiveOverlapped* overlapped); // 828ce0d0
DWORD XSessionArbitrationRegister(void* session, DWORD flags, QWORD nonce, DWORD* size, FLiveRegistrants* results,
    FLiveOverlapped* overlapped);                                                                             // 828ce178
DWORD XSessionStart(void* session, DWORD flags, FLiveOverlapped* overlapped);                                 // 828ce250
DWORD XSessionEnd(void* session, FLiveOverlapped* overlapped);                                                // 828ce2e8
DWORD XSessionSearch(DWORD query, DWORD user, DWORD numResults, WORD numProperties, WORD numContexts, const FLiveProperty* properties,
    const FLiveContext* contexts, DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped);     // 828ce398
DWORD XSessionSearchByID(FLiveSessionId session, DWORD user, DWORD* size, FLiveSearchResults* results, FLiveOverlapped* overlapped); // 828ce488
DWORD XSessionFlushStats(void* session, FLiveOverlapped* overlapped);                                         // 828ce570
DWORD XSessionWriteStats(void* session, FUniqueNetId player, DWORD count, const FLiveStatsWrite* views, FLiveOverlapped* overlapped); // 828ce610
DWORD XInviteGetAcceptedInfo(DWORD user, FLiveInvite* invite);                                                // 828cd930

constexpr DWORD QOS_Enable = 0x1;
constexpr DWORD QOS_Disable = 0x2;
constexpr DWORD QOS_SetData = 0x4;
constexpr DWORD QOS_Release = 0x10;
DWORD XNetRandom(BYTE* data, DWORD size);                                                                     // 826b9fe0
DWORD XNetCreateKey(FLiveSessionId* session, FLiveSessionKey* key);                                           // 826b9ff0
DWORD XNetRegisterKey(const FLiveSessionId* session, const FLiveSessionKey* key);                             // 826ba000
DWORD XNetUnregisterKey(const FLiveSessionId* session);                                                       // 826ba010
DWORD XNetXnAddrToInAddr(const FLiveAddress* address, const FLiveSessionId* session, BYTE* ip);               // 826ba020
DWORD XNetQosListen(const FLiveSessionId* session, const BYTE* data, DWORD size, DWORD bitsPerSecond, DWORD flags); // 826ba060
DWORD XNetQosLookup(DWORD count, const FLiveAddress** addresses, const FLiveSessionId** sessions, const FLiveSessionKey** keys,
    DWORD numProbes, DWORD bitsPerSecond, DWORD flags, void* event, FLiveHostReplies** replies);              // 826ba080
DWORD XNetQosRelease(FLiveHostReplies* replies);                                                              // 826ba0e8
DWORD XNetGetTitleXnAddr(FLiveAddress* address);                                                              // 826ba0f8, 0 while there is none

// a kind of voice data, the talkers here use the one for chat
using FVoiceMode = const void*;
extern const FVoiceMode VoiceChatMode; // 8205a810

class FLiveVoiceEngine {
public:
    virtual ~FLiveVoiceEngine() = default;
    virtual void Release() = 0;                                                           // 0x04
    virtual DWORD StartLocalProcessingModes(DWORD user, const FVoiceMode* modes, DWORD count) = 0;           // 0x0c
    virtual DWORD StartRemoteProcessingModes(FUniqueNetId player, const FVoiceMode* modes, DWORD count) = 0; // 0x14
    virtual DWORD RegisterLocalTalker(DWORD user) = 0;                                    // 0x20
    virtual DWORD UnregisterLocalTalker(DWORD user) = 0;                                  // 0x24
    virtual DWORD RegisterRemoteTalker(FUniqueNetId player, void* a, void* b, void* c) = 0; // 0x28
    virtual DWORD UnregisterRemoteTalker(FUniqueNetId player) = 0;                        // 0x2c
    virtual UBOOL IsHeadsetPresent(DWORD user) = 0;                                       // 0x34
    virtual UBOOL IsLocalTalking(DWORD user) = 0;                                         // 0x38
    virtual UBOOL IsRemoteTalking(FUniqueNetId player) = 0;                               // 0x3c
    // a bit for each player here who said something
    virtual DWORD GetDataReadyFlags() = 0;                                                // 0x48
    virtual INT GetLocalChatData(DWORD user, BYTE* data, DWORD* size, DWORD* packets) = 0; // 0x4c
    virtual DWORD SetPlaybackPriority(FUniqueNetId player, DWORD user, INT priority) = 0; // 0x50
    virtual INT SubmitIncomingChatData(FUniqueNetId player, const BYTE* data, DWORD* size) = 0; // 0x54
};

struct FLiveVoiceSettings { // 0x30 bytes
    DWORD MaxRemoteTalkers;
    DWORD MaxLocalTalkers;
    const FVoiceMode* LocalModes;
    DWORD NumLocalModes;
    const FVoiceMode* RemoteModes;
    DWORD NumRemoteModes;
    DWORD Unused[6];
};
INT CreateVoiceEngine(const FLiveVoiceSettings* settings, void** workerThread, FLiveVoiceEngine** engine); // 8293e8a0, below 0 when it failed
INT XSetThreadProcessor(void* thread, DWORD processor); // 82613900

class APlayerController* GetPlayerController(DWORD user); // 824a6f08
