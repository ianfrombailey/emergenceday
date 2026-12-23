// the data stores of the game, and the providers for settings and localized text.
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnClient.h"
#include "UnConfig.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnParse.h"
#include "UnPaths.h"
#include "UnSystem.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "UnUIMarkup.h"

static void AddField(TArray<FUIDataProviderField>& fields, FName tag, BYTE type, UUIDataProvider* provider = nullptr)
{
    fields.AddItem(FUIDataProviderField(tag, type, provider));
}

template <class T>
static T* CreateProvider(UClass* c, UObject* outer, FName name = NAME_None)
{
    return static_cast<T*>(UObject::StaticConstructObject(c, outer, name));
}

static void LoadClasses(const TArray<FString>& names, UClass* base, TArray<UClass*>& classes)
{
    for (INT i = 0; i < names.Num(); i++)
        if (UClass* const c = StaticLoadClass(base, nullptr, *names(i)))
            classes.AddUniqueItem(c);
}

// 822bc9f8: the stores that all players share are made here. the ones of a player wait for the player.
void UDataStoreClient::InitializeDataStores()
{
    for (INT i = 0; i < GlobalDataStoreClasses.Num(); i++)
        if (UClass* const c = StaticLoadClass(UUIDataStore::StaticClass(), nullptr, *GlobalDataStoreClasses(i))) {
            static_cast<UUIDataStore*>(c->GetDefaultObject())->LoadDependentClasses();
            if (UUIDataStore* const store = CreateDataStore(c))
                RegisterDataStore(store, nullptr);
        }
    for (INT i = 0; i < PlayerDataStoreClassNames.Num(); i++)
        if (UClass* const c = StaticLoadClass(UUIDataStore::StaticClass(), nullptr, *PlayerDataStoreClassNames(i))) {
            PlayerDataStoreClasses.AddUniqueItem(c);
            static_cast<UUIDataStore*>(c->GetDefaultObject())->LoadDependentClasses();
        }
}

// 822bcb60
UUIDataStore* UDataStoreClient::CreateDataStore(UClass* dataStoreClass)
{
    if (!dataStoreClass || !dataStoreClass->IsChildOf(UUIDataStore::StaticClass()))
        return nullptr;
    UUIDataStore* const store = CreateProvider<UUIDataStore>(dataStoreClass, this);
    store->InitializeDataStore();
    return store;
}

// 822bcc08: the shared stores, then the ones of the player, then the one of the scene
void UDataStoreClient::GetAvailableDataStores(UUIScene* currentScene, TArray<UUIDataStore*>& out_DataStores)
{
    out_DataStores.Empty();
    for (INT i = 0; i < GlobalDataStores.Num(); i++)
        if (GlobalDataStores(i))
            out_DataStores.AddUniqueItem(GlobalDataStores(i));
    if (!currentScene)
        return;
    if (currentScene->PlayerOwner) {
        const TArray<UUIDataStore*>& stores = PlayerDataStores(FindPlayerDataStoreIndex(currentScene->PlayerOwner)).DataStores;
        for (INT i = 0; i < stores.Num(); i++)
            if (stores(i))
                out_DataStores.AddItem(stores(i));
    }
    if (UUIDataStore* const store = currentScene->GetSceneDataStore())
        out_DataStores.AddUniqueItem(store);
}

// 822be838
UUIConfigFileProvider* UUIDataStore_Strings::CreateLocProvider(const FString& fileName)
{
    FConfigFile* const file = GConfig->Find(*fileName, 0);
    if (!file)
        return nullptr;
    UUIConfigFileProvider* const provider =
        CreateProvider<UUIConfigFileProvider>(UUIConfigFileProvider::StaticClass(), this, FName(*BaseNameOf(fileName)));
    provider->ConfigFileName = fileName;
    provider->InitializeProvider(file);
    return provider;
}

