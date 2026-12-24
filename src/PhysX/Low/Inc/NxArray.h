// growable array on the user allocator. T is copied as plain data.
#pragma once

#include "NxFoundation.h"

template<class T>
class NxArray
{
public:
    NxArray() = default;
    NxArray(const NxArray&) = delete;
    NxArray& operator=(const NxArray&) = delete;
    ~NxArray() { Clear(); }

    u32 Size() const { return static_cast<u32>(Last - First); }
    u32 Capacity() const { return static_cast<u32>(MemEnd - First); }
    T& operator[](u32 index) { return First[index]; }
    const T& operator[](u32 index) const { return First[index]; }
    T* begin() { return First; }
    T* end() { return Last; }

    void Reserve(u32 count)
    {
        if (Capacity() >= count)
            return;
        T* memory = static_cast<T*>(GNxAllocator->malloc(count * sizeof(T), AllocationType));
        const u32 size = Size();
        for (u32 i = 0; i < size; ++i)
            memory[i] = First[i];
        if (First)
            GNxAllocator->free(First);
        First = memory;
        Last = memory + size;
        MemEnd = memory + count;
    }

    void PushBack(const T& value)
    {
        const T copy = value;
        if (MemEnd <= Last)
            Reserve((Size() + 1) * 2);
        *Last++ = copy;
    }

    void Append(const T* values, u32 count)
    {
        if (Capacity() < Size() + count)
            Reserve((Size() + count) * 2);
        for (u32 i = 0; i < count; ++i)
            *Last++ = values[i];
    }

    // the last element takes the place of the removed one.
    void ReplaceWithLast(u32 index)
    {
        --Last;
        First[index] = *Last;
    }

    // the memory stays.
    void Truncate(u32 count) { Last = First + count; }

    void Clear()
    {
        if (First)
            GNxAllocator->free(First);
        First = Last = MemEnd = nullptr;
    }

private:
    static constexpr int AllocationType = 0x10e;

    T* First = nullptr;
    T* Last = nullptr;
    T* MemEnd = nullptr;
};
