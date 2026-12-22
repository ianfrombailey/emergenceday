// the engine's allocator.
#pragma once

#include "UnTypes.h"

class FOutputDevice;

// takes console commands. true when the command was one of its own.
class FExec {
public:
    virtual UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) = 0;
};

class FMalloc : public FExec {
public:
    UBOOL Exec(const TCHAR*, FOutputDevice&) override { return 0; }
    virtual void* Malloc(DWORD count, DWORD alignment) = 0;
    virtual void* Realloc(void* original, DWORD count, DWORD alignment) = 0;
    virtual void Free(void* original) = 0;
    virtual void* PhysicalAlloc(DWORD count, DWORD cacheMode) = 0;
    virtual void PhysicalFree(void* original) = 0;
};

constexpr DWORD DEFAULT_ALIGNMENT = 8;

// 82bed1fc
extern FMalloc* GMalloc;
// 82216290: makes the allocator, on first use
void appCreateMalloc();

void* appMalloc(DWORD count, DWORD alignment = DEFAULT_ALIGNMENT);
void* appRealloc(void* original, DWORD count, DWORD alignment = DEFAULT_ALIGNMENT);
void appFree(void* original);
