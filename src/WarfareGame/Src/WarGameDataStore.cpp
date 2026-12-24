// the data store with the state of the menus: chosen maps, messages and the lists of the game's resources.
#include "Crt.h"
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnClass.h"
#include "UnClient.h"
#include "UnMisc.h"
#include "UnPaths.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"

namespace {

constexpr INT FILTER_None = -1;

FName MapCycleTag() { return FName(TEXT("MapCycle")); }
FName VersusMapsTag() { return FName(TEXT("WarfareVersusMaps")); }
FName CurrentMapTag() { return FName(TEXT("CurrentVersusMap")); }

FString CustomCycleText() { return Localize(TEXT("VersusSettings"), TEXT("CustomCycle"), TEXT("WarfareGame")); }

using FResourceStore = UUIDataStore_WarfareGameResource;

// the values that menus read and write by name
struct FStringField {
    const TCHAR* Name;
    FString FResourceStore::*Value;
};
struct FIntField {
    const TCHAR* Name;
    INT FResourceStore::*Value;
};
const FStringField StringFields[] = {
    {TEXT("HostingGame"), &FResourceStore::HostingGame},
    {TEXT("LoadGame"), &FResourceStore::LoadGame},
    {TEXT("CurrentMap"), &FResourceStore::CurrentMap},
    {TEXT("ConnectionType"), &FResourceStore::ConnectionType},
    {TEXT("SplitScreen"), &FResourceStore::Splitscreen},
    {TEXT("GameSettingsDatastore"), &FResourceStore::GameSettingsDatastore},
    {TEXT("CurrentChapterPoint"), &FResourceStore::CurrentChapterPoint},
    {TEXT("GlobalMessage_TitleMarkup"), &FResourceStore::GlobalMessage_TitleMarkup},
    {TEXT("GlobalMessage_MessageMarkup"), &FResourceStore::GlobalMessage_MessageMarkup},
    {TEXT("RefreshMessage"), &FResourceStore::RefreshMessage},
    {TEXT("SearchingMessage"), &FResourceStore::SearchingMessage},
    {TEXT("NoMatchesFoundMessage"), &FResourceStore::NoMatchesFoundMessage},
};
const FIntField IntFields[] = {
    {TEXT("CurrentFilter"), &FResourceStore::CurrentFilter},
    {TEXT("DisplayedStorageDeviceError"), &FResourceStore::DisplayedStorageDeviceError},
    {TEXT("SkipTitleScreen"), &FResourceStore::SkipTitleScreen},
    {TEXT("ShouldSave"), &FResourceStore::ShouldSave},
    {TEXT("EnabledButton"), &FResourceStore::EnabledButton},
    {TEXT("AllowPublicSlots"), &FResourceStore::AllowPublicSlots},
    {TEXT("ShouldShowCreditsScreen"), &FResourceStore::ShouldShowCreditsScreen},
};
// scales of the picture that belong to the players
struct FPictureField {
    const TCHAR* Name;
    FLOAT UPlayer::*Value;
};
const FPictureField PictureFields[] = {
    {TEXT("TempShadows"), &UPlayer::PP_ShadowsMultiplier},
    {TEXT("TempDesaturation"), &UPlayer::PP_DesaturationMultiplier},
    {TEXT("TempMidTones"), &UPlayer::PP_MidTonesMultiplier},
    {TEXT("TempHighlights"), &UPlayer::PP_HighlightsMultiplier},
};

template <class T, size_t N>
const T* FindField(const T (&fields)[N], const FString& name)
{
    for (const T& field : fields)
        if (name == field.Name)
            return &field;
    return nullptr;
}

UBOOL HasPlayers() { return GEngine && GEngine->GamePlayers.Num(); }

UBOOL SetValue(FUIProviderFieldValue& value, const TCHAR* name, const FString& text)
{
    value.PropertyTag = FName(name);
    value.StringValue = text;
    return 1;
}

// the element at a place in the list of those that the filter lets through
UUIDataProvider_WarfareResource* FindFiltered(const TArray<UUIResourceDataProvider*>& providers, INT filter, INT index)
{
    for (INT i = 0; i < providers.Num(); i++) {
        auto* const provider = Cast<UUIDataProvider_WarfareResource>(providers(i));
        if (provider && (provider->Filter == filter || provider->Filter == FILTER_None || filter == FILTER_None) && --index == -1)
            return provider;
    }
    return nullptr;
}

} // namespace

