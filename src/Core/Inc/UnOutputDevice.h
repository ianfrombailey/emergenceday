// where log lines go.
#pragma once

#include "UnTemplate.h"
#include "UnNames.h"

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
