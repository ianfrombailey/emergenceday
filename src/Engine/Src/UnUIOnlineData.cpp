// the ui's data that comes from the online system: game settings, searches, stats, friends and the player's profile.
#include "Crt.h"
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnClient.h"
#include "UnMisc.h"
#include "UnUIInterfaces.h"
#include "UnWorld.h"

static void AddDataField(TArray<FUIDataProviderField>& fields, FName tag, BYTE type, UUIDataProvider* provider = nullptr)
{
    fields.AddItem(FUIDataProviderField(tag, type, provider));
}

static void AddIndices(TArray<INT>& elements, INT count)
{
    for (INT i = 0; i < count; i++)
        elements.AddItem(i);
}

template <class T>
static T* NewObject(UClass* c = T::StaticClass())
{
    return static_cast<T*>(UObject::StaticConstructObject(c, UObject::GObjTransientPkg));
}

// 822c3818: a setting is one of the named choices or a property with a value
UBOOL UUIDataProvider_Settings::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (Super::GetFieldValue(fieldName, value, arrayIndex))
        return 1;
    FString text;
    const FName valueName = Settings->GetStringSettingValueNameByName(FName(*fieldName));
    if (valueName != NAME_None)
        text = valueName.ToString();
    if (!text.Len())
        text = Settings->GetPropertyAsStringByName(FName(*fieldName));
    if (!text.Len())
        return 0;
    value.PropertyTag = FName(*fieldName);
    value.PropertyType = DATATYPE_Property;
    value.StringValue = text;
    return 1;
}

// 822c39d0
FString UUIDataProvider_Settings::GenerateFillerData(const FString& dataTag)
{
    FString text = Super::GenerateFillerData(dataTag);
    if (!text.Len()) {
        const FName valueName = Settings->GetStringSettingValueNameByName(FName(*dataTag));
        if (valueName != NAME_None)
            text = valueName.ToString();
    }
    if (!text.Len())
        text = Settings->GetPropertyAsStringByName(FName(*dataTag));
    return text;
}

// 822c3b18
FScriptInterface UUIDataProvider_Settings::ResolveListElementProvider(const FString& fieldName)
{
    if (!bIsAListRow) {
        FString markup = fieldName;
        FString tag;
        ParseNextDataTag(markup, tag);
        const FName name(*tag);
        for (INT i = 0; i < SettingsArrayProviders.Num(); i++)
            if (SettingsArrayProviders(i).SettingsName == name) {
                UUIDataProvider_SettingsArray* const provider = SettingsArrayProviders(i).Provider;
                return {provider, static_cast<IUIListElementProvider*>(provider)};
            }
    }
    return {nullptr, nullptr};
}

// 822c3d90: a row of a list has plain values where the settings themselves have lists of choices
void UUIDataProvider_Settings::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    Super::GetSupportedDataFields(fields);
    if (!bIsAListRow) {
        for (INT i = 0; i < SettingsArrayProviders.Num(); i++) {
            const FName name = Settings->GetStringSettingName(SettingsArrayProviders(i).SettingsId);
            if (name != NAME_None)
                AddDataField(fields, name, DATATYPE_Collection);
        }
        return;
    }
    for (INT i = 0; i < Settings->LocalizedSettingsMappings.Num(); i++)
        AddDataField(fields, Settings->LocalizedSettingsMappings(i).Name, DATATYPE_Property);
    for (INT i = 0; i < Settings->PropertyMappings.Num(); i++)
        AddDataField(fields, Settings->PropertyMappings(i).Name, DATATYPE_Property);
}

// 822c4038
UBOOL UUIDataProvider_Settings::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    FString text = value.StringValue;
    return Super::SetFieldValue(fieldName, value, arrayIndex) || Settings->SetStringSettingValueFromStringByName(FName(*fieldName), text)
        || Settings->SetPropertyFromStringByName(FName(*fieldName), text);
}

