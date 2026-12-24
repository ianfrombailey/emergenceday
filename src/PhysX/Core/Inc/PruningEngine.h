// the trees that the scene queries search. numbers are console offsets.
#pragma once

#include "PruningHandles.h"
#include "CoreArray.h"
#include "NxBoxUtil.h"
#include "NxMath.h"
#include "OpcodeRay.h"
#include "OpcodeVolume.h"
#include "PruningPool.h"

class Pruner;
class ShapeSim;
struct OctreeCell;

constexpr u16 NO_PRUNER_HANDLE = 0xffff;
constexpr u32 PRUNABLE_HIDDEN = 0x1;                     // only found by a cull that asks for it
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
    // brings the box in the pruner up to date.
    const NxBounds3& RefreshBox();
    // false for a flag that only the pruner may change.
    bool SetFlag(u32 flag);
    bool ClearFlag(u32 flag);
    bool ToggleFlag(u32 flag);
    bool SetFlag(u32 flag, bool on) { return on ? SetFlag(flag) : ClearFlag(flag); }    // 829aac40

    ShapeSim* Owner = nullptr;                          // 04
    u32 Flags = 0;                                      // 08
    ShapePrunable* PreviousInCell = nullptr;            // 14: in the octree of the pruner
    ShapePrunable* NextInCell = nullptr;                // 18
    OctreeCell* Cell = nullptr;                         // 1c: null when the octree does not have it
    Pruner* OwnerPruner = nullptr;                      // 20
    u32 GroupBit = 0xffffffff;                          // 24: a query finds the ones in its mask
    u16 Handle = NO_PRUNER_HANDLE;                      // 28: in the pruner, ffff when it is in none
    u8 Type = PRUNING_STATIC;                           // 2a
    u8 Section = PRUNING_COMPOUND_CHILD;                // 2b
};

using PrunedObjects = CoreArray<ShapePrunable*>;

// a query puts the objects in the array, the array is not emptied.
struct PruningQuery
{
    PrunedObjects* Objects = nullptr;
    bool First = false;                                 // one object is enough
    u32 Groups = 0xffffffff;
};

enum PruningCullFlag : u32
{
    PRUNING_CULL_HIDDEN = 1,                            // finds hidden objects too
    PRUNING_CULL_MARK = 2,                              // marks the objects that a plane cuts
};

// a cull with marks sets the lowest bit of the pointers.
inline ShapePrunable* MarkClipped(ShapePrunable* prunable, bool clipped)
{
    return reinterpret_cast<ShapePrunable*>(reinterpret_cast<uintptr_t>(prunable) | uintptr_t(clipped));
}
inline bool IsClipped(const ShapePrunable* prunable) { return reinterpret_cast<uintptr_t>(prunable) & 1; }
inline ShapePrunable* WithoutMark(ShapePrunable* prunable)
{
    return reinterpret_cast<ShapePrunable*>(reinterpret_cast<uintptr_t>(prunable) & ~uintptr_t(1));
}

// what the queries keep between two calls.
struct PruningTemps
{
    PruningTemps() { Sphere.Touched = Bounds.Touched = Box.Touched = Capsule.Touched = &Touched; }
    PruningTemps(const PruningTemps&) = delete;
    PruningTemps& operator=(const PruningTemps&) = delete;

    IceContainer Touched;                               // 00: places in the pool
    Opcode::SphereCache Sphere;                         // 10
    Opcode::BoundsCache Bounds;                         // 2c
    Opcode::BoxCache Box;                               // 50
    Opcode::CapsuleCache Capsule;                       // 98
    PrunedObjects Clipped;                              // c0
    PrunedObjects Inside;                               // d0
};

// false ends the query.
using PruningCallback = bool (*)(ShapePrunable& prunable, void* userData);

// 82a664b8, 82a66550
class Pruner : public CoreObject
{
public:
    Pruner() : Handle(AddPrunerHandle(this)) {}
    Pruner(const Pruner&) = delete;
    Pruner& operator=(const Pruner&) = delete;
    virtual ~Pruner() { RemovePrunerHandle(Handle); }

    virtual bool AddObject(ShapePrunable& prunable) = 0;        // 04: gives the handle
    virtual bool RemoveObject(ShapePrunable& prunable) = 0;     // 08
    virtual bool UpdateObject(ShapePrunable& prunable) = 0;     // 0c
    virtual void Resize(u32 count, bool shrink) {}              // 10
    virtual void OnObjectsUpdated() {}                          // 14: after a step

    virtual bool Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, u32 flags) = 0;                                    // 18
    virtual bool Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, NxReal maxDistance, u32 groups) = 0;          // 1c
    virtual bool Raycast(PruningTemps& temps, const PruningQuery& query, const NxRay& ray, NxReal maxDistance) = 0;                                     // 20
    virtual bool OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule) = 0;                                    // 24
    virtual bool OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box) = 0;                                        // 28
    virtual bool OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds) = 0;                                            // 2c
    virtual bool OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere) = 0;                                             // 30

    // room for new objects.
    void Reserve(u32 count) { Pool.Reserve(count); }

    PruningPool Pool;                                   // 04: the boxes and objects, by their handle
    NxBounds3 WorldBox{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};    // 1c
    u32 Handle;                                         // 34
    u32 ChangeCount = 0;                                // 38
};

// tests a box against the planes in the mask. false when it is behind one, clipped has the planes that cut it.
bool CullBounds(const NxBounds3& bounds, const NxPlane* planes, u32 mask, u32& clipped);

// 82bd3168: computes the box of an object.
extern void (*GPrunableBoxCallback)(ShapeSim* owner, NxBounds3& box);
// 82bd3164: the sphere around an object, for the octree.
extern void (*GPrunableSphereCallback)(ShapeSim* owner, NxSphere& sphere);

class PruningEngine
{
public:
    PruningEngine() = default;
    ~PruningEngine();
    PruningEngine(const PruningEngine&) = delete;
    PruningEngine& operator=(const PruningEngine&) = delete;

    // false when the prunable is in a pruner already or has a wrong type.
    bool Add(ShapePrunable& prunable);
    bool Remove(ShapePrunable& prunable);
    // room for this many objects in every pruner.
    void Resize(u32 count, bool shrink);
    // the shapes without a body and the ones with one, whose pruner has the given type.
    void Reserve(u32 staticCount, u32 dynamicCount, u32 dynamicType);
    void OnObjectsUpdated();

    // these ask the pruners of the types in the mask. the array of a cull is emptied first.
    bool Cull(PruningTemps& temps, PrunedObjects& objects, const NxPlane* planes, u32 count, bool hidden, bool mark, u32 types);
    bool Raycast(PruningTemps& temps, PruningCallback callback, void* userData, const NxRay& ray, u32 types, NxReal maxDistance, u32 groups);
    bool OverlapSphere(PruningTemps& temps, const PruningQuery& query, const NxSphere& sphere, u32 types);
    bool OverlapBounds(PruningTemps& temps, const PruningQuery& query, const NxBounds3& bounds, u32 types);
    bool OverlapBox(PruningTemps& temps, const PruningQuery& query, const Opcode::OrientedBox& box, u32 types);
    bool OverlapCapsule(PruningTemps& temps, const PruningQuery& query, const Opcode::Capsule& capsule, u32 types);

    NxBounds3 WorldBox{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};    // 04
    Pruner* Pruners[PRUNING_TYPE_COUNT] = {};           // 1c: made with their first object

private:
    static Pruner* CreatePruner(u32 type);
};
