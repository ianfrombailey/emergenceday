// the simulated cloth, as the api cloth sees it. numbers are console vtable offsets.
#pragma once

#include "NpActor.h"
#include "NxCloth.h"

class NxDebugRenderable;
class NxStream;
class ShapeSim;
struct NxBounds3;
struct NxGroupsMask;
struct NxRay;

class ClothCore
{
public:
    virtual NxReal Unknown14() const = 0;                                                           // 14
    virtual u16 GetGroup() const = 0;                                                               // 18
    virtual NxGroupsMask GetGroupsMask() const = 0;                                                 // 1c
    virtual bool SaveToDesc(NxClothDesc& desc) const = 0;                                           // 20
    virtual void SetBendingStiffness(NxReal stiffness) = 0;                                         // 24
    virtual NxReal GetBendingStiffness() const = 0;                                                 // 28
    virtual void SetStretchingStiffness(NxReal stiffness) = 0;                                      // 2c
    virtual NxReal GetStretchingStiffness() const = 0;                                              // 30
    virtual void SetFriction(NxReal friction) = 0;                                                  // 34
    virtual NxReal GetFriction() const = 0;                                                         // 38
    virtual void SetPressure(NxReal pressure) = 0;                                                  // 3c
    virtual NxReal GetPressure() const = 0;                                                         // 40
    virtual void SetTearFactor(NxReal factor) = 0;                                                  // 44
    virtual NxReal GetTearFactor() const = 0;                                                       // 48
    virtual void SetAttachmentTearFactor(NxReal factor) = 0;                                        // 4c
    virtual NxReal GetAttachmentTearFactor() const = 0;                                             // 50
    virtual void SetThickness(NxReal thickness) = 0;                                                // 54
    virtual NxReal GetThickness() const = 0;                                                        // 58
    virtual NxReal GetDensity() const = 0;                                                          // 5c
    virtual void SetDampingCoefficient(NxReal damping) = 0;                                         // 60
    virtual NxReal GetDampingCoefficient() const = 0;                                               // 64
    virtual void SetSolverIterations(u32 iterations) = 0;                                           // 68
    virtual u32 GetSolverIterations() const = 0;                                                    // 6c
    virtual void SetCollisionResponseCoefficient(NxReal coefficient) = 0;                           // 70
    virtual NxReal GetCollisionResponseCoefficient() const = 0;                                     // 74
    virtual void SetAttachmentResponseCoefficient(NxReal coefficient) = 0;                          // 78
    virtual NxReal GetAttachmentResponseCoefficient() const = 0;                                    // 7c
    virtual void SetExternalAcceleration(const NxVec3& acceleration) = 0;                           // 80
    virtual NxVec3 GetExternalAcceleration() const = 0;                                             // 84
    virtual NxClothMesh* GetClothMesh() const = 0;                                                  // 88
    virtual void SetPositions(const void* buffer, u32 stride) = 0;                                  // 8c
    virtual void GetPositions(void* buffer, u32 stride) const = 0;                                  // 90
    virtual void SetVelocities(const void* buffer, u32 stride) = 0;                                 // 94
    virtual void GetVelocities(void* buffer, u32 stride) const = 0;                                 // 98
    virtual u32 GetParticleCount() const = 0;                                                       // 9c
    virtual u32 GetStateSize() const = 0;                                                           // a0
    virtual void SaveState(NxStream& stream) const = 0;                                             // a4
    virtual void LoadState(NxStream& stream) = 0;                                                   // a8
    virtual bool IsSleeping() const = 0;                                                            // ac
    virtual NxReal GetSleepLinearVelocity() const = 0;                                              // b0
    virtual void SetSleepLinearVelocity(NxReal velocity) = 0;                                       // b4
    virtual void WakeUp(NxReal wakeCounter) = 0;                                                    // b8
    virtual void PutToSleep() = 0;                                                                  // bc
    virtual void GetWorldBounds(NxBounds3& bounds) const = 0;                                       // c0
    virtual void SetFlags(u32 flags) = 0;                                                           // c4
    virtual u32 GetFlags() const = 0;                                                               // c8
    virtual void SetApiCloth(NxCloth* cloth) = 0;                                                   // cc
    virtual void AttachToShape(const ShapeSim* shape, u32 flags) = 0;                               // d4
    virtual void AttachToCollidingShapes(u32 flags) = 0;                                            // d8
    virtual void DetachFromShape(const ShapeSim* shape) = 0;                                        // dc
    virtual void AttachVertexToShape(u32 vertex, const ShapeSim* shape, const NxVec3& position, u32 flags) = 0; // e0
    virtual void AttachVertexToGlobalPosition(u32 vertex, const NxVec3& position) = 0;              // e4
    virtual void FreeVertex(u32 vertex) = 0;                                                        // e8
    virtual bool TearVertex(u32 vertex, const NxVec3& normal) = 0;                                  // ec
    virtual bool Raycast(const NxRay& ray, NxVec3& hit, u32& vertex) const = 0;                     // f0
    virtual void AddForceAtVertex(const NxVec3& force, u32 vertex, NxForceMode mode) = 0;           // f4
    virtual void AddForceAtPos(const NxVec3& position, const NxVec3& force, NxReal radius, NxForceMode mode) = 0;   // f8
    virtual bool OverlapTriangles(const NxBounds3& bounds, u32& count, const u32*& indices) = 0;    // fc
    virtual void SetGroup(u16 group) = 0;                                                           // 100
    virtual void SetGroupsMask(const NxGroupsMask& mask) = 0;                                       // 104
    virtual const NxMeshData& GetMeshData() const = 0;                                              // 10c
    virtual void SetMeshData(const NxMeshData& data) = 0;                                           // 110
    virtual void Visualize(NxDebugRenderable& renderable) = 0;                                      // 114

protected:
    ~ClothCore() = default;
};