// 822c4110
UBOOL UUIDataProvider_Settings::BindSettings(USettings* settings, UBOOL bIsInList)
{
    Settings = settings;
    bIsAListRow = bIsInList;
    DataClass = settings->Class;
    if (!BindProviderInstance(settings))
        return 0;
    if (!bIsAListRow) {
        SettingsArrayProviders.Empty(Settings->LocalizedSettingsMappings.Num());
        for (INT i = 0; i < Settings->LocalizedSettingsMappings.Num(); i++) {
            const INT id = Settings->LocalizedSettingsMappings(i).Id;
            UUIDataProvider_SettingsArray* const provider = NewObject<UUIDataProvider_SettingsArray>();
            provider->Settings = Settings;
            provider->SettingsId = id;
            provider->SettingsName = Settings->GetStringSettingName(id);
            Settings->GetStringSettingValueNames(id, provider->Values);
            if (provider->SettingsName == NAME_None)
                continue;
            const FName name = Settings->GetStringSettingName(id);
            if (name == NAME_None)
                continue;
            FSettingsArrayProvider entry;
            entry.SettingsId = id;
            entry.SettingsName = name;
            entry.Provider = provider;
            SettingsArrayProviders.AddItem(entry);
        }
    }
    return 1;
}

// 822c5b28, for the settings and for the profile
template <class T>
static UBOOL IsArrayField(T* provider, FName settingName, const TCHAR* fieldName)
{
    FString markup = fieldName;
    FString tag;
    provider->ParseNextDataTag(markup, tag);
    return FName(*tag) == settingName;
}

UBOOL UUIDataProvider_SettingsArray::IsMatch(const TCHAR* fieldName) { return IsArrayField(this, SettingsName, fieldName); }
UBOOL UUIDataProvider_OnlineProfileSettingsArray::IsMatch(const TCHAR* fieldName) { return IsArrayField(this, ProfileSettingsName, fieldName); }

// 822c4310
UBOOL UUIDataProvider_SettingsArray::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    INT valueIndex;
    if (!IsMatch(*fieldName) || !Settings->GetStringSettingValue(SettingsId, valueIndex))
        return 0;
    const FName valueName = Settings->GetStringSettingValueName(SettingsId, valueIndex);
    if (valueName == NAME_None)
        return 0;
    value.PropertyTag = SettingsName;
    value.PropertyType = DATATYPE_Collection;
    value.StringValue = valueName.ToString();
    return 1;
}

// 822c4400
UBOOL UUIDataProvider_SettingsArray::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    FString text = value.StringValue;
    return IsMatch(*fieldName) && Settings->SetStringSettingValueFromStringByName(SettingsName, text);
}

// 822c5c48
UBOOL UUIDataProvider_OnlineProfileSettingsArray::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (!IsMatch(*fieldName))
        return 0;
    const FName valueName = ProfileSettings->GetProfileSettingValueName(ProfileSettingId);
    if (valueName == NAME_None)
        return 0;
    value.PropertyTag = ProfileSettingsName;
    value.PropertyType = DATATYPE_Collection;
    value.StringValue = valueName.ToString();
    return 1;
}

// 822c5d10
UBOOL UUIDataProvider_OnlineProfileSettingsArray::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    FString text = value.StringValue;
    return IsMatch(*fieldName) && ProfileSettings->SetProfileSettingValueByName(ProfileSettingsName, text);
}

