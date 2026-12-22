#include "UnMisc.h"

#include <cstdarg>
#include <cstdlib>

#include "Crt.h"

TCHAR GErrorHist[0x1000];

void appErrorf(const TCHAR* format, ...)
{
    va_list args;
    va_start(args, format);
    CrtVsnwprintf(GErrorHist, 0x1000, format, args);
    va_end(args);
    // the console writes to address 3 to stop here
    abort();
}

FString Localize(const TCHAR* section, const TCHAR* key, const TCHAR* package, const TCHAR* language, UBOOL optional)
{
    NOT_DECOMPILED(0x8232e678);
}

void appSleep(DWORD milliseconds) { NOT_PORTED(0x826128b8); }
