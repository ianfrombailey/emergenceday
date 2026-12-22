// software side of the low level library: shapes, atoms, bodies and contact managers. the numbers behind members are console offsets.
#pragma once

#include "PxcArray.h"
#include "PxcHeightField.h"

class PxsContext;
class PxsDynamicsContext;
class PxsBody;
class PxsAtom;
class PxsContactManager;

// context << 26 | type << 20 | index.
using PxdHandle = u32;

enum PxdHandleType : u32
{
    PXD_HANDLE_CONTEXT = 1,
    PXD_HANDLE_SHAPE = 2,
    PXD_HANDLE_BODY = 3,
    PXD_HANDLE_ATOM = 4,
    PXD_HANDLE_CONTACT_MANAGER = 5,
    PXD_HANDLE_VOLUME = 8,
    PXD_HANDLE_TASK = 14,
};

inline PxdHandle PxdMakeHandle(u32 context, PxdHandleType type, u32 index)
{
    return (context << 26) + index + (static_cast<u32>(type) << 20);
}

enum PxdShapeType : s32
{
    PXD_SHAPE_SPHERE = 1,
    PXD_SHAPE_PLANE = 2,
    PXD_SHAPE_CAPSULE = 3,
    PXD_SHAPE_BOX = 5,
    PXD_SHAPE_CONVEX = 6,
    PXD_SHAPE_MESH = 7,
    PXD_SHAPE_HEIGHTFIELD = 8,
};

struct PxsShapeDesc
{
    s32 Type = 0;                // 0
    u32 UserData = 0;            // 4
    PxcVec3 Extents = {};        // 8, radius and half height or the half extents
    const void* Mesh = nullptr;  // 8, mesh and convex
    u8 MeshFlag = 0;             // c
};

class PxsShape
{
public:
    PxsShape(PxsContext* context, u32 index) : Context(context), Index(index) {}

    void Initialize(const PxsShapeDesc& desc);
    void Release();
    void SetRadius(float radius);
    float GetRadius() const { return Extents.x; }
    void SetHalfHeight(float halfHeight);
    float GetHalfHeight() const { return Extents.y; }
    void SetHalfExtents(const PxcVec3& extents);
    const PxcVec3& GetHalfExtents() const { return Extents; }
    void SetMesh(const void* mesh);
    const void* GetMesh() const { return Mesh; }
    void SetMeshFlag(u8 flag);
    u8 GetMeshFlag() const { return MeshFlag; }

    u32 GetRows() const { return HeightField->GetRows(); }
    u32 GetColumns() const { return HeightField->GetColumns(); }
    u32 GetSampleStride() const { return HeightField->GetSampleStride(); }
    const void* GetSamples() const { return HeightField->GetSamples(); }
    float GetRowScale() const { return HeightField->GetRowScale(); }
    float GetColumnScale() const { return HeightField->GetColumnScale(); }
    float GetHeightScale() const { return HeightField->GetHeightScale(); }
    float GetThickness() const { return HeightField->GetThickness(); }
    u32 GetHeightFieldFlags() const { return HeightField->GetFlags(); }
    u16 GetHoleMaterial() const { return HeightField->GetHoleMaterial(); }
    float GetConvexEdgeThreshold() const { return HeightField->GetConvexEdgeThreshold(); }
    void SetRows(u32 rows);
    void SetColumns(u32 columns);
    void SetSampleStride(u32 stride);
    void SetSamples(const void* samples);
    void SetRowScale(float scale);
    void SetColumnScale(float scale);
    void SetHeightScale(float scale);
    void SetThickness(float thickness);
    void SetHeightFieldFlags(u32 flags);
    void SetHoleMaterial(u32 material);
    void SetConvexEdgeThreshold(float threshold);

    s32 GetType() const { return Type; }
    PxdHandle GetHandle() const;
    u32 GetIndex() const { return Index; }
    u32 GetStamp() const { return Stamp; }

private:
    friend class PxsContext;
    void MarkChanged();
    void Touch();

    PxsContext* Context;                    // 4
    u32 Index;                              // 8
    u32 Stamp = 0;                          // c
    u32 UserData = 0;                       // 10
    s32 Type = 0;                           // 14
    u8 MeshFlag = 0;                        // 18
    PxcVec3 Extents = {};                   // 1c, one storage with the two pointers below on the console
    const void* Mesh = nullptr;             // 1c
    PxcHeightField* HeightField = nullptr;  // 1c
};

