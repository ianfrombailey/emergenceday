// the players, their settings and saved games: one profile on this machine and one more for each further controller,
// without online play. what a call would ask the online service for is empty.
#include <dirent.h>
#include <sys/stat.h>
#if defined(__vita__)
#include <psp2/io/devctl.h>
#else
#include <sys/statvfs.h>
#endif
#include <unistd.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "HostFile.h"
#include "HostObjects.h"
#include "PortApp.h"
#include "SystemSettings.h"
#include "UnLiveSystem.h"
#include "WarContent.h"
#include "XeDrvXdk.h"
#include "XeVoiceXdk.h"

namespace {

using namespace host;

constexpr DWORD SignedInLocally = 1;
constexpr DWORD StorageDevice = 1;
constexpr DWORD LanguageEnglish = 1;

bool HasPad(DWORD user)
{
    port::PadState pad;
    port::ReadPad(user, &pad);
    return pad.Connected;
}
DWORD GetSigninState(DWORD user) { return user == 0 || (user < MAX_LocalUsers && HasPad(user)) ? SignedInLocally : SIGNIN_None; }

// ends a call at once: its result is there before the game asks for it
DWORD Finish(FLiveOverlapped* overlapped, DWORD error, DWORD length = 0)
{
    if (!overlapped)
        return error;
    overlapped->Error = error;
    overlapped->ExtendedError = error;
    overlapped->Length = length;
    if (overlapped->Event)
        SignalEvent(overlapped->Event);
    return LIVE_Pending;
}

std::string ProfileFolder(DWORD user) { return std::string(port::StoragePath()) + "/profile" + std::to_string(user); }
std::string ContentFolder(DWORD user, const char* fileName) { return ProfileFolder(user) + "/content/" + fileName; }
bool Exists(const std::string& path) { return access(path.c_str(), F_OK) == 0; }
void MakeFolders(const std::string& path)
{
    for (size_t slash = path.find('/', 1);; slash = path.find('/', slash + 1)) {
        mkdir(path.substr(0, slash).c_str(), 0755);
        if (slash == std::string::npos)
            return;
    }
}
bool ReadWhole(const std::string& path, std::vector<BYTE>& data)
{
    std::FILE* file = std::fopen(path.c_str(), "rb");
    // (the vita's rename deletes the old file first: a power cut there leaves the new one under its first name)
    if (!file)
        file = std::fopen((path + ".part").c_str(), "rb");
    if (!file)
        return false;
    std::setvbuf(file, nullptr, _IONBF, 0);
    std::fseek(file, 0, SEEK_END);
    data.resize(static_cast<size_t>(std::max(std::ftell(file), 0l)));
    std::rewind(file);
    const bool worked = std::fread(data.data(), 1, data.size(), file) == data.size();
    std::fclose(file);
    return worked;
}
// written beside the old one first, so a crash leaves one of them whole
bool WriteOnce(const std::string& path, const void* data, size_t size)
{
    const std::string part = path + ".part";
    std::FILE* const file = std::fopen(part.c_str(), "wb");
    if (!file)
        return false;
    const bool worked = std::fwrite(data, 1, size, file) == size;
    return std::fclose(file) == 0 && worked && std::rename(part.c_str(), path.c_str()) == 0;
}
bool WriteWhole(const std::string& path, const void* data, size_t size)
{
    if (WriteOnce(path, data, size))
        return true;
    // a suspend in the middle takes the open file, and the game has already deleted the save this one replaces: written again
    for (int attempt = 0; attempt < 5; attempt++) {
        Xdk::Sleep(200);
        if (WriteOnce(path, data, size))
            return true;
    }
    std::fprintf(stderr, "%s could not be written (%u bytes)\n", path.c_str(), static_cast<unsigned>(size));
    return false;
}

// a list that is handed over in parts
struct ContentList final : HandleObject {
    std::vector<FContentData> Items;
    size_t Next = 0;
};

// notices for each listener. a new one hears about the players at once, as on the console.
constexpr DWORD NoticeSystemScreen = 0x9, NoticeSigninChanged = 0xa, NoticeInputDevicesChanged = 0x12;
struct Listener final : HandleObject {
    std::deque<std::pair<DWORD, DWORD>> Notices{{NoticeSystemScreen, 0}, {NoticeSigninChanged, 1}};
    DWORD Pads = 0;
};
DWORD GetPads()
{
    DWORD pads = 0;
    for (DWORD i = 0; i < MAX_LocalUsers; i++)
        pads |= HasPad(i) << i;
    return pads;
}
void* CreateListener()
{
    Listener* const listener = new Listener;
    listener->Pads = GetPads();
    return static_cast<HandleObject*>(listener);
}
bool GetNotice(void* handle, DWORD filter, DWORD& id, DWORD& parameter)
{
    Listener* const listener = As<Listener>(handle);
    if (!listener)
        return false;
    if (const DWORD pads = GetPads(); pads != listener->Pads) {
        listener->Pads = pads;
        listener->Notices.push_back({NoticeInputDevicesChanged, 0});
        listener->Notices.push_back({NoticeSigninChanged, pads | 1});
    }
    const auto found = std::find_if(listener->Notices.begin(), listener->Notices.end(), [&](const auto& notice) { return !filter || notice.first == filter; });
    if (found == listener->Notices.end())
        return false;
    id = found->first;
    parameter = found->second;
    listener->Notices.erase(found);
    return true;
}

// the settings of a profile, one file each. the number of a setting holds its type and the most bytes it can have.
enum ESettingType : BYTE { TypeInt = 1, TypeInt64, TypeDouble, TypeText, TypeFloat, TypeBlob, TypeDateTime };
BYTE GetType(DWORD id) { return static_cast<BYTE>(id >> 28); }
DWORD GetMaxBytes(DWORD id) { return id >> 16 & 0xfff; }
bool HasBytes(DWORD id) { return GetType(id) == TypeText || GetType(id) == TypeBlob; }
std::string SettingFile(DWORD user, DWORD id)
{
    char name[32];
    std::snprintf(name, sizeof(name), "/settings/%08x", id);
    return ProfileFolder(user) + name;
}
constexpr DWORD SettingVibration = 0x10040003;
constexpr DWORD VibrationOn = 3;

DWORD CreateContent(DWORD user, const char* root, const FContentData& data, DWORD flags)
{
    constexpr DWORD dispositionMask = 0xf, createNew = 1, openExisting = 3;
    const std::string folder = ContentFolder(user, data.FileName);
    const bool exists = Exists(folder);
    if ((flags & dispositionMask) == createNew) {
        if (exists)
            return ErrorAlreadyExists;
        MakeFolders(folder);
        WriteWhole(folder + ".info", &data, sizeof(data));
    } else if ((flags & dispositionMask) == openExisting && !exists) {
        return ErrorPathNotFound;
    }
    MountDrive(root, folder);
    return LIVE_Ok;
}

}

