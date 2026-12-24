#include "ShapeOctree.h"

#include "PruningEngine.h"

#include <algorithm>
#include <cmath>

namespace
{
// the console's 1 / ln 2, a little too large.
constexpr NxReal TO_LOG2 = 1.442695022f;

// the number of cells in all levels above this one.
u32 CellsAbove(u32 level)
{
    const u32 side = 1u << level;
    return (side * side * side - 1) / 7;
}

bool Contains(const NxBounds3& outer, const NxBounds3& inner)
{
    return outer.min.x <= inner.min.x && outer.min.y <= inner.min.y && outer.min.z <= inner.min.z && outer.max.x >= inner.max.x &&
           outer.max.y >= inner.max.y && outer.max.z >= inner.max.z;
}

NxBounds3 SphereBounds(const ShapePrunable& prunable)
{
    NxSphere sphere;
    if (GPrunableSphereCallback)
        GPrunableSphereCallback(prunable.Owner, sphere);
    const NxVec3 reach(sphere.radius, sphere.radius, sphere.radius);
    return {sphere.center - reach, sphere.center + reach};
}
}

// 82a2fd00
bool ShapeOctree::Init(u32 depth, const NxBounds3& bounds)
{
    delete[] Cells;
    Depth = depth;
    CellCount = CellsAbove(depth + 1);
    Bounds = bounds;
    Cells = new OctreeCell[CellCount];
    const NxVec3 extents = (bounds.max - bounds.min) * 0.5f;
    const NxVec3 center = (bounds.max + bounds.min) * 0.5f;
    const NxReal largest = std::max(extents.x, std::max(extents.y, extents.z));
    const NxVec3 half(largest, largest, largest);
    const NxBounds3 cube = {center - half, center + half};
    Size = largest * 2.0f;
    ToOrigin = cube.min * -1.0f;
    InitCell(0, cube);
    // 82a2f850: neighbours overlap, so an object near a border has a cell too.
    for (u32 i = 0; i < CellCount; ++i)
    {
        NxBounds3& box = Cells[i].Bounds;
        const NxVec3 middle = (box.max + box.min) * 0.5f;
        const NxVec3 reach = (box.max - box.min) * 0.5f * 2.0f;
        box = {middle - reach, middle + reach};
    }
    return true;
}

// 82a2f9c0
void ShapeOctree::InitCell(u32 index, const NxBounds3& bounds)
{
    if (index >= CellCount)
        return;
    Cells[index].Bounds = bounds;
    const NxVec3 center = (bounds.max + bounds.min) * 0.5f;
    for (u32 child = 0; child < CHILDREN; ++child)
    {
        NxBounds3 part = bounds;
        (child & 4 ? part.min : part.max).x = center.x;
        (child & 2 ? part.min : part.max).y = center.y;
        (child & 1 ? part.min : part.max).z = center.z;
        InitCell(GetChild(index, child), part);
    }
}

