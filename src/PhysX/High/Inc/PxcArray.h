// containers of the low level library: array, sorted set, pools and the direct mapped cache.
#pragma once

#include "PxcBitMap.h"
#include "PxcMath.h"

#include <type_traits>

// elements are moved with memcpy and never destroyed.
template <class T> class PxcArray
{
public:
    PxcArray() = default;
    ~PxcArray() { PXC_FREE(Data); }
    PxcArray(const PxcArray&) = delete;
    PxcArray& operator=(const PxcArray&) = delete;

    void Reserve(u32 capacity)
    {
        if (Capacity >= capacity)
            return;
        T* data = static_cast<T*>(PXC_ALLOC(capacity * sizeof(T)));
        if (Size)
            std::memcpy(static_cast<void*>(data), static_cast<const void*>(Data), Size * sizeof(T));
        PXC_FREE(Data);
        Data = data;
        Capacity = capacity;
        // elements with a constructor are made for the whole capacity.
        if constexpr (!std::is_trivially_default_constructible_v<T>)
        {
            for (u32 i = Size; i < capacity; ++i)
                new (&Data[i]) T();
        }
    }
    // the pointer arrays at 82a70e80: reserves and clears the unused part.
    void ReserveCleared(u32 capacity)
    {
        if (Capacity >= capacity)
            return;
        Reserve(capacity);
        for (u32 i = Size; i < capacity; ++i)
            Data[i] = T();
    }
    void PushBack(const T& value)
    {
        const T copy = value;
        if (Capacity <= Size)
            Reserve(Capacity * 2 + 1);
        Data[Size++] = copy;
    }
    void Clear() { Size = 0; }
    void SetSize(u32 size) { Size = size; }
    // new elements have their first values, or those they had when the array was this long before.
    void Resize(u32 size)
    {
        Size = 0;
        Reserve(size);
        Size = size;
    }
    // the last element takes the place of the removed one.
    void RemoveSwap(u32 index)
    {
        --Size;
        if (index != Size)
            Data[index] = Data[Size];
    }
    T& operator[](u32 i) { return Data[i]; }
    const T& operator[](u32 i) const { return Data[i]; }
    u32 GetSize() const { return Size; }
    u32 GetCapacity() const { return Capacity; }
    T* Begin() { return Data; }

private:
    T* Data = nullptr;  // 0
    u32 Capacity = 0;   // 4
    u32 Size = 0;       // 8
};

// sorted array of values, the slab lists of PxcFreePool are kept in one.
template <class T> class PxcSet
{
public:
    explicit PxcSet(u32 capacity = 4) : Data(static_cast<T*>(PXC_ALLOC(capacity * sizeof(T)))), Capacity(capacity) {}
    ~PxcSet() { PXC_FREE(Data); }
    PxcSet(const PxcSet&) = delete;
    PxcSet& operator=(const PxcSet&) = delete;

    // 82a646d8
    void Reserve(u32 capacity)
    {
        if (Capacity >= capacity)
            return;
        T* data = static_cast<T*>(PXC_ALLOC(capacity * sizeof(T)));
        std::memcpy(data, Data, Size * sizeof(T));
        PXC_FREE(Data);
        Data = data;
        Capacity = capacity;
    }

    // 82a651b0: false when the value is in the set already. index gets its place in both cases.
    bool Insert(const T& value, u32* index)
    {
        s32 low = 0;
        s32 high = static_cast<s32>(Size) - 1;
        while (high >= low)
        {
            const s32 middle = (high + low) / 2;
            if (Data[middle] > value)
                high = middle - 1;
            else if (Data[middle] == value)
            {
                if (index)
                    *index = static_cast<u32>(middle);
                return false;
            }
            else
                low = middle + 1;
        }
        if (Capacity <= Size)
            Reserve(Capacity * 2 + 1);
        const u32 count = Size - static_cast<u32>(low);
        if (count)
            std::memmove(Data + low + 1, Data + low, count * sizeof(T));
        Data[low] = value;
        ++Size;
        if (index)
            *index = static_cast<u32>(low);
        return true;
    }

    bool Contains(const T& value) const
    {
        s32 low = 0;
        s32 high = static_cast<s32>(Size) - 1;
        while (high >= low)
        {
            const s32 middle = (high + low) / 2;
            if (Data[middle] > value)
                high = middle - 1;
            else if (Data[middle] == value)
                return true;
            else
                low = middle + 1;
        }
        return false;
    }

    u32 GetSize() const { return Size; }
    T& operator[](u32 i) { return Data[i]; }
    void Release()
    {
        Size = 0;
        Capacity = 0;
        PXC_FREE(Data);
        Data = nullptr;
    }

private:
    T* Data;            // 0
    u32 Capacity;       // 4
    u32 Size = 0;       // 8
};