// ---- the system screens. the console's own have no counterpart here

DWORD XShowSigninUI(DWORD, DWORD) { return LIVE_Ok; }
DWORD XShowFriendsUI(DWORD) { return LIVE_Ok; }
DWORD XShowPlayersUI(DWORD) { return LIVE_Ok; }
DWORD XShowMessagesUI(DWORD) { return LIVE_Ok; }
DWORD XShowGamerCardUI(DWORD, FUniqueNetId) { return LIVE_Ok; }
DWORD XShowAchievementsUI(DWORD) { return LIVE_Ok; }
DWORD XShowPlayerReviewUI(DWORD, FUniqueNetId) { return LIVE_Ok; }
DWORD XShowMarketplaceUI(DWORD, DWORD, QWORD, DWORD) { return LIVE_Ok; }
DWORD XShowFriendRequestUI(DWORD, FUniqueNetId) { return LIVE_Ok; }
DWORD XShowGameInviteUI(DWORD, const FUniqueNetId*, DWORD, const TCHAR*) { return LIVE_Ok; }
void XNotifyPositionUI(DWORD) {}

DWORD XShowKeyboardUI(DWORD, DWORD, const TCHAR* text, const TCHAR* title, const TCHAR*, TCHAR* result, DWORD resultLength, FLiveOverlapped* overlapped)
{
    constexpr DWORD cancelled = 0x4c7;
    overlapped->Error = LIVE_Pending;
    port::AskText(title ? title : TEXT(""), text ? text : TEXT(""), resultLength - 1, [=](const char16_t* typed) {
        if (typed) {
            DWORD length = 0;
            for (; typed[length] && length < resultLength - 1; length++)
                result[length] = typed[length];
            result[length] = 0;
        }
        Finish(overlapped, typed ? LIVE_Ok : cancelled);
    });
    return LIVE_Pending;
}
// there is one device, so nothing is asked
DWORD XShowDeviceSelectorUI(DWORD, DWORD, DWORD, QWORD, INT* device, FLiveOverlapped* overlapped)
{
    *device = StorageDevice;
    return Finish(overlapped, LIVE_Ok);
}

