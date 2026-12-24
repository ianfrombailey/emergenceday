// what happens when a system call of the online subsystem is over.
#include "UnLiveTasks.h"
#include "UnPaths.h"

void SendResult(UOnlineSubsystemLive* live, FScriptDelegate& delegate, UBOOL bWasSuccessful, FName name)
{
    FLiveResultParms parms = {};
    parms.bWasSuccessful = bWasSuccessful ? 1 : 0;
    live->ProcessDelegate(name, &delegate, &parms);
}

void AddTask(UOnlineSubsystemLive* live, FLiveTask* task) { live->AsyncTasks.AddItem(task); }

UBOOL AddOrFail(UOnlineSubsystemLive* live, FLiveTask* task, DWORD error)
{
    if (WasStarted(error)) {
        AddTask(live, task);
        return 1;
    }
    if (task->Delegate)
        SendResult(live, *task->Delegate, 0);
    delete task;
    return 0;
}

FLiveSearchData::~FLiveSearchData()
{
    delete[] Results;
    if (Replies)
        XNetQosRelease(Replies);
}

UBOOL FLiveSearchTask::Finish(UOnlineSubsystemLive* live)
{
    auto* const data = static_cast<FLiveSearchData*>(TaskData);
    if (GetError() == LIVE_Ok) {
        if (bIsSearching) {
            bIsSearching = 0;
            live->ParseSearchResults(live->GameSearch, reinterpret_cast<FLiveSearchResults*>(data->Results));
            if (live->AskHosts(data))
                return 0;
        } else if (data->Replies) {
            if (data->Replies->NumPending != 0)
                return 0;
            live->ParseHostReplies(data->Replies);
        }
    }
    if (live->GameSearch)
        live->GameSearch->bIsSearchInProgress = 0;
    return 1;
}

UBOOL FLiveCreateSessionTask::Finish(UOnlineSubsystemLive* live)
{
    FLiveSession* const session = GetSession(live);
    if (GetError() != LIVE_Ok) {
        delete session;
        live->SessionInfo = nullptr;
        live->GameSettings = nullptr;
        live->CurrentGameState = OGS_NoSession;
        return 1;
    }
    if (bIsHost) {
        UOnlineGameSettings* const settings = live->GameSettings;
        memcpy(settings->ServerNonce, &session->Nonce, sizeof(settings->ServerNonce));
        TLivePacketWriter<512> packet;
        packet.WriteId(settings->OwningPlayerId);
        packet.WriteString(settings->OwningPlayerName);
        packet.WriteBytes(settings->ServerNonce, sizeof(settings->ServerNonce));
        memcpy(live->QoSPacket, packet.Data, packet.NumBytes);
        XNetQosListen(&session->Info.SessionId, live->QoSPacket, packet.NumBytes, 0, QOS_Enable | QOS_SetData);
    }
    live->CurrentGameState = OGS_Pending;
    live->JoinLocalPlayers(bFromInvite);
    return 1;
}

UBOOL FLiveStartSessionTask::Finish(UOnlineSubsystemLive* live)
{
    // only those who registered can be in the game, the other places close
    if (bUsesArbitration)
        live->ModifySession(live->ArbitrationList.Num(), 0);
    live->CurrentGameState = NewState;
    return 1;
}

UBOOL FLiveEndSessionTask::Finish(UOnlineSubsystemLive* live)
{
    live->CurrentGameState = NewState;
    return 1;
}

FLiveDeleteSessionTask::~FLiveDeleteSessionTask()
{
    if (Session)
        XCloseHandle(Session);
}

UBOOL FLiveJoinRemoteTask::Finish(UOnlineSubsystemLive* live)
{
    if (GetError() == LIVE_Ok || bPrivate != 1 || bHasTriedPublic)
        return 1;
    bHasTriedPublic = 1;
    bPrivate = 0;
    Restart();
    XSessionJoinRemote(GetSession(live)->Handle, 1, &PlayerId, &bPrivate, &Overlapped);
    return 0;
}

UBOOL FLiveLeaveRemoteTask::Finish(UOnlineSubsystemLive* live)
{
    const UOnlineGameSettings* const settings = live->GameSettings;
    if (settings && settings->bUsesArbitration && live->CurrentGameState > OGS_Pending)
        live->ModifySession(settings->NumPublicConnections - 1, 0);
    return 1;
}

UBOOL FLiveArbitrationTask::Finish(UOnlineSubsystemLive* live)
{
    live->ParseArbitrationResults(reinterpret_cast<const FLiveRegistrants*>(Results));
    return 1;
}

