// the engine's allocator.
#include "UnMemory.h"

FMalloc* GMalloc;

void appCreateMalloc() { NOT_DECOMPILED(0x82216290); }

static FMalloc* GetMalloc()
{
    if (!GMalloc)
        appCreateMalloc();
    return GMalloc;
}

// 821702e0
void* appMalloc(DWORD count, DWORD alignment) { return GetMalloc()->Malloc(count, alignment); }

void* appRealloc(void* original, DWORD count, DWORD alignment) { return GetMalloc()->Realloc(original, count, alignment); }

// 82170268
void appFree(void* original) { GetMalloc()->Free(original); }
