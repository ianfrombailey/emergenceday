// system calls that run on while the game does. the online subsystem looks at them each frame.
#pragma once

#include "UnLivePacket.h"

// what a script delegate about the end of something gets
struct FLiveResultParms { BITFIELD bWasSuccessful : 1; };
void SendResult(UOnlineSubsystemLive* live, FScriptDelegate& delegate, UBOOL bWasSuccessful, FName name = NAME_None);

// memory a call needs until it ends
class FLiveTaskData {
public:
    virtual ~FLiveTaskData() = default; // 82502dd8
};

class FLiveTask {
public:
    FLiveOverlapped Overlapped;            // 0x04
    FScriptDelegate* Delegate;             // 0x20, told about the end when it is set
    FLiveTaskData* TaskData;               // 0x24
    const TCHAR* Name;                     // 0x28

    FLiveTask(FScriptDelegate* delegate, const TCHAR* name, FLiveTaskData* data = nullptr) : Delegate(delegate), TaskData(data), Name(name) {}
    FLiveTask(const FLiveTask&) = delete;
    virtual ~FLiveTask() { delete TaskData; } // 824b2028

    virtual DWORD GetError() { return XGetOverlappedExtendedError(&Overlapped); } // 0x4, 824b1668
    // called when the call is over. 0 when the task started another one
    virtual UBOOL Finish(UOnlineSubsystemLive*) { return 1; } // 0x8, 823e2388

protected:
    void Restart() { Overlapped = FLiveOverlapped(); }
};

// keeps a task that was started. one that failed is deleted after its delegate was told
void AddTask(UOnlineSubsystemLive* live, FLiveTask* task); // 822c7780
UBOOL AddOrFail(UOnlineSubsystemLive* live, FLiveTask* task, DWORD error);

// a game that is made or joined: the key and the address of its host
struct FLiveSession { // 0x48 bytes
    QWORD Nonce = 0;         // 0x00
    void* Handle = nullptr;  // 0x08
    FLiveHostInfo Info = {}; // 0x0c
};
inline FLiveSession* GetSession(const UOnlineSubsystemLive* live) { return static_cast<FLiveSession*>(live->SessionInfo); }
inline FLiveVoiceEngine* GetVoice(const UOnlineSubsystemLive* live) { return static_cast<FLiveVoiceEngine*>(live->VoiceEngine); }

class FLiveSearchData final : public FLiveTaskData {
public:
    static constexpr INT MAX_HOSTS = 50;
    BYTE* Results;                                 // 0x004
    const FLiveAddress* Addresses[MAX_HOSTS] = {}; // 0x008
    const FLiveSessionId* Sessions[MAX_HOSTS] = {}; // 0x0d0
    const FLiveSessionKey* Keys[MAX_HOSTS] = {};   // 0x198
    FLiveHostReplies* Replies = nullptr;           // 0x260
    TArray<FLiveProperty> Properties;              // 0x264
    TArray<FLiveContext> Contexts;                 // 0x268

    explicit FLiveSearchData(DWORD size) : Results(new BYTE[size]) {}
    ~FLiveSearchData() override; // 824b1f28
};

// first the games, then how far away their hosts are
class FLiveSearchTask final : public FLiveTask {
public:
    UBOOL bIsSearching = 1; // 0x2c
    FLiveSearchTask(FScriptDelegate* delegate, FLiveSearchData* data) : FLiveTask(delegate, TEXT("XSessionSearch()"), data) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a70d0
};

class FLiveCreateSessionTask final : public FLiveTask {
public:
    UBOOL bIsHost;     // 0x2c
    UBOOL bFromInvite; // 0x30
    FLiveCreateSessionTask(FScriptDelegate* delegate, UBOOL isHost, UBOOL fromInvite)
        : FLiveTask(delegate, TEXT("XSessionCreate()")), bIsHost(isHost), bFromInvite(fromInvite) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7750
};

class FLiveStartSessionTask final : public FLiveTask {
public:
    BYTE NewState;          // 0x2c
    UBOOL bUsesArbitration; // 0x30
    FLiveStartSessionTask(FScriptDelegate* delegate, UBOOL arbitration)
        : FLiveTask(delegate, TEXT("XSessionStart()")), NewState(OGS_InProgress), bUsesArbitration(arbitration) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a76f0
};

class FLiveEndSessionTask final : public FLiveTask {
public:
    BYTE NewState = OGS_Ended; // 0x2c
    explicit FLiveEndSessionTask(FScriptDelegate* delegate) : FLiveTask(delegate, TEXT("XSessionEnd()")) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a76e0
};