struct PxsAtomDesc
{
    u32 UserData = 0;      // 4
    PxdHandle Body = 0;    // 8, 0 for a static atom
    PxdHandle Shape = 0;   // c
    PxcTransform Pose = {};  // 10
};

// a shape at a pose, in the space of a body or of the world.
class PxsAtom
{
public:
    PxsAtom(PxsContext* context, u32 index) : Context(context), Index(index) {}

    void SetPose(const PxcTransform& pose);
    const PxcTransform& GetPose() const { return Pose; }
    void SetBody(PxsBody* body);
    PxsBody* GetBody() const { return Body; }
    void Initialize(const PxsAtomDesc& desc);
    PxsShape* GetShape() const { return Shape; }
    void SetUserData(u32 data) { UserData = data; }
    u32 GetUserData() const { return UserData; }
    PxdHandle GetHandle() const;
    void Release();
    u32 GetIndex() const { return Index; }
    u32 GetStamp() const { return Stamp; }

private:
    void MarkChanged();

    PxsContext* Context;        // 4
    u32 Index;                  // 8
    PxsBody* Body = nullptr;    // c
    PxsShape* Shape = nullptr;  // 10
    u32 UserData = 0;           // 14
    u32 Stamp = 0;              // 18
    PxcTransform Pose = {};     // 1c
};

struct PxsSpatial
{
    PxcVec3 Linear = {};
    PxcVec3 Angular = {};
};

// a body as the solver sees it. element of the thread context's array, 70 bytes on the console.
struct PxsSolverBody
{
    PxcVec3 LinearVelocity;        // 0
    PxcVec3 AngularVelocity;       // 10
    PxcVec3 MotionLinearVelocity;  // 20
    float InvMass;                 // 2c
    PxcVec3 MotionAngularVelocity; // 30
    float InvInertia[3][3];        // 3c, world space
    PxsBody* Body;                 // 60
    u32 SolverIterations;          // 64

    void Load(PxsBody& body);
    void LoadWorld();
    void Store() const;
};

struct PxsBodyDesc
{
    PxcTransform Pose = {{0, 0, 0}, {0, 0, 0, 1}};  // 4
    PxsSpatial Velocity;                            // 20
    PxsSpatial Acceleration;                        // 38
    PxcVec3 InvInertia = {};                        // 50
    float InvMass = 0.0f;                           // 5c
    float MaxLinearVelocity = 0.0f;                 // 60
    float MaxAngularVelocity = 0.0f;                // 64
    float LinearDamping = 0.0f;                     // 68
    float AngularDamping = 0.0f;                    // 6c
    u32 SolverIterations = 4;                       // 70
};

class PxsBody
{
public:
    PxsBody(PxsDynamicsContext* dynamics, u32 index) : Dynamics(dynamics), Index(index) {}
    void Initialize(const PxsBodyDesc& desc);

    const PxcTransform& GetPose() const { return Pose; }
    void SetPose(const PxcTransform& pose);
    const PxsSpatial& GetVelocity() const { return Velocity; }
    void SetVelocity(const PxsSpatial& velocity) { Velocity = velocity; }          // 82a78010
    const PxsSpatial& GetAcceleration() const { return Acceleration; }
    void SetAcceleration(const PxsSpatial& acceleration) { Acceleration = acceleration; }  // 82a78058
    void GetDamping(float& linear, float& angular) const;
    void SetDamping(float linear, float angular);
    void GetMaxVelocity(float& linear, float& angular) const;
    void SetMaxVelocity(float linear, float angular);
    void GetMassProperties(PxcVec3& invInertia, float& invMass) const;
    void SetMassProperties(const PxcVec3& invInertia, float invMass);
    void Activate();
    void Deactivate();
    u8 IsActive() const { return Active; }
    u8 IsFrozen() const { return Frozen; }
    void SetFrozen(u8 frozen) { Frozen = frozen; }
    void SetSolverIterations(u32 count) { SolverIterations = count; }
    u32 GetSolverIterations() const { return SolverIterations; }
    void SetLimitRotation(u8 limit) { LimitRotation = limit; }
    u8 GetLimitRotation() const { return LimitRotation; }
    PxdHandle GetHandle() const;
    void Release();
    u32 GetIndex() const { return Index; }
    u32 GetMovedStamp() const { return MovedStamp; }
    PxcListLink<PxsContactManager>& GetContactManagers() { return ContactManagers; }

private:
    friend class PxsDynamicsContext;
    friend struct PxsSolverBody;

