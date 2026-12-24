// a loose octree over the shapes. numbers are console offsets.
#pragma once

#include "CoreArray.h"
#include "NxMath.h"

struct ShapePrunable;

struct OctreeCell
{
    NxBounds3 Bounds;                       // 00: twice as large as its part of the space
    u32 Count = 0;                          // 18: objects here and below
    ShapePrunable* First = nullptr;         // 1c
};

// 82a2f990
class ShapeOctree : public CoreObject
{
public:
    static constexpr u32 CHILDREN = 8;

    ShapeOctree() = default;
    ShapeOctree(const ShapeOctree&) = delete;
    ShapeOctree& operator=(const ShapeOctree&) = delete;
    ~ShapeOctree() { delete[] Cells; }      // 82a30540

    bool Init(u32 depth, const NxBounds3& bounds);
    // without a box the sphere of the shape is taken. false when it is too large or outside, no query finds it then.
    bool Insert(ShapePrunable& prunable, const NxBounds3* box);
    bool Remove(ShapePrunable& prunable);
    // false when the shape is still inside its cell.
    bool Update(ShapePrunable& prunable);
    bool IsEmpty() const { return !Cells || !Cells[0].Count; }

    // the shapes in cells that the planes cut, and the ones in cells inside of all of them.
    void Cull(const NxPlane* planes, u32 count, CoreArray<ShapePrunable*>& clipped, CoreArray<ShapePrunable*>& inside) const;

    const OctreeCell* GetCell(u32 index) const { return index < CellCount ? Cells + index : nullptr; }
    static u32 GetChild(u32 cell, u32 child) { return cell * CHILDREN + child + 1; }

private:
    void InitCell(u32 index, const NxBounds3& bounds);
    void Collect(u32 index, CoreArray<ShapePrunable*>& objects) const;
    void CullCell(u32 index, const NxPlane* planes, u32 mask, CoreArray<ShapePrunable*>& clipped, CoreArray<ShapePrunable*>& inside) const;

    NxBounds3 Bounds;                       // 00
    NxVec3 ToOrigin;                        // 18: moves the corner of the cube to zero
    NxReal Size = 0.0f;                     // 24: of the cube. the console has the sizes of eight levels, only the first is read
    u32 Depth = 0;                          // 44
    u32 CellCount = 0;                      // 48
    OctreeCell* Cells = nullptr;            // 4c
};