class FLiveDeleteSessionTask final : public FLiveTask {
public:
    void* Session; // 0x2c
    FLiveDeleteSessionTask(FScriptDelegate* delegate, void* session) : FLiveTask(delegate, TEXT("XSessionDelete()")), Session(session) {}
    ~FLiveDeleteSessionTask() override; // 824b1f90
};

class FLiveJoinLocalData final : public FLiveTaskData {
public:
    DWORD Users[MAX_LocalUsers];         // 0x04
    DWORD Count = 0;                     // 0x14
    UBOOL bPrivate[MAX_LocalUsers] = {}; // 0x18
};

// a player who does not get a private place tries for a public one
class FLiveJoinRemoteTask final : public FLiveTask {
public:
    FUniqueNetId PlayerId;      // 0x30
    UBOOL bPrivate;             // 0x38
    UBOOL bHasTriedPublic = 0;  // 0x3c
    FLiveJoinRemoteTask(FScriptDelegate* delegate, FUniqueNetId player, UBOOL isPrivate)
        : FLiveTask(delegate, TEXT("XSessionJoinRemote()")), PlayerId(player), bPrivate(isPrivate) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7f40
};

class FLiveLeaveRemoteTask final : public FLiveTask {
public:
    FUniqueNetId PlayerId; // 0x30
    FLiveLeaveRemoteTask(FScriptDelegate* delegate, FUniqueNetId player) : FLiveTask(delegate, TEXT("XSessionLeaveRemote()")), PlayerId(player) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7ee0
};

class FLiveArbitrationTask final : public FLiveTask {
public:
    BYTE* Results; // 0x2c
    FLiveArbitrationTask(FScriptDelegate* delegate, DWORD size) : FLiveTask(delegate, TEXT("XSessionArbitrationRegister()")), Results(new BYTE[size]) {}
    ~FLiveArbitrationTask() override { delete[] Results; } // 824b1b70
    UBOOL Finish(UOnlineSubsystemLive* live) override;     // 824a7eb0
};

class FLiveInviteTask final : public FLiveTask {
public:
    DWORD User;    // 0x2c
    BYTE* Results; // 0x30
    FLiveInviteTask(FScriptDelegate* delegate, DWORD user, DWORD size)
        : FLiveTask(delegate, TEXT("XInviteGetAcceptedInfo()/XSessionSearchByID()")), User(user), Results(new BYTE[size]) {}
    ~FLiveInviteTask() override { delete[] Results; }  // 824b2918
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7da8
};

// the settings of the game are kept as three blobs of the profile
constexpr INT PROFILE_BlockSize = 1000;
constexpr INT PROFILE_NumBlocks = 3;
constexpr INT PROFILE_Size = PROFILE_BlockSize * PROFILE_NumBlocks;
constexpr DWORD PROFILE_BlockIds[PROFILE_NumBlocks] = { 0x63e83fff, 0x63e83ffe, 0x63e83ffd };

class FLiveReadProfileData final : public FLiveTaskData {
public:
    DWORD User;                  // 0x004
    BYTE* Blocks = nullptr;      // 0x008
    DWORD BlocksSize = 0;        // 0x018
    BYTE* Settings = nullptr;    // 0x01c
    TArray<DWORD> Ids;           // 0x020
    DWORD SettingsSize = 0;      // 0x028
    UBOOL bReadsSettings = 0;    // 0x02c, the second read is for what only the system knows
    BYTE Data[PROFILE_Size] = {}; // 0x030
    INT DataSize = 0;            // 0xbe8

    FLiveReadProfileData(DWORD user, const TArray<INT>& ids); // 824b1d38
    ~FLiveReadProfileData() override;                         // 824b1e80
};

class FLiveReadProfileTask final : public FLiveTask {
public:
    FLiveReadProfileTask(FScriptDelegate* delegate, FLiveReadProfileData* data) : FLiveTask(delegate, TEXT("XUserReadProfileSettings()"), data) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7190
private:
    UBOOL ReadBlocks(UOnlineSubsystemLive* live, FLiveReadProfileData* data);
};

class FLiveWriteProfileData final : public FLiveTaskData {
public:
    DWORD User;                                      // 0x004
    BYTE Data[PROFILE_Size] = {};                    // 0x008
    FLiveProfileSetting Blocks[PROFILE_NumBlocks] = {}; // 0xbc0

    FLiveWriteProfileData(DWORD user, const BYTE* data, INT size); // 824b1bd8
};

class FLiveWriteProfileTask final : public FLiveTask {
public:
    FLiveWriteProfileTask(FScriptDelegate* delegate, FLiveWriteProfileData* data) : FLiveTask(delegate, TEXT("XUserWriteProfileSettings()"), data) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a76a8
};