// ---- the players

DWORD XUserGetSigninState(DWORD user) { return GetSigninState(user); }
DWORD XUserGetName(DWORD user, char* name, DWORD size)
{
    if (!GetSigninState(user))
        return ErrorNoSuchUser;
    std::snprintf(name, size, user ? "Player %u" : "Player", user + 1);
    return LIVE_Ok;
}
DWORD XUserGetXUID(DWORD user, FUniqueNetId& player)
{
    std::memset(&player, 0, sizeof(player));
    if (!GetSigninState(user))
        return ErrorNoSuchUser;
    // the numbers of profiles without online play start with this byte
    player.Uid[0] = 0xe0;
    player.Uid[7] = static_cast<BYTE>(user + 1);
    return LIVE_Ok;
}
DWORD XUserAreUsersFriends(DWORD, const FUniqueNetId*, DWORD, UBOOL* result, void* overlapped)
{
    *result = 0;
    return Finish(static_cast<FLiveOverlapped*>(overlapped), LIVE_Ok);
}
DWORD XUserCheckPrivilege(DWORD, DWORD, UBOOL* result)
{
    *result = 0;
    return LIVE_Ok;
}
DWORD XUserMuteListQuery(DWORD, FUniqueNetId, UBOOL* result)
{
    *result = 0;
    return LIVE_Ok;
}
DWORD XUserSetContext(DWORD, DWORD, DWORD, FLiveOverlapped* overlapped) { return Finish(overlapped, LIVE_Ok); }
DWORD XUserSetPresence(DWORD, DWORD, DWORD) { return LIVE_Ok; }
DWORD XUserSetProperty(DWORD, DWORD, DWORD, const void*, FLiveOverlapped* overlapped) { return Finish(overlapped, LIVE_Ok); }
DWORD XUserAwardGamerPicture(DWORD, DWORD, DWORD, FLiveOverlapped* overlapped) { return Finish(overlapped, LIVE_Ok); }
DWORD XUserWriteAchievements(DWORD count, const FLiveAchievement* achievements, FLiveOverlapped* overlapped)
{
    for (DWORD i = 0; i < count; i++)
        std::fprintf(stderr, "achievement %u for player %u\n", achievements[i].Id, achievements[i].User);
    return Finish(overlapped, LIVE_Ok);
}

DWORD XUserReadProfileSettings(DWORD, DWORD user, DWORD count, const DWORD* ids, DWORD* size, FLiveProfileSettings* results, FLiveOverlapped* overlapped)
{
    DWORD needed = sizeof(FLiveProfileSettings) + count * sizeof(FLiveProfileSetting);
    for (DWORD i = 0; i < count; i++)
        needed += HasBytes(ids[i]) ? (GetMaxBytes(ids[i]) + 7) & ~7u : 0;
    if (!results || *size < needed) {
        *size = needed;
        return LIVE_InsufficientBuffer;
    }
    std::memset(static_cast<void*>(results), 0, needed);
    results->NumSettings = count;
    results->Settings = reinterpret_cast<FLiveProfileSetting*>(results + 1);
    BYTE* bytes = reinterpret_cast<BYTE*>(results->Settings + count);
    QWORD player = 0;
    FUniqueNetId id;
    if (XUserGetXUID(user, id) == LIVE_Ok)
        std::memcpy(&player, &id, sizeof(player));
    for (DWORD i = 0; i < count; i++) {
        FLiveProfileSetting& setting = results->Settings[i];
        setting.User = player;
        setting.Id = ids[i];
        setting.Value.Type = GetType(ids[i]);
        std::vector<BYTE> stored;
        const bool known = ReadWhole(SettingFile(user, ids[i]), stored);
        // 1 is the default of the system and 2 what a game has set
        setting.Source = known ? 2 : HasBytes(ids[i]) ? 0 : 1;
        if (HasBytes(ids[i])) {
            const DWORD length = std::min(static_cast<DWORD>(stored.size()), GetMaxBytes(ids[i]));
            std::memcpy(bytes, stored.data(), length);
            setting.Value.Blob.Size = length;
            setting.Value.Blob.Bytes = bytes;
            bytes += (GetMaxBytes(ids[i]) + 7) & ~7u;
        } else if (known) {
            std::memcpy(&setting.Value.Int64, stored.data(), std::min(stored.size(), sizeof(QWORD)));
        } else if (ids[i] == SettingVibration) {
            setting.Value.Int = VibrationOn;
        }
    }
    return Finish(overlapped, LIVE_Ok);
}
DWORD XUserWriteProfileSettings(DWORD user, DWORD count, const FLiveProfileSetting* settings, FLiveOverlapped* overlapped)
{
    MakeFolders(ProfileFolder(user) + "/settings");
    bool worked = true;
    for (DWORD i = 0; i < count; i++) {
        const FLiveProfileSetting& setting = settings[i];
        const std::string file = SettingFile(user, setting.Id);
        worked &= HasBytes(setting.Id) ? WriteWhole(file, setting.Value.Blob.Bytes, setting.Value.Blob.Size)
                                       : WriteWhole(file, &setting.Value.Int64, sizeof(QWORD));
    }
    return Finish(overlapped, worked ? LIVE_Ok : ErrorInvalidParameter);
}

