// the settings the engine's core needs before anything else.
#pragma once

#include "UnClass.h"

extern UBOOL GIsStarted; // 82bf5238

// 0xe4 bytes, 820e5010
class USystem : public USubsystem {
    DECLARE_CLASS(USystem, USubsystem, UObject, CLASS_Transient | CLASS_Config | CLASS_Intrinsic, "Core", "Engine")

    INT PurgeCacheDays;                       // 0x40
    FLOAT AsyncIOBandwidthLimit;              // 0x44
    FString SavePath{NoInit};                 // 0x48
    FString CachePath{NoInit};                // 0x54
    FString CacheExt{NoInit};                 // 0x60
    FString ScreenShotPath{NoInit};           // 0x6c
    TArray<FString> Paths{NoInit};            // 0x78
    TArray<FString> ScriptPaths{NoInit};      // 0x84
    TArray<FString> FRScriptPaths{NoInit};    // 0x90
    TArray<FString> BakeMapPaths{NoInit};     // 0x9c
    TArray<FString> RunBakedPaths{NoInit};    // 0xa8
    TArray<FString> CutdownPaths{NoInit};     // 0xb4
    TArray<FName> Suppress{NoInit};           // 0xc0
    TArray<FString> Extensions{NoInit};       // 0xcc
    TArray<FString> LocalizationPaths{NoInit}; // 0xd8

    void StaticConstructor(); // 82332348
    // console commands. it belongs to the FExec part.
    UBOOL Exec(const TCHAR* command, FOutputDevice& out); // 82332c50
};

// "path\\language\\package.language" for one of the localization folders
FString LocalizationFile(INT path, const TCHAR* language, const TCHAR* package);
