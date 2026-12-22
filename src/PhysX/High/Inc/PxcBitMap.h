// growing bit map and the union find of the island builder.
#pragma once

#include "PxcFoundation.h"

class PxcBitMap
{
public:
    PxcBitMap() = default;
    ~PxcBitMap();
    PxcBitMap(const PxcBitMap&) = delete;
    PxcBitMap& operator=(const PxcBitMap&) = delete;

    void Extend(u32 bit);
    void Clear();
    void Combine(const PxcBitMap& other);
    u32 FindLast() const;

    void Set(u32 bit)
    {
        Extend(bit);
        Map[bit >> 5] |= 1u << (bit & 31);
    }
    void Reset(u32 bit);
    bool Test(u32 bit) const { return (bit >> 5) < WordCount && (Map[bit >> 5] & 1u << (bit & 31)) != 0; }
    u32 GetWordCount() const { return WordCount; }

    // walks the set bits upwards. each word is read once, when the walk gets to it.
    class Iterator
    {
    public:
        explicit Iterator(const PxcBitMap& map) : Source(map), Bits(map.WordCount ? map.Map[0] : 0) {}
        // -1 at the end.
        s32 Next()
        {
            for (;;)
            {
                for (; Bits && Bit < 32; ++Bit, Bits >>= 1)
                {
                    if (Bits & 1)
                    {
                        const s32 index = static_cast<s32>(Word * 32 + Bit);
                        ++Bit;
                        Bits >>= 1;
                        return index;
                    }
                }
                if (++Word >= Source.WordCount)
                    return -1;
                Bit = 0;
                Bits = Source.Map[Word];
            }
        }

    private:
        const PxcBitMap& Source;
        u32 Word = 0;
        u32 Bit = 0;
        u32 Bits;
    };

private:
    u32* Map = nullptr;  // 0
    u32 WordCount = 0;   // 4
};

class PxcUnionFind
{
public:
    PxcUnionFind() = default;
    ~PxcUnionFind();
    PxcUnionFind(const PxcUnionFind&) = delete;
    PxcUnionFind& operator=(const PxcUnionFind&) = delete;

    void Resize(u32 count);
    u32 Find(u32 item);
    void Unite(u32 a, u32 b);

private:
    u32* Parents = nullptr;  // 0
    u32 Capacity = 0;        // 4
};