// 82a2ffa0
bool ShapeOctree::Insert(ShapePrunable& prunable, const NxBounds3* box)
{
    const NxBounds3 bounds = box ? *box : SphereBounds(prunable);
    const NxVec3 center = (bounds.max + bounds.min) * 0.5f;
    const NxReal radius = (bounds.max.x - bounds.min.x) * 0.5f;
    prunable.Cell = nullptr;
    prunable.PreviousInCell = prunable.NextInCell = nullptr;
    if (radius > Size * 0.5f || center.x > Bounds.max.x || center.x < Bounds.min.x || center.y > Bounds.max.y || center.y < Bounds.min.y ||
        center.z > Bounds.max.z || center.z < Bounds.min.z)
        return false;

    // the smallest cells that are as large as the object.
    const NxReal ratio = Size / (radius * 2.0f);
    const NxReal wanted = std::log(ratio) * TO_LOG2;
    const u32 level = wanted < static_cast<NxReal>(Depth) ? static_cast<u32>(static_cast<s32>(wanted)) : Depth;
    const NxReal scale = static_cast<NxReal>(1u << level) / Size;
    const u32 x = static_cast<u32>(static_cast<s32>((ToOrigin.x + center.x) * scale));
    const u32 y = static_cast<u32>(static_cast<s32>((ToOrigin.y + center.y) * scale));
    const u32 z = static_cast<u32>(static_cast<s32>((ToOrigin.z + center.z) * scale));
    u32 index = 0;
    for (u32 bit = 0; bit < level; ++bit)
        index |= (z >> bit & 1) << (bit * 3) | (y >> bit & 1) << (bit * 3 + 1) | (x >> bit & 1) << (bit * 3 + 2);
    index += CellsAbove(level);
    for (u32 child = 0; child < CHILDREN; ++child)
    {
        const u32 below = GetChild(index, child);
        if (below < CellCount && Contains(Cells[below].Bounds, bounds))
        {
            index = below;
            break;
        }
    }
    for (u32 i = index; i; i = (i - 1) / CHILDREN)
        ++Cells[i].Count;
    ++Cells[0].Count;

    OctreeCell& cell = Cells[index];
    prunable.Cell = &cell;
    prunable.NextInCell = cell.First;
    if (cell.First)
        cell.First->PreviousInCell = &prunable;
    cell.First = &prunable;
    return true;
}

// 82a2fc40
bool ShapeOctree::Remove(ShapePrunable& prunable)
{
    OctreeCell* cell = prunable.Cell;
    if (!cell)
        return false;
    for (u32 i = static_cast<u32>(cell - Cells); i; i = (i - 1) / CHILDREN)
        --Cells[i].Count;
    --Cells[0].Count;
    if (prunable.PreviousInCell)
        prunable.PreviousInCell->NextInCell = prunable.NextInCell;
    if (prunable.NextInCell)
        prunable.NextInCell->PreviousInCell = prunable.PreviousInCell;
    if (cell->First == &prunable)
        cell->First = prunable.PreviousInCell ? prunable.PreviousInCell : prunable.NextInCell;
    return true;
}

// 82a303f0
bool ShapeOctree::Update(ShapePrunable& prunable)
{
    if (!prunable.Cell)
        return Insert(prunable, nullptr);
    const NxBounds3 bounds = SphereBounds(prunable);
    if (Contains(prunable.Cell->Bounds, bounds))
        return false;
    Remove(prunable);
    return Insert(prunable, &bounds);
}

// 82a67768
void ShapeOctree::Collect(u32 index, CoreArray<ShapePrunable*>& objects) const
{
    if (index >= CellCount || !Cells[index].Count)
        return;
    for (ShapePrunable* prunable = Cells[index].First; prunable; prunable = prunable->NextInCell)
        objects.PushBack(prunable);
    for (u32 child = 0; child < CHILDREN; ++child)
        Collect(GetChild(index, child), objects);
}

// 82a67820
void ShapeOctree::CullCell(u32 index, const NxPlane* planes, u32 mask, CoreArray<ShapePrunable*>& clipped, CoreArray<ShapePrunable*>& inside) const
{
    if (index >= CellCount || !Cells[index].Count || !CullBounds(Cells[index].Bounds, planes, mask, mask))
        return;
    if (!mask)
    {
        Collect(index, inside);
        return;
    }
    for (ShapePrunable* prunable = Cells[index].First; prunable; prunable = prunable->NextInCell)
        clipped.PushBack(prunable);
    for (u32 child = 0; child < CHILDREN; ++child)
        CullCell(GetChild(index, child), planes, mask, clipped, inside);
}

// 82a679f0
void ShapeOctree::Cull(const NxPlane* planes, u32 count, CoreArray<ShapePrunable*>& clipped, CoreArray<ShapePrunable*>& inside) const
{
    CullCell(0, planes, (1u << count) - 1, clipped, inside);
}