// the two array classes have the same code for the rest: the list has one element for each choice of the setting
#define IMPLEMENT_SETTINGS_ARRAY(TClass, Name)                                                                                              \
    void TClass::GetSupportedDataFields(TArray<FUIDataProviderField>& fields) { AddDataField(fields, Name, DATATYPE_Collection); }          \
    FScriptInterface TClass::ResolveListElementProvider(const FString& fieldName)                                                           \
    {                                                                                                                                       \
        return IsMatch(*fieldName) ? FScriptInterface{this, static_cast<IUIListElementProvider*>(this)} : FScriptInterface{nullptr, nullptr}; \
    }                                                                                                                                       \
    TArray<FName> TClass::GetElementProviderTags()                                                                                          \
    {                                                                                                                                       \
        TArray<FName> tags;                                                                                                                 \
        tags.AddItem(Name);                                                                                                                 \
        return tags;                                                                                                                        \
    }                                                                                                                                       \
    INT TClass::GetElementCount(FName fieldName) { return IsMatch(*fieldName.ToString()) ? Values.Num() : 0; }                              \
    UBOOL TClass::GetListElements(FName fieldName, TArray<INT>& elements)                                                                   \
    {                                                                                                                                       \
        if (!IsMatch(*fieldName.ToString()))                                                                                                \
            return 0;                                                                                                                       \
        AddIndices(elements, Values.Num());                                                                                                 \
        return 1;                                                                                                                           \
    }                                                                                                                                       \
    FScriptInterface TClass::GetElementCellSchemaProvider(FName fieldName)                                                                  \
    {                                                                                                                                       \
        if (!IsMatch(*fieldName.ToString()))                                                                                                \
            return {nullptr, nullptr};                                                                                                      \
        return {this, static_cast<IUIListElementCellProvider*>(this)};                                                                      \
    }                                                                                                                                       \
    FScriptInterface TClass::GetElementCellValueProvider(FName fieldName, INT listIndex) { return GetElementCellSchemaProvider(fieldName); } \
    void TClass::GetElementCellTags(TArray<FName>& cellTags) { cellTags.AddItem(Name); }                                                    \
    UBOOL TClass::GetCellFieldType(FName cellTag, BYTE& cellFieldType)                                                                      \
    {                                                                                                                                       \
        if (!IsMatch(*cellTag.ToString()))                                                                                                  \
            return 0;                                                                                                                       \
        cellFieldType = DATATYPE_Property;                                                                                                  \
        return 1;                                                                                                                           \
    }                                                                                                                                       \
    UBOOL TClass::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)                             \
    {                                                                                                                                       \
        const UBOOL found = IsMatch(*cellTag.ToString()) && listIndex >= 0 && listIndex < Values.Num();                                     \
        if (found)                                                                                                                          \
            value.StringValue = Values(listIndex).ToString();                                                                               \
        value.PropertyTag = Name;                                                                                                           \
        value.PropertyType = DATATYPE_Property;                                                                                             \
        return found;                                                                                                                       \
    }

// 822c4478, 822c5d88, 822c5fa0, 822c5fe8, 822c6098, 822c4518, 822c4508, 822c5e20, 822c5eb8
IMPLEMENT_SETTINGS_ARRAY(UUIDataProvider_SettingsArray, SettingsName)
IMPLEMENT_SETTINGS_ARRAY(UUIDataProvider_OnlineProfileSettingsArray, ProfileSettingsName)

// 822c3650
void UUIDataStore_OnlineGameSettings::InitializeDataStore()
{
    GameSettings = NewObject<UOnlineGameSettings>(GameSettingsClass);
    if (!GameSettings)
        return;
    Provider = NewObject<UUIDataProvider_Settings>();
    if (Provider)
        Provider->BindSettings(GameSettings, 0);
}

// 822c36f0
void UUIDataStore_OnlineGameSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    if (Provider)
        Provider->GetSupportedDataFields(fields);
}

// 822c3758
UBOOL UUIDataStore_OnlineGameSettings::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return Provider ? Provider->GetFieldValue(fieldName, value, arrayIndex) : 0;
}

// 822c3780
UBOOL UUIDataStore_OnlineGameSettings::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    return Provider ? Provider->SetFieldValue(fieldName, value, arrayIndex) : 0;
}

// 822c37a8
FScriptInterface UUIDataStore_OnlineGameSettings::ResolveListElementProvider(const FString& fieldName)
{
    if (!Provider)
        return {nullptr, nullptr};
    return Provider->ResolveListElementProvider(fieldName);
}