UBOOL FLiveInviteTask::Finish(UOnlineSubsystemLive* live)
{
    if (GetError() == LIVE_Ok) {
        auto* const search = static_cast<UOnlineGameSearch*>(
            UObject::StaticConstructObject(UOnlineGameSearch::StaticClass(), reinterpret_cast<UObject*>(UObject::GObjTransientPkg)));
        live->InviteCache[User].InviteSearch = search;
        live->ParseSearchResults(search, reinterpret_cast<FLiveSearchResults*>(Results));
        struct { UOnlineGameSettings* GameInvite; } parms = { search->Results.Num() > 0 ? search->Results(0).GameSettings : nullptr };
        if (parms.GameInvite)
            parms.GameInvite->bWasFromInvite = 1;
        live->ProcessDelegate(NAME_None, Delegate, &parms);
    }
    // it has other parameters than the others and was told already
    Delegate = nullptr;
    return 1;
}

FLiveReadProfileData::FLiveReadProfileData(DWORD user, const TArray<INT>& ids) : User(user)
{
    for (INT i = 0; i < ids.Num(); i++)
        Ids.AddItem(ids(i));
    XUserReadProfileSettings(0, 0, PROFILE_NumBlocks, PROFILE_BlockIds, &BlocksSize, nullptr, nullptr);
    Blocks = new BYTE[BlocksSize]();
}

FLiveReadProfileData::~FLiveReadProfileData()
{
    delete[] Settings;
    delete[] Blocks;
}

// the settings of the system by the number the script has for each. 8208385c
static constexpr DWORD GLiveProfileIds[] = { 0x00000001, 0x10040003, 0x10040002, 0x10040006, 0x5004000b, 0x1004000c, 0x1004000d,
    0x1004000e, 0x4064000f, 0x10040012, 0x402c0011, 0x10040013, 0x10040015, 0x10040018, 0x1004001d, 0x1004001e, 0x10040022, 0x10040023,
    0x10040024, 0x10040026, 0x10040027, 0x10040028, 0x10040029, 0x10040038, 0x10040039 };

// 824a6c98
static INT ToProfileSettingId(DWORD liveId)
{
    for (INT i = 1; i < static_cast<INT>(sizeof(GLiveProfileIds) / sizeof(GLiveProfileIds[0])); i++)
        if (GLiveProfileIds[i] == liveId)
            return i;
    return 0;
}

// 824ad118
static void ParseLiveSettings(const FLiveProfileSettings* results, UOnlineProfileSettings* profile)
{
    profile->SetDefaultVersionNumber();
    for (DWORD i = 0; i < results->NumSettings; i++) {
        const FLiveProfileSetting& from = results->Settings[i];
        const INT id = ToProfileSettingId(from.Id);
        INT index = 0;
        while (index < profile->ProfileSettings.Num() && profile->ProfileSettings(index).ProfileSetting.PropertyId != id)
            index++;
        if (index == profile->ProfileSettings.Num())
            profile->ProfileSettings.AddZeroed();
        FOnlineProfileSetting& to = profile->ProfileSettings(index);
        to.Owner = OPPO_Game;
        to.ProfileSetting.PropertyId = id;
        if (from.Source)
            CopyFromLive(to.ProfileSetting.Data, from.Value);
    }
}

// 824ad2b0: what was read goes on top of the defaults. missing keeps the settings only the system knows
static void AddDefaults(UOnlineProfileSettings* profile, TArray<DWORD>& missing)
{
    const TArray<FOnlineProfileSetting> read = profile->ProfileSettings;
    profile->SetToDefaults();
    for (INT i = 0; i < read.Num(); i++) {
        INT index = 0;
        while (index < profile->ProfileSettings.Num()
            && profile->ProfileSettings(index).ProfileSetting.PropertyId != read(i).ProfileSetting.PropertyId)
            index++;
        if (index == profile->ProfileSettings.Num())
            profile->ProfileSettings.AddZeroed();
        profile->ProfileSettings(index) = read(i);
    }
    for (INT i = 0; i < profile->ProfileSettings.Num(); i++)
        for (INT j = 0; j < missing.Num(); j++)
            if (missing(j) == static_cast<DWORD>(profile->ProfileSettings(i).ProfileSetting.PropertyId)) {
                if (profile->ProfileSettings(i).Owner != OPPO_OnlineService)
                    missing.Remove(j);
                break;
            }
}