// 822be938: the files of the language, or the english ones when it has none
void UUIDataStore_Strings::InitializeDataStore()
{
    if (!GSys || !GIsStarted || !GConfig)
        return;
    TArray<FString> names;
    GConfig->GetConfigFilenames(names);
    const TCHAR* const languages[] = {GLanguage, TEXT("INT")};
    UBOOL found = 0;
    for (INT i = 0; i < 2 && !found; i++)
        for (INT j = 0; j < names.Num(); j++)
            if (!appStricmp(*ExtensionOf(names(j)), languages[i])) {
                if (UUIConfigFileProvider* const provider = CreateLocProvider(names(j)))
                    LocFileProviders.AddUniqueItem(provider);
                found = 1;
            }
}

// 822beb70: File.Section.Key
UBOOL UUIDataStore_Strings::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    TArray<FString> parts;
    ParseIntoArray(fieldName, parts, TEXT("."), 1);
    if (parts.Num() < 3)
        return 0;
    value.PropertyTag = FName(*fieldName);
    value.PropertyType = DATATYPE_Property;
    value.StringValue = Localize(*parts(1), *parts(2), *parts(0));
    return value.StringValue.Len() > 0;
}

UBOOL UUIDataStore_Strings::GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) { return GetFieldValue(markup, value, -1); }

// 822becc0
FString UUIDataStore_Strings::GenerateFillerData(const FString& dataTag)
{
    return TEXT("The quick brown fox jumped over the lazy black dog.");
}

// 822becf8
void UUIDataStore_Strings::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    for (INT i = 0; i < LocFileProviders.Num(); i++)
        AddField(fields, FName(*BaseNameOf(LocFileProviders(i)->ConfigFileName)), DATATYPE_Provider, LocFileProviders(i));
    Super::GetSupportedDataFields(fields);
}

UBOOL UUIDataStore_Images::GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) { return GetFieldValue(markup, value, -1); }

// 822bb950
FName UUIDataStore_Images::GetDataStoreID() const { return NAME_Images; }

// 822bf210: every font that is loaded
void UUIDataStore_Fonts::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    FObjectIterator it(UFont::StaticClass());
    if (it && it->HasAnyFlags(RF_ClassDefaultObject))
        ++it;
    for (; it; ++it)
        AddField(fields, FName(*it->GetPathName()), DATATYPE_Property);
    Super::GetSupportedDataFields(fields);
}

// 822bf430: "/" goes back to the font before
UBOOL UUIDataStore_Fonts::ParseStringModifier(const FString& modifier, FUIStringNodeModifier& node)
{
    if (!modifier.Len())
        return 0;
    if (!appStricmp(*modifier, TEXT("/"))) {
        node.RemoveFont();
        return 1;
    }
    UObject* package = nullptr;
    FString name = modifier;
    UObject::ResolveName(package, name, 1, 1);
    if (!package)
        return 0;
    UFont* const font = static_cast<UFont*>(
        UObject::StaticFindObjectFast(UFont::StaticClass(), package, FName(*name), 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading));
    if (!font)
        return 0;
    TArray<UFont*>& fonts = node.ModifierStack(node.ModifierStack.Num() - 1).InlineFontStack;
    if (fonts.FindItem(font) == -1) {
        fonts.AddItem(font);
        node.CustomStyleData.DrawFont = font;
    }
    return 1;
}

// 82389ad8
UBOOL FUIStringNodeModifier::RemoveFont(UFont* font)
{
    FModifierData& current = ModifierStack(ModifierStack.Num() - 1);
    TArray<UFont*>& fonts = current.InlineFontStack;
    if (fonts.Num() <= 0)
        return 0;
    if (!font)
        font = fonts(fonts.Num() - 1);
    if (!font || fonts.FindItem(font) == -1)
        return 0;
    for (INT i = 0; i < fonts.Num(); i++)
        if (fonts(i) == font)
            fonts.Remove(i--);
    if (font != CustomStyleData.DrawFont)
        return 1;
    if (fonts.Num() > 0)
        CustomStyleData.DrawFont = fonts(fonts.Num() - 1);
    else
        CustomStyleData.InitializeStyle(current.Style);
    return 1;
}

// 822bf670
UBOOL USceneDataStore::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return SceneDataProvider && SceneDataProvider->GetFieldValue(fieldName, value, arrayIndex);
}

