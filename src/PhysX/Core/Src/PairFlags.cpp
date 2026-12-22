#include "PairFlags.h"

#include <utility>

namespace
{
constexpr u32 NONE = 0xffffffff;

// the integer hash of thomas wang, with arithmetic shifts.
u32 HashPair(u16 low, u16 high)
{
    u32 key = u32(high) << 16 | low;
    key += ~(key << 15);
    key ^= u32(s32(key) >> 10);
    key += key << 3;
    key ^= u32(s32(key) >> 6);
    key += ~(key << 11);
    key ^= u32(s32(key) >> 16);
    return key;
}

template<class T>
void Free(T*& memory)
{
    if (memory)
        GNxAllocator->free(memory);
    memory = nullptr;
}
}

// 829b3f80, 829b4018
void PairFlags::Clear()
{
    Free(Next);
    Free(Entries);
    Free(Heads);
    Capacity = Mask = Count = 0;
}

u32 PairFlags::FindIndex(u16 low, u16 high) const
{
    if (!Heads)
        return NONE;
    u32 index = Heads[HashPair(low, high) & Mask];
    while (index != NONE && (Entries[index].Low != low || Entries[index].High != high))
        index = Next[index];
    return index;
}

// 829b4020
const PairFlagsEntry* PairFlags::Find(u16 a, u16 b) const
{
    if (a > b)
        std::swap(a, b);
    const u32 index = FindIndex(a, b);
    return index == NONE ? nullptr : &Entries[index];
}

void PairFlags::Grow()
{
    u32 mask = Count + 1;
    for (u32 shift = 1; shift <= 16; shift *= 2)
        mask |= mask >> shift;
    Capacity = mask + 1;
    Mask = mask;
    Free(Heads);
    Heads = static_cast<u32*>(GNxAllocator->malloc(Capacity * sizeof(u32), 0x10a));
    for (u32 i = 0; i < Capacity; ++i)
        Heads[i] = NONE;
    auto* entries = static_cast<PairFlagsEntry*>(GNxAllocator->malloc(Capacity * sizeof(PairFlagsEntry), 0x10b));
    auto* next = static_cast<u32*>(GNxAllocator->malloc(Capacity * sizeof(u32), 0x10a));
    for (u32 i = 0; i < Count; ++i)
    {
        entries[i] = Entries[i];
        u32& head = Heads[HashPair(entries[i].Low, entries[i].High) & Mask];
        next[i] = head;
        head = i;
    }
    Free(Next);
    Free(Entries);
    Next = next;
    Entries = entries;
}

// 829b4118
void PairFlags::Set(u16 a, u16 b, u32 flags, bool overwrite)
{
    if (a > b)
        std::swap(a, b);
    const u32 found = FindIndex(a, b);
    if (found != NONE)
    {
        if (overwrite)
            Entries[found].Flags = flags;
        return;
    }
    if (Count >= Capacity)
        Grow();
    u32& head = Heads[HashPair(a, b) & Mask];
    Entries[Count] = {a, b, flags};
    Next[Count] = head;
    head = Count++;
}

void PairFlags::Unlink(u32 head, u32 index)
{
    if (Heads[head] == index)
    {
        Heads[head] = Next[index];
        return;
    }
    u32 previous = Heads[head];
    while (Next[previous] != index)
        previous = Next[previous];
    Next[previous] = Next[index];
}

// 829b4510
bool PairFlags::Remove(u16 a, u16 b, u32* flags)
{
    if (a > b)
        std::swap(a, b);
    const u32 index = FindIndex(a, b);
    if (index == NONE)
        return false;
    if (flags)
        *flags = Entries[index].Flags;
    Unlink(HashPair(a, b) & Mask, index);
    // the last entry moves into the hole.
    const u32 last = Count - 1;
    if (last != index)
    {
        const u32 head = HashPair(Entries[last].Low, Entries[last].High) & Mask;
        Unlink(head, last);
        Entries[index] = Entries[last];
        Next[index] = Heads[head];
        Heads[head] = index;
    }
    Count = last;
    return true;
}
