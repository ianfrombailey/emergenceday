// 82bd2918: set while a shape or the buffers of a cloth change, so that a callback can not do the same.
#pragma once

#include "NpSceneLock.h"

inline bool GInApiChange = false;

class NpCallbackGuard
{
public:
    NpCallbackGuard(const char* file, int line) : Entered(!GInApiChange)
    {
        if (!Entered)
            NxReportError(NXE_INVALID_OPERATION, file, line, nullptr, "Reentry check: You may not call this API method from a callback!");
        GInApiChange = true;
    }
    ~NpCallbackGuard()
    {
        if (Entered)
            GInApiChange = false;
    }
    NpCallbackGuard(const NpCallbackGuard&) = delete;
    NpCallbackGuard& operator=(const NpCallbackGuard&) = delete;

    const bool Entered;
};