// 822bf6a0
UBOOL USceneDataStore::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    return SceneDataProvider && SceneDataProvider->SetFieldValue(fieldName, value, arrayIndex);
}

// 822bf6d0
void USceneDataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    if (UUIScene* const parent = OwnerScene->GetPreviousScene(1))
        if (USceneDataStore* const store = parent->GetSceneDataStore())
            AddField(fields, FName(TEXT("ParentScene")), DATATYPE_Provider, store);
    if (SceneDataProvider)
        SceneDataProvider->GetSupportedDataFields(fields);
}

// 822bf790
UUIDataProvider* USceneDataStore::GetDefaultDataProvider() { return SceneDataProvider ? static_cast<UUIDataProvider*>(SceneDataProvider) : this; }

// 822bf7a8
void UUIConfigFileProvider::InitializeProvider(FConfigFile* file)
{
    if (!file)
        return;
    Sections.Empty();
    for (INT i = 0; i < file->Pairs.Num(); i++) {
        const FString& name = file->Pairs(i).Key;
        if (UUIConfigSectionProvider* const section =
                CreateProvider<UUIConfigSectionProvider>(UUIConfigSectionProvider::StaticClass(), this, FName(*name))) {
            section->SectionName = name;
            Sections.AddItem(section);
        }
    }
}

// 822bf900
void UUIConfigFileProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    for (INT i = 0; i < Sections.Num(); i++)
        AddField(fields, FName(*Sections(i)->SectionName), DATATYPE_Provider, Sections(i));
    Super::GetSupportedDataFields(fields);
}

static FConfigSection* FindSection(const UUIConfigSectionProvider* provider)
{
    if (!provider->SectionName.Len())
        return nullptr;
    const UUIConfigFileProvider* const owner = static_cast<const UUIConfigFileProvider*>(provider->Outer);
    if (!owner->ConfigFileName.Len())
        return nullptr;
    FConfigFile* const file = GConfig->FindConfigFile(*owner->ConfigFileName);
    return file ? file->TMap<FString, FConfigSection>::Find(provider->SectionName) : nullptr;
}

// 822bfa30
UBOOL UUIConfigSectionProvider::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    FConfigSection* const section = FindSection(this);
    const FString* const text = section ? section->Find(fieldName) : nullptr;
    if (!text)
        return 0;
    value.PropertyTag = FName(*fieldName);
    value.StringValue = *text;
    return 1;
}

// 822bfb68: a key that is there more than once is a collection
void UUIConfigSectionProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    if (FConfigSection* const section = FindSection(this)) {
        TArray<FString> keys;
        for (INT i = 0; i < section->Pairs.Num(); i++)
            keys.AddUniqueItem(section->Pairs(i).Key);
        for (INT i = 0; i < keys.Num(); i++) {
            TArray<FString> values;
            section->MultiFind(keys(i), values);
            AddField(fields, FName(*keys(i)), values.Num() >= 2 ? DATATYPE_Collection : DATATYPE_Property);
        }
    }
    Super::GetSupportedDataFields(fields);
}

// 822bfd80: a section like [MapName WarMapProvider] in the config of the class makes a provider with that name
void UUIDataStore_GameResource::InitializeListElementProviders()
{
    ListElementProviders.Empty();
    for (INT i = 0; i < ElementProviderTypes.Num(); i++) {
        const FGameResourceDataProvider& type = ElementProviderTypes(i);
        TArray<FString> sections;
        if (!GConfig->GetPerObjectConfigSections(*type.ProviderClass->GetConfigName(), type.ProviderClass->GetName(), sections, 1024))
            continue;
        for (INT j = 0; j < sections.Num(); j++) {
            const FName name(*sections(j).Left(sections(j).InStr(TEXT(" "))));
            if (name == NAME_None)
                continue;
            UUIResourceDataProvider* provider =
                Cast<UUIResourceDataProvider>(UObject::StaticFindObject(type.ProviderClass, ANY_PACKAGE, *name.ToString(), 1));
            if (!provider)
                provider = CreateProvider<UUIResourceDataProvider>(type.ProviderClass, this, name);
            if (provider)
                ListElementProviders.AddPair(type.ProviderTag, provider);
        }
    }
}

