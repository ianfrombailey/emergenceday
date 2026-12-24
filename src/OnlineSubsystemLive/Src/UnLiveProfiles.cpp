// what the system keeps for a player: settings, friends, downloads, achievements, and the screens that ask for something.
#include "UnLiveTasks.h"
#include "UnUI.h"

void SetLiveProperties(DWORD user, const TArray<FSettingsProperty>& properties);

// 824aab58
UBOOL UOnlineSubsystemLive::ShowKeyboardUI(BYTE localUserNum, const FString& titleText, const FString& descriptionText, UBOOL bShouldValidate,
    const FString& defaultText, INT maxResultLength)
{
    if (localUserNum >= MAX_LocalUsers)
        return 0;
    DWORD flags;
    switch (XGetLanguage()) {
    case 2: flags = 0x20001000; break; // japanese
    case 7: flags = 0x20002000; break; // korean
    case 8: flags = 0x20004000; break; // chinese
    default: flags = 0x20000001; break;
    }
    auto* const data = new FLiveKeyboardData(titleText, defaultText, descriptionText, maxResultLength, bShouldValidate);
    auto* const task = new FLiveKeyboardTask(&__OnKeyboardInputComplete__Delegate, data);
    return AddOrFail(this, task, XShowKeyboardUI(localUserNum, flags, *data->DefaultText, *data->Title, *data->Description,
        data->Result.GetData(), maxResultLength, &task->Overlapped));
}

// 824aad88
void UOnlineSubsystemLive::SetNetworkNotificationPosition(BYTE newPos)
{
    static constexpr BYTE positions[NNP_MAX] = { 5, 1, 9, 4, 0, 8, 6, 2, 10 };
    CurrentNotificationPosition = newPos;
    if (newPos < NNP_MAX)
        XNotifyPositionUI(positions[newPos]);
}

// 824ad970
UBOOL UOnlineSubsystemLive::ShowInviteUI(BYTE localUserNum, const FString& inviteText)
{
    if (localUserNum >= MAX_LocalUsers)
        return 0;
    return XShowGameInviteUI(localUserNum, nullptr, 0, inviteText.Len() > 0 ? *inviteText : nullptr) == 0;
}

// 824adad0
UBOOL UOnlineSubsystemLive::ShowDeviceSelectionUI(BYTE localUserNum, INT sizeNeeded, UBOOL bForceShowUI)
{
    if (localUserNum >= MAX_LocalUsers)
        return 0;
    FDeviceIdCache& cache = DeviceCache[localUserNum];
    auto* const task = new FLiveTask(&cache.DeviceSelectionMulticast, TEXT("XShowDeviceSelectorUI()"));
    return AddOrFail(this, task, XShowDeviceSelectorUI(localUserNum, 1, bForceShowUI ? 0x200 : 0, XContentCalculateSize(sizeNeeded, 1),
        &cache.DeviceID, &task->Overlapped));
}

// 824adc38
INT UOnlineSubsystemLive::GetDeviceSelectionResults(BYTE localPlayerNum, FString& deviceName)
{
    deviceName = FString();
    if (localPlayerNum >= MAX_LocalUsers || DeviceCache[localPlayerNum].DeviceID <= 0)
        return 0;
    INT& device = DeviceCache[localPlayerNum].DeviceID;
    if (XUserGetSigninState(localPlayerNum) == 0) {
        device = 0;
        return 0;
    }
    FContentDeviceData data = {};
    if (XContentGetDeviceData(device, data) != 0)
        return 0;
    deviceName = data.Name;
    return device;
}

// 824add50
UBOOL UOnlineSubsystemLive::UnlockAchievement(BYTE localUserNum, INT achievementId)
{
    if (localUserNum >= MAX_LocalUsers)
        return 0;
    auto* const data = new FLiveAchievementData(localUserNum, achievementId);
    auto* const task = new FLiveTask(&AchievementDelegates[localUserNum], TEXT("XUserWriteAchievements()"), data);
    return AddOrFail(this, task, XUserWriteAchievements(1, &data->Achievement, &task->Overlapped));
}

// 824aded0
UBOOL UOnlineSubsystemLive::UnlockGamerPicture(BYTE localUserNum, INT pictureId)
{
    if (localUserNum >= MAX_LocalUsers)
        return 0;
    auto* const task = new FLiveTask(nullptr, TEXT("XUserAwardGamerPicture()"));
    return AddOrFail(this, task, XUserAwardGamerPicture(localUserNum, pictureId, 0, &task->Overlapped));
}