// ---- lists of the online service. the callers read the first view without a look at the count, so there is one for each that was asked

DWORD XUserReadStats(DWORD, DWORD, const FUniqueNetId*, DWORD numSpecs, const FLiveStatsSpec* specs, DWORD* size, FLiveStatsResults* results, FLiveOverlapped* overlapped)
{
    const DWORD needed = sizeof(FLiveStatsResults) + numSpecs * sizeof(FLiveStatsView);
    if (!results || *size < needed) {
        *size = needed;
        return LIVE_InsufficientBuffer;
    }
    results->NumViews = numSpecs;
    results->Views = reinterpret_cast<FLiveStatsView*>(results + 1);
    for (DWORD i = 0; i < numSpecs; i++)
        results->Views[i] = {specs[i].ViewId, 0, 0, nullptr};
    return Finish(overlapped, LIVE_Ok);
}
DWORD XUserCreateStatsEnumeratorByRank(DWORD, DWORD, DWORD, DWORD, const FLiveStatsSpec*, DWORD*, void**) { return LIVE_NoMoreFiles; }
DWORD XUserCreateStatsEnumeratorByPlayer(DWORD, FUniqueNetId, DWORD, DWORD, const FLiveStatsSpec*, DWORD*, void**) { return LIVE_NoMoreFiles; }
DWORD XFriendsCreateEnumerator(DWORD, DWORD, DWORD, DWORD*, void**) { return LIVE_NoMoreFiles; }
DWORD XEnumerate(void*, void*, DWORD, DWORD* count, FLiveOverlapped* overlapped)
{
    if (count)
        *count = 0;
    return Finish(overlapped, LIVE_NoMoreFiles);
}
DWORD XContentGetMarketplaceCounts(DWORD, DWORD, DWORD, FLiveOfferCounts* counts, FLiveOverlapped* overlapped)
{
    *counts = {};
    return Finish(overlapped, LIVE_Ok);
}
DWORD XStringVerify(DWORD, const char*, DWORD count, const FLiveVerifyText*, DWORD resultSize, FLiveVerifyResult* result, FLiveOverlapped* overlapped)
{
    if (resultSize < sizeof(FLiveVerifyResult))
        return LIVE_InsufficientBuffer;
    // the game has set the place of the codes. they do not lie behind the result, and its size does not count them.
    result->NumTexts = static_cast<WORD>(count);
    std::fill_n(result->Results, count, 0);
    return Finish(overlapped, LIVE_Ok);
}
DWORD XGetOverlappedExtendedError(FLiveOverlapped* overlapped) { return overlapped ? overlapped->ExtendedError : LIVE_Ok; }

// ---- notices

