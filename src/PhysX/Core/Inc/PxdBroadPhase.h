// the low level broad phase as the core sees it. numbers are console slots.
#pragma once

#include "PxdConstraint.h"

enum PxdEntityType
{
    PXD_ENTITY_BOX = 1,
    PXD_ENTITY_SHAPE = 3,
};

// 829f4fa8 clears it.
struct PxdBroadPhaseEntityDesc
{
    u32 type = 0;                       // 00: PxdEntityType
    u32 group = 0;                      // 04
    void* owner = nullptr;              // 08: comes back in the overlaps
    // the center or the shape is at 0c, only one of them is used.
    NxVec3 center;                      // 0c
    NxVec3 extents;                     // 18
    PxdHandle shape = 0;
};

struct PxdOverlap
{
    PxdHandle entity[2];
    void* owner[2];
};

enum PxdBroadPhaseVector
{
    PXD_ENTITY_CENTER,
    PXD_ENTITY_EXTENTS,
};

enum PxdBroadPhaseList
{
    PXD_NEW_OVERLAP_COUNT = 4,
    PXD_NEW_OVERLAPS = 5,
    PXD_LOST_OVERLAP_COUNT = 6,
    PXD_LOST_OVERLAPS = 7,
};

class PxdBroadPhaseEntity
{
public:
    virtual void SetCenter(const NxVec3& center) = 0;           // 04
    virtual void SetExtents(const NxVec3& extents) = 0;         // 0c
    virtual PxdHandle GetHandle() const = 0;                    // 28
    virtual void Release() = 0;                                 // 2c

protected:
    ~PxdBroadPhaseEntity() = default;
};

class PxdOverlapSource
{
public:
    virtual u32 GetNewOverlapCount() = 0;                       // 00
    virtual u32 GetLostOverlapCount() = 0;                      // 04
    virtual void* GetNewOverlaps(PxdOverlap* overlaps) = 0;     // 08
    virtual void* GetLostOverlaps(PxdOverlap* overlaps) = 0;    // 0c

protected:
    ~PxdOverlapSource() = default;
};

class PxdAtom;
struct PxdAtomDesc;
class PxdShape;
class PxdShapeInstance;
struct PxdShapeDesc;

class PxdContextObject
{
public:
    virtual PxdShape* CreateShape(const PxdShapeDesc& desc) = 0;                            // 00
    virtual PxdShapeInstance* CreateShapeInstance(const PxdShapeDesc& desc) = 0;            // 04
    virtual PxdAtom* CreateAtom(const PxdAtomDesc& desc) = 0;                               // 08
    virtual PxdBroadPhaseEntity* CreateEntity(const PxdBroadPhaseEntityDesc& desc) = 0;     // 0c
    virtual PxdShape* GetShape(PxdHandle handle) = 0;                                       // 20
    virtual PxdShapeInstance* GetShapeInstance(PxdHandle handle) = 0;                       // 24
    virtual PxdAtom* GetAtom(PxdHandle handle) = 0;                                         // 28
    virtual PxdBroadPhaseEntity* GetEntity(PxdHandle handle) = 0;                           // 2c
    virtual PxdOverlapSource* GetOverlapSource() = 0;                                       // 48
    // starts the update and gives the handle of its task.
    virtual PxdHandle UpdateBroadPhase() = 0;                                               // 58

protected:
    ~PxdContextObject() = default;
};

// 82bd3190: a handle has the number of its context in the top six bits. the console has no bounds check.
constexpr u32 PXD_MAX_CONTEXTS = 64;
extern PxdContextObject* GPxdContexts[PXD_MAX_CONTEXTS];
PxdContextObject* PxdGetContext(PxdHandle context);
PxdContextObject* PxdGetContextOf(PxdHandle object);

PxdHandle PxdBroadPhaseEntityCreate(PxdHandle context, const PxdBroadPhaseEntityDesc& desc);
void PxdBroadPhaseEntityRelease(PxdHandle entity);
void PxdBroadPhaseEntitySetVec3(PxdHandle entity, int parameter, const NxVec3& value);
PxdHandle PxdBroadPhaseUpdate(PxdHandle context);
u32 PxdBroadPhaseGetOverlapCount(PxdHandle context, int list);
void* PxdBroadPhaseGetOverlaps(PxdHandle context, int list, PxdOverlap* overlaps);

void PxdReportError(int level, const char* format, ...);        // 829aa1f0
