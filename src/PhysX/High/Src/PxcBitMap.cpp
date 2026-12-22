#include "PxcBitMap.h"

// 82a6dfd0
PxcBitMap::~PxcBitMap()
{
    PXC_FREE(Map);
}

// 82a6dfe8
void PxcBitMap::Extend(u32 bit)
{
    const u32 word = bit >> 5;
    if (word < WordCount)
        return;
    const u32 count = word + 1;
    u32* map = static_cast<u32*>(PXC_ALLOC(count * sizeof(u32)));
    if (Map)
    {
        std::memcpy(map, Map, WordCount * sizeof(u32));
        PXC_FREE(Map);
    }
    std::memset(map + WordCount, 0, (count - WordCount) * sizeof(u32));
    Map = map;
    WordCount = count;
}

// 82a6e080
void PxcBitMap::Clear()
{
    if (WordCount)
        std::memset(Map, 0, WordCount * sizeof(u32));
}

// 82a63ab8
void PxcBitMap::Reset(u32 bit)
{
    Extend(bit);
    Map[bit >> 5] &= ~(1u << (bit & 31));
}

// 82a6e098
u32 PxcBitMap::FindLast() const
{
    for (u32 word = WordCount; word-- != 0;)
    {
        if (!Map[word])
            continue;
        for (u32 bit = 32; bit-- != 0;)
        {
            if (Map[word] & 1u << bit)
                return word * 32 + bit;
        }
    }
    return 0;
}

// 82a6e108
void PxcBitMap::Combine(const PxcBitMap& other)
{
    if (other.WordCount <= WordCount)
    {
        for (u32 i = 0; i < other.WordCount; ++i)
            Map[i] |= other.Map[i];
        return;
    }
    u32* map = static_cast<u32*>(PXC_ALLOC(other.WordCount * sizeof(u32)));
    u32 i = 0;
    for (; i < WordCount; ++i)
        map[i] = Map[i] | other.Map[i];
    for (; i < other.WordCount; ++i)
        map[i] = other.Map[i];
    if (Map)
        PXC_FREE(Map);
    Map = map;
    WordCount = other.WordCount;
}

// 82a800a8
PxcUnionFind::~PxcUnionFind()
{
    PXC_FREE(Parents);
}

// 82a800c0
void PxcUnionFind::Resize(u32 count)
{
    // it also shrinks once less than half is used.
    if (count > Capacity || count < Capacity >> 1)
    {
        PXC_FREE(Parents);
        Parents = static_cast<u32*>(PXC_ALLOC(count * sizeof(u32)));
        Capacity = count;
    }
    for (u32 i = 0; i < count; ++i)
        Parents[i] = i;
}

// 82a6e228
u32 PxcUnionFind::Find(u32 item)
{
    const u32 parent = Parents[item];
    if (parent != item)
        Parents[item] = Find(parent);
    return Parents[item];
}

// 82a6e288
void PxcUnionFind::Unite(u32 a, u32 b)
{
    const u32 rootA = Find(a);
    const u32 rootB = Find(b);
    if (rootA < rootB)
        Parents[rootB] = rootA;
    else if (rootA > rootB)
        Parents[rootA] = rootB;
}
