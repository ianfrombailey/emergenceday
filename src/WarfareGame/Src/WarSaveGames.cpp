// saved games: the list of them, the store that shows it, and the actions of the menus that use them.
#include <cstring>
#include "UnFullScreenMovie.h"
#include "UnMemory.h"
#include "UnSecureHash.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "WarContent.h"
#include "WarUIScene.h"

namespace {

constexpr const char* SaveRoot = "save";
constexpr INT PROFILE_SaveDevice = 0x134;
constexpr INT MaxPlayers = 4;
constexpr DWORD MaxSaveGames = 16;
const FName& SavesTag()
{
    static const FName tag(TEXT("WarGameSaves"));
    return tag;
}

UDataStoreClient* GetStores()
{
    return GEngine && GEngine->GameViewport && GEngine->GameViewport->UIController ? GEngine->GameViewport->UIController->DataStoreManager : nullptr;
}

template <INT N>
void CopyName(char (&to)[N], const char* from)
{
    std::strncpy(to, from, N - 1);
    to[N - 1] = 0;
}

void SetInputBlocked(UBOOL bBlock)
{
    if (GEngine && GEngine->GameViewport)
        if (UWarUIInteraction* const controller = Cast<UWarUIInteraction>(GEngine->GameViewport->UIController))
            controller->eventBlockUIInput(bBlock);
}

// looks for a saved game that this player made (0x94 bytes, 8209e868)
class FCheckSaveGameWork : public FQueuedWork {
public:
    FCheckSaveGameWork(DWORD user, DWORD device, INT* isDone, INT* exists) : User(user), Device(device), IsDone(isDone), Exists(exists)
    {
        CopyName(FileName, DefaultCheckpointFile);
        CopyName(Path, GetSaveGamePath(user));
        *IsDone = 0;
        *Exists = 0;
    }

    void DoWork() override; // 821b6180
    void Dispose() override { delete this; }

private:
    char FileName[64]; // 0x04
    char Path[64];     // 0x44
    DWORD User;        // 0x84
    DWORD Device;      // 0x88
    INT* IsDone;       // 0x8c
    INT* Exists;       // 0x90
};

// 821b6180
void FCheckSaveGameWork::DoWork()
{
    FContentData content = {};
    CopyName(content.FileName, FileName);
    content.DeviceId = Device;
    content.ContentType = CONTENTTYPE_SavedGame;
    UBOOL exists = 0;
    if (!XContentCreate(User, SaveRoot, content, CONTENT_OpenExisting)) {
        XContentGetCreator(User, content, exists);
        if (exists && !ContentFileExists(Path))
            exists = 0;
        XContentClose(SaveRoot);
    }
    // the game thread waits for the second one
    __atomic_store_n(Exists, exists, __ATOMIC_SEQ_CST);
    __atomic_store_n(IsDone, 1, __ATOMIC_SEQ_CST);
}

// writes a saved game over the one of the same name (0x184 bytes, 8209e878)
class FWriteSaveGameWork : public FQueuedWork {
public:
    FWriteSaveGameWork(DWORD user, const FContentData& content, const void* data, INT size) : Content(content), User(user), Size(size)
    {
        CopyName(Path, GetSaveGamePath(user));
        Data = appMalloc(size);
        std::memcpy(Data, data, size);
    }
    ~FWriteSaveGameWork() override { appFree(Data); } // 821b6790

    void DoWork() override; // 821b66e0
    void Dispose() override { delete this; }

private:
    FContentData Content; // 0x004
    char Path[64];        // 0x138
    DWORD User;           // 0x178
    INT Size;             // 0x17c
    void* Data;           // 0x180
};

// 821b66e0
void FWriteSaveGameWork::DoWork()
{
    XContentDelete(User, Content);
    if (!XContentCreate(User, SaveRoot, Content, CONTENT_CreateNew)) {
        WriteContentFile(Path, Data, Size);
        XContentClose(SaveRoot);
    }
}

} // namespace

// 821b5dd8
const char* GetSaveGamePath(DWORD user)
{
    static char path[0x30]; // 82c117c4
    constexpr INT RootLength = 6;
    // the size of a pointer was given for that of the buffer, so only three letters of the name are used
    constexpr DWORD NameSize = 4;
    std::memset(path, 0, sizeof(path));
    CopyName(path, "save:\\");
    XUserGetName(user, path + RootLength, NameSize);
    return path;
}

// 821b60b8
UUIDataProvider_WarGameSaves* FindSaveGames(INT controllerId)
{
    UDataStoreClient* const stores = GetStores();
    const INT player = UUIInteraction::GetPlayerIndex(controllerId);
    if (!stores || player < 0 || player >= GEngine->GamePlayers.Num())
        return nullptr;
    const auto* const store = Cast<UUIDataStore_Warfare>(stores->FindDataStore(FName(TEXT("WarfareData")), GEngine->GamePlayers(player)));
    return store ? store->SaveGamesProvider : nullptr;
}

