// where log lines go.
#include "UnOutputDevice.h"

#include <cstdarg>
#include <cstdlib>

#include "Crt.h"

static bool IsSuppressed(DWORD event) { return FName::Initialized && (FName::Names(event)->Flags & RF_Suppress); }

void FOutputDevice::Log(const TCHAR* text)
{
    if (!IsSuppressed(NAME_Log))
        Serialize(text, NAME_Log);
}

void FOutputDevice::Logf(DWORD event, const TCHAR* format, ...)
{
    va_list args;
    va_start(args, format);
    LogArgs(event, format, args);
    va_end(args);
}

void FOutputDevice::Logf(const TCHAR* format, ...)
{
    va_list args;
    va_start(args, format);
    LogArgs(NAME_Log, format, args);
    va_end(args);
}

void FOutputDevice::LogArgs(DWORD event, const TCHAR* format, va_list args)
{
    if (IsSuppressed(event))
        return;
    TCHAR* buffer = nullptr;
    INT length = -1;
    for (size_t size = 1024; length == -1; size *= 2) {
        buffer = static_cast<TCHAR*>(realloc(buffer, size * sizeof(TCHAR)));
        va_list copy;
        va_copy(copy, args);
        length = CrtVsnwprintf(buffer, size - 1, format, copy);
        va_end(copy);
    }
    buffer[length] = 0;
    Serialize(buffer, event);
    free(buffer);
}
