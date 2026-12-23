// where log lines go.
#pragma once

#include "UnTemplate.h"
#include "UnNames.h"

class UObject;

class FOutputDevice {
public:
    virtual ~FOutputDevice() = default;
    // takes one line and the name of the log it belongs to
    virtual void Serialize(const TCHAR* text, DWORD event) = 0;
    virtual void Flush() {}    // 0x08
    virtual void TearDown() {} // 0x0c, closes it
    // 8232ab58: writes a line to the main log
    void Log(const TCHAR* text);
    // 8232aba8, 8232ac88: formats a line. does nothing when the log of that name is suppressed.
    void Logf(DWORD event, const TCHAR* format, ...);
    void Logf(const TCHAR* format, ...);

private:
    void LogArgs(DWORD event, const TCHAR* format, va_list args);
};

// the log of warnings, which also shows progress and asks questions
// a line in the list of the map check, and what the editor offers to do about it
enum { MCTYPE_ERROR, MCTYPE_WARNING, MCTYPE_NOTE };
enum { MCACTION_NONE, MCACTION_DELETE };

class FFeedbackContext : public FOutputDevice {
public:
    virtual UBOOL YesNo(const TCHAR* question) { return 1; }                          // 0x10
    virtual void BeginSlowTask(const TCHAR* task, UBOOL showProgress) {}              // 0x14
    virtual void EndSlowTask() {}                                                     // 0x18
    virtual UBOOL StatusUpdate(INT done, INT total, const TCHAR* text) { return 1; }  // 0x1c
    virtual void MapCheck_Add(INT type, UObject* actor, const TCHAR* message, INT recommendedAction, const TCHAR* group) {} // 0x3c

    TArray<FString> Warnings;        // 0x04
    TArray<FString> Errors;          // 0x10
    UBOOL TreatWarningsAsErrors = 0; // 0x1c
};
