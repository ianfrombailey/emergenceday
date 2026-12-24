// the shapes of the low level. a shape is the geometry, an instance puts it on an atom. numbers are console slots.
#pragma once

#include "PxdAtom.h"

enum PxdShapeType
{
    PXD_SHAPE_SPHERE = 1,
    PXD_SHAPE_PLANE = 2,
    PXD_SHAPE_CAPSULE = 3,
    PXD_SHAPE_BOX = 5,
    PXD_SHAPE_CONVEX = 6,
    PXD_SHAPE_MESH = 7,
    PXD_SHAPE_HEIGHT_FIELD = 8,
    PXD_SHAPE_INSTANCE = 10,
};

enum PxdShapeFloat
{
    PXD_SHAPE_RADIUS = 0,
    PXD_SHAPE_HALF_HEIGHT = 1,
    PXD_SHAPE_ROW_SCALE = 10,
    PXD_SHAPE_COLUMN_SCALE = 11,
    PXD_SHAPE_HEIGHT_SCALE = 12,
    PXD_SHAPE_FLOAT_13 = 13,
    PXD_SHAPE_FLOAT_14 = 14,
};

enum PxdShapeInt
{
    PXD_SHAPE_INT_6 = 6,
    PXD_SHAPE_INT_7 = 7,
    PXD_SHAPE_INT_8 = 8,
    PXD_SHAPE_HEIGHT_FIELD_FLAGS = 15,
    PXD_SHAPE_HOLE_MATERIAL = 16,
    PXD_SHAPE_SMOOTH_SPHERE = 17,
};

enum PxdHeightFieldFlag
{
    PXD_HEIGHT_FIELD_NO_BOUNDARY_EDGES = 1,
    PXD_HEIGHT_FIELD_SMOOTH_SPHERE = 2,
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
    const void* mesh = nullptr;         // 08: the simulation mesh of a convex or triangle mesh shape
    bool smoothSphereCollisions = false;    // 0c
    PxdHandle atom = 0;                 // 08: none for a shape that never moves
    PxdHandle shape = 0;                // 0c
    PxdAtomPose pose;                   // 10
    u32 pageTriangleCount = 0;          // 2c: only for a page of a mesh
    const void* pageTriangles = nullptr;    // 30
    u32 rows = 0, columns = 0;          // 08, 0c: a height field
    u32 sampleStride = 0;               // 10
    const void* samples = nullptr;      // 14
    NxReal rowScale = 0.0f, columnScale = 0.0f, heightScale = 0.0f;     // 18, 1c, 20
    NxReal verticalExtent = 0.0f;       // 24
    u32 heightFieldFlags = 0;           // 28
    u32 holeMaterial = 0;               // 2c
    NxReal convexEdgeThreshold = 0.0f;  // 30
};

class PxdShape
{
public:
    virtual void SetRadius(NxReal radius) = 0;          // 00
    virtual void SetHalfHeight(NxReal halfHeight) = 0;  // 08
    virtual void SetExtents(const NxVec3& extents) = 0; // 10
    virtual void SetSmoothSphere(bool smooth) = 0;      // 20
    virtual void SetInt6(u32 value) = 0;                // 54
    virtual void SetInt7(u32 value) = 0;                // 58
    virtual void SetInt8(u32 value) = 0;                // 5c
    virtual void SetRowScale(NxReal value) = 0;          // 64
    virtual void SetColumnScale(NxReal value) = 0;          // 68
    virtual void SetHeightScale(NxReal value) = 0;          // 6c
    virtual void SetFloat13(NxReal value) = 0;          // 70
    virtual void SetHeightFieldFlags(u32 flags) = 0;    // 74
    virtual void SetHoleMaterial(u32 material) = 0;     // 78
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
void PxdShapeSetInt(PxdHandle shape, int parameter, u32 value);
void PxdShapeSetVec(PxdHandle shape, int parameter, const NxVec3& value);
void PxdShapeSetPose(PxdHandle instance, const PxdAtomPose& pose);
