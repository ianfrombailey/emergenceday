// the packages that are loaded before the game starts.
#include "UnStartupPackages.h"

#include "EngineClasses.h"
#include "UnClass.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnParse.h"
#include "UnPaths.h"
#include "UnWorld.h"

namespace {

// 822164d0
void AddNativePackages(TArray<FString>& names)
{
    names.AddItem(TEXT("Core"));
    names.AddItem(TEXT("Engine"));
    names.AddItem(TEXT("GameFramework"));
    names.AddItem(TEXT("UnrealScriptTest"));
}
// 822163f8
void AddGamePackages(TArray<FString>& names)
{
    names.AddItem(TEXT("WarfareGame"));
    if (!ParseParam(GCmdLine, TEXT("CHECK_NATIVE_CLASS_SIZES"))) {
        names.AddItem(TEXT("OnlineSubsystemLive"));
        names.AddItem(TEXT("VinceOnlineSubsystemLive"));
    }
}
// 82216628: the packages with code, each after the one with its texts
void GetStartupPackages(TArray<FString>& names)
{
    AddNativePackages(names);
    AddGamePackages(names);
    for (INT i = 0; i < names.Num(); i++) {
        const FString localized = names(i) + TEXT("_LOC");
        FString file;
        if (GPackageFileCache->FindPackageFile(*localized, nullptr, file))
            names.InsertItem(localized, i++);
    }
}
// 82216890
void AddForcedPackages(TArray<FString>& names)
{
    const FConfigSection* const section =
        GConfig->GetSectionPrivate(TEXT("Engine.PackagesToForceLoadAtStartupForSeekFree"), 0, 1, GEngineIni);
    if (!section)
        return;
    for (INT i = 0; i < section->Pairs.Num(); i++)
        if (section->Pairs(i).Key == TEXT("Package"))
            names.AddItem(section->Pairs(i).Value);
}
#if !defined(__vita__)
// 822169c8
void PreloadPackages(const TArray<FString>& names)
{
    for (INT i = 0; i < names.Num(); i++)
        appPreloadPackage(*names(i));
}
// 82216b18
FString GetStartupMap()
{
    FString map;
    GConfig->GetString(TEXT("URL"), TEXT("LocalMap"), map, GEngineIni);
    return BaseNameOf(ParseURL(nullptr, *map, TRAVEL_Absolute).Map);
}
#endif
} // namespace

// 82216a38
void LoadPackages(const TArray<FString>& names)
{
    for (INT i = 0; i < names.Num(); i++)
        UObject::LoadPackage(nullptr, *names(i), 0);
}
// 82216ab0
void LoadStartupPackages()
{
    TArray<FString> names;
    GetStartupPackages(names);
    LoadPackages(names);
}
// 82216c38: loads the packages with code. the forced ones are loaded later, the disc reads them ahead.
void PreloadAndLoadStartupPackages(TArray<FString>& forced)
{
    UBOOL bPreload = 0;
    GConfig->GetBool(TEXT("Engine.SeekFree"), TEXT("bPreloadPackagesFromMemory"), bPreload, GEngineIni);
    if (!bPreload) {
        LoadStartupPackages();
        return;
    }
    TArray<FString> names;
    GetStartupPackages(names);
    AddForcedPackages(forced);
#if !defined(__vita__)
    // (the vita has no room for them whole, their loaders read them in pieces)
    PreloadPackages(names);
    PreloadPackages(forced);
    appPreloadPackage(*GetStartupMap());
#endif
    LoadPackages(names);
}
