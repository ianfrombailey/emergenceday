// the shapes of the low level. a shape is the geometry, an instance puts it on an atom. numbers are console slots.
#pragma once

#include "PxdAtom.h"

enum PxdShapeType
{
    PXD_SHAPE_SPHERE = 1,
    PXD_SHAPE_PLANE = 2,
    PXD_SHAPE_CAPSULE = 3,
    PXD_SHAPE_BOX = 5,
    PXD_SHAPE_INSTANCE = 10,
};

enum PxdShapeFloat
{
    PXD_SHAPE_RADIUS = 0,
    PXD_SHAPE_HALF_HEIGHT = 1,
    PXD_SHAPE_FLOAT_10 = 10,
    PXD_SHAPE_FLOAT_11 = 11,
    PXD_SHAPE_FLOAT_12 = 12,
    PXD_SHAPE_FLOAT_13 = 13,
    PXD_SHAPE_FLOAT_14 = 14,
};

enum PxdShapeVector
{
    PXD_SHAPE_EXTENTS = 1,
};

// 82a40de0 is its empty constructor. the console keeps the kinds in one union behind the type.
struct PxdShapeDesc
{
    u32 type = 0;                       // 00
    NxReal radius = 0.0f;               // 08
    NxReal halfHeight = 0.0f;           // 0c
    NxVec3 extents;                     // 08
    PxdHandle atom = 0;                 // 08: none for a shape that never moves
    PxdHandle shape = 0;                // 0c
    PxdAtomPose pose;                   // 10
};

class PxdShape
{
public:
    virtual void SetRadius(NxReal radius) = 0;          // 00
    virtual void SetHalfHeight(NxReal halfHeight) = 0;  // 08
    virtual void SetExtents(const NxVec3& extents) = 0; // 10
    virtual void SetFloat10(NxReal value) = 0;          // 64
    virtual void SetFloat11(NxReal value) = 0;          // 68
    virtual void SetFloat12(NxReal value) = 0;          // 6c
    virtual void SetFloat13(NxReal value) = 0;          // 70
    virtual void SetFloat14(NxReal value) = 0;          // 7c
    virtual PxdHandle GetHandle() const = 0;            // 8c
    virtual void Release() = 0;                         // 90

protected:
    ~PxdShape() = default;
};

class PxdShapeInstance
{
public:
    virtual void SetPose(const PxdAtomPose& pose) = 0;  // 00
    virtual PxdHandle GetHandle() const = 0;            // 1c
    virtual void Release() = 0;                         // 20

protected:
    ~PxdShapeInstance() = default;
};

PxdHandle PxdShapeCreate(PxdHandle context, const PxdShapeDesc& desc);
// takes shapes and instances.
void PxdShapeRelease(PxdHandle shape);
void PxdShapeSetFloat(PxdHandle shape, int parameter, NxReal value);
void PxdShapeSetVec(PxdHandle shape, int parameter, const NxVec3& value);
void PxdShapeSetPose(PxdHandle instance, const PxdAtomPose& pose);