// 822c45e8
UBOOL UUIDataProvider_OnlineFriends::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    value.PropertyTag = cellTag;
    value.PropertyType = DATATYPE_Property;
    if (listIndex >= 0 && listIndex < FriendsList.Num()) {
        const FOnlineFriend& person = FriendsList(listIndex);
        const auto flag = [&](UBOOL set) { value.StringValue = set ? GTrueText : GFalseText; };
        if (cellTag == FName(TEXT("NickName")))
            value.StringValue = person.NickName;
        else if (cellTag == FName(TEXT("PresenceInfo")))
            value.StringValue = person.PresenceInfo;
        else if (cellTag == FName(TEXT("bIsOnline")))
            flag(person.bIsOnline);
        else if (cellTag == FName(TEXT("bIsPlaying")))
            flag(person.bIsPlaying);
        else if (cellTag == FName(TEXT("bIsPlayingThisGame")))
            flag(person.bIsPlayingThisGame);
        else if (cellTag == FName(TEXT("bIsJoinable")))
            flag(person.bIsJoinable);
        else if (cellTag == FName(TEXT("bHasVoiceSupport")))
            flag(person.bHasVoiceSupport);
    }
    if (!value.StringValue.Len())
        value.StringValue = TEXT("No whammies");
    return 1;
}

// 822c49c8
UBOOL UUIDataProvider_OnlineFriends::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return GetCellFieldValue(FName(*fieldName), -1, value, arrayIndex);
}

// 822c4a40
void UUIDataStore_OnlinePlayerData::LoadDependentClasses()
{
    if (ProfileSettingsClassName.Len())
        ProfileSettingsClass = StaticLoadClass(UOnlineProfileSettings::StaticClass(), nullptr, *ProfileSettingsClassName);
}

// 822c4ac8
void UUIDataStore_OnlinePlayerData::InitializeDataStore()
{
    if (!FriendsProvider)
        FriendsProvider = NewObject<UUIDataProvider_OnlineFriends>();
    if (!PlayersProvider)
        PlayersProvider = NewObject<UUIDataProvider_OnlinePlayers>();
    if (!ClanMatesProvider)
        ClanMatesProvider = NewObject<UUIDataProvider_OnlineClanMates>();
    if (!ProfileProvider)
        ProfileProvider = NewObject<UUIDataProvider_OnlineProfileSettings>();
    ProcessEvent(FindFunctionChecked(ENGINE_RegisterDelegates), nullptr);
}

// 822c4c10
void UUIDataStore_OnlinePlayerData::OnRegister(ULocalPlayer* playerOwner)
{
    if (FriendsProvider)
        FriendsProvider->OnRegister(playerOwner);
    if (PlayersProvider)
        PlayersProvider->OnRegister(playerOwner);
    if (ClanMatesProvider)
        ClanMatesProvider->OnRegister(playerOwner);
    if (ProfileProvider && ProfileSettingsClass) {
        ProfileProvider->BindProfileSettings(NewObject<UOnlineProfileSettings>(ProfileSettingsClass));
        ProfileProvider->OnRegister(playerOwner);
    }
    ProcessEvent(FindFunctionChecked(ENGINE_OnRegister), &playerOwner);
}

// 822c4d18
void UUIDataStore_OnlinePlayerData::OnUnregister(ULocalPlayer* playerOwner)
{
    if (FriendsProvider)
        FriendsProvider->OnUnregister();
    if (PlayersProvider)
        PlayersProvider->OnUnregister();
    if (ClanMatesProvider)
        ClanMatesProvider->OnUnregister();
    if (ProfileProvider)
        ProfileProvider->OnUnregister();
    ProcessEvent(FindFunctionChecked(ENGINE_OnUnregister), nullptr);
}