// 1 when there is nothing more to read
UBOOL FLiveReadProfileTask::ReadBlocks(UOnlineSubsystemLive* live, FLiveReadProfileData* data)
{
    const auto* const results = reinterpret_cast<const FLiveProfileSettings*>(data->Blocks);
    for (DWORD i = 0; i < results->NumSettings; i++) {
        const FLiveProfileSetting& block = results->Settings[i];
        if (block.Source && block.Value.Type == SDT_Blob) {
            memcpy(data->Data + data->DataSize, block.Value.Blob.Bytes, block.Value.Blob.Size);
            data->DataSize += block.Value.Blob.Size;
        }
    }
    TArray<FOnlineProfileSetting> settings;
    if (data->DataSize) {
        FLivePacketReader reader(data->Data, data->DataSize);
        const INT count = static_cast<INT>(reader.ReadInt());
        settings.AddZeroed(count);
        for (INT i = 0; i < count; i++) {
            settings(i).Owner = reader.ReadByte();
            reader.ReadProperty(settings(i).ProfileSetting);
        }
    }
    UOnlineProfileSettings* const profile = live->ProfileCache[data->User].Profile;
    TArray<DWORD> missing;
    for (INT i = 0; i < data->Ids.Num(); i++) {
        INT index = 0;
        while (index < settings.Num() && static_cast<DWORD>(settings(index).ProfileSetting.PropertyId) != data->Ids(i))
            index++;
        if (index < settings.Num())
            profile->ProfileSettings.AddItem(settings(index));
        else
            missing.AddItem(data->Ids(i));
    }
    if (missing.Num() < 1)
        return 1;
    AddDefaults(profile, missing);
    if (missing.Num() < 1)
        return 1;
    for (INT i = 0; i < missing.Num(); i++)
        data->Ids(i) = GLiveProfileIds[missing(i)];
    data->SettingsSize = 0;
    XUserReadProfileSettings(0, 0, missing.Num(), data->Ids.GetData(), &data->SettingsSize, nullptr, nullptr);
    data->Settings = new BYTE[data->SettingsSize];
    Restart();
    DWORD size = data->SettingsSize;
    if (!WasStarted(XUserReadProfileSettings(0, data->User, missing.Num(), data->Ids.GetData(), &size,
            reinterpret_cast<FLiveProfileSettings*>(data->Settings), &Overlapped)))
        return 1;
    data->bReadsSettings = 1;
    return 0;
}

UBOOL FLiveReadProfileTask::Finish(UOnlineSubsystemLive* live)
{
    auto* const data = static_cast<FLiveReadProfileData*>(TaskData);
    UOnlineProfileSettings*& profile = live->ProfileCache[data->User].Profile;
    if (GetError() != LIVE_Ok) {
        if (profile)
            profile->SetToDefaults();
    } else if (data->bReadsSettings) {
        if (profile)
            ParseLiveSettings(reinterpret_cast<const FLiveProfileSettings*>(data->Settings), profile);
    } else if (profile && !ReadBlocks(live, data)) {
        return 0;
    }
    if (profile) {
        if (profile->VersionNumber != profile->GetVersionNumber())
            profile->SetToDefaults();
        profile->AsyncState = OPAS_None;
    }
    return 1;
}

// each block takes what the ones before it left. the console sends the data of the second block in the third one too
FLiveWriteProfileData::FLiveWriteProfileData(DWORD user, const BYTE* data, INT size) : User(user & 0xff)
{
    memcpy(Data, data, size);
    INT previous = 0;
    for (INT i = 0; i < PROFILE_NumBlocks; i++) {
        FLiveProfileSetting& block = Blocks[i];
        const INT count = size < PROFILE_BlockSize ? size : PROFILE_BlockSize;
        block.Source = 2;
        block.Id = PROFILE_BlockIds[i];
        block.Value.Type = SDT_Blob;
        block.Value.Blob.Size = count;
        block.Value.Blob.Bytes = Data + previous;
        previous = count;
        size -= count;
    }
}

UBOOL FLiveWriteProfileTask::Finish(UOnlineSubsystemLive* live)
{
    UOnlineProfileSettings* const profile = live->ProfileCache[static_cast<FLiveWriteProfileData*>(TaskData)->User].Profile;
    if (profile)
        profile->AsyncState = OPAS_None;
    return 1;
}

FLiveListData::~FLiveListData()
{
    delete[] Buffer;
    XCloseHandle(Enumerator);
}

DWORD FLiveFriendsTask::GetError()
{
    const DWORD error = FLiveTask::GetError();
    return error == LIVE_NoMoreFilesResult ? LIVE_Ok : error;
}

UBOOL FLiveFriendsTask::Finish(UOnlineSubsystemLive* live)
{
    auto* const data = static_cast<FLiveListData*>(TaskData);
    DWORD error = XGetOverlappedExtendedError(&Overlapped);
    if (error == LIVE_Ok) {
        live->AddFriend(data->User, reinterpret_cast<const FLiveFriend*>(data->Buffer));
        Restart();
        error = XEnumerate(data->Enumerator, data->Buffer, sizeof(FLiveFriend), nullptr, &Overlapped);
    } else {
        live->FriendsCache[data->User].ReadState = OERS_Done;
    }
    return !WasStarted(error);
}

