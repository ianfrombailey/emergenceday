// the simulation side of a shape. the api shapes (Np*Shape) hold one and forward to it.
// the numbers are the console vtable offsets, every type adds its own functions behind the shared ones.
#pragma once

#include "NxShapeDescs.h"

class CCDSkeleton;
class ConvexMesh;
class NpShape;
class NxShape;
class ShapeSim;
class CoreTriangleMesh;
struct NxRay;
struct NxTriangle;
struct NxRaycastHit;
struct NxWheelContactData;
struct NxInertiaTensor;
template<class T> class NxUserEntityReport;

class Shape
{
public:
    // takes the shape out of its actor and the scene and deletes it.
    virtual void ReleaseShape() = 0;                                                    // 00
    virtual NxShapeType GetType() const = 0;                                            // 04
    // the shared part of the same api shape.
    virtual NpShape* GetNpShape() const = 0;                                            // 10
    // the api shapes of the whole actor. a single shape has an array of one.
    virtual NxShape* const* GetNxShapes() const = 0;                                    // 14
    virtual NxShape* GetNxShape() const = 0;                                            // 18
    virtual void GetWorldSphere(NxSphere& sphere) const = 0;                            // 20
    virtual void SetMaterial(u16 material) = 0;                                         // 24
    virtual u16 GetMaterial() const = 0;                                                // 28
    virtual NxVec3 GetLocalPosition() const = 0;                                        // 2c
    virtual NxQuat GetLocalOrientation() const = 0;                                     // 30
    virtual void SetLocalPosition(const NxVec3& position) = 0;                          // 34
    virtual void SetLocalOrientation(const NxQuat& orientation) = 0;                    // 38
    virtual void SetLocalPose(const NxVec3& position, const NxQuat& orientation) = 0;   // 3c
    virtual void SetFlags(u32 flags) = 0;                                               // 40
    virtual u32 GetFlags() const = 0;                                                   // 44
    virtual void SetSkinWidth(NxReal skinWidth) = 0;                                    // 48
    virtual NxReal GetSkinWidth() const = 0;                                            // 4c
    virtual void SetGroup(u16 group) = 0;                                               // 50
    virtual u16 GetGroup() const = 0;                                                   // 54
    virtual void SetGroupsMask(const NxGroupsMask& mask) = 0;                           // 58
    virtual NxGroupsMask GetGroupsMask() const = 0;                                     // 5c
    virtual void SetActorFlags(u32 flags) = 0;                                          // 60
    virtual void SetActorGroup(u16 group) = 0;                                          // 64
    virtual void GetWorldBounds(NxBounds3& bounds) const = 0;                           // 6c
    virtual bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit,
                         bool firstHit) const = 0;                                      // 70
    virtual bool CheckOverlapSphere(const NxSphere& sphere) const = 0;                  // 74
    virtual bool CheckOverlapOBB(const NxBox& box) const = 0;                           // 78
    virtual bool CheckOverlapAABB(const NxBounds3& bounds) const = 0;                   // 7c
    virtual bool CheckOverlapCapsule(const NxCapsule& capsule) const = 0;               // 80
    virtual void SetCCDSkeleton(CCDSkeleton* skeleton) = 0;                             // 84
    virtual CCDSkeleton* GetCCDSkeleton() const = 0;                                    // 88
    // port: the other half of the same object, without a search through its bases
    virtual ShapeSim* GetSim() = 0;

protected:
    ~Shape() = default;
};

// NX_SHAPE_COMPOUND: an actor with more than one shape has this one around them.
class CompoundShape : public Shape
{
public:
    virtual Shape* const* GetShapes() const = 0;                                        // 1b4
    virtual void AddShape(Shape* shape) = 0;                                            // 1c0
    virtual u32 GetShapeCount() const = 0;                                              // 1bc
};

class PlaneShape : public Shape
{
public:
    virtual NxPlane GetPlane() const = 0;                                               // b0
    virtual void SetPlane(const NxPlane& plane) = 0;                                    // b4
};

class SphereShape : public Shape
{
public:
    virtual void SetRadius(NxReal radius) = 0;                                          // 94
    virtual NxReal GetRadius() const = 0;                                               // 9c
};

class BoxShape : public Shape
{
public:
    virtual void SetDimensions(const NxVec3& dimensions) = 0;                           // 8c
    virtual NxVec3 GetDimensions() const = 0;                                           // 90
};

class CapsuleShape : public Shape
{
public:
    virtual void SetRadius(NxReal radius) = 0;                                          // 94
    virtual void SetHeight(NxReal height) = 0;                                          // 98
    virtual NxReal GetRadius() const = 0;                                               // 9c
    virtual NxReal GetHeight() const = 0;                                               // a0
    virtual u32 GetCapsuleFlags() const = 0;                                            // a4
    virtual void GetWorldCapsule(NxCapsule& capsule) const = 0;                         // ac
};