// a list that is read element by element
class FLiveListData : public FLiveTaskData {
public:
    void* Enumerator; // 0x04
    BYTE* Buffer;     // 0x08
    DWORD Size;       // 0x0c
    INT Count;        // 0x10
    DWORD User;       // 0x1c

    FLiveListData(DWORD user, void* enumerator, DWORD size, INT count) // 824b1ab0
        : Enumerator(enumerator), Buffer(new BYTE[size]), Size(size), Count(count), User(user) {}
    ~FLiveListData() override; // 824b1870
};

class FLiveFriendsTask final : public FLiveTask {
public:
    FLiveFriendsTask(FScriptDelegate* delegate, FLiveListData* data) : FLiveTask(delegate, TEXT("XFriendsCreateEnumerator()"), data) {}
    DWORD GetError() override;                         // 824b1a78
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7840
};

class FLiveContentData final : public FLiveListData {
public:
    using FLiveListData::FLiveListData;
    FString Root;         // 0x20
    FString FriendlyName; // 0x2c
};

// takes the packages of a player one after the other and opens each
class FLiveContentTask final : public FLiveTask {
public:
    UBOOL bIsOpening = 0; // 0x2c
    FLiveContentTask(FScriptDelegate* delegate, FLiveContentData* data) : FLiveTask(delegate, TEXT("XContentCreateEnumerator()"), data) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a78d8
};

class FLiveDownloadsData final : public FLiveTaskData {
public:
    FLiveOfferCounts Counts = {}; // 0x04
    DWORD User;                   // 0x0c
    explicit FLiveDownloadsData(DWORD user) : User(user) {}
};

class FLiveDownloadsTask final : public FLiveTask {
public:
    FLiveDownloadsTask(FScriptDelegate* delegate, FLiveDownloadsData* data) : FLiveTask(delegate, TEXT("XContentGetMarketplaceCounts()"), data) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7bb0
};

class FLiveKeyboardData final : public FLiveTaskData {
public:
    TArray<TCHAR> Result;            // 0x04
    UBOOL bShouldValidate;           // 0x08
    FLiveVerifyText VerifyText = {}; // 0x0c
    INT VerifyCode = 0;
    FLiveVerifyResult VerifyResult;  // 0x14
    FString DefaultText;             // 0x18
    FString Title;                   // 0x24
    FString Description;             // 0x30

    FLiveKeyboardData(const FString& title, const FString& defaultText, const FString& description, INT length, UBOOL shouldValidate); // 824b20a0
};

class FLiveKeyboardTask final : public FLiveTask {
public:
    UBOOL bIsVerifying = 0; // 0x2c
    FLiveKeyboardTask(FScriptDelegate* delegate, FLiveKeyboardData* data) : FLiveTask(delegate, TEXT("XShowKeyboardUI()"), data) {}
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7be8
};

class FLiveAchievementData final : public FLiveTaskData {
public:
    FLiveAchievement Achievement; // 0x04
    FLiveAchievementData(DWORD user, DWORD id) : Achievement{ user, id } {}
};

// statistics of some players
class FLiveReadStatsTask final : public FLiveTask {
public:
    static constexpr INT MAX_PLAYERS = 32;
    FLiveStatsSpec Specs[5] = {};           // 0x02c, only the first is used
    FUniqueNetId Players[MAX_PLAYERS] = {}; // 0x2d4
    BYTE* Results = nullptr;                // 0x3d4
    explicit FLiveReadStatsTask(FScriptDelegate* delegate) : FLiveTask(delegate, TEXT("XUserReadStats()")) {}
    ~FLiveReadStatsTask() override { delete[] Results; } // 824b1788
    UBOOL Finish(UOnlineSubsystemLive* live) override;   // 824a7cd8
};

// a part of the ranking
class FLiveRankingTask final : public FLiveTask {
public:
    FLiveStatsSpec Specs[5] = {}; // 0x02c, only the first is used
    void* Enumerator = nullptr;   // 0x2d4
    BYTE* Results = nullptr;      // 0x2d8
    explicit FLiveRankingTask(FScriptDelegate* delegate) : FLiveTask(delegate, TEXT("XUserCreateStatsEnumeratorByRank()")) {}
    ~FLiveRankingTask() override;                      // 824b16c0
    UBOOL Finish(UOnlineSubsystemLive* live) override; // 824a7d40
};

class FLiveWriteStatsTask final : public FLiveTask {
public:
    static constexpr INT MAX_VIEWS = 5;
    FLiveStatsWrite Views[MAX_VIEWS] = {}; // 0x02c
    TArray<FLiveProperty> Properties;      // 0x068, room for 64 on the console
    FLiveWriteStatsTask() : FLiveTask(nullptr, TEXT("XSessionWriteStats()")) {}
};