// 821b6300
void CheckSaveGame(DWORD user, const char* fileName, INT* isDone, INT* exists)
{
    if (user >= MaxPlayers)
        return;
    UUIDataProvider_WarGameSaves* const saves = FindSaveGames(user);
    if (!saves)
        return;
    if (const INT device = saves->GetCurrentDeviceID(user))
        GThreadPool->AddQueuedWork(new FCheckSaveGameWork(user, device, isDone, exists));
}

// 821b63e8
UBOOL WriteSaveGame(DWORD device, DWORD user, const char* fileName, const TCHAR* friendlyName, INT size, const void* data)
{
    if (!device)
        return 0;
    FContentData content = {};
    CopyName(content.FileName, fileName);
    for (INT i = 0; i < 127 && friendlyName[i]; i++)
        content.DisplayName[i] = friendlyName[i];
    content.DeviceId = device;
    content.ContentType = CONTENTTYPE_SavedGame;
    GThreadPool->AddQueuedWork(new FWriteSaveGameWork(user, content, data, size));
    return 1;
}

// 821b6800
DWORD LoadSaveGame(const FContentData& content, DWORD user, void*& data, DWORD& size)
{
    DWORD error = XContentCreate(user, SaveRoot, content, CONTENT_OpenExisting);
    if (error)
        return error;
    error = ReadContentFile(GetSaveGamePath(user), data, size);
    XContentClose(SaveRoot);
    return error;
}

// 821b6508
UBOOL UUIDataProvider_WarGameSaves::GetSaveGames(INT inDeviceID, INT inPlayerID)
{
    SaveGameList.Empty();
    DWORD size;
    void* handle;
    if (XContentCreateEnumerator(inPlayerID, inDeviceID, CONTENTTYPE_SavedGame, 0, MaxSaveGames, size, handle))
        return 0;
    FContentData* const contents = static_cast<FContentData*>(appMalloc(size));
    DWORD count;
    const DWORD error = XContentEnumerate(handle, contents, size, count);
    if (!error) {
        SaveGameList.AddZeroed(count);
        for (DWORD i = 0; i < count; i++) {
            TCHAR fileName[sizeof(contents[i].FileName)] = {};
            for (INT c = 0; c < static_cast<INT>(sizeof(contents[i].FileName)) - 1 && contents[i].FileName[c]; c++)
                fileName[c] = static_cast<BYTE>(contents[i].FileName[c]);
            SaveGameList(i).SaveFileName = fileName;
            SaveGameList(i).FriendlyName = contents[i].DisplayName;
        }
    }
    appFree(contents);
    return !error;
}

// 821d4bb8
void UUIDataProvider_WarGameSaves::execGetSaveGames(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(inDeviceID);
    P_GET_INT(inPlayerID);
    P_FINISH;
    GetSaveGames(inDeviceID, inPlayerID);
    *static_cast<UBOOL*>(Result) = 1;
}

// 821b6b88
INT UUIDataProvider_WarGameSaves::GetCurrentDeviceID(INT inPlayerID)
{
    INT device = -1;
    const INT player = UUIInteraction::GetPlayerIndex(inPlayerID);
    const UGameUISceneClient* const scenes = GetSceneClient();
    if (!scenes || player >= GEngine->GamePlayers.Num())
        return device;
    const auto* const store = Cast<UUIDataStore_OnlinePlayerData>(
        scenes->DataStoreManager->FindDataStore(FName(TEXT("OnlinePlayerData")), GEngine->GamePlayers(player)));
    if (store)
        if (UWarProfileSettings* const profile = Cast<UWarProfileSettings>(store->ProfileProvider->Profile))
            profile->GetProfileSettingValueInt(PROFILE_SaveDevice, device);
    return device;
}

// 821b8058
void UUIDataProvider_WarGameSaves::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.AddItem(FUIDataProviderField(SavesTag(), DATATYPE_ProviderCollection, nullptr));
}

// 821b80f0
void UUIDataProvider_WarGameSaves::GetElementCellTags(TArray<FName>& cellTags)
{
    cellTags.AddItem(FName(TEXT("FileName")));
    cellTags.AddItem(FName(TEXT("FriendlyName")));
}

// 821b6ad8
UBOOL UUIDataProvider_WarGameSaves::GetCellFieldType(FName cellTag, BYTE& cellFieldType)
{
    if (cellTag != FName(TEXT("Filename")) && cellTag != FName(TEXT("FriendlyName")))
        return 0;
    cellFieldType = DATATYPE_Property;
    return 1;
}

// 822c49c8
UBOOL UUIDataProvider_WarGameSaves::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return GetCellFieldValue(FName(*fieldName), -1, value, arrayIndex);
}

// 821b6978
UBOOL UUIDataProvider_WarGameSaves::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    value.PropertyTag = cellTag;
    if (listIndex >= 0 && listIndex < SaveGameList.Num()) {
        if (cellTag == FName(TEXT("Filename")))
            value.StringValue = *SaveGameList(listIndex).SaveFileName;
        else if (cellTag == FName(TEXT("FriendlyName")))
            value.StringValue = *SaveGameList(listIndex).FriendlyName;
    }
    if (value.StringValue.Len() == 0)
        value.StringValue = TEXT("--- Field Name Not Found! ---");
    return 1;
}