// 822c4da8
void UUIDataStore_OnlinePlayerData::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    AddDataField(fields, FName(TEXT("PlayerNickName")), DATATYPE_Property);
    AddDataField(fields, FName(TEXT("NumNewDownloadsAvailable")), DATATYPE_Property);
    AddDataField(fields, FName(TEXT("TotalDownloadsAvailable")), DATATYPE_Property);
    FriendsProvider->GetSupportedDataFields(fields);
    PlayersProvider->GetSupportedDataFields(fields);
    ClanMatesProvider->GetSupportedDataFields(fields);
    if (ProfileProvider)
        AddDataField(fields, ProfileProvider->ProviderName, DATATYPE_Provider, ProfileProvider);
}

// 822c4f78
UBOOL UUIDataStore_OnlinePlayerData::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    const FName name(*fieldName);
    if (name == FName(TEXT("PlayerNickName")))
        value.StringValue = PlayerNick;
    else if (name == FName(TEXT("NumNewDownloadsAvailable")))
        value.StringValue = Printf(TEXT("%d"), NumNewDownloads);
    else if (name == FName(TEXT("TotalDownloadsAvailable")))
        value.StringValue = Printf(TEXT("%d"), NumTotalDownloads);
    else
        return 0;
    value.PropertyType = DATATYPE_Property;
    return 1;
}

// 822c5108
TArray<FName> UUIDataStore_OnlinePlayerData::GetElementProviderTags()
{
    TArray<FName> tags;
    tags.AddItem(FName(TEXT("Friends")));
    return tags;
}

// 823e2388
INT UUIDataStore_OnlinePlayerData::GetElementCount(FName fieldName) { return 1; }

// 822c5170: only the friends have elements
UBOOL UUIDataStore_OnlinePlayerData::GetListElements(FName fieldName, TArray<INT>& elements)
{
    if (FriendsProvider && fieldName == FName(TEXT("Friends")))
        AddIndices(elements, FriendsProvider->FriendsList.Num());
    return fieldName == FName(TEXT("ClanMates")) || fieldName == FName(TEXT("Players")) || fieldName == FName(TEXT("Friends"));
}

// 822c5310
FScriptInterface UUIDataStore_OnlinePlayerData::GetElementCellSchemaProvider(FName fieldName)
{
    if (fieldName == FName(TEXT("Friends")))
        return {FriendsProvider, static_cast<IUIListElementCellProvider*>(FriendsProvider)};
    if (fieldName == FName(TEXT("Players")))
        return {PlayersProvider, static_cast<IUIListElementCellProvider*>(PlayersProvider)};
    if (fieldName == FName(TEXT("ClanMates")))
        return {ClanMatesProvider, static_cast<IUIListElementCellProvider*>(ClanMatesProvider)};
    return {nullptr, nullptr};
}

// 822c5438
FScriptInterface UUIDataStore_OnlinePlayerData::GetElementCellValueProvider(FName fieldName, INT listIndex) { return GetElementCellSchemaProvider(fieldName); }

// 822c5478: "Profile.Setting" is a list of the profile, everything else one of the store
FScriptInterface UUIDataStore_OnlinePlayerData::ResolveListElementProvider(const FString& fieldName)
{
    FString markup = fieldName;
    FString tag;
    ParseNextDataTag(markup, tag);
    if (FName(*tag) == ProfileProvider->ProviderName)
        return ProfileProvider->ResolveListElementProvider(markup);
    return {this, static_cast<IUIListElementProvider*>(this)};
}

// 822c5570
UBOOL UUIDataProvider_OnlineProfileSettings::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    const FName name(*fieldName);
    if (!Profile->GetProfileSettingValueByName(name, value.StringValue))
        return 0;
    value.PropertyTag = name;
    value.PropertyType = DATATYPE_Property;
    return 1;
}

// 822c5620
UBOOL UUIDataProvider_OnlineProfileSettings::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    FString text = value.StringValue;
    return Profile->SetProfileSettingValueByName(FName(*fieldName), text);
}

