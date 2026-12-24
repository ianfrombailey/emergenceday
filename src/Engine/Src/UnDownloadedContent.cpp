// takes the files of a downloaded package into the game: its packages, settings, texts and what a map needs.
#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnConfig.h"
#include "UnLinker.h"
#include "UnPaths.h"
#include "UnSystem.h"
#include "UnWorld.h"

// 824294c8
void UGameEngine::AddPackagesOfMap(FName mapName, const TArray<FName>& packages)
{
    FPerMapPackagesInfo& info = PerMapPackagesToLoad(PerMapPackagesToLoad.AddZeroed());
    info.MapName = mapName;
    info.PackagesToLoad = packages;
    LoadPackagesOfMap(GWorld->PersistentLevel->GetOutermost()->GetFName());
}

// the lists of maps and characters are made from the settings, so they change with them
static void RefreshGameResources()
{
    if (!GEngine || !GEngine->GameViewport || !GEngine->GameViewport->UIController)
        return;
    UDataStoreClient* const stores = GEngine->GameViewport->UIController->DataStoreManager;
    if (!stores)
        return;
    auto* const resources = static_cast<UUIDataStore_GameResource*>(stores->FindDataStore(FName(TEXT("WarfareGameResources")), nullptr));
    if (!resources)
        return;
    resources->InitializeListElementProviders();
    resources->ProcessEvent(resources->FindFunctionChecked(ENGINE_RefreshSubscribers), nullptr);
}

// the settings file a downloaded one belongs to, or a new one with its name
static FConfigFile* AddSettings(const TArray<FString>& known, const FString& name, const FString& extension, const TCHAR* file)
{
    for (INT i = 0; i < known.Num(); i++)
        if (!appStricmp(*appCleanFilename(known(i)), *name)) {
            FConfigFile* const settings = GConfig->FindConfigFile(*known(i));
            settings->Combine(file);
            return settings;
        }
    const FString path = !appStricmp(*extension, TEXT("ini")) ? appGameConfigDir() + *name
                                                              : JoinPath(JoinPath(GSys->LocalizationPaths(0), *extension), *name);
    // any value makes the file
    GConfig->SetBool(TEXT("DLCDummy"), TEXT("A"), 0, *path);
    FConfigFile* const settings = GConfig->FindConfigFile(*path);
    settings->Read(file);
    return settings;
}

// a map name starts a new list, the packages below it belong to the map
static void AddMapPackages(UGameEngine* engine, const FConfigSection& section)
{
    FName map = NAME_None;
    TArray<FName> packages;
    for (INT i = 0; i < section.Pairs.Num(); i++) {
        const FString& key = section.Pairs(i).Key;
        const TCHAR* const value = *section.Pairs(i).Value;
        if (!appStricmp(*key, TEXT("MapName"))) {
            if (packages.Num()) {
                engine->AddPackagesOfMap(map, packages);
                packages.Empty();
            }
            map = FName(value);
        } else if (!appStricmp(*key, TEXT("Package"))) {
            packages.AddItem(FName(value));
        }
    }
    if (packages.Num())
        engine->AddPackagesOfMap(map, packages);
}

// 82382390
void UOnlineSubsystem::InstallContent(const FOnlineContent& content)
{
    for (INT i = 0; i < content.ContentPackages.Num(); i++)
        GPackageFileCache->CacheDownloadedPackage(*content.ContentPackages(i), content.UserIndex);
    const UBOOL wereFilesDisabled = GConfig->AreFileOperationsDisabled();
    GConfig->EnableFileOperations();
    GConfig->StartUsingLocalUser(content.UserIndex);
    TArray<FString> known;
    GConfig->GetConfigFilenames(known);
    for (INT i = 0; i < content.ContentFiles.Num(); i++) {
        const TCHAR* const file = *content.ContentFiles(i);
        FString name = appCleanFilename(content.ContentFiles(i));
        const FString extension = ExtensionOf(name);
        if (appStricmp(*extension, TEXT("ini")) && appStricmp(*extension, GLanguage))
            continue;
        // what is in front of the two lines only keeps the names of the packages apart
        if (const TCHAR* const mark = appStrstr(*name, TEXT("__")))
            name = FString(mark + 2);
        FConfigFile* const settings = AddSettings(known, name, extension, file);
        if (auto* const engine = Cast<UGameEngine>(GEngine))
            if (const FConfigSection* const section = settings->Find(TEXT("Engine.PackagesToFullyLoadForDLC")))
                AddMapPackages(engine, *section);
    }
    GConfig->StopUsingLocalUser();
    if (wereFilesDisabled)
        GConfig->DisableFileOperations();
    RefreshGameResources();
}

// 82383720
void UOnlineSubsystem::RemoveContent(INT numUsers)
{
    for (INT user = -1; user < numUsers; user++) {
        GPackageFileCache->ClearDownloadedPackages(user);
        GConfig->RemoveSectionsOfUser(user);
    }
    RefreshGameResources();
    if (auto* const engine = Cast<UGameEngine>(GEngine)) {
        engine->CleanupPackagesOfMap(GWorld->PersistentLevel->GetOutermost()->GetFName());
        engine->PerMapPackagesToLoad.Empty(); // 82429aa0
    }
}
