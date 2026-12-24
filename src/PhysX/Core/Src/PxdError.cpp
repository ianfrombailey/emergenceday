#include <cstdarg>
#include <cstdio>

#include "PxdBroadPhase.h"

PxdErrorCallback GPxdErrorCallback = nullptr;

// 829aa1f0
void PxdReportError(int level, const char* format, ...)
{
    if (!GPxdErrorCallback)
        return;
    char message[1024];
    va_list arguments;
    va_start(arguments, format);
    vsnprintf(message, sizeof(message), format, arguments);
    va_end(arguments);
    GPxdErrorCallback(level, message);
}