// 824ad888
void UOnlineSubsystemLive::SetRichPresence(BYTE localUserNum, INT presenceMode, TArray<FLocalizedStringSetting>& localizedStringSettings,
    TArray<FSettingsProperty>& properties)
{
    for (INT i = 0; i < localizedStringSettings.Num(); i++)
        XUserSetContext(localUserNum, localizedStringSettings(i).Id, localizedStringSettings(i).ValueIndex, nullptr);
    SetLiveProperties(localUserNum, properties);
    XUserSetPresence(localUserNum, CONTEXT_Presence, presenceMode);
    if (GameSettings && GameSettings->bIsLanMatch) {
        GameSettings->UpdateStringSettings(localizedStringSettings, 1);
        GameSettings->UpdateProperties(properties, 1);
    }
}

// 824acdb0
UBOOL UOnlineSubsystemLive::ReadProfileSettings(BYTE localUserNum, UOnlineProfileSettings* profileSettings)
{
    FProfileSettingsCache& cache = ProfileCache[localUserNum];
    if (cache.Profile) {
        if (cache.Profile->AsyncState == OPAS_Read) {
            SendResult(this, cache.ReadDelegate, 0);
            return 0;
        }
        if (cache.Profile != profileSettings)
            profileSettings->ProfileSettings = cache.Profile->ProfileSettings;
        SendResult(this, cache.ReadDelegate, 1);
        return 1;
    }
    if (!profileSettings)
        return 0;
    cache.Profile = profileSettings;
    profileSettings->AsyncState = OPAS_Read;
    profileSettings->ProfileSettings.Empty();
    profileSettings->AppendVersionToReadIds();
    if (XUserGetSigninState(localUserNum) == 0) {
        profileSettings->SetToDefaults();
        profileSettings->AsyncState = OPAS_None;
        SendResult(this, cache.ReadDelegate, 1);
        return 0;
    }
    auto* const data = new FLiveReadProfileData(localUserNum, profileSettings->ProfileSettingIds);
    auto* const task = new FLiveReadProfileTask(&cache.ReadDelegate, data);
    DWORD size = data->BlocksSize;
    if (AddOrFail(this, task, XUserReadProfileSettings(0, localUserNum, PROFILE_NumBlocks, PROFILE_BlockIds, &size,
            reinterpret_cast<FLiveProfileSettings*>(data->Blocks), &task->Overlapped)))
        return 1;
    cache.Profile = nullptr;
    return 0;
}

// 824ad5c0
UBOOL UOnlineSubsystemLive::WriteProfileSettings(BYTE localUserNum, UOnlineProfileSettings* profileSettings)
{
    FProfileSettingsCache& cache = ProfileCache[localUserNum];
    if ((cache.Profile && cache.Profile->AsyncState != OPAS_None) || !profileSettings)
        return 0;
    profileSettings->AsyncState = OPAS_Write;
    profileSettings->AppendVersionToSettings();
    cache.Profile = profileSettings;
    if (XUserGetSigninState(localUserNum) == 0) {
        cache.Profile->AsyncState = OPAS_None;
        SendResult(this, cache.WriteDelegate, 1);
        return 0;
    }
    TLivePacketWriter<PROFILE_Size> packet;
    packet.WriteInt(profileSettings->ProfileSettings.Num());
    for (INT i = 0; i < profileSettings->ProfileSettings.Num(); i++) {
        const FOnlineProfileSetting& setting = profileSettings->ProfileSettings(i);
        packet.WriteByte(setting.Owner);
        packet.WriteInt(setting.ProfileSetting.PropertyId);
        packet.WriteValue(setting.ProfileSetting.Data);
    }
    auto* const data = new FLiveWriteProfileData(localUserNum, packet.Data, packet.NumBytes);
    auto* const task = new FLiveWriteProfileTask(&cache.WriteDelegate, data);
    return AddOrFail(this, task, XUserWriteProfileSettings(localUserNum, PROFILE_NumBlocks, data->Blocks, &task->Overlapped));
}

// sets the state of a list after its first read was started. 1 when it was, or when there is nothing to read
static UBOOL EndListStart(UOnlineSubsystemLive* live, DWORD error, BYTE& state, FScriptDelegate& delegate, FName name)
{
    if (WasStarted(error))
        return 1;
    const UBOOL isEmpty = error == LIVE_NoMoreFiles;
    state = isEmpty ? OERS_Done : OERS_Failed;
    if (IsDelegateSet(delegate))
        SendResult(live, delegate, isEmpty, name);
    return isEmpty;
}