// 8217cb50
UBOOL UUIDataStore_WarfareGameResource::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (const FStringField* const field = FindField(StringFields, fieldName))
        return SetValue(value, field->Name, this->*field->Value);
    if (const FIntField* const field = FindField(IntFields, fieldName))
        return SetValue(value, field->Name, Printf(TEXT("%i"), this->*field->Value));
    if (fieldName == TEXT("DisplayGlobalMessage"))
        return SetValue(value, TEXT("DisplayGlobalMessage"), Printf(TEXT("%i"), DisplayGlobalMessage ? 1 : 0));
    if (fieldName == TEXT("MapCycle") && arrayIndex >= 0 && arrayIndex < MapCycle.Num())
        return GetFieldValue(TEXT("WarfareVersusMaps"), value, MapCycle(arrayIndex));
    if (fieldName == TEXT("CurrentVersusMap")) {
        TArray<UUIResourceDataProvider*> providers;
        ListElementProviders.MultiFind(VersusMapsTag(), providers);
        const auto* const map = CurrentVersusMap >= 0 && CurrentVersusMap < providers.Num()
            ? Cast<UUIDataProvider_WarfareVersusMaps>(providers(CurrentVersusMap)) : nullptr;
        return SetValue(value, TEXT("CurrentVersusMap"), map ? map->FriendlyName : CustomCycleText());
    }
    const FPictureField* const field = FindField(PictureFields, fieldName);
    if (field && HasPlayers())
        return SetValue(value, field->Name, Printf(TEXT("%f"), static_cast<const UPlayer*>(GEngine->GamePlayers(0))->*field->Value));
    return 0;
}

// 8217e9f8
UBOOL UUIDataStore_WarfareGameResource::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    const FString& text = value.StringValue;
    if (!text.Len())
        return 0;
    if (const FStringField* const field = FindField(StringFields, fieldName)) {
        this->*field->Value = text;
        return 1;
    }
    if (const FIntField* const field = FindField(IntFields, fieldName)) {
        this->*field->Value = appAtoi(*text);
        return 1;
    }
    if (fieldName == TEXT("DisplayGlobalMessage")) {
        DisplayGlobalMessage = appAtoi(*text) != 0;
        return 1;
    }
    if (fieldName == TEXT("CurrentVersusMap")) {
        CurrentVersusMap = FindMapIndexByTitle(text);
        return 1;
    }
    const FPictureField* const field = FindField(PictureFields, fieldName);
    if (!field || !HasPlayers())
        return 0;
    const FLOAT scale = static_cast<FLOAT>(CrtWtof(*text));
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
        static_cast<UPlayer*>(GEngine->GamePlayers(i))->*field->Value = scale;
    return 1;
}

// 82180230: by the name that players see, -1 for none
INT UUIDataStore_WarfareGameResource::FindMapIndexByTitle(const FString& title)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(VersusMapsTag(), providers);
    for (INT i = 0; i < providers.Num(); i++) {
        const auto* const map = Cast<UUIDataProvider_WarfareVersusMaps>(providers(i));
        if (map && map->FriendlyName == title)
            return i;
    }
    return -1;
}

// 8217db08
void UUIDataStore_WarfareGameResource::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    Super::GetSupportedDataFields(fields);
    for (const TCHAR* const name : {TEXT("CurrentFilter"), TEXT("CurrentMap"), TEXT("ConnectionType"), TEXT("HostingGame"), TEXT("LoadGame"),
             TEXT("SplitScreen"), TEXT("GameSettingsDatastore"), TEXT("CurrentChapterPoint"), TEXT("EnabledButton"), TEXT("AllowPublicSlots"),
             TEXT("GlobalMessage_TitleMarkup"), TEXT("GlobalMessage_MessageMarkup"), TEXT("DisplayGlobalMessage"), TEXT("RefreshMessage"),
             TEXT("SearchingMessage"), TEXT("NoMatchesFoundMessage"), TEXT("CurrentVersusMap"), TEXT("DisplayedStorageDeviceError"),
             TEXT("SkipTitleScreen"), TEXT("ShouldSave"), TEXT("TempShadows"), TEXT("TempHighlights"), TEXT("TempMidTones"),
             TEXT("TempDesaturation"), TEXT("ShouldShowCreditsScreen")})
        fields.AddItem(FUIDataProviderField(FName(name), DATATYPE_Property, nullptr));

    TArray<UUIResourceDataProvider*> maps;
    ListElementProviders.MultiFind(VersusMapsTag(), maps);
    FUIDataProviderField cycle(MapCycleTag(), DATATYPE_ProviderCollection, nullptr);
    for (INT i = 0; i < MapCycle.Num(); i++)
        if (MapCycle(i) >= 0 && MapCycle(i) < maps.Num())
            cycle.FieldProviders.AddItem(maps(MapCycle(i)));
    fields.AddItem(cycle);
}

