// allocation, math types and the interlocked list the low level library is built on.
#pragma once

#include "Decomp.h"

#include <atomic>
#include <cstring>
#include <mutex>
#include <new>

#include "PortLock.h"

// the sdk's allocator hooks at 82bd314c and 82bd3150. file and line are for its leak reports.
extern void* (*PxcAllocHook)(size_t size, const char* file, int line);
extern void (*PxcFreeHook)(void* memory, const char* file, int line);

#define PXC_ALLOC(size) PxcAllocHook((size), __FILE__, __LINE__)
#define PXC_FREE(memory) PxcFreeHook((memory), __FILE__, __LINE__)

// the block's own address is kept in front of the aligned one.
void* PxcAlignedAlloc(size_t size, size_t alignment);
void PxcAlignedFree(void* memory);

struct PxcVec3
{
    float x, y, z;
};

struct PxcQuat
{
    float x, y, z, w;
};

// a rotation followed by a translation, the position comes first in memory.
struct PxcTransform
{
    PxcVec3 p;
    PxcQuat q;
};

// entry of a PxcSList, the first member of everything that is kept in one.
struct PxcSListEntry
{
    PxcSListEntry* Next = nullptr;
};

// stands for the kernel's interlocked list. the lock avoids the aba problem its 64 bit header solves on the console.
class PxcSList
{
public:
    void Push(PxcSListEntry* entry)
    {
        std::lock_guard<port::Lock> lock(Mutex);
        entry->Next = Head;
        Head = entry;
    }
    PxcSListEntry* Pop()
    {
        std::lock_guard<port::Lock> lock(Mutex);
        PxcSListEntry* entry = Head;
        if (entry)
            Head = entry->Next;
        return entry;
    }
    PxcSListEntry* Flush()
    {
        std::lock_guard<port::Lock> lock(Mutex);
        PxcSListEntry* entry = Head;
        Head = nullptr;
        return entry;
    }

private:
    port::Lock Mutex;
    PxcSListEntry* Head = nullptr;
};

// link of a circular list. Owner is null in a list head.
template <class T> struct PxcListLink
{
    PxcListLink* Next = this;
    PxcListLink* Prev = this;
    T* Owner = nullptr;

    PxcListLink() = default;
    explicit PxcListLink(T* owner) : Owner(owner) {}
    PxcListLink(const PxcListLink&) = delete;
    PxcListLink& operator=(const PxcListLink&) = delete;

    void InsertBefore(PxcListLink& head)
    {
        Next = &head;
        Prev = head.Prev;
        head.Prev = this;
        Prev->Next = this;
    }
    void Unlink()
    {
        Next->Prev = Prev;
        Prev->Next = Next;
        Prev = this;
        Next = this;
    }
};