// 822c56a0: the settings with named choices are lists, the others are values
void UUIDataProvider_OnlineProfileSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    for (INT i = 0; i < ProfileSettingsArrayProviders.Num(); i++)
        AddDataField(fields, ProfileSettingsArrayProviders(i).ProfileSettingsName, DATATYPE_Collection);
    for (INT i = 0; i < Profile->DefaultSettings.Num(); i++) {
        const INT id = Profile->DefaultSettings(i).ProfileSetting.PropertyId;
        if (!Profile->IsProfileSettingIdMapped(id))
            AddDataField(fields, Profile->GetProfileSettingName(id), DATATYPE_Property);
    }
}

// 822c58b0
FScriptInterface UUIDataProvider_OnlineProfileSettings::ResolveListElementProvider(const FString& fieldName)
{
    const FName name(*fieldName);
    for (INT i = 0; i < ProfileSettingsArrayProviders.Num(); i++)
        if (ProfileSettingsArrayProviders(i).ProfileSettingsName == name) {
            UUIDataProvider_OnlineProfileSettingsArray* const provider = ProfileSettingsArrayProviders(i).Provider;
            return {provider, static_cast<IUIListElementProvider*>(provider)};
        }
    return {nullptr, nullptr};
}

// 822c5998
void UUIDataProvider_OnlineProfileSettings::BindProfileSettings(UOnlineProfileSettings* settings)
{
    Profile = settings;
    for (INT i = 0; i < Profile->ProfileMappings.Num(); i++) {
        const INT id = Profile->ProfileMappings(i).Id;
        if (!Profile->IsProfileSettingIdMapped(id))
            continue;
        UUIDataProvider_OnlineProfileSettingsArray* const provider = NewObject<UUIDataProvider_OnlineProfileSettingsArray>();
        provider->ProfileSettings = Profile;
        provider->ProfileSettingId = id;
        provider->ProfileSettingsName = Profile->GetProfileSettingName(id);
        Profile->GetProfileSettingValues(id, provider->Values);
        if (provider->ProfileSettingsName == NAME_None)
            continue;
        FProfileSettingsArrayProvider entry;
        entry.ProfileSettingsId = id;
        entry.ProfileSettingsName = provider->ProfileSettingsName;
        entry.Provider = provider;
        ProfileSettingsArrayProviders.AddItem(entry);
    }
}

// 822c61f0
void UUIDataStore_OnlineGameSearch::InitializeDataStore()
{
    Search = NewObject<UOnlineGameSearch>(GameSearchClass);
    if (!Search)
        return;
    DesiredSettingsProvider = NewObject<UUIDataProvider_Settings>();
    if (DesiredSettingsProvider && DesiredSettingsProvider->BindSettings(Search, 0) == 1) {
        BuildSearchResults();
        ProcessEvent(FindFunctionChecked(ENGINE_Init), nullptr);
    }
}

// 822c62e0
void UUIDataStore_OnlineGameSearch::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    AddDataField(fields, FName(TEXT("DesiredSettings")), DATATYPE_Provider, DesiredSettingsProvider);
    AddDataField(fields, SearchResultsName, DATATYPE_Collection);
}

// 822c63c8
UBOOL UUIDataStore_OnlineGameSearch::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return DesiredSettingsProvider ? DesiredSettingsProvider->GetFieldValue(fieldName, value, arrayIndex) : 0;
}

// 822c63f0
UBOOL UUIDataStore_OnlineGameSearch::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    return DesiredSettingsProvider ? DesiredSettingsProvider->SetFieldValue(fieldName, value, arrayIndex) : 0;
}

// 822c6418
FScriptInterface UUIDataStore_OnlineGameSearch::ResolveListElementProvider(const FString& fieldName)
{
    if (FName(*fieldName) == SearchResultsName)
        return {this, static_cast<IUIListElementProvider*>(this)};
    return DesiredSettingsProvider->ResolveListElementProvider(fieldName);
}

