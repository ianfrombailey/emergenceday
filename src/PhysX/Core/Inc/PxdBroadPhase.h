// the low level broad phase as the core sees it. numbers are console slots.
#pragma once

#include "PxdConstraint.h"
#include "PxdTaskCallback.h"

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

class PxdContact;
class PxdConstraint;
class PxdContactPoint;
class PxdJointAxes;
class PxdTask;
struct PxdConstraintDesc;
struct PxdContactDesc;
struct PxdContactPointDesc;
struct PxdJointDesc;
struct PxdTouch;

class PxdContextObject
{
public:
    virtual PxdShape* CreateShape(const PxdShapeDesc& desc) = 0;                            // 00
    virtual PxdShapeInstance* CreateShapeInstance(const PxdShapeDesc& desc) = 0;            // 04
    virtual PxdAtom* CreateAtom(const PxdAtomDesc& desc) = 0;                               // 08
    virtual PxdBroadPhaseEntity* CreateEntity(const PxdBroadPhaseEntityDesc& desc) = 0;     // 0c
    virtual PxdContact* CreateContact(const PxdContactDesc& desc) = 0;                      // 10
    virtual PxdConstraint* CreateConstraint(const PxdConstraintDesc& desc) = 0;             // 14
    virtual PxdContactPoint* CreateContactPoint(const PxdContactPointDesc& desc) = 0;       // 18
    virtual PxdJointAxes* CreateJointAxes(const PxdJointDesc& desc) = 0;                    // 1c
    virtual PxdShape* GetShape(PxdHandle handle) = 0;                                       // 20
    virtual PxdShapeInstance* GetShapeInstance(PxdHandle handle) = 0;                       // 24
    virtual PxdAtom* GetAtom(PxdHandle handle) = 0;                                         // 28
    virtual PxdBroadPhaseEntity* GetEntity(PxdHandle handle) = 0;                           // 2c
    virtual PxdContact* GetContact(PxdHandle handle) = 0;                                   // 30
    virtual PxdConstraint* GetConstraint(PxdHandle handle) = 0;                             // 34
    virtual PxdContactPoint* GetContactPoint(PxdHandle handle) = 0;                         // 38
    virtual PxdJointAxes* GetJointAxes(PxdHandle handle) = 0;                               // 3c
    virtual PxdHandle GetHandle() = 0;                                                      // 40
    virtual void Destroy() = 0;                                                             // 44
    virtual PxdOverlapSource* GetOverlapSource() = 0;                                       // 48
    virtual void SetBounceThreshold(NxReal threshold) = 0;                                  // 50
    virtual PxdTask* GetTask(PxdHandle handle) = 0;                                         // 54
    // starts the update and gives the handle of its task.
    virtual PxdHandle UpdateBroadPhase() = 0;                                               // 58
    virtual PxdHandle UpdateContacts(NxReal timeStep) = 0;                                  // 5c
    virtual PxdHandle UpdateDynamics(NxReal timeStep) = 0;                                  // 60
    virtual void SetSubTaskCallback(PxdTaskCallback callback, void* user) = 0;              // 64
    virtual void GetTouchCounts(int& began, int& ended) = 0;                                // 68
    virtual void GetTouches(PxdTouch* began, PxdTouch* ended) = 0;                          // 6c

protected:
    ~PxdContextObject() = default;
};

// 82bd3190: a handle has the number of its context in the top six bits. the console has no bounds check.
constexpr u32 PXD_MAX_CONTEXTS = 64;
extern PxdContextObject* GPxdContexts[PXD_MAX_CONTEXTS];
PxdContextObject* PxdGetContext(PxdHandle context);
PxdContextObject* PxdGetContextOf(PxdHandle object);
// 82a65dc8: a context of the low level with that number.
PxdContextObject* MakePxdContext(u32 index);
// takes a free number for the context. null when there is none, or for a type other than 0.
PxdContextObject* PxdCreateContextObject(int type);
void PxdReleaseContextObject(PxdContextObject* context);

PxdHandle PxdBroadPhaseEntityCreate(PxdHandle context, const PxdBroadPhaseEntityDesc& desc);
void PxdBroadPhaseEntityRelease(PxdHandle entity);
void PxdBroadPhaseEntitySetVec3(PxdHandle entity, int parameter, const NxVec3& value);
PxdHandle PxdBroadPhaseUpdate(PxdHandle context);
u32 PxdBroadPhaseGetOverlapCount(PxdHandle context, int list);
void* PxdBroadPhaseGetOverlaps(PxdHandle context, int list, PxdOverlap* overlaps);

// 82bd315c: gets the finished text of each error.
using PxdErrorCallback = void (*)(int level, const char* message);
extern PxdErrorCallback GPxdErrorCallback;
struct PxdCallbacks
{
    void* (*Allocate)(size_t size, const char* file, int line) = nullptr;   // 00
    void (*Free)(void* memory, const char* file, int line) = nullptr;       // 04
    PxdErrorCallback Error = nullptr;                                       // 08
    // stored and never called by the low level.
    void* (*AllocateDebug)(size_t size, const char* file, int line) = nullptr;  // 0c
    void (*FreeDebug)(void* memory, const char* file, int line) = nullptr;      // 10
};
void PxdSetErrorCallback(PxdErrorCallback callback);            // 829aa1e0
void PxdSetCallbacks(const PxdCallbacks& callbacks);            // 8298c2a8
void PxdReportError(int level, const char* format, ...);        // 829aa1f0
