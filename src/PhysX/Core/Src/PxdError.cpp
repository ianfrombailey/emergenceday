#include <cstdarg>
#include <cstdio>

#include "PxcFoundation.h"
#include "PxdBroadPhase.h"

PxdErrorCallback GPxdErrorCallback = nullptr;

// 829aa1e0
void PxdSetErrorCallback(PxdErrorCallback callback) { GPxdErrorCallback = callback; }

// 8298c2a8
void PxdSetCallbacks(const PxdCallbacks& callbacks)
{
    PxcAllocHook = callbacks.Allocate;
    PxcFreeHook = callbacks.Free;
    PxdSetErrorCallback(callbacks.Error);
}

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
