#include "NpSceneLock.h"

#include "NxArray.h"

#include <new>

bool (*GNpSettleStep)() = nullptr;

// 82955a38
void NpSceneLock::Lock()
{
    Mutex.lock();
    u32 expected = 0;
    Acquired.compare_exchange_strong(expected, 1);
    Owner = std::this_thread::get_id();
}

// 82955ab8
bool NpSceneLock::TryLock()
{
    u32 previous = 0;
    if (!Acquired.compare_exchange_strong(previous, 1) && Owner.load() != std::this_thread::get_id())
        return false;
    Lock();
    return true;
}

// 82955b60: the flag is cleared even when the owner still holds an outer lock.
void NpSceneLock::Unlock()
{
    u32 expected = 1;
    Acquired.compare_exchange_strong(expected, 0);
    Mutex.unlock();
}

namespace
{
struct NamedObject
{
    const void* Object;
    const char* Name;
};

// 82bd2914: exists only while at least one object has a name.
NxArray<NamedObject>* GObjectNames;
}

// 82955058
bool NpSetObjectName(const void* object, const char* name)
{
    if (!object)
        return false;
    if (!GObjectNames)
    {
        if (!name)
            return true;
        GObjectNames = new (GNxAllocator->malloc(sizeof(*GObjectNames), 0x1c)) NxArray<NamedObject>;
    }

    NxArray<NamedObject>& names = *GObjectNames;
    for (u32 i = 0; i < names.Size(); ++i)
    {
        if (names[i].Object != object)
            continue;
        if (name)
        {
            names[i].Name = name;
            return true;
        }
        names.ReplaceWithLast(i);
        if (names.Size() == 0)
            NpForgetObjectNames();
        return true;
    }
    names.PushBack({object, name});
    return true;
}

// 82953010
void NpForgetObjectNames()
{
    if (!GObjectNames)
        return;
    GObjectNames->~NxArray();
    GNxAllocator->free(GObjectNames);
    GObjectNames = nullptr;
}

// 82951e48
const char* NpGetObjectName(const void* object)
{
    if (!GObjectNames || !object)
        return nullptr;
    for (const NamedObject& entry : *GObjectNames)
        if (entry.Object == object)
            return entry.Name;
    return nullptr;
}
