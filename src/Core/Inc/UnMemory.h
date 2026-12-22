// the engine's allocator.
#pragma once

#include "UnTypes.h"

class FOutputDevice;

// takes console commands. true when the command was one of its own.
class FExec {
public:
    virtual UBOOL Exec(const TCHAR* cmd, FOutputDevice& ar) = 0;
};

// the offsets are those in the vtable, 820bc2e8. an allocator that has nothing to say in a slot leaves it empty.
class FMalloc : public FExec {
public:
    UBOOL Exec(const TCHAR*, FOutputDevice&) override { return 0; }                        // 0x00
    virtual void* Malloc(DWORD count, DWORD alignment) = 0;                                // 0x04
    virtual void* Realloc(void* original, DWORD count, DWORD alignment) = 0;               // 0x08
    virtual void Free(void* original) = 0;                                                 // 0x0c
    // memory the graphics chip can read
    virtual void* PhysicalAlloc(DWORD count, DWORD cacheMode) = 0;                         // 0x10
    virtual void PhysicalFree(void* original) = 0;                                         // 0x14
    virtual void OutOfMemory(DWORD size, DWORD alignment) {}                               // 0x30
    virtual void HeapCheck() {}                                                            // 0x34
    virtual void Init() {}                                                                 // 0x38
    virtual UBOOL IsInternallyThreadSafe() const { return 0; }                             // 0x3c
    virtual void GetAllocationInfo(DWORD& virtualBytes, DWORD& physicalBytes) { virtualBytes = physicalBytes = 0; } // 0x40
};

constexpr DWORD DEFAULT_ALIGNMENT = 8;

// 82bed1fc
extern FMalloc* GMalloc;
// 82216290: makes the allocator, on first use
void appCreateMalloc();

void* appMalloc(DWORD count, DWORD alignment = DEFAULT_ALIGNMENT);
void* appRealloc(void* original, DWORD count, DWORD alignment = DEFAULT_ALIGNMENT);
void appFree(void* original);
