#include "UnPaths.h"

#include <algorithm>

#include "UnConfig.h"
#include "UnSystem.h"

TCHAR GBaseDir[1024];

FString FolderOf(const FString& name)
{
    const INT slash = std::max(name.InStr(TEXT("\\"), 1), name.InStr(TEXT("/"), 1));
    return slash == -1 ? FString(TEXT("")) : name.Left(slash);
}

FString ExtensionOf(const FString& name)
{
    const INT dot = name.InStr(TEXT("."), 1);
    return dot == -1 ? FString(TEXT("")) : name.Mid(dot + 1);
}

FString BaseNameOf(const FString& name, UBOOL removeFolders)
{
    const FString clean = removeFolders ? appCleanFilename(name) : name;
    const INT dot = clean.InStr(TEXT("."), 1);
    return dot == -1 ? clean : clean.Left(dot);
}

FString JoinPath(const FString& folder, const TCHAR* name)
{
    if (folder.Len() && (*folder)[folder.Len() - 1] != '\\')
        return folder + TEXT("\\") + name;
    return folder + name;
}

FString LocalizedNameOf(const FString& name, const TCHAR* language)
{
    FString localized = FolderOf(name);
    if (localized.Len())
        localized += TEXT("\\");
    localized += *(BaseNameOf(name) + TEXT("_") + (language ? language : GLanguage));
    const FString extension = ExtensionOf(name);
    if (extension.Len())
        localized += *(FString(TEXT(".")) + extension);
    return localized;
}

FString LowerCaseBaseNameOf(const TCHAR* name)
{
    FString base(name);
    for (const TCHAR* slash : { TEXT("\\"), TEXT("/") }) {
        const INT at = base.InStr(slash, 1);
        if (at != -1)
            base = base.Mid(at + 1);
    }
    const INT dot = base.InStr(TEXT("."));
    if (dot != -1)
        base = base.Left(dot);
    return base.Locs();
}

// 82330270
static void FixSlashes(FString& path)
{
    for (INT i = 0; i < path.Len(); i++)
        if (path(i) == '/')
            path(i) = '\\';
}

// 82330568: takes "folder\..\" out
static FString CollapseRelativeFolders(FString path)
{
    FixSlashes(path);
    const FString up(TEXT("..\\"));
    for (INT at; (at = path.InStr(*up)) >= 0;) {
        const FString rest = path.Mid(at + up.Len());
        INT end = at - 1;
        if (end >= 0 && path(end) == '\\')
            end--;
        while (end >= 0 && path(end) != '\\')
            end--;
        path = path.Left(end + 1) + rest;
    }
    return path;
}

FString ToAbsolutePath(const FString& name)
{
    const UBOOL relative = !appStrnicmp(*name, TEXT("../"), 3) || !appStrnicmp(*name, TEXT("..\\"), 3);
    return CollapseRelativeFolders(JoinPath(relative ? FString(GBaseDir) : FString(TEXT("")), *name));
}

void appFindFilesInDirectory(TArray<FString>& found, const TCHAR* folder, UBOOL packages, UBOOL others)
{
    const FString all = JoinPath(folder, TEXT("*.*"));
    TArray<FString> folders;
    GFileManager->FindFiles(folders, *all, 0, 1);
    for (INT i = 0; i < folders.Num(); i++)
        appFindFilesInDirectory(found, *JoinPath(folder, *folders(i)), packages, others);
    TArray<FString> files;
    GFileManager->FindFiles(files, *all, 1, 0);
    for (INT i = 0; i < files.Num(); i++) {
        const UBOOL isPackage = GSys && GSys->Extensions.FindItem(ExtensionOf(files(i))) != -1;
        if (isPackage ? packages : others)
            found.AddItem(JoinPath(folder, *files(i)));
    }
}