// slabs of raw storage with a free list through the elements. the live ones are destroyed with the pool.
template <class T, u32 PerSlab> class PxcFreePool
{
public:
    PxcFreePool() = default;
    ~PxcFreePool()
    {
        DestroyLive();
        for (u32 i = 0; i < Slabs.GetSize(); ++i)
            PXC_FREE(Slabs[i]);
        Slabs.Release();
        FreeList = nullptr;
    }
    PxcFreePool(const PxcFreePool&) = delete;
    PxcFreePool& operator=(const PxcFreePool&) = delete;

    template <class... Args> T* Construct(Args&&... args)
    {
        if (!FreeList)
            Grow();
        void* memory = Allocate();
        return memory ? new (memory) T(static_cast<Args&&>(args)...) : nullptr;
    }
    void Destroy(T* element)
    {
        if (!element)
            return;
        element->~T();
        Link* link = reinterpret_cast<Link*>(element);
        link->Next = FreeList;
        FreeList = link;
    }
    // 82a72098. every element is free again and they are handed out by rising address. nothing is destructed.
    void Reset()
    {
        static_assert(std::is_trivially_destructible_v<T>);
        FreeList = nullptr;
        for (u32 i = Slabs.GetSize(); i-- != 0;)
            LinkSlab(Slabs[i]);
    }

private:
    struct Link
    {
        Link* Next;
    };
    static_assert(sizeof(T) >= sizeof(Link) && alignof(T) >= alignof(Link));

    void* Allocate()
    {
        Link* link = FreeList;
        FreeList = link->Next;
        return link;
    }
    void Grow()
    {
        char* slab = static_cast<char*>(PXC_ALLOC(PerSlab * sizeof(T)));
        Slabs.Insert(slab, nullptr);
        LinkSlab(slab);
    }
    void LinkSlab(char* slab)
    {
        for (u32 i = PerSlab; i-- != 0;)
        {
            Link* link = reinterpret_cast<Link*>(slab + i * sizeof(T));
            link->Next = FreeList;
            FreeList = link;
        }
    }
    void DestroyLive()
    {
        PxcSet<char*> freeElements;
        for (Link* link = FreeList; link; link = link->Next)
            freeElements.Insert(reinterpret_cast<char*>(link), nullptr);
        if (freeElements.GetSize() == PerSlab * Slabs.GetSize())
            return;
        for (u32 slab = 0; slab < Slabs.GetSize(); ++slab)
        {
            char* element = Slabs[slab];
            for (u32 i = 0; i < PerSlab; ++i, element += sizeof(T))
            {
                if (!freeElements.Contains(element))
                    reinterpret_cast<T*>(element)->~T();
            }
        }
    }

    PxcSet<char*> Slabs;       // 0
    Link* FreeList = nullptr;  // 14
};

