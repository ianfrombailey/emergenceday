// shape descriptors. the numbers are console offsets, defaults that no asm confirms are marked as such.
#pragma once

#include "NxJointDescs.h"

class NxConvexMesh;
class NxHeightField;
class NxTriangleMesh;
class NpCCDSkeleton;

enum NxShapeType : u32
{
    NX_SHAPE_PLANE = 0,
    NX_SHAPE_SPHERE = 1,
    NX_SHAPE_BOX = 2,
    NX_SHAPE_CAPSULE = 3,
    NX_SHAPE_WHEEL = 4,
    NX_SHAPE_CONVEX = 5,
    NX_SHAPE_MESH = 6,
    NX_SHAPE_HEIGHTFIELD = 7,
    NX_SHAPE_COMPOUND = 9,
};

enum NxShapeFlag : u32
{
    NX_TRIGGER_ON_ENTER = 1,
    NX_TRIGGER_ON_LEAVE = 2,
    NX_TRIGGER_ON_STAY = 4,
    NX_TRIGGER_ENABLE = 7,
    NX_SF_VISUALIZATION = 8,
};

struct NxGroupsMask
{
    u32 bits0 = 0;
    u32 bits1 = 0;
    u32 bits2 = 0;
    u32 bits3 = 0;
};

// 82957ee8 sets the defaults (in the copy for planes).
struct NxShapeDesc
{
    explicit NxShapeDesc(NxShapeType inType) : type(inType) {}
    virtual ~NxShapeDesc() = default;
    // 82413310: what every shape has to keep to.
    virtual bool isValid() const;

    NxShapeType type;                       // 04
    NxMat34 localPose;                      // 08
    u32 shapeFlags = NX_SF_VISUALIZATION;   // 38
    u16 group = 0;                          // 3c
    u16 materialIndex = 0;                  // 3e
    NpCCDSkeleton* ccdSkeleton = nullptr;   // 40
    NxReal density = 1.0f;                  // 44
    NxReal mass = -1.0f;                    // 48
    NxReal skinWidth = -1.0f;               // 4c: negative means the sdk's NX_SKIN_WIDTH
    void* userData = nullptr;               // 50
    const char* name = nullptr;             // 54
    NxGroupsMask groupsMask;                // 58
};

struct NxPlaneShapeDesc : NxShapeDesc
{
    NxPlaneShapeDesc() : NxShapeDesc(NX_SHAPE_PLANE) {}
    bool isValid() const override;

    NxVec3 normal{0.0f, 1.0f, 0.0f};        // 68
    NxReal d = 0.0f;                        // 74: points on the plane have normal.p = d
};

struct NxSphereShapeDesc : NxShapeDesc
{
    NxSphereShapeDesc() : NxShapeDesc(NX_SHAPE_SPHERE) {}
    bool isValid() const override;          // 82413b88
    NxReal radius = 0.0f;                   // 68
};

struct NxBoxShapeDesc : NxShapeDesc
{
    NxBoxShapeDesc() : NxShapeDesc(NX_SHAPE_BOX) {}
    bool isValid() const override;          // 82570a30
    NxVec3 dimensions;                      // 68: half sides
};

struct NxCapsuleShapeDesc : NxShapeDesc
{
    NxCapsuleShapeDesc() : NxShapeDesc(NX_SHAPE_CAPSULE) {}
    bool isValid() const override;          // 82570dc8
    NxReal radius = 0.0f;                   // 68
    NxReal height = 0.0f;                   // 6c
    u32 flags = 0;                          // 70
};

struct NxConvexShapeDesc : NxShapeDesc
{
    NxConvexShapeDesc() : NxShapeDesc(NX_SHAPE_CONVEX) {} // 825710d0
    bool isValid() const override { return meshData && NxShapeDesc::isValid(); } // 82413eb8
    NxConvexMesh* meshData = nullptr;       // 68
    u32 meshFlags = 0;                      // 6c
};

struct NxTriangleMeshShapeDesc : NxShapeDesc
{
    NxTriangleMeshShapeDesc() : NxShapeDesc(NX_SHAPE_MESH) {} // 82413e20
    bool isValid() const override { return meshData && NxShapeDesc::isValid(); } // 82413eb8
    NxTriangleMesh* meshData = nullptr;     // 68
    u32 meshFlags = 0;                      // 6c
    u32 meshPagingMode = 0;                 // 70
};

struct NxHeightFieldShapeDesc : NxShapeDesc
{
    NxHeightFieldShapeDesc() : NxShapeDesc(NX_SHAPE_HEIGHTFIELD) {}
    NxHeightField* heightField = nullptr;   // 68
    NxReal heightScale = 1.0f;              // 6c
    NxReal rowScale = 1.0f;                 // 70
    NxReal columnScale = 1.0f;              // 74
    u16 materialIndexHighBits = 0;          // 78
    u16 holeMaterial = 0;                   // 7a
    u32 meshFlags = 0;                      // 7c
};

// 14 bytes of data behind a vtable.
struct NxTireFunctionDesc
{
    bool isValid() const;                   // 82478a38

    NxReal extremumSlip = 1.0f;             // 04
    NxReal extremumValue = 0.02f;           // 08
    NxReal asymptoteSlip = 2.0f;            // 0c
    NxReal asymptoteValue = 0.01f;          // 10
    NxReal stiffnessFactor = 1000000.0f;    // 14
};

struct NxWheelShapeDesc : NxShapeDesc
{
    NxWheelShapeDesc() : NxShapeDesc(NX_SHAPE_WHEEL) {}
    bool isValid() const override;                      // 82478ba0
    NxReal radius = 1.0f;                               // 68
    NxReal suspensionTravel = 1.0f;                     // 6c
    NxSpringDesc suspension{1.0f, 0.0f, 0.0f};          // 70
    NxTireFunctionDesc longitudalTireForceFunction;     // 7c
    NxTireFunctionDesc lateralTireForceFunction;        // 94
    NxReal inverseWheelMass = 1.0f;                     // ac
    u32 wheelFlags = 0;                                 // b0
    NxReal motorTorque = 0.0f;                          // b4
    NxReal brakeTorque = 0.0f;                          // b8
    NxReal steerAngle = 0.0f;                           // bc
};
