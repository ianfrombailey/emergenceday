#include "PxcArray.h"

// 82a64dc0
PxcCache::PxcCache(u32 count) : Lines(static_cast<PxcCacheLine*>(PXC_ALLOC(count * sizeof(PxcCacheLine)))), Count(count)
{
    Clear();
}

void PxcCache::Clear()
{
    for (u32 i = 0; i < Count; ++i)
        Lines[i].Key = nullptr;
}
