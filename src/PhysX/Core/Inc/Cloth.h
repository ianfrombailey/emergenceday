// the cloth of the software solver. numbers are console offsets.
#pragma once

#include "ClothCore.h"
#include "ClothHash.h"
#include "ClothMeshBuilder.h"
#include "NxDebugRenderable.h"
#include "PxcMovingPoint.h"

#include <vector>

class Body;
class ClothManager;
class Scene;

enum ClothParticleFlag : u32
{
    CLOTH_ATTACHED = 0x1,           // to a shape, or to the world without one
    CLOTH_FOLLOWS = 0x2,            // the attachment moves the particle and gets nothing back
    CLOTH_IN_CONTACT = 0x4,
    CLOTH_SPLIT = 0x8,
    CLOTH_SLOW = 0x20,              // below the sleep velocity
    CLOTH_TEAR = 0x80,
    CLOTH_ATTACHMENT_TEARS = 0x100,
    CLOTH_MARKED = 0x200,           // drawn as a point
};

// 80 on the console, the pointer makes it longer here.
struct ClothParticle
{
    NxVec3 Position;                                    // 00
    NxReal InverseMass = 0.0f;                          // 0c
    NxVec3 Predicted;                                   // 10
    u32 Unused0 = 0;                                    // 1c
    NxVec3 Velocity;                                    // 20
    NxReal PlaneDistance = 0.0f;                        // 2c: of the contact, along its normal
    NxVec3 Anchor;                                      // 30: in the frame of the shape or in the world. y or z is set for a contact
    u32 Flags = 0;                                      // 3c
    NxVec3 ContactNormal;                               // 40
    u32 Vertex = 0;                                     // 4c: of the mesh, a torn vertex keeps the number of its parent
    NxVec3 Force;                                       // 50: on the shape
    ShapeSim* Shape = nullptr;                          // 5c
    NxVec3 Normal;                                      // 60
    u32 Unused1 = 0;                                    // 6c
    NxVec3 Start;                                       // 70: where the cloth was made
    u32 Unused2 = 0;                                    // 7c
};

// a vertex of any cloth close to a triangle of this one.
struct ClothTouch
{
    u32 Cloth;                                          // 00
    u32 Vertex;                                         // 04
    u32 Corners[3];                                     // 08
    NxReal Side;                                        // 14
};

// a triangle at a vertex that is torn.
struct ClothFan
{
    u32 Slot;                                           // 00: of the vertex in the triangle list
    u32 Next, Last;                                     // 04: the other two corners
    s32 Group;                                          // 0c: the triangles that stay together, the first group keeps the vertex
    s32 Side;                                           // 10: of the plane that cuts, 1 or -1
};

struct ClothSegment
{
    NxVec3 From;
    NxVec3 To;

    void Shorten(NxReal length);                        // 82a36b18
    void GetBounds(NxBounds3& bounds) const;            // 82a369f8
};

class Cloth final : public ClothCore, public CoreObject
{
public:
    Cloth(ClothManager* manager, u32 handle);           // 82a3cdc0
    ~Cloth();                                           // 82a3bdf0, 82a3d508