// 824aeb50
UBOOL UOnlineSubsystemLive::ReadFriendsList(BYTE localUserNum, INT count, INT startingAt)
{
    FFriendsListCache& cache = FriendsCache[localUserNum];
    cache.Friends.Empty();
    cache.ReadState = OERS_NotStarted;
    DWORD size = 0;
    void* enumerator = nullptr;
    DWORD error = XFriendsCreateEnumerator(localUserNum, startingAt, 1, &size, &enumerator);
    if (error == LIVE_Ok) {
        auto* const data = new FLiveListData(localUserNum, enumerator, size, count);
        auto* const task = new FLiveFriendsTask(&cache.ReadCompleteDelegate, data);
        error = XEnumerate(enumerator, data->Buffer, size, nullptr, &task->Overlapped);
        if (AddOrFail(this, task, error))
            cache.ReadState = OERS_InProgress;
    }
    return EndListStart(this, error, cache.ReadState, __OnReadFriendsComplete__Delegate, ONLINESUBSYSTEMLIVE_OnReadFriendsComplete);
}

// 824aed70
BYTE UOnlineSubsystemLive::GetFriendsList(BYTE localUserNum, TArray<FOnlineFriend>& friends, INT count, INT startingAt)
{
    const FFriendsListCache& cache = FriendsCache[localUserNum];
    if (cache.ReadState != OERS_Done)
        return cache.ReadState;
    if (count == 0)
        count = cache.Friends.Num();
    count = std::max(std::min(count, cache.Friends.Num() - startingAt), 0);
    friends.Empty();
    for (INT i = 0; i < count; i++)
        friends.AddItem(cache.Friends(startingAt + i));
    return OERS_Done;
}

constexpr DWORD TITLE_Id = 0x4d5307d5;

// 824aee68
void UOnlineSubsystemLive::AddFriend(DWORD user, const FLiveFriend* from)
{
    TArray<FOnlineFriend>& friends = FriendsCache[user].Friends;
    FOnlineFriend& to = friends(friends.AddZeroed());
    to.UniqueId = from->PlayerId;
    to.NickName = FromAnsi(from->Name);
    to.PresenceInfo = from->Presence;
    to.bIsOnline = from->State & 1;
    to.bIsPlayingThisGame = from->TitleId == TITLE_Id;
}

// 824aef88
UBOOL UOnlineSubsystemLive::ReadContentList(BYTE localUserNum)
{
    FContentListCache& cache = ContentCache[localUserNum];
    cache.Content.Empty();
    cache.ReadState = OERS_NotStarted;
    DWORD size = 0;
    void* enumerator = nullptr;
    DWORD error = XContentCreateEnumerator(localUserNum, 0, 2, 0, 1, &size, &enumerator);
    if (error == LIVE_Ok) {
        auto* const data = new FLiveContentData(localUserNum, enumerator, size, 0);
        auto* const task = new FLiveContentTask(&cache.ReadCompleteDelegate, data);
        error = XEnumerate(enumerator, data->Buffer, size, nullptr, &task->Overlapped);
        if (AddOrFail(this, task, error))
            cache.ReadState = OERS_InProgress;
    }
    return EndListStart(this, error, cache.ReadState, __OnReadContentComplete__Delegate, ONLINESUBSYSTEMLIVE_OnReadContentComplete);
}

// 824af1d8
BYTE UOnlineSubsystemLive::GetContentList(BYTE localUserNum, TArray<FOnlineContent>& contentList)
{
    const FContentListCache& cache = ContentCache[localUserNum];
    if (cache.ReadState == OERS_Done)
        contentList = cache.Content;
    return cache.ReadState;
}

// 824af228
UBOOL UOnlineSubsystemLive::QueryAvailableDownloads(BYTE localUserNum)
{
    auto* const data = new FLiveDownloadsData(localUserNum);
    auto* const task = new FLiveDownloadsTask(&ContentCache[localUserNum].QueryDownloadsDelegate, data);
    return AddOrFail(this, task, XContentGetMarketplaceCounts(localUserNum, 0xffffffff, sizeof(data->Counts), &data->Counts, &task->Overlapped));
}