// 822c0590
INT UUIDataStore_GameResource::FindProviderTypeIndex(FName providerTag) const
{
    for (INT i = 0; i < ElementProviderTypes.Num(); i++)
        if (ElementProviderTypes(i).ProviderTag == providerTag)
            return i;
    return -1;
}

// 822c05f0
TArray<FName> UUIDataStore_GameResource::GetElementProviderTags()
{
    TArray<FName> tags;
    for (INT i = 0; i < ElementProviderTypes.Num(); i++)
        tags.AddItem(ElementProviderTypes(i).ProviderTag);
    return tags;
}

// 822c06b8
INT UUIDataStore_GameResource::GetElementCount(FName fieldName)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName, providers);
    return providers.Num();
}

// 822c0710
UBOOL UUIDataStore_GameResource::GetListElements(FName fieldName, TArray<INT>& elements)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName, providers);
    if (!providers.Num() && FindProviderTypeIndex(fieldName) == -1)
        return 0;
    elements.Empty();
    for (INT i = 0; i < providers.Num(); i++)
        elements.AddUniqueItem(i);
    return 1;
}

// 822c0848
UBOOL UUIDataStore_GameResource::IsElementEnabled(FName fieldName, INT collectionIndex)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName, providers);
    if (collectionIndex < 0 || collectionIndex >= providers.Num())
        return 0;
    UBOOL disabled = 0;
    UUIResourceDataProvider* const provider = providers(collectionIndex);
    provider->ProcessEvent(provider->FindFunctionChecked(ENGINE_IsProviderDisabled), &disabled);
    return !disabled;
}

static FScriptInterface GetCellProvider(UUIResourceDataProvider* provider)
{
    return {provider, provider ? static_cast<IUIListElementCellProvider*>(provider) : nullptr};
}

// 822c08f8
FScriptInterface UUIDataStore_GameResource::GetElementCellSchemaProvider(FName fieldName)
{
    const INT index = FindProviderTypeIndex(fieldName);
    UClass* const c = index != -1 ? ElementProviderTypes(index).ProviderClass : nullptr;
    return GetCellProvider(c ? static_cast<UUIResourceDataProvider*>(c->GetDefaultObject()) : nullptr);
}

// 822c0990
FScriptInterface UUIDataStore_GameResource::GetElementCellValueProvider(FName fieldName, INT listIndex)
{
    TArray<UUIResourceDataProvider*> providers;
    ListElementProviders.MultiFind(fieldName, providers);
    return GetCellProvider(listIndex >= 0 && listIndex < providers.Num() ? providers(listIndex) : nullptr);
}

// 822c0a28: a type whose class is missing is dropped
void UUIDataStore_GameResource::LoadDependentClasses()
{
    for (INT i = ElementProviderTypes.Num() - 1; i >= 0; i--) {
        FGameResourceDataProvider& type = ElementProviderTypes(i);
        if (!type.ProviderClassName.Len())
            continue;
        type.ProviderClass = StaticLoadClass(UUIResourceDataProvider::StaticClass(), nullptr, *type.ProviderClassName);
        if (!type.ProviderClass)
            ElementProviderTypes.Remove(i);
    }
}

// 822c0ae8
void UUIDataStore_GameResource::InitializeDataStore() { InitializeListElementProviders(); }

// 822c0af8
FScriptInterface UUIDataStore_GameResource::ResolveListElementProvider(const FString& fieldName)
{
    if (!IsDataTagSupported(FName(*fieldName)))
        return {nullptr, nullptr};
    return {this, static_cast<IUIListElementProvider*>(this)};
}