static INT GContentCounter; // 82c0eba4, each package gets a root of its own

// kept from the console: a package that can not be opened leaves the read in progress
UBOOL FLiveContentTask::Finish(UOnlineSubsystemLive* live)
{
    auto* const data = static_cast<FLiveContentData*>(TaskData);
    FContentListCache& cache = live->ContentCache[data->User];
    const DWORD error = GetError();
    Restart();
    if (!bIsOpening) {
        if (error == LIVE_Ok) {
            const auto* const content = reinterpret_cast<const FLiveContent*>(data->Buffer);
            const FString root = Printf(TEXT("DLC%d"), GContentCounter++);
            char ansiRoot[32];
            ToAnsi(ansiRoot, sizeof(ansiRoot), *root);
            if (WasStarted(XContentCreate(data->User, ansiRoot, content, 3, nullptr, nullptr, &Overlapped))) {
                data->Root = root;
                data->FriendlyName = FString(content->DisplayName);
                bIsOpening = 1;
            } else {
                XEnumerate(data->Enumerator, data->Buffer, sizeof(FLiveContent), nullptr, &Overlapped);
            }
        } else {
            cache.ReadState = OERS_Done;
        }
    } else if (error == LIVE_Ok) {
        FOnlineContent& content = cache.Content(cache.Content.AddZeroed());
        content.FriendlyName = data->FriendlyName;
        content.ContentPath = data->Root;
        appFindFilesInDirectory(content.ContentPackages, *(data->Root + TEXT(":\\")), 1, 0);
        appFindFilesInDirectory(content.ContentFiles, *(data->Root + TEXT(":\\")), 0, 1);
        live->InstallContent(content);
        if (WasStarted(XEnumerate(data->Enumerator, data->Buffer, sizeof(FLiveContent), nullptr, &Overlapped)))
            bIsOpening = 0;
        else
            cache.ReadState = OERS_Done;
    }
    return cache.ReadState == OERS_Done;
}

UBOOL FLiveDownloadsTask::Finish(UOnlineSubsystemLive* live)
{
    const auto* const data = static_cast<const FLiveDownloadsData*>(TaskData);
    live->ContentCache[data->User].NewDownloadCount = data->Counts.NewOffers;
    live->ContentCache[data->User].TotalDownloadCount = data->Counts.TotalOffers;
    return 1;
}

FLiveKeyboardData::FLiveKeyboardData(const FString& title, const FString& defaultText, const FString& description, INT length, UBOOL shouldValidate)
    : bShouldValidate(shouldValidate), VerifyResult{ 0, &VerifyCode }, DefaultText(defaultText), Title(title), Description(description)
{
    Result.AddZeroed(length + 1);
}

UBOOL FLiveKeyboardTask::Finish(UOnlineSubsystemLive* live)
{
    auto* const data = static_cast<FLiveKeyboardData*>(TaskData);
    if (!bIsVerifying && data->bShouldValidate) {
        Restart();
        data->VerifyText.Length = static_cast<WORD>(appStrlen(data->Result.GetData()));
        data->VerifyText.Text = data->Result.GetData();
        if (!WasStarted(XStringVerify(0, "en-us", 1, &data->VerifyText, 10, &data->VerifyResult, &Overlapped)))
            return 1;
        bIsVerifying = 1;
        return 0;
    }
    // a text that is not allowed comes back empty
    const UBOOL bIsAllowed = !bIsVerifying || data->VerifyResult.Results[0] == 0;
    live->KeyboardInputResults = bIsAllowed ? data->Result.GetData() : TEXT("");
    return 1;
}

UBOOL FLiveReadStatsTask::Finish(UOnlineSubsystemLive* live)
{
    if (GetError() == LIVE_Ok)
        live->ParseStatsResults(reinterpret_cast<const FLiveStatsResults*>(Results));
    live->CurrentStatsRead = nullptr;
    return 1;
}

FLiveRankingTask::~FLiveRankingTask()
{
    delete[] Results;
    if (Enumerator)
        XCloseHandle(Enumerator);
}

UBOOL FLiveRankingTask::Finish(UOnlineSubsystemLive* live)
{
    if (GetError() == LIVE_Ok)
        live->ParseStatsResults(reinterpret_cast<const FLiveStatsResults*>(Results));
    live->CurrentStatsRead = nullptr;
    return 1;
}