    PxsDynamicsContext* Dynamics;        // 4
    u32 Index;                           // 8
    PxsBody* IslandNext = nullptr;       // c
    PxsBody* IslandLast = this;          // 10
    u32 IslandCount = 1;                 // 14
    PxsSolverBody* Solver = nullptr;     // 18
    PxsSpatial Acceleration;             // 1c
    PxsSpatial Velocity;                 // 34
    PxsSpatial MotionVelocity;           // 4c
    PxcTransform Pose = {{0, 0, 0}, {0, 0, 0, 1}};  // 64
    float LinearDamping = 0.0f;          // 80
    float AngularDamping = 0.0f;         // 84
    float MaxLinearVelocitySq = 3.40282347e+38f;   // 88
    float MaxAngularVelocitySq = 3.40282347e+38f;  // 8c
    float InvMass = 0.0f;                // 90
    PxcVec3 InvInertia = {};             // 94
    u8 Active = 0;                       // a0
    u8 Frozen = 0;                       // a1
    u8 LimitRotation = 0;                // a2
    u32 MovedStamp = 1;                  // a4
    u32 SolverIterations = 4;            // a8
    PxcListLink<PxsContactManager> ContactManagers;  // b8
};

// the part of the dynamics context the bodies need. the solver and the island builder are not written yet.
class PxsDynamicsContext
{
public:
    explicit PxsDynamicsContext(PxsContext* context) : Context(context), Bodies(this, 0x80, 0x800) {}

    PxsBody* CreateBody(const PxsBodyDesc& desc);
    PxsBody* FindBody(PxdHandle handle);
    void ReleaseBody(PxsBody* body);
    void BodyActivated(PxsBody* body);
    void BodyDeactivated(PxsBody* body);
    void SetTimeStep(float dt);
    void IntegrateVelocity(PxsBody& body) const;
    void IntegratePose(PxsBody& body) const;
    void ClearIslands() { IslandPairCount = 0; }  // 82a6e4a0
    PxsContext* GetContext() const { return Context; }

private:
    PxsContext* Context;                         // 0
    PxcPool<PxsBody, PxsDynamicsContext> Bodies; // 4
    PxcBitMap ActiveBodies;                      // 2c
    float TimeStep = 0.0f;                       // 3c
    float InvTimeStep = 0.0f;                    // 40
    u32 IslandPairCount = 0;                     // c4
};

class PxsContext
{
public:
    explicit PxsContext(u32 index);

    PxsShape* CreateShape(const PxsShapeDesc& desc);
    PxsAtom* CreateAtom(const PxsAtomDesc& desc);
    PxsShape* FindShape(PxdHandle handle);
    PxsAtom* FindAtom(PxdHandle handle);
    PxdHandle GetHandle() const;
    void ReleaseShape(PxsShape* shape);
    void ReleaseAtom(PxsAtom* atom);
    void ClearChanged();
    void GetTouchCounts(u32* found, u32* lost) const;

    PxsBody* CreateBody(const PxsBodyDesc& desc) { return Dynamics.CreateBody(desc); }  // 82a63d48
    PxsBody* FindBody(PxdHandle handle) { return Dynamics.FindBody(handle); }          // 82a63e00
    PxsDynamicsContext& GetDynamics() { return Dynamics; }
    u32 GetIndex() const { return Index; }
    u32 GetStamp() const { return Stamp; }
    u32 GetDynamicsStamp() const { return DynamicsStamp; }
    PxcBitMap& GetChangedAtoms() { return ChangedAtoms; }
    PxcBitMap& GetChangedShapes() { return ChangedShapes; }

private:
    u32 Index;                              // 30
    PxcPool<PxsShape, PxsContext> Shapes;   // 74
    PxcPool<PxsAtom, PxsContext> Atoms;     // 9c
    u32 TouchFoundCount = 0;                // fc
    u32 TouchLostCount = 0;                 // 100
    PxcBitMap ChangedAtoms;                 // 134
    PxcBitMap ChangedShapes;                // 13c
    u32 Stamp = 1;                          // 144
    u32 DynamicsStamp = 1;                  // 148
    PxsDynamicsContext Dynamics;            // 38, its own allocation on the console
};