// 821b6c70
void UUIDataStore_Warfare::InitializeDataStore()
{
    if (!SaveGamesProvider)
        SaveGamesProvider = static_cast<UUIDataProvider_WarGameSaves*>(
            UObject::StaticConstructObject(UUIDataProvider_WarGameSaves::StaticClass(), UObject::GObjTransientPkg));
    ProcessEvent(FindFunctionChecked(FName(TEXT("RegisterDelegates"))), nullptr);
}

// 821b6d08
void UUIDataStore_Warfare::OnRegister(ULocalPlayer* playerOwner)
{
    if (SaveGamesProvider)
        SaveGamesProvider->OnRegister(playerOwner);
    CallEvent(this, TEXT("OnRegister"), playerOwner);
}

UUIDataProvider* UUIDataStore_Warfare::GetDefaultDataProvider() { return SaveGamesProvider; }

// 821b6d78
void UUIDataStore_Warfare::OnUnregister(ULocalPlayer* playerOwner)
{
    if (SaveGamesProvider)
        SaveGamesProvider->OnUnregister();
    CallEvent(this, TEXT("OnUnregister"));
}

// 821b6dd8
void UUIDataStore_Warfare::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    SaveGamesProvider->GetSupportedDataFields(fields);
}

// 821b6e30
TArray<FName> UUIDataStore_Warfare::GetElementProviderTags()
{
    TArray<FName> tags;
    tags.AddItem(SavesTag());
    return tags;
}

// 821b6e98
UBOOL UUIDataStore_Warfare::GetListElements(FName fieldName, TArray<INT>& elements)
{
    if (fieldName != SavesTag())
        return 0;
    if (SaveGamesProvider)
        for (INT i = 0; i < SaveGamesProvider->SaveGameList.Num(); i++)
            elements.AddItem(i);
    return 1;
}

// 821b6f78
FScriptInterface UUIDataStore_Warfare::GetElementCellSchemaProvider(FName fieldName)
{
    FScriptInterface result = {};
    if (fieldName == SavesTag()) {
        result.Object = SaveGamesProvider;
        result.Interface = SaveGamesProvider ? static_cast<IUIListElementCellProvider*>(SaveGamesProvider) : nullptr;
    }
    return result;
}

FScriptInterface UUIDataStore_Warfare::GetElementCellValueProvider(FName fieldName, INT listIndex) { return GetElementCellSchemaProvider(fieldName); }

// 821b7028
void UUIAction_RefreshSaveGames::Activated()
{
    if (!GetSceneClient())
        return;
    UUIScreenObject* const owner = GetOwner();
    const UUIScene* const scene = owner ? owner->GetScene() : nullptr;
    ULocalPlayer* const player = scene ? scene->PlayerOwner : nullptr;
    UDataStoreClient* const stores = GetStores();
    const auto* const store = stores ? Cast<UUIDataStore_Warfare>(stores->FindDataStore(FName(TEXT("WarfareData")), player)) : nullptr;
    if (!store)
        return;
    struct {
        INT DeviceID;
        INT PlayerID;
    } parms = {DeviceID, player->ControllerId};
    CallEvent(store->SaveGamesProvider, TEXT("RefreshSaveGamesList"), parms);
}

// 821b7158
void UUIAction_SaveGameExists::Activated()
{
    bIsDone = 0;
    SetInputBlocked(1);
    const INT user = GEngine && PlayerIndex >= 0 && PlayerIndex < GEngine->GamePlayers.Num() ? GEngine->GamePlayers(PlayerIndex)->ControllerId : -1;
    CheckSaveGame(user, DefaultCheckpointFile, &bIsDone, &bExists);
}

// 821b7238
UBOOL UUIAction_SaveGameExists::UpdateOp(FLOAT deltaTime)
{
    const INT isDone = __atomic_load_n(&bIsDone, __ATOMIC_SEQ_CST);
    if (isDone) {
        SetInputBlocked(0);
        FSeqOpOutputLink& link = OutputLinks(bExists == 1 ? 1 : 0);
        if (!link.bDisabled)
            link.bHasImpulse = 1;
    }
    return isDone;
}

// 821b7300
void UUIAction_LoadSaveGame::Activated()
{
    if (!GFullScreenMovie->GameThreadIsMoviePlaying(TEXT("Startup.sfd")))
        GFullScreenMovie->GameThreadPlayMovie(MF_LoopedLoading, TEXT("Startup.sfd"), 0);
    GEngine->SetClientTravel(*Printf(TEXT("WarGame_P?LoadSaveGame")), TRAVEL_Absolute);
    if (!OutputLinks(1).bDisabled)
        OutputLinks(1).bHasImpulse = 1;
}

// 821b7d40
FScriptInterface UUIDataStore_Warfare::ResolveListElementProvider(const FString&) { return {this, static_cast<IUIListElementProvider*>(this)}; }
