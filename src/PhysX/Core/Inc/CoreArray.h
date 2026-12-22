// the user allocator array with removal from the end, and the allocation of core objects.
#pragma once

#include "NxArray.h"

template<class T>
class CoreArray : public NxArray<T>
{
public:
    void Truncate(u32 count)
    {
        while (this->Size() > count)
            this->ReplaceWithLast(this->Size() - 1);
    }

    T PopBack()
    {
        const T value = (*this)[this->Size() - 1];
        this->ReplaceWithLast(this->Size() - 1);
        return value;
    }
};

// objects of the simulation live on the user allocator.
struct CoreObject
{
    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0); }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }
};
