// the memory the libraries of the system ask for. one kind of block comes and goes all the time in a few sizes, so the
// blocks that are given back are kept for the next request of the same size.
#include "UnMemory.h"
#include "UnTemplate.h"
#include "XeDrvXdk.h"

// 82bfb3f8
class FSystemMemoryCache {
public:
    void* Allocate(DWORD size); // 82219260
    void Free(void* memory);    // in 822193d8

private:
    struct FBlock {
        void* Memory;
        DWORD Size;
    };
    TArray<FBlock> Used;    // 0x00
    TArray<FBlock> Unused;  // 0x0c
    INT NumAllocations = 0; // 0x18
    INT NumFrees = 0;       // 0x1c
};
static FSystemMemoryCache GSystemMemoryCache;
constexpr DWORD CachedAttributes = 0xa7820007;

void* FSystemMemoryCache::Allocate(DWORD size)
{
    NumAllocations++;
    void* memory = nullptr;
    for (INT i = Unused.Num() - 1; i >= 0; i--) {
        if (Unused(i).Size == size) {
            memory = Unused(i).Memory;
            Unused.Remove(i);
            break;
        }
    }
    if (!memory)
        memory = GMalloc->PhysicalAlloc((size + 127) & ~127u, 0);
    Used.AddItem({memory, size});
    return memory;
}
void FSystemMemoryCache::Free(void* memory)
{
    NumFrees++;
    for (INT i = 0; i < Used.Num(); i++) {
        if (Used(i).Memory == memory) {
            Unused.AddItem(Used(i));
            Used.Remove(i);
            return;
        }
    }
}

// 822193b0 and 822193d8: the system calls these in place of its own
void* XMemAlloc(DWORD size, DWORD attributes)
{
    return attributes == CachedAttributes ? GSystemMemoryCache.Allocate(size) : Xdk::DefaultAlloc(size, attributes);
}
void XMemFree(void* memory, DWORD attributes)
{
    if (attributes == CachedAttributes)
        GSystemMemoryCache.Free(memory);
    else
        Xdk::DefaultFree(memory, attributes);
}