// objects with an index that stays the same: all of a slab are constructed at once with (owner, index) and used again without a new
// construction.
template <class T, class Owner> class PxcPool
{
public:
    // 82a641e0
    PxcPool(Owner* owner, u32 perSlab, u32 maxSlabs)
        : PerSlab(perSlab), MaxSlabs(maxSlabs), Slabs(static_cast<T**>(PXC_ALLOC(maxSlabs * sizeof(T*)))), Parent(owner)
    {
        if (MaxSlabs > 1)
        {
            while (PerSlab != 1u << SlabShift)
                ++SlabShift;
        }
    }
    ~PxcPool()
    {
        for (u32 slab = 0; slab < SlabCount; ++slab)
        {
            for (u32 i = 0; i < PerSlab; ++i)
                Slabs[slab][i].~T();
        }
        for (u32 slab = 0; slab < SlabCount; ++slab)
            PXC_FREE(Slabs[slab]);
        PXC_FREE(Free);
        PXC_FREE(Slabs);
    }
    PxcPool(const PxcPool&) = delete;
    PxcPool& operator=(const PxcPool&) = delete;

    // null when every slab is in use.
    T* Get()
    {
        if (!FreeCount && !Grow())
            return nullptr;
        T* element = Free[--FreeCount];
        Used.Set(element->GetIndex());
        return element;
    }
    void Put(T* element)
    {
        Used.Reset(element->GetIndex());
        Free[FreeCount++] = element;
    }
    // null when the index is not in use.
    T* Find(u32 index)
    {
        if (index >= SlabCount * PerSlab || !Used.Test(index))
            return nullptr;
        return &At(index);
    }
    T& At(u32 index)
    {
        if (MaxSlabs == 1)
            return Slabs[0][index];
        return Slabs[index >> SlabShift][index & (PerSlab - 1)];
    }
    const PxcBitMap& GetUsed() const { return Used; }

private:
    bool Grow()
    {
        if (SlabCount == MaxSlabs)
            return false;
        T* slab = static_cast<T*>(PXC_ALLOC(PerSlab * sizeof(T)));
        if (!slab)
            return false;
        Slabs[SlabCount++] = slab;
        if (Free)
            PXC_FREE(Free);
        // nothing is free here, so the old list needs no copy.
        Free = static_cast<T**>(PXC_ALLOC(PerSlab * SlabCount * sizeof(T*)));
        Used.Reset(PerSlab * SlabCount - 1);
        for (s32 i = static_cast<s32>(PerSlab) - 1; i >= 0; --i)
            Free[FreeCount++] = new (slab + i) T(Parent, (SlabCount - 1) * PerSlab + static_cast<u32>(i));
        return true;
    }

    u32 PerSlab;             // 0
    u32 MaxSlabs;            // 4
    u32 SlabCount = 0;       // 8
    u32 SlabShift = 0;       // c
    T** Free = nullptr;      // 10
    u32 FreeCount = 0;       // 14
    T** Slabs;               // 18
    Owner* Parent;           // 1c
    PxcBitMap Used;          // 20
};

// world poses of an atom. Body is the frame the solver works in, the body's pose or the identity.
struct PxcCachedPose
{
    PxcTransform World;    // 0
    PxcMat34 WorldMatrix;  // 1c
    PxcMat34 Body;         // 4c
};

// direct mapped, 128 bytes a line on the console. a line is empty when its key is null.
struct PxcCacheLine
{
    const void* Key;     // 0
    PxcCachedPose Pose;  // 4
};

class PxcCache
{
public:
    explicit PxcCache(u32 count);
    ~PxcCache() { PXC_FREE(Lines); }
    PxcCache(const PxcCache&) = delete;
    PxcCache& operator=(const PxcCache&) = delete;
    void Clear();
    PxcCacheLine& operator[](u32 i) { return Lines[i]; }
    // count is a power of two. index 0 does not go to line 0.
    u32 GetLine(u32 index) const { return (index + 1) & (Count - 1); }

private:
    PxcCacheLine* Lines;  // 0
    u32 Count;            // 4
};