class WheelShape : public Shape
{
public:
    virtual void SetRadius(NxReal radius) = 0;                                          // b8
    virtual NxReal GetRadius() const = 0;                                               // bc
    virtual void SetSuspensionTravel(NxReal travel) = 0;                                // c0
    virtual NxReal GetSuspensionTravel() const = 0;                                     // c4
    virtual void SetInverseWheelMass(NxReal inverseMass) = 0;                           // c8
    virtual NxReal GetInverseWheelMass() const = 0;                                     // cc
    virtual void SetWheelFlags(u32 flags) = 0;                                          // d0
    virtual u32 GetWheelFlags() const = 0;                                              // d4
    virtual void SetMotorTorque(NxReal torque) = 0;                                     // d8
    virtual NxReal GetMotorTorque() const = 0;                                          // dc
    virtual void SetBrakeTorque(NxReal torque) = 0;                                     // e0
    virtual NxReal GetBrakeTorque() const = 0;                                          // e4
    virtual void SetSteerAngle(NxReal angle) = 0;                                       // e8
    virtual NxReal GetSteerAngle() const = 0;                                           // ec
    virtual void SetSuspension(NxSpringDesc spring) = 0;                                // f0
    virtual NxSpringDesc GetSuspension() const = 0;                                     // f4
    virtual void SetLongitudalTireForceFunction(NxTireFunctionDesc function) = 0;       // f8
    virtual NxTireFunctionDesc GetLongitudalTireForceFunction() const = 0;              // fc
    virtual void SetLateralTireForceFunction(NxTireFunctionDesc function) = 0;          // 100
    virtual NxTireFunctionDesc GetLateralTireForceFunction() const = 0;                 // 104
    virtual void SetAxleSpeed(NxReal speed) = 0;                                        // 110
    virtual NxReal GetAxleSpeed() const = 0;                                            // 114
    // the shape the wheel stands on, null in the air.
    virtual Shape* GetContact(NxWheelContactData& contact) const = 0;                   // 118
};

class ConvexShape : public Shape
{
public:
    virtual ConvexMesh* GetMesh() const = 0;                                            // 120
    virtual NxConvexMesh* GetNxMesh() const = 0;                                        // 128
    virtual u32 GetMeshFlags() const = 0;                                               // 148
};

class TriangleMeshShape : public Shape
{
public:
    virtual CoreTriangleMesh* GetMesh() const = 0;                                          // 130
    virtual NxTriangleMesh* GetNxMesh() const = 0;                                      // 138
    virtual bool MapPageInstance(u32 pageIndex) = 0;                                    // 13c
    virtual void UnmapPageInstance(u32 pageIndex) = 0;                                  // 140
    virtual bool IsPageInstanceMapped(u32 pageIndex) const = 0;                         // 144
    virtual u32 GetMeshFlags() const = 0;                                               // 148
    virtual bool GetTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation,
                             bool worldRotation) const = 0;                             // 158
    virtual bool OverlapAABBTriangles(const NxBounds3& bounds, u32 flags,
                                      NxU32& count, const NxU32*& triangles) const = 0; // 15c
};

class HeightFieldShape : public Shape
{
public:
    virtual u32 GetMeshFlags() const = 0;                                               // 148
    virtual void SetMeshFlags(u32 flags) = 0;                                           // 14c
    virtual bool GetTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation,
                             bool worldRotation) const = 0;                             // 158
    virtual bool OverlapAABBTriangles(const NxBounds3& bounds, u32 flags,
                                      NxU32& count, const NxU32*& triangles) const = 0; // 15c
    virtual NxHeightField* GetHeightField() const = 0;                                  // 174
    virtual NxReal GetHeightScale() const = 0;                                          // 178
    virtual void SetHeightScale(NxReal scale) = 0;                                      // 17c
    virtual NxReal GetRowScale() const = 0;                                             // 180
    virtual void SetRowScale(NxReal scale) = 0;                                         // 184
    virtual NxReal GetColumnScale() const = 0;                                          // 188
    virtual void SetColumnScale(NxReal scale) = 0;                                      // 18c
    virtual u16 GetMaterialIndexHighBits() const = 0;                                   // 190
    virtual void SetMaterialIndexHighBits(u16 bits) = 0;                                // 194
    virtual u16 GetHoleMaterial() const = 0;                                            // 198
    virtual void SetHoleMaterial(u16 material) = 0;                                     // 19c
    virtual bool IsShapePointOnHeightField(NxReal x, NxReal z) const = 0;               // 1a0
    virtual NxReal GetHeightAtShapePoint(NxReal x, NxReal z) const = 0;                 // 1a4
    virtual u16 GetMaterialAtShapePoint(NxReal x, NxReal z) const = 0;                  // 1a8
    virtual NxVec3 GetNormalAtShapePoint(NxReal x, NxReal z) const = 0;                 // 1ac
    virtual NxVec3 GetSmoothNormalAtShapePoint(NxReal x, NxReal z) const = 0;           // 1b0
};
