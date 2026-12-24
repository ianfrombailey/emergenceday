// a hash grid over boxes, for the vertices of all cloths of a scene and for the triangles of one cloth.
#pragma once

#include "CoreArray.h"
#include "NxMath.h"

#include <vector>

struct ClothHashItem
{
    u32 Cloth;
    u32 Index;

    bool operator==(const ClothHashItem& other) const { return Cloth == other.Cloth && Index == other.Index; }
    bool operator<(const ClothHashItem& other) const { return Cloth != other.Cloth ? Cloth < other.Cloth : Index < other.Index; }
};

struct ClothHashEntry
{
    ClothHashItem Item;                                 // 00
    s32 Next;                                           // 08
};

class ClothHash
{
public:
    static constexpr u32 BUCKET_COUNT = 17011;

    ClothHash();                                        // 82a40170
    ~ClothHash() = default;                             // 82a400f0
    // the buckets are not touched, their old stamp makes them empty.
    void Reset();                                       // 82a40150
    void Add(const NxBounds3& bounds, const ClothHashItem& item);   // 82a401d0

    // items of all cells that the bounds touch, one can be there more than once. a negative limit is none.
    void Find(const NxBounds3& bounds, std::vector<ClothHashItem>& items, s32 limit) const;     // 82a40570

    s32 ToCell(NxReal value) const;
    static u32 GetBucket(s32 x, s32 y, s32 z);
    // the first entry of a cell, -1 for none.
    s32 GetFirst(s32 x, s32 y, s32 z) const;

    NxReal CellSize = 0.25f;                            // 00
    NxReal InverseCellSize = 4.0f;                      // 04
    u32 Stamp = 1;                                      // 08

    struct Bucket
    {
        s32 First = -1;
        u32 Stamp = 0;
    };
    Bucket Buckets[BUCKET_COUNT];                       // 0c
    CoreArray<ClothHashEntry> Entries;                  // 213a4
};
