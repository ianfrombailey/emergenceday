#include "PruningHandles.h"

#include <algorithm>

namespace
{
constexpr u16 NO_PLACE = 0xffff;
constexpr u32 MAX_HANDLES = 0xffff;
PruningHandles* GPrunerHandles;
}

PruningHandles::PruningHandles() { Resize(2); }

void PruningHandles::Resize(u32 size)
{
    Objects.resize(size);
    Places.resize(size, NO_PLACE);
    Handles.resize(size, NO_PLACE);
    Stamps.resize(size, 0);
}

u32 PruningHandles::Add(void* object)
{
    u32 handle = Count;
    if (FreeCount)
    {
        handle = Handles[Count];
        --FreeCount;
    }
    else
    {
        if (Count == Objects.size())
            Resize(std::min(Count * 2, MAX_HANDLES));
        Handles[Count] = static_cast<u16>(handle);
    }
    Objects[Count] = object;
    Places[handle] = static_cast<u16>(Count);
    ++Count;
    return u32(Stamps[handle]) << 16 | handle;
}

void PruningHandles::Remove(u32 handle)
{
    const u32 index = handle & 0xffff;
    if (index >= Objects.size())
        return;
    const u16 place = Places[index];
    if (place == NO_PLACE || place >= Objects.size() || !Count || Stamps[index] != handle >> 16)
        return;
    // the last object takes the place.
    --Count;
    Objects[place] = Objects[Count];
    Places[Handles[Count]] = place;
    Handles[place] = Handles[Count];
    Handles[Count] = static_cast<u16>(index);
    Places[index] = NO_PLACE;
    ++FreeCount;
    ++Stamps[index];
}

u32 AddPrunerHandle(void* pruner)
{
    if (!GPrunerHandles)
        GPrunerHandles = new PruningHandles;
    return GPrunerHandles->Add(pruner);
}

void RemovePrunerHandle(u32 handle)
{
    if (GPrunerHandles)
        GPrunerHandles->Remove(handle);
}

void FreePrunerHandles()
{
    delete GPrunerHandles;
    GPrunerHandles = nullptr;
}
