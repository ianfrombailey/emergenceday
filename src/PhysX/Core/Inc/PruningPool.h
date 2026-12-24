// the objects of a pruner with their boxes, sorted by section. numbers are console offsets.
#pragma once

#include "NxMath.h"

struct ShapePrunable;

// 82a35b80, 82a35ba8
class PruningPool
{
public:
    PruningPool() = default;
    PruningPool(const PruningPool&) = delete;
    PruningPool& operator=(const PruningPool&) = delete;
    ~PruningPool() { Release(); }

    bool Add(ShapePrunable& prunable);
    void Remove(ShapePrunable& prunable);
    // new empty arrays. the console counts all their places as taken.
    bool Reserve(u32 count);

    // the compounds in the last section are not found by queries, only their children.
    u32 GetQueryCount() const { return SectionCounts[0] + SectionCounts[1]; }
    ShapePrunable* GetObject(u32 index) const { return Objects[index]; }
    NxBounds3& GetBox(u32 index) const { return Boxes[index]; }
    NxBounds3* GetBoxes() const { return Boxes; }

private:
    bool Grow();
    void Release();
    void Move(u32 from, u32 to);
    void Put(u32 index, ShapePrunable& prunable);

    u32 SectionCounts[3] = {};              // 00
    u16 Count = 0;                          // 0c
    u16 Capacity = 0;                       // 0e
    NxBounds3* Boxes = nullptr;             // 10
    ShapePrunable** Objects = nullptr;      // 14
};