void* XNotifyCreateListener(QWORD) { return CreateListener(); }
UBOOL XNotifyGetNext(void* listener, DWORD filter, DWORD* id, DWORD* parameter) { return GetNotice(listener, filter, *id, *parameter); }
DWORD XInputGetCapabilities(DWORD user, DWORD, void* capabilities)
{
    constexpr size_t capabilitiesSize = 20;
    constexpr DWORD notConnected = 0x48f;
    if (!HasPad(user))
        return notConnected;
    std::memset(capabilities, 0, capabilitiesSize);
    static_cast<BYTE*>(capabilities)[0] = 1; // a gamepad
    static_cast<BYTE*>(capabilities)[1] = 1;
    return LIVE_Ok;
}
UBOOL XCloseHandle(void* handle) { return Xdk::CloseHandle(handle) != 0; }
void XSleep(DWORD milliseconds) { Xdk::Sleep(milliseconds); }
INT XSetThreadProcessor(void*, DWORD processor) { return static_cast<INT>(processor); }

// ---- saved games: a folder each, with what the list shows in a file beside it

DWORD XContentCreate(DWORD user, const char* root, const FContentData& data, DWORD flags) { return CreateContent(user, root, data, flags); }
DWORD XContentClose(const char* root)
{
    MountDrive(root, "");
    return LIVE_Ok;
}
static void RemoveFolder(const std::string& folder)
{
    if (DIR* const directory = opendir(folder.c_str())) {
        while (const dirent* const entry = readdir(directory)) {
            const std::string name = entry->d_name, path = folder + "/" + name;
            if (name != "." && name != ".." && unlink(path.c_str()) != 0)
                RemoveFolder(path);
        }
        closedir(directory);
    }
    rmdir(folder.c_str());
}
DWORD XContentDelete(DWORD user, const FContentData& data)
{
    const std::string folder = ContentFolder(user, data.FileName);
    if (!Exists(folder))
        return ErrorPathNotFound;
    RemoveFolder(folder);
    unlink((folder + ".info").c_str());
    return LIVE_Ok;
}
DWORD XContentGetCreator(DWORD, const FContentData&, UBOOL& isCreator)
{
    isCreator = 1;
    return LIVE_Ok;
}
DWORD XContentCreateEnumerator(DWORD user, DWORD device, DWORD type, DWORD, DWORD count, DWORD& bufferSize, void*& handle)
{
    ContentList* const list = new ContentList;
    const std::string folder = ProfileFolder(user) + "/content/";
    if (DIR* const directory = opendir((ProfileFolder(user) + "/content").c_str())) {
        while (const dirent* const entry = readdir(directory)) {
            const std::string name = entry->d_name;
            std::vector<BYTE> info;
            if (name.size() < 5 || name.compare(name.size() - 5, 5, ".info") || !ReadWhole(folder + name, info) || info.size() != sizeof(FContentData))
                continue;
            FContentData data;
            std::memcpy(&data, info.data(), sizeof(data));
            data.DeviceId = device;
            if (data.ContentType == type && Exists(folder + data.FileName))
                list->Items.push_back(data);
        }
        closedir(directory);
    }
    if (list->Items.empty()) {
        delete list;
        return LIVE_NoMoreFiles;
    }
    bufferSize = count * sizeof(FContentData);
    handle = static_cast<HandleObject*>(list);
    return LIVE_Ok;
}
DWORD XContentEnumerate(void* handle, void* buffer, DWORD bufferSize, DWORD& count)
{
    ContentList* const list = As<ContentList>(handle);
    count = list ? static_cast<DWORD>(std::min<size_t>(bufferSize / sizeof(FContentData), list->Items.size() - list->Next)) : 0;
    if (!count)
        return LIVE_NoMoreFiles;
    std::memcpy(buffer, &list->Items[list->Next], count * sizeof(FContentData));
    list->Next += count;
    return LIVE_Ok;
}
UBOOL ContentFileExists(const char* path) { return Exists(PathToRead(path)); }
DWORD ReadContentFile(const char* path, void*& data, DWORD& size)
{
    std::vector<BYTE> bytes;
    if (!ReadWhole(PathToRead(path), bytes))
        return ErrorFileNotFound;
    size = static_cast<DWORD>(bytes.size());
    data = appMalloc(size);
    std::memcpy(data, bytes.data(), size);
    return LIVE_Ok;
}
void WriteContentFile(const char* path, const void* data, DWORD size) { WriteWhole(PathToWrite(path), data, size); }