// 8217c490
TArray<FName> UUIDataStore_WarfareGameResource::GetElementProviderTags()
{
    TArray<FName> tags = Super::GetElementProviderTags();
    tags.AddItem(MapCycleTag());
    return tags;
}
// 8217c4e8: the current map has one more choice, a cycle of one's own, except in ranked games
INT UUIDataStore_WarfareGameResource::GetElementCount(FName fieldName)
{
    if (fieldName == MapCycleTag())
        return MapCycle.Num();
    TArray<UUIResourceDataProvider*> providers;
    if (fieldName != CurrentMapTag()) {
        ListElementProviders.MultiFind(fieldName, providers);
        INT shown = 0;
        for (INT i = 0; i < providers.Num(); i++) {
            const auto* const provider = Cast<UUIDataProvider_WarfareResource>(providers(i));
            if (provider && (provider->Filter == CurrentFilter || provider->Filter == FILTER_None || CurrentFilter == FILTER_None))
                shown++;
        }
        return shown;
    }
    ListElementProviders.MultiFind(VersusMapsTag(), providers);
    INT count = providers.Num();
    const UUIInteraction* const controller = GetUIController();
    if (controller && controller->DataStoreManager) {
        const auto* const store =
            Cast<UUIDataStore_OnlineGameSettings>(controller->DataStoreManager->FindDataStore(FName(TEXT("TDM_GameSettings")), nullptr));
        const UWarTDMSettings* const settings = store ? Cast<UWarTDMSettings>(store->GameSettings) : nullptr;
        if (settings && !settings->bUsesArbitration)
            count++;
    }
    return count;
}
// 8217c6f0
UBOOL UUIDataStore_WarfareGameResource::GetListElements(FName fieldName, TArray<INT>& elements)
{
    if (fieldName == MapCycleTag()) {
        elements = MapCycle;
        return 1;
    }
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName, providers);
    if (fieldName == VersusMapsTag()) {
        // the maps that are not in the cycle yet. the console reports a failure here, although it fills the list.
        if (providers.Num() > 0) {
            elements.Empty();
            for (INT i = 0; i < providers.Num(); i++)
                if (MapCycle.FindItem(i) == -1)
                    elements.AddItem(i);
        }
        return 0;
    }
    if (providers.Num() < 1 && FindProviderTypeIndex(fieldName) == -1)
        return 0;
    elements.Empty();
    // an element is its place among the shown ones, the lookups count the same way
    INT shown = 0;
    for (INT i = 0; i < providers.Num(); i++) {
        const auto* const provider = Cast<UUIDataProvider_WarfareResource>(providers(i));
        if ((provider && (provider->Filter == CurrentFilter || provider->Filter == FILTER_None)) || CurrentFilter == FILTER_None)
            elements.AddUniqueItem(shown++);
    }
    return 1;
}
// 8217f438
UBOOL UUIDataStore_WarfareGameResource::IsElementEnabled(FName fieldName, INT collectionIndex)
{
    if (fieldName == MapCycleTag())
        return 1;
    if (fieldName != FName(TEXT("WarfareMaps")))
        return Super::IsElementEnabled(fieldName, collectionIndex);
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName, providers);
    UUIDataProvider_WarfareResource* const provider = FindFiltered(providers, CurrentFilter, collectionIndex);
    if (!provider)
        return 0;
    UBOOL disabled = 0;
    provider->ProcessEvent(provider->FindFunctionChecked(FName(TEXT("IsProviderDisabled"))), &disabled);
    return !disabled;
}
// 8217e718
FScriptInterface UUIDataStore_WarfareGameResource::GetElementCellSchemaProvider(FName fieldName)
{
    return Super::GetElementCellSchemaProvider(fieldName == MapCycleTag() ? VersusMapsTag() : fieldName);
}
// 8217e7d0
FScriptInterface UUIDataStore_WarfareGameResource::GetElementCellValueProvider(FName fieldName, INT listIndex)
{
    if (fieldName == CurrentMapTag())
        return {this, static_cast<IUIListElementCellProvider*>(this)};
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName == MapCycleTag() ? VersusMapsTag() : fieldName, providers);
    UUIDataProvider_WarfareResource* const provider = FindFiltered(providers, CurrentFilter, listIndex);
    return {provider, provider ? static_cast<IUIListElementCellProvider*>(provider) : nullptr};
}

// 8217c948
void UUIDataStore_WarfareGameResource::GetElementCellTags(TArray<FName>& cellTags) { cellTags.AddItem(FName(TEXT("FriendlyName"))); }
// 8217c998
UBOOL UUIDataStore_WarfareGameResource::GetCellFieldType(FName cellTag, BYTE& cellFieldType)
{
    if (cellTag != FName(TEXT("FriendlyName")))
        return 0;
    cellFieldType = DATATYPE_Property;
    return 1;
}
// 8217ca08
UBOOL UUIDataStore_WarfareGameResource::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (cellTag != CurrentMapTag())
        return 0;
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(VersusMapsTag(), providers);
    value.PropertyType = DATATYPE_Property;
    value.StringValue = listIndex >= 0 && listIndex < providers.Num() ? Cast<UUIDataProvider_WarfareVersusMaps>(providers(listIndex))->FriendlyName
                                                                      : CustomCycleText();
    return 1;
}

// 82184ba0
UBOOL UUIDataProvider_WarfareResource::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (cellTag != FName(TEXT("Filter")))
        return Super::GetCellFieldValue(cellTag, listIndex, value, arrayIndex);
    value.StringValue = Printf(TEXT("%i"), Filter);
    return 1;
}
// 82184c90
UBOOL UUIDataProvider_WarfareVersusMaps::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    if (cellTag != FName(TEXT("IncludedInMapCycle")))
        return Super::GetCellFieldValue(cellTag, listIndex, value, arrayIndex);
    value.StringValue = Localize(TEXT("VersusMapCycle"), bIncludedInMapCycle ? TEXT("Yes") : TEXT("No"), TEXT("WarfareGame"));
    return 1;
}