// 822c64e8: every result has the same fields, the first one tells them
void UUIDataStore_OnlineGameSearch::GetElementCellTags(TArray<FName>& cellTags)
{
    if (SearchResults.Num() <= 0)
        return;
    TArray<FUIDataProviderField> fields;
    SearchResults(0)->GetSupportedDataFields(fields);
    for (INT i = 0; i < fields.Num(); i++)
        cellTags.AddItem(fields(i).FieldTag);
}

// 822bafc0
UBOOL UUIDataStore_OnlineGameSearch::GetCellFieldType(FName cellTag, BYTE& cellFieldType)
{
    cellFieldType = DATATYPE_Property;
    return 1;
}

// 822c6578
UBOOL UUIDataStore_OnlineGameSearch::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (listIndex < 0 || listIndex >= SearchResults.Num())
        return 0;
    return SearchResults(listIndex)->GetFieldValue(cellTag.ToString(), value, arrayIndex);
}

// 822c6628
TArray<FName> UUIDataStore_OnlineGameSearch::GetElementProviderTags()
{
    TArray<FName> tags;
    tags.AddItem(SearchResultsName);
    return tags;
}

// 822c6670
INT UUIDataStore_OnlineGameSearch::GetElementCount(FName fieldName) { return fieldName == SearchResultsName ? SearchResults.Num() : 0; }

// 822c66a8
UBOOL UUIDataStore_OnlineGameSearch::GetListElements(FName fieldName, TArray<INT>& elements)
{
    if (fieldName != SearchResultsName)
        return 0;
    AddIndices(elements, SearchResults.Num());
    return 1;
}

// 822c6778
FScriptInterface UUIDataStore_OnlineGameSearch::GetElementCellSchemaProvider(FName fieldName)
{
    if (fieldName != SearchResultsName)
        return {nullptr, nullptr};
    return {this, static_cast<IUIListElementCellProvider*>(this)};
}

FScriptInterface UUIDataStore_OnlineGameSearch::GetElementCellValueProvider(FName fieldName, INT listIndex) { return GetElementCellSchemaProvider(fieldName); }

// 822c67e0
void UUIDataStore_OnlineGameSearch::BuildSearchResults()
{
    SearchResults.Empty(Search->Results.Num());
    for (INT i = 0; i < Search->Results.Num(); i++) {
        UUIDataProvider_Settings* const provider = NewObject<UUIDataProvider_Settings>(SearchResultsProviderClass);
        if (provider->BindSettings(Search->Results(i).GameSettings, 1))
            SearchResults.AddItem(provider);
    }
}

// 822c6910
void UUIDataStore_OnlineStats::InitializeDataStore()
{
    for (INT i = 0; i < StatsReadClasses.Num(); i++) {
        StatsRead = NewObject<UOnlineStatsRead>(StatsReadClasses(i));
        if (StatsRead)
            StatsReadObjects.AddItem(StatsRead);
    }
    ProcessEvent(FindFunctionChecked(ENGINE_Init), nullptr);
}

// 821c3178
void UUIDataStore_OnlineStats::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    AddDataField(fields, StatsReadName, DATATYPE_Collection);
    AddDataField(fields, TotalRowsName, DATATYPE_Property);
}

// 821c3250
UBOOL UUIDataStore_OnlineStats::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (FName(*fieldName) != TotalRowsName)
        return 0;
    value.PropertyType = DATATYPE_Property;
    value.StringValue = Printf(TEXT("%d"), StatsRead ? StatsRead->TotalRowsInView : 0);
    return 1;
}

// 821c3320
FScriptInterface UUIDataStore_OnlineStats::ResolveListElementProvider(const FString& fieldName)
{
    if (FName(*fieldName) != StatsReadName)
        return {nullptr, nullptr};
    return {this, static_cast<IUIListElementProvider*>(this)};
}

// 822c6a38
void UUIDataStore_OnlineStats::GetElementCellTags(TArray<FName>& cellTags)
{
    cellTags.Empty();
    cellTags.AddItem(RankName);
    cellTags.AddItem(PlayerNickName);
    for (INT i = 0; i < StatsRead->ColumnMappings.Num(); i++)
        cellTags.AddItem(StatsRead->ColumnMappings(i).Name);
}

