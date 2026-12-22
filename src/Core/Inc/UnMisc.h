// errors and localized text.
#pragma once

#include "UnTemplate.h"

// 8232dba0: keeps the message for the crash report and stops the game
[[noreturn]] void appErrorf(const TCHAR* format, ...);
extern TCHAR GErrorHist[0x1000]; // 82c0f558

// 8232e678: a text from the localization files, or the key when it is missing
FString Localize(const TCHAR* section, const TCHAR* key, const TCHAR* package = TEXT("Core"),
    const TCHAR* language = nullptr, UBOOL optional = 0);
inline FString LocalizeError(const TCHAR* key, const TCHAR* package = TEXT("Core"))
{
    return Localize(TEXT("Errors"), key, package);
}

// gives the rest of the time slice away, or more
void appSleep(DWORD milliseconds);

class FOutputDevice;
extern FOutputDevice* GWarn; // 82bed1ec