// 822c0b98
void UUIDataStore_GameResource::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    for (INT i = 0; i < ElementProviderTypes.Num(); i++) {
        TArray<UUIResourceDataProvider*> providers;
        ListElementProviders.MultiFind(ElementProviderTypes(i).ProviderTag, providers);
        FUIDataProviderField field(ElementProviderTypes(i).ProviderTag, DATATYPE_ProviderCollection, nullptr);
        for (INT j = 0; j < providers.Num(); j++)
            field.FieldProviders.AddItem(providers(j));
        fields.AddItem(field);
    }
    Super::GetSupportedDataFields(fields);
}

// 822c0d00
void UUIDataStore_GameResource::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < ListElementProviders.Pairs.Num(); i++)
        if (ListElementProviders.Pairs(i).Value)
            AddReferencedObject(objects, ListElementProviders.Pairs(i).Value);
}

// 822c0dd8
void UUIDataStore_GameResource::PostReloadConfig(UProperty* property)
{
    if (HasAnyFlags(RF_ClassDefaultObject) || (property && property->GetFName() != FName(TEXT("ElementProviderTypes"))))
        return;
    LoadDependentClasses();
    InitializeListElementProviders();
    ProcessEvent(FindFunctionChecked(ENGINE_RefreshSubscribers), nullptr);
}

// 822c0ee8
void UCurrentGameDataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    if (GameData)
        GameData->GetSupportedDataFields(fields);
    Super::GetSupportedDataFields(fields);
}

// 822c0f58
UBOOL UCurrentGameDataStore::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return GameData && GameData->GetFieldValue(fieldName, value, arrayIndex);
}

// 822c0f88
UUIDataProvider* UCurrentGameDataStore::GetDefaultDataProvider() { return GameData; }

// 822c0f90
void UPlayerOwnerDataStore::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    if (PlayerData) {
        PlayerData->GetSupportedDataFields(fields);
        if (CurrentWeapon)
            AddField(fields, FName(TEXT("CurrentWeapon")), DATATYPE_Provider, CurrentWeapon);
    }
    Super::GetSupportedDataFields(fields);
}

// 822c1040
UBOOL UPlayerOwnerDataStore::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    return PlayerData && PlayerData->GetFieldValue(fieldName, value, arrayIndex);
}

// 822c3628
void UPlayerOwnerDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    if (PlayerData)
        PlayerData->GetSupportedDataFields(fields);
    else
        Super::GetSupportedDataFields(fields);
}

// 822c1070
void UUIDataStore_SessionSettings::InitializeDataStore()
{
    LoadClasses(SessionSettingsProviderClassNames, USessionSettingsProvider::StaticClass(), SessionSettingsProviderClasses);
    if (!GIsGame)
        return;
    for (INT i = 0; i < SessionSettingsProviderClasses.Num(); i++)
        if (USessionSettingsProvider* const provider = CreateProvider<USessionSettingsProvider>(SessionSettingsProviderClasses(i), this))
            SessionSettings.AddItem(provider);
}

template <class T>
static void AddSettingsFields(TArray<FUIDataProviderField>& fields, const TArray<T*>& settings)
{
    fields.Empty();
    for (INT i = 0; i < settings.Num(); i++)
        AddField(fields, settings(i)->ProviderTag, DATATYPE_Provider, settings(i));
}

// 822c1240
void UUIDataStore_SessionSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddSettingsFields(fields, SessionSettings);
    Super::GetSupportedDataFields(fields);
}

void UUIDataStore_PlayerSettings::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddSettingsFields(fields, PlayerSettings);
    Super::GetSupportedDataFields(fields);
}

// 822c1340
void UUIDataStore_PlayerSettings::InitializeDataStore()
{
    LoadClasses(PlayerSettingsProviderClassNames, UPlayerSettingsProvider::StaticClass(), PlayerSettingsProviderClasses);
}

// 822c13e0
void UUIDataStore_PlayerSettings::OnRegister(ULocalPlayer* playerOwner)
{
    if (GEngine && playerOwner) {
        PlayerIndex = GEngine->GamePlayers.FindItem(playerOwner);
        if (GIsGame)
            for (INT i = 0; i < PlayerSettingsProviderClasses.Num(); i++)
                if (UPlayerSettingsProvider* const provider = CreateProvider<UPlayerSettingsProvider>(PlayerSettingsProviderClasses(i), this)) {
                    PlayerSettings.AddItem(provider);
                    provider->OnRegister(playerOwner);
                }
    }
    ProcessEvent(FindFunctionChecked(ENGINE_Registered), &playerOwner);
}

