#include "PxcFoundation.h"

#include <cstdlib>

static void* DefaultAlloc(size_t size, const char*, int)
{
    return std::malloc(size);
}

static void DefaultFree(void* memory, const char*, int)
{
    std::free(memory);
}

void* (*PxcAllocHook)(size_t, const char*, int) = DefaultAlloc;
void (*PxcFreeHook)(void*, const char*, int) = DefaultFree;

// 82a63b58
void* PxcAlignedAlloc(size_t size, size_t alignment)
{
    // the console has 4 bytes for the pointer in front, the host needs its own pointer size.
    const size_t header = alignment + sizeof(void*);
    char* memory = static_cast<char*>(PXC_ALLOC(size + header));
    char* aligned = memory + header;
    aligned -= reinterpret_cast<uintptr_t>(aligned) & (alignment - 1);
    std::memcpy(aligned - sizeof(void*), &memory, sizeof(void*));
    return aligned;
}

void PxcAlignedFree(void* memory)
{
    if (!memory)
        return;
    void* block;
    std::memcpy(&block, static_cast<char*>(memory) - sizeof(void*), sizeof(void*));
    PXC_FREE(block);
}
