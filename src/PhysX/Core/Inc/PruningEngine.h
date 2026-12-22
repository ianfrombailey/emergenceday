// the trees that the scene queries search. numbers are console offsets.
#pragma once

#include "CoreArray.h"
#include "NxMath.h"

class Pruner;
class ShapeSim;

constexpr u16 NO_PRUNER_HANDLE = 0xffff;
constexpr u32 PRUNABLE_BOUNDS_VALID = 0x2;

enum PruningType : u8
{
    PRUNING_STATIC = 0,                                 // the shapes without a body
    PRUNING_TYPE_COUNT = 4,
};

enum PruningSection : u8
{
    PRUNING_COMPOUND_CHILD = 0,
    PRUNING_SINGLE_SHAPE = 1,
    PRUNING_COMPOUND = 2,
    PRUNING_SECTION_COUNT = 3,
};

// how a shape is known to the scene queries.
struct ShapePrunable
{
    bool SetType(u32 type);
    bool SetSection(u32 section);

    ShapeSim* Owner = nullptr;                          // 04
    u32 Flags = 0;                                      // 08
    Pruner* OwnerPruner = nullptr;                      // 20
    u16 Handle = NO_PRUNER_HANDLE;                      // 28: in the pruner, ffff when it is in none
    u8 Type = PRUNING_STATIC;                           // 2a
    u8 Section = PRUNING_COMPOUND_CHILD;                // 2b
};

class Pruner
{
public:
    virtual ~Pruner() = default;
    virtual bool AddObject(ShapePrunable& prunable) = 0;        // 04: gives the handle
    virtual bool RemoveObject(ShapePrunable& prunable) = 0;     // 08
    virtual bool UpdateObject(ShapePrunable& prunable) = 0;     // 0c
    virtual void Resize(u32 count, bool shrink) = 0;            // 10

    NxBounds3 WorldBox;                                 // 1c
};

class PruningEngine
{
public:
    PruningEngine() = default;
    PruningEngine(const PruningEngine&) = delete;
    PruningEngine& operator=(const PruningEngine&) = delete;

    // false when the prunable is in a pruner already or has a wrong type.
    bool Add(ShapePrunable& prunable);
    bool Remove(ShapePrunable& prunable);
    // room for this many objects in every pruner.
    void Resize(u32 count, bool shrink);

    NxBounds3 WorldBox{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};    // 04
    Pruner* Pruners[PRUNING_TYPE_COUNT] = {};           // 1c: made with their first object

private:
    static Pruner* CreatePruner(u32 type);
};