// 821b7f48
void UPlayerSettingsProvider::OnRegister(ULocalPlayer* playerOwner) { ProcessEvent(FindFunctionChecked(ENGINE_OnRegister), &playerOwner); }

// 822bc600
void UPlayerSettingsProvider::OnUnregister() { ProcessEvent(FindFunctionChecked(ENGINE_OnUnregister), nullptr); }

void UUIDataProvider_OnlinePlayerDataBase::OnRegister(ULocalPlayer* playerOwner)
{
    ProcessEvent(FindFunctionChecked(ENGINE_OnRegister), &playerOwner);
}

void UUIDataProvider_OnlinePlayerDataBase::OnUnregister() { ProcessEvent(FindFunctionChecked(ENGINE_OnUnregister), nullptr); }

// 822bac58
void UUIDataProvider_OnlineClanMates::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddField(fields, FName(TEXT("ClanMates")), DATATYPE_Collection);
}

// 822bafd0
void UUIDataProvider_OnlineFriends::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddField(fields, FName(TEXT("Friends")), DATATYPE_Collection);
}

// 822bb148
void UUIDataProvider_OnlinePlayers::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddField(fields, FName(TEXT("Players")), DATATYPE_Collection);
}

// 822badd8
void UUIDataProvider_OnlineFriends::GetElementCellTags(TArray<FName>& cellTags)
{
    static const TCHAR* const Tags[] = {TEXT("NickName"), TEXT("PresenceInfo"), TEXT("bIsOnline"), TEXT("bIsPlaying"),
        TEXT("bIsPlayingThisGame"), TEXT("bIsJoinable"), TEXT("bHasVoiceSupport")};
    for (const TCHAR* tag : Tags)
        cellTags.AddItem(FName(tag));
}

// 822bafc0
UBOOL UUIDataProvider_OnlineFriends::GetCellFieldType(FName cellTag, BYTE& cellFieldType)
{
    cellFieldType = DATATYPE_Property;
    return 1;
}

void UUIDataStore::eventSubscriberAttached(FScriptInterface subscriber) { ProcessEvent(FindFunctionChecked(ENGINE_SubscriberAttached), &subscriber); }

// 822c8b00
void UUIDataStore::eventSubscriberDetached(FScriptInterface subscriber) { ProcessEvent(FindFunctionChecked(ENGINE_SubscriberDetached), &subscriber); }

// 82389660: a binding belongs to one subscriber, and its store tells that one when something changes
UBOOL FUIDataStoreBinding::ResolveMarkup(FScriptInterface subscriber)
{
    if (Subscriber.Object && Subscriber.Interface && ResolvedDataStore)
        ResolvedDataStore->eventSubscriberDetached(Subscriber);
    Subscriber = subscriber;
    if (!Subscriber.Object || !Subscriber.Interface || !MarkupString.Len())
        return 0;
    UUIScene* const scene = static_cast<UUIScreenObject*>(Subscriber.Object)->GetScene();
    const FUIStringParser parser(MarkupString, 0);
    UBOOL resolved = 0;
    for (INT i = 0; i < parser.Chunks.Num(); i++) {
        FString tag;
        FString path;
        if (!parser.Chunks(i)->IsMarkup() || !parser.Chunks(i)->GetDataStoreMarkup(tag, path))
            continue;
        ResolvedDataStore = scene->ResolveDataStore(FName(*tag));
        if (!ResolvedDataStore)
            continue;
        DataStoreName = FName(*tag);
        DataStoreField = FName(*path);
        FScriptInterface attached = Subscriber;
        ResolvedDataStore->ProcessEvent(ResolvedDataStore->FindFunctionChecked(ENGINE_SubscriberAttached), &attached);
        resolved = 1;
    }
    return resolved;
}