DWORD XContentGetDeviceState(DWORD device, void*) { return device == StorageDevice ? LIVE_Ok : ErrorPathNotFound; }
DWORD XContentGetDeviceData(DWORD deviceId, FContentDeviceData& data)
{
    if (deviceId != StorageDevice)
        return ErrorPathNotFound;
#if defined(__vita__)
    constexpr unsigned getSpace = 0x3001;
    SceIoDevInfo info{};
    if (sceIoDevctl("ux0:", getSpace, nullptr, 0, &info, sizeof(info)) < 0)
        info.max_size = info.free_size = 1024 * 1024 * 1024; // the card is there, the game runs from it: a save still tries
    data = {deviceId, 1, static_cast<QWORD>(info.max_size), static_cast<QWORD>(info.free_size), {}};
#else
    struct statvfs info;
    if (statvfs(port::StoragePath(), &info))
        return ErrorPathNotFound;
    data = {deviceId, 1, static_cast<QWORD>(info.f_blocks) * info.f_frsize, static_cast<QWORD>(info.f_bavail) * info.f_frsize, {}};
#endif
    const std::u16string name = TEXT("Hard Drive");
    std::copy(name.begin(), name.end(), data.Name);
    return LIVE_Ok;
}
// downloads: there are none
DWORD XContentCreateEnumerator(DWORD, DWORD, DWORD, DWORD, DWORD, DWORD*, void**) { return LIVE_NoMoreFiles; }
DWORD XContentCreate(DWORD, const char*, const FLiveContent*, DWORD, DWORD*, DWORD*, FLiveOverlapped* overlapped) { return Finish(overlapped, ErrorPathNotFound); }

// ---- what the machine is set to

DWORD XGetLanguage() { return SystemSettings::GetLanguage(); }
DWORD SystemSettings::GetLanguage() { return LanguageEnglish; }
UBOOL SystemSettings::IsInEurope() { return 0; }
UBOOL SystemSettings::IsInNorthAmerica() { return 1; }
UBOOL SystemSettings::GetControllerButtons(DWORD index, WORD& buttons)
{
    port::PadState pad;
    port::ReadPad(index, &pad);
    buttons = pad.Buttons;
    return pad.Connected;
}

namespace Xdk {

u32 XInputGetState(u32 controller, XInputState& state)
{
    constexpr u32 notConnected = 0x48f;
    static u32 packet;
    port::PadState pad;
    port::ReadPad(controller, &pad);
    if (!pad.Connected)
        return notConnected;
    state = {++packet, {pad.Buttons, pad.LeftTrigger, pad.RightTrigger, pad.LeftX, pad.LeftY, pad.RightX, pad.RightY}};
    return 0;
}
u32 XInputSetState(u32 controller, const XInputVibration& vibration)
{
    port::SetPadVibration(controller, vibration.LeftMotorSpeed, vibration.RightMotorSpeed);
    return 0;
}
bool IsWideScreen() { return true; }
bool IsHighDefinition() { return true; }

}

// ---- the voice library: nobody has a headset

namespace XeVoice::Kernel {

s32 VoiceCreate(u32, u32, void*&) { return static_cast<s32>(0x80004005); }
void VoiceClose(void*) {}
s32 VoiceSubmitPacket(void*, bool, Packet&) { return static_cast<s32>(0x80004005); }
bool VoiceHeadsetPresent(void*) { return false; }
u32 UserGetSigninState(u32 user) { return GetSigninState(user); }
u32 UserReadProfileSettings(u32, const u32*, u32 count, u32& size, ProfileSettings* settings, Overlapped* overlapped)
{
    const u32 needed = static_cast<u32>(sizeof(ProfileSettings) + count * sizeof(ProfileSetting));
    if (!settings || size < needed) {
        size = needed;
        return ErrorInsufficientBuffer;
    }
    settings->Count = 0;
    settings->Settings = reinterpret_cast<ProfileSetting*>(settings + 1);
    if (!overlapped)
        return 0;
    overlapped->Result = 0;
    return ErrorPending;
}
u32 UserCheckPrivilege(u32, u32, bool& allowed)
{
    allowed = false;
    return 0;
}
u32 UserAreUsersFriends(u32, const u64&, bool& friends)
{
    friends = false;
    return 0;
}
u32 GetOverlappedResult(Overlapped& overlapped) { return overlapped.Result; }
void CancelOverlapped(Overlapped&) {}
void* NotifyCreateListener() { return CreateListener(); }
bool NotifyGetNext(void* listener, u32& id)
{
    DWORD parameter;
    return GetNotice(listener, 0, id, parameter);
}
void NotifyCloseListener(void* listener) { Xdk::CloseHandle(listener); }

}
