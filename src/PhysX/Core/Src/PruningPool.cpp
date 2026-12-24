#include "PruningPool.h"

#include "PruningEngine.h"

#include <algorithm>

namespace
{
constexpr u32 MAX_CAPACITY = 0xffff;
constexpr u32 FIRST_CAPACITY = 4;
constexpr int BOXES_ALLOCATION = 0x3b;
constexpr int OBJECTS_ALLOCATION = 0x3c;
}

void PruningPool::Release()
{
    if (Boxes)
        GNxAllocator->free(Boxes);
    if (Objects)
        GNxAllocator->free(Objects);
    Boxes = nullptr;
    Objects = nullptr;
}

// 82a35c30
bool PruningPool::Reserve(u32 count)
{
    if (!count)
        return false;
    Release();
    Count = Capacity = static_cast<u16>(count);
    Boxes = static_cast<NxBounds3*>(GNxAllocator->malloc(count * sizeof(NxBounds3), BOXES_ALLOCATION));
    if (!Boxes)
        return false;
    Objects = static_cast<ShapePrunable**>(GNxAllocator->malloc(count * sizeof(ShapePrunable*), OBJECTS_ALLOCATION));
    return Objects != nullptr;
}

// 82a35d20
bool PruningPool::Grow()
{
    if (Count != Capacity)
        return true;
    if (Capacity == MAX_CAPACITY)
        return false;
    Capacity = static_cast<u16>(Capacity ? std::min(Capacity * 2u, MAX_CAPACITY) : FIRST_CAPACITY);
    auto* boxes = static_cast<NxBounds3*>(GNxAllocator->malloc(Capacity * sizeof(NxBounds3), BOXES_ALLOCATION));
    if (!boxes)
        return false;
    auto** objects = static_cast<ShapePrunable**>(GNxAllocator->malloc(Capacity * sizeof(ShapePrunable*), OBJECTS_ALLOCATION));
    if (!objects)
        return false;
    std::copy_n(Boxes, Boxes ? Count : 0, boxes);
    std::copy_n(Objects, Objects ? Count : 0, objects);
    Release();
    Boxes = boxes;
    Objects = objects;
    return true;
}

void PruningPool::Move(u32 from, u32 to)
{
    if (from == to)
        return;
    Boxes[to] = Boxes[from];
    Objects[to] = Objects[from];
    Objects[to]->Handle = static_cast<u16>(to);
}

void PruningPool::Put(u32 index, ShapePrunable& prunable)
{
    Boxes[index] = {{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};
    Objects[index] = &prunable;
    prunable.Handle = static_cast<u16>(index);
}

// 82a35e88: the first object of each later section makes room by moving to its end.
bool PruningPool::Add(ShapePrunable& prunable)
{
    if (!Grow())
        return false;
    const u32 lastSection = SectionCounts[0] + SectionCounts[1];
    u32 index = Count;
    if (prunable.Section == PRUNING_COMPOUND_CHILD || prunable.Section == PRUNING_SINGLE_SHAPE)
    {
        index = lastSection;
        if (SectionCounts[PRUNING_COMPOUND])
            Move(index, Count);
    }
    if (prunable.Section == PRUNING_COMPOUND_CHILD)
    {
        index = SectionCounts[0];
        if (SectionCounts[PRUNING_SINGLE_SHAPE])
            Move(index, lastSection);
    }
    Put(index, prunable);
    ++SectionCounts[std::min<u32>(prunable.Section, PRUNING_COMPOUND)];
    ++Count;
    return true;
}

// 82a36170: the last object of the section fills the gap, then the last of each later section moves up.
void PruningPool::Remove(ShapePrunable& prunable)
{
    --Count;
    const u32 section = std::min<u32>(prunable.Section, PRUNING_COMPOUND);
    u32 gap = prunable.Handle;
    u32 end = 0;
    for (u32 i = 0; i < PRUNING_SECTION_COUNT; ++i)
    {
        end += SectionCounts[i];
        if (i < section)
            continue;
        Move(end - 1, gap);
        gap = end - 1;
    }
    --SectionCounts[section];
    prunable.Handle = NO_PRUNER_HANDLE;
}