    NxReal Unknown14() const override { return 1.0f; }                                  // 82a3c4d0
    u16 GetGroup() const override { return Group; }                                     // 82a3c478
    NxGroupsMask GetGroupsMask() const override { return GroupsMask; }                  // 82a3c4a8
    bool SaveToDesc(NxClothDesc& desc) const override;                                  // 82a36578
    void SetBendingStiffness(NxReal stiffness) override { BendingStiffness = stiffness; }           // 82a3c350
    NxReal GetBendingStiffness() const override { return BendingStiffness; }                        // 82a3c358
    void SetStretchingStiffness(NxReal stiffness) override { StretchingStiffness = stiffness; }     // 82a3c340
    NxReal GetStretchingStiffness() const override { return StretchingStiffness; }                  // 82a3c348
    void SetFriction(NxReal friction) override { Friction = friction; }                             // 82a3c390
    NxReal GetFriction() const override { return Friction; }                                        // 82a3c398
    void SetPressure(NxReal pressure) override { Pressure = pressure; }                             // 82a3c360
    NxReal GetPressure() const override { return Pressure; }                                        // 82a3c368
    void SetTearFactor(NxReal factor) override { TearFactor = factor; }                             // 82a3c370
    NxReal GetTearFactor() const override { return TearFactor; }                                    // 82a3c378
    void SetAttachmentTearFactor(NxReal factor) override { AttachmentTearFactor = factor; }         // 82a3c380
    NxReal GetAttachmentTearFactor() const override { return AttachmentTearFactor; }                // 82a3c388
    void SetThickness(NxReal thickness) override { Radius = thickness * 0.5f; }                     // 82a3c3b0
    NxReal GetThickness() const override { return Radius * 2.0f; }                                  // 82a3c3c8
    NxReal GetDensity() const override { return Density; }                                          // 82a3c3e0
    void SetDampingCoefficient(NxReal damping) override { Damping = damping; }                      // 82a3c3f8
    NxReal GetDampingCoefficient() const override { return Damping; }                               // 82a3c400
    void SetSolverIterations(u32 iterations) override { SolverIterations = iterations; }            // 82a3c3a0
    u32 GetSolverIterations() const override { return SolverIterations; }                           // 82a3c3a8
    void SetCollisionResponseCoefficient(NxReal coefficient) override { CollisionResponse = coefficient; }      // 82a3c408
    NxReal GetCollisionResponseCoefficient() const override { return CollisionResponse; }                       // 82a3c410
    void SetAttachmentResponseCoefficient(NxReal coefficient) override { AttachmentResponse = coefficient; }    // 82a3c418
    NxReal GetAttachmentResponseCoefficient() const override { return AttachmentResponse; }                     // 82a3c420
    void SetExternalAcceleration(const NxVec3& acceleration) override { ExternalAcceleration = acceleration; }  // 82a3c428
    NxVec3 GetExternalAcceleration() const override { return ExternalAcceleration; }                            // 82a3c448
    NxClothMesh* GetClothMesh() const override { return Mesh->GetApiMesh(); }                                   // 82a366f8
    void SetPositions(const void* buffer, u32 stride) override;                         // 82a379c8
    void GetPositions(void* buffer, u32 stride) const override;                         // 82a37a38
    void SetVelocities(const void* buffer, u32 stride) override;                        // 82a37aa8
    void GetVelocities(void* buffer, u32 stride) const override;                        // 82a37b20
    u32 GetParticleCount() const override { return static_cast<u32>(Particles.size()); }    // 82a37b98
    u32 GetStateSize() const override;                                                  // 82a37bb0
    void SaveState(NxStream& stream) const override;                                    // 82a37bd0
    void LoadState(NxStream& stream) override;                                          // 82a3af70
    bool IsSleeping() const override { return WakeCounter <= 0.0f; }                    // 82a36870
    NxReal GetSleepLinearVelocity() const override { return SleepVelocity; }            // 82a36898
    void SetSleepLinearVelocity(NxReal velocity) override { SleepVelocity = velocity; } // 82a368a0
    void WakeUp(NxReal wakeCounter) override;                                           // 82a368a8
    void PutToSleep() override;                                                         // 82a37d30
    void GetWorldBounds(NxBounds3& bounds) const override { bounds = Bounds; }          // 82a368b8
    void SetFlags(u32 flags) override { Flags = flags; }                                // 82a3c3e8
    u32 GetFlags() const override { return Flags; }                                     // 82a3c3f0
    void SetApiCloth(NxCloth* cloth) override { ApiCloth = cloth; }                     // 82a3c468
    void AttachToShape(const ShapeSim* shape, u32 flags) override;                      // 82a37428
    void AttachToCollidingShapes(u32 flags) override;                                   // 82a3d958
    void DetachFromShape(const ShapeSim* shape) override;                               // 82a377d8
    void AttachVertexToShape(u32 vertex, const ShapeSim* shape, const NxVec3& position, u32 flags) override;    // 82a378c8
    void AttachVertexToGlobalPosition(u32 vertex, const NxVec3& position) override;     // 82a37858
    void FreeVertex(u32 vertex) override;                                               // 82a37970
    bool TearVertex(u32 vertex, const NxVec3& normal) override;                         // 82a3ff60
    bool Raycast(const NxRay& ray, NxVec3& hit, u32& vertex) const override;            // 82a39ce8
    void AddForceAtVertex(const NxVec3& force, u32 vertex, NxForceMode mode) override;  // 82a37298
    void AddForceAtPos(const NxVec3& position, const NxVec3& force, NxReal radius, NxForceMode mode) override;  // 82a3d570
    bool OverlapTriangles(const NxBounds3& bounds, u32& count, const u32*& indices) override;                   // 82a3c4e0
    void SetGroup(u16 group) override { Group = group; }                                // 82a3c470
    void SetGroupsMask(const NxGroupsMask& mask) override { GroupsMask = mask; }        // 82a3c480
    const NxMeshData& GetMeshData() const override { return MeshData; }                 // 82a366f0
    void SetMeshData(const NxMeshData& data) override;                                  // 82a36710

    Scene* GetScene() const;                                                            // 82a36860
    NxCloth* GetApiCloth() const { return ApiCloth; }                                   // 828f87a8
    bool LoadFromDesc(const NxClothDesc& desc);                                         // 82a3e5f0
    void Visualize(NxDebugRenderable& renderable) override;                             // 82a3a340

    // the parts of a step, in this order.
    void FindShapes();                                  // 82a392b8
    void Predict(NxReal timeStep);                      // 82a3b7d8
    void AddToHash(ClothHash& hash) const;              // 82a3b660
    void FindContacts(const ClothHash& hash);           // 82a3e578
    void Iterate(NxReal timeStep);                      // 82a39458
    void FinishStep(NxReal timeStep);                   // 82a3ff68
    void WriteMeshData();                               // 82a36ee8

