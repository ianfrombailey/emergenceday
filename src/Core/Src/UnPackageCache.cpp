// where the packages are on the disc.
#include "UnClass.h"
#include "UnConfig.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"
#include "UnPaths.h"
#include "UnSystem.h"

FPackageFileCache* GPackageFileCache;

static FString PathsMode()
{
    TCHAR mode[4096] = {};
    return Parse(GCmdLine, TEXT("PATHS="), mode, 4096) ? FString(mode) : FString(TEXT("Normal"));
}

void FMapPackageFileCache::CachePath(const TCHAR* folder)
{
    TArray<FString> found;
    appFindFilesInDirectory(found, folder, 1, 0);
    for (INT i = 0; i < found.Num(); i++)
        CachePackage(*found(i), 0, 1);
}

void FMapPackageFileCache::CachePaths()
{
    Files.Empty();
    const FString mode = PathsMode();
    const UBOOL bakeMap = !appStricmp(*mode, TEXT("BakeMap")), runBaked = !appStricmp(*mode, TEXT("RunBaked"));
    TArray<FString>* paths = &GSys->Paths;
    if (bakeMap)
        paths = &GSys->BakeMapPaths;
    else if (runBaked)
        paths = &GSys->RunBakedPaths;
    else if (!appStricmp(*mode, TEXT("Cutdown")))
        paths = &GSys->CutdownPaths;
    // the original adds these to the list in the ini object, every time
    if (!bakeMap && !runBaked)
        for (INT i = 0; i < GSys->FRScriptPaths.Num(); i++)
            paths->AddItem(GSys->FRScriptPaths(i));
    for (INT i = 0; i < paths->Num(); i++)
        CachePath(*(*paths)(i));
}

UBOOL FMapPackageFileCache::CachePackage(const TCHAR* path, UBOOL override, UBOOL warn)
{
    const FString name = LowerCaseBaseNameOf(path);
    FString fixed(path);
    fixed = fixed.Replace(TEXT("/"), TEXT("\\"));
    const FString* existing = Files.Find(name);
    if (!override && existing) {
        const FString oldPath = ToAbsolutePath(*existing), newPath = ToAbsolutePath(fixed);
        // the same file with another extension will do
        if (BaseNameOf(newPath, 0) == BaseNameOf(oldPath, 0))
            return 1;
        if (warn == 1 && appStricmp(*PathsMode(), TEXT("BakeMap")) && !GIsUnattended)
            appMsgf(0, TEXT("Ambiguous package name: Using '%s', not '%s'"), *oldPath, *newPath);
        return 0;
    }
    Files.Set(name, fixed);
    return 1;
}

UBOOL FMapPackageFileCache::FindPackageFile(const TCHAR* name, const FGuid*, FString& file, const TCHAR* language)
{
    if (!language)
        language = GLanguage;
    const FString asked(name);
    if (asked.Len() > 4 && !appStricmp(*asked + asked.Len() - 4, TEXT(".dll")))
        return 0;
    for (INT pass = 0; pass < 3; pass++) {
        FString key = LowerCaseBaseNameOf(name);
        if (pass == 0)
            key = LocalizedNameOf(key, language);
        else if (pass == 1)
            key = LocalizedNameOf(key, TEXT("INT"));
        if (const FDownloadedFile* downloaded = Downloaded.Find(key)) {
            file = downloaded->Path;
            return 1;
        }
        if (const FString* known = Files.Find(key)) {
            file = *known;
            return 1;
        }
    }
    return 0;
}

TArray<FString> FMapPackageFileCache::GetPackageFileList()
{
    TArray<FString> list;
    for (INT i = 0; i < Downloaded.Num(); i++)
        list.AddItem(Downloaded.Pairs(i).Value.Path);
    for (INT i = 0; i < Files.Num(); i++)
        list.AddItem(Files.Pairs(i).Value);
    return list;
}

UBOOL FMapPackageFileCache::CacheDownloadedPackage(const TCHAR* path, INT userIndex)
{
    Downloaded.Set(LowerCaseBaseNameOf(path), { path, userIndex });
    return 1;
}

void FMapPackageFileCache::ClearDownloadedPackages(INT userIndex)
{
    TArray<FString> names;
    for (INT i = 0; i < Downloaded.Num(); i++)
        if (Downloaded.Pairs(i).Value.UserIndex == userIndex)
            names.AddItem(Downloaded.Pairs(i).Key);
    for (INT i = 0; i < names.Num(); i++)
        Downloaded.Remove(names(i));
}