// 822bafc0
UBOOL UUIDataStore_OnlineStats::GetCellFieldType(FName cellTag, BYTE& cellFieldType)
{
    cellFieldType = DATATYPE_Property;
    return 1;
}

// 822c6b38
UBOOL UUIDataStore_OnlineStats::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (listIndex < 0 || listIndex >= StatsRead->Rows.Num())
        return 0;
    const FOnlineStatsRow& row = StatsRead->Rows(listIndex);
    if (cellTag == RankName) {
        value.StringValue = row.Rank.ToString();
        value.PropertyTag = RankName;
        return 1;
    }
    if (cellTag == PlayerNickName) {
        value.StringValue = row.NickName;
        value.PropertyTag = PlayerNickName;
        return 1;
    }
    for (INT i = 0; i < StatsRead->ColumnMappings.Num(); i++) {
        if (StatsRead->ColumnMappings(i).Name != cellTag)
            continue;
        for (INT j = 0; j < row.Columns.Num(); j++)
            if (row.Columns(j).ColumnNo == StatsRead->ColumnMappings(i).Id) {
                value.StringValue = row.Columns(j).StatValue.ToString();
                value.PropertyTag = cellTag;
                return 1;
            }
    }
    return 0;
}

// 822c6db8
TArray<FName> UUIDataStore_OnlineStats::GetElementProviderTags()
{
    TArray<FName> tags;
    tags.AddItem(StatsReadName);
    return tags;
}

// 821c33d8
INT UUIDataStore_OnlineStats::GetElementCount(FName fieldName) { return StatsRead->Rows.Num(); }

// 822c6ce0
UBOOL UUIDataStore_OnlineStats::GetListElements(FName fieldName, TArray<INT>& elements)
{
    if (fieldName != StatsReadName)
        return 0;
    AddIndices(elements, StatsRead->Rows.Num());
    return 1;
}

// 821c33e8
FScriptInterface UUIDataStore_OnlineStats::GetElementCellSchemaProvider(FName fieldName)
{
    if (fieldName != StatsReadName)
        return {nullptr, nullptr};
    return {this, static_cast<IUIListElementCellProvider*>(this)};
}

FScriptInterface UUIDataStore_OnlineStats::GetElementCellValueProvider(FName fieldName, INT listIndex) { return GetElementCellSchemaProvider(fieldName); }

// a player without a rank comes last
static INT GetSortRank(const FOnlineStatsRow& row) { return row.Rank.Type == SDT_Int32 ? row.Rank.Value1 : 0x7fffffff; }

// 822c6e00, with the sort itself (822c7e28)
void UUIDataStore_OnlineStats::SortResultsByRank()
{
    if (StatsRead && StatsRead->Rows.Num() > 0)
        Sort(StatsRead->Rows.GetData(), StatsRead->Rows.Num(), [](const FOnlineStatsRow& a, const FOnlineStatsRow& b) { return GetSortRank(a) - GetSortRank(b); });
}

// 822c6e70
void UUIDataStore_Gamma::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    AddDataField(fields, FName(TEXT("Gamma")), DATATYPE_Property);
}

// 822c6f10
UBOOL UUIDataStore_Gamma::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (FName(*fieldName) != FName(TEXT("Gamma")))
        return 0;
    value.PropertyType = DATATYPE_Property;
    value.StringValue = Printf(TEXT("%f"), GEngine->Client->DisplayGamma);
    return 1;
}

// 822c7008
UBOOL UUIDataStore_Gamma::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    if (FName(*fieldName) != FName(TEXT("Gamma")))
        return 0;
    GEngine->Client->DisplayGamma = static_cast<FLOAT>(CrtWtof(*value.StringValue));
    return 1;
}

// 822c70d8
void UUIDataStore_Gamma::OnCommit() { GEngine->Client->SaveConfig(); }