    // for the touches of the other cloths.
    ClothSegment GetPath(u32 vertex) const { return {Particles[vertex].Position, Particles[vertex].Predicted}; }    // 82a399b0
    const NxVec3& GetPredicted(u32 vertex) const { return Particles[vertex].Predicted; }                            // 82a399f0
    NxReal GetInverseMass(u32 vertex) const { return Particles[vertex].InverseMass; }                               // 82a39a50
    void Push(u32 vertex, const NxVec3& predicted);     // 82a39a18

    u32 GetHandle() const { return Handle; }

private:
    static constexpr u32 MAX_SHAPES = 100;

    void PlaceParticles();                              // 82a3c7c0
    void Measure(NxReal& area, NxReal& volume) const;   // 82a39a68
    void MeasurePredicted(NxReal& area, NxReal& volume) const;  // 82a39ba8
    void ResetParticles();                              // 82a3ac10
    void ClearForces();                                 // 82a38300
    void SolvePressure();                               // 82a3b030
    void SolveAttachments(NxReal timeStep);             // 82a38360
    void SolveContacts(NxReal timeStep);                // 82a387d0
    void SolveConstraints();                            // 82a6c758
    void SolveTouches();                                // 82a38de0
    void FindShapeContacts();                           // 82a388f0
    void FindTouches(const ClothHash& hash);            // 82a3ded0
    void DampEdges();                                   // 82a37d98
    void DampAroundCenter();                            // 82a37ed0
    void ApplyFriction();                               // 82a3b488
    void PushShapes(NxReal timeStep);                   // 82a3c928
    void PushBody(Body* body, const NxVec3& impulse, const NxVec3& position);   // 82a3ba90
    bool Tear();                                        // 82a3fde8
    void TearAt(u32 vertex, const NxVec3* normal);      // 82a3ef68
    void GroupFans();
    void SplitEdge(ClothEdge& edge, u32 vertex, u32 firstNew, std::vector<u32>& ends);
    void ComputeNormals();                              // 82a394e0
    void UpdateBounds(NxReal timeStep);                 // 82a39768

    void VisualizeContacts(NxDebugRenderable& renderable, NxReal scale) const;
    void VisualizeTouches(NxDebugRenderable& renderable) const;
    void VisualizePatches(NxDebugRenderable& renderable) const;

    NxCloth* ApiCloth = nullptr;                        // 04
    NxDebugRenderable Debug;                            // 08: drawn once with the next visualization
    NxReal StretchingStiffness = 1.0f;                  // 44
    NxReal BendingStiffness = 1.0f;                     // 48
    NxReal Damping = 0.98f;                             // 4c
    NxReal CollisionResponse = 0.2f;                    // 50
    NxReal AttachmentResponse = 0.2f;                   // 54
    NxReal Friction = 0.5f;                             // 58
    NxReal Pressure = 2.0f;                             // 5c
    NxReal TearFactor = 0.0f;                           // 60: not set by the console, like the next one
    NxReal AttachmentTearFactor = 0.0f;                 // 64
    u32 SolverIterations = 5;                           // 68
    NxVec3 ExternalAcceleration;                        // 6c
    NxReal WakeUpCounter = 0.0f;                        // 78: what a change of the cloth wakes it with
    NxReal SleepVelocity = 0.0f;                        // 7c
    NxReal WakeCounter = 0.0f;                          // 80
    u32 Flags = 0;                                      // 84
    bool MeshDataOutdated = true;                       // 88
    u16 Group = 0;                                      // 8a
    NxGroupsMask GroupsMask;                            // 8c
    ClothMeshBuilder* Mesh = nullptr;                   // a0
    NxMeshData MeshData;                                // a4
    u32 Handle;                                         // e4
    NxReal Radius = 0.01f;                              // e8: half the thickness
    NxReal Density = 1.0f;                              // ec
    NxMat34 Pose;                                       // f0
    NxBounds3 Bounds{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};           // 120
    NxBounds3 PredictedBounds{{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};  // 138
    NxShape* Shapes[MAX_SHAPES] = {};                   // 150
    u32 ShapeCount = 0;                                 // 164
    ClothManager* Manager;                              // 168
    std::vector<ClothParticle> Particles;               // 16c
    u32 TriangleCount = 0;                              // 180
    std::vector<u32> Triangles;                         // 184
    std::vector<ClothEdge> Edges;                       // 198
    std::vector<ClothTouch> Touches;                    // 1ac
    std::vector<u32> TriangleMap;                       // 1c0
    std::vector<ClothHashItem> Found;                   // 215d0: by the last search of a hash
    std::vector<u32> FoundTriangles;                    // 215e4
    std::vector<ClothFan> Fans;                         // 215fc
    NxReal StartArea = 0.0f;                            // 215c8
    NxReal StartVolume = 0.0f;                          // 215cc
};
