// parts of file names, and the folders of the game.
#pragma once

#include "UnFile.h"

FString FolderOf(const FString& name);    // 8232ba18, without the last backslash
FString ExtensionOf(const FString& name); // 8232b800, without the dot
FString BaseNameOf(const FString& name, UBOOL removeFolders = 1); // 8232b940, without the extension
FString JoinPath(const FString& folder, const TCHAR* name);       // 821bca78
// "folder\\name_INT.ext" for a name without the language
FString LocalizedNameOf(const FString& name, const TCHAR* language); // 8232bac0
FString LowerCaseBaseNameOf(const TCHAR* name);                   // 823302c8
FString ToAbsolutePath(const FString& name);                      // 82330978
// every package below a folder, or every other file
void appFindFilesInDirectory(TArray<FString>& found, const TCHAR* folder, UBOOL packages, UBOOL others); // 8232f8f8

extern TCHAR GBaseDir[1024]; // 82c0e938
