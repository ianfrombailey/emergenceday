// errors and localized text.
#pragma once

#include "UnTemplate.h"

// 8232dba0: keeps the message for the crash report and stops the game
[[noreturn]] void appErrorf(const TCHAR* format, ...);

// 8245cf80: a message for the user. the message box of the pc is gone, the answer is always 1.
INT appMsgf(INT type, const TCHAR* format, ...);

DOUBLE appSeconds();
constexpr DOUBLE GSecondsPerCycle = 1e-9; // 82bf5220, the length of a unit of the profile's clock

struct FSystemTime {
    INT Year, Month, DayOfWeek, Day, Hour, Minute, Second, Milliseconds;
};
FSystemTime appSystemTime(); // 8245d008
struct FGuid appCreateGuid();       // 8245d0d0
QWORD appCycles();           // 826117c8

// 8232e678: a text from the localization files, or the key when it is missing
FString Localize(const TCHAR* section, const TCHAR* key, const TCHAR* package = TEXT("Core"),
    const TCHAR* language = nullptr, UBOOL optional = 0);
inline FString LocalizeError(const TCHAR* key, const TCHAR* package = TEXT("Core"))
{
    return Localize(TEXT("Errors"), key, package);
}

// 8232beb0: finds a word start in a text, ignoring case. null when it is not there.
const TCHAR* appStrfind(const TCHAR* text, const TCHAR* find);
// 8232dd30: whether a switch is in a command line, as -name or /name
UBOOL ParseParam(const TCHAR* stream, const TCHAR* name);
// these read the value after a word like "name=" and return 0 when it is not there
UBOOL Parse(const TCHAR* stream, const TCHAR* match, TCHAR* value, INT maxLength); // 8232dc08
UBOOL Parse(const TCHAR* stream, const TCHAR* match, FLOAT& value);                // 8232ded8
UBOOL Parse(const TCHAR* stream, const TCHAR* match, INT& value);                  // 8232df30
extern TCHAR GCmdLine[4096]; // 82bf7de8

// gives the rest of the time slice away, or more
void appSleep(DWORD milliseconds);

class FOutputDevice;
class FFeedbackContext;
extern FFeedbackContext* GWarn; // 82bed1ec
