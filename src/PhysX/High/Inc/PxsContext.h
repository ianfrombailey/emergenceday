// software side of the low level library: shapes, atoms, bodies and contact managers. the numbers behind members are console offsets.
#pragma once

#include "PxcArray.h"
#include "PxcHeightField.h"
#include "PxdShapeType.h"
#include "PxsBroadPhase.h"
#include "PxsConstraint.h"
#include "PxsSolver.h"
#include "PxsTask.h"
#include "PxsWorkUnit.h"

class PxsContext;
class PxsDynamicsContext;
class PxsBody;
class PxsAtom;
class PxsContactManager;

enum PxdHandleType : u32
{
    PXD_HANDLE_CONTEXT = 1,
    PXD_HANDLE_SHAPE = 2,
    PXD_HANDLE_BODY = 3,
    PXD_HANDLE_ATOM = 4,
    PXD_HANDLE_CONTACT_MANAGER = 5,
    PXD_HANDLE_VOLUME = 8,
    PXD_HANDLE_ROW_CONSTRAINT = 9,
    PXD_HANDLE_JOINT = 10,
    PXD_HANDLE_POINT_CONSTRAINT = 11,
    PXD_HANDLE_CONTACT = 12,
    PXD_HANDLE_TASK = 14,
};

inline PxdHandle PxdMakeHandle(u32 context, PxdHandleType type, u32 index)
{
    return (context << 26) + index + (static_cast<u32>(type) << 20);
}

struct PxsShapeDesc
{
    s32 Type = 0;                // 0
    u32 UserData = 0;            // 4
    PxcVec3 Extents = {};        // 8, radius and half height or the half extents
    const void* Mesh = nullptr;  // 8, mesh and convex
    u8 MeshFlag = 0;             // c
    PxcHeightFieldDesc Field;    // 8, height fields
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
    PxcGeometry GetGeometry() const { return {Extents, Mesh, HeightField, MeshFlag}; }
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
    // the axis aligned bounds of the shape at a pose.
    void ComputeBounds(const PxcTransform& pose, PxcVec3& center, PxcVec3& extents) const;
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
    void ComputeBounds(PxcVec3& center, PxcVec3& extents) const;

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
    // 82a75e28
    void SaveMotion()
    {
        MotionLinearVelocity = LinearVelocity;
        MotionAngularVelocity = AngularVelocity;
    }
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
    PxsSolverBody* GetSolverBody() const { return Solver; }
    PxcListLink<PxsConstraint>& GetConstraints() { return Constraints; }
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
    PxcListLink<PxsConstraint> Constraints;          // ac
    PxcListLink<PxsContactManager> ContactManagers;  // b8
};

struct PxsContactManagerDesc
{
    u32 UserData = 0;               // 4
    PxdHandle AtomA = 0;            // 8
    PxdHandle AtomB = 0;            // c
    float StaticFriction = 0.0f;   // 10
    float DynamicFriction = 0.0f;    // 14
    float Restitution = 0.0f;       // 18
    s32 ReportTouch = 0;            // 20
    s32 ReportForce = 0;            // 24
    s32 ModifyContacts = 0;         // 28
    float RestOffset = 0.2f;        // 2c
    float MatchDistance = 0.1f;     // 30
    s32 NoResponse = 0;             // 34
};

enum PxsContactManagerFlags : u32
{
    PXS_CM_REPORT_TOUCH = 1,
    PXS_CM_REPORT_FORCE = 2,
    PXS_CM_MODIFY_CONTACTS = 4,
    PXS_CM_PATCH_FRICTION = 8,
    PXS_CM_TOUCHING = 0x10,
    PXS_CM_WAS_TOUCHING = 0x20,
    PXS_CM_ACTIVE = 0x40,
    PXS_CM_SWAPPED = 0x80,
    PXS_CM_NO_RESPONSE = 0x100,
    PXS_CM_HAS_FORCES = 0x200,
};

// a pair of atoms that are near each other.
class PxsContactManager
{
public:
    PxsContactManager(PxsContext* context, u32 index);

    void Initialize(const PxsContactManagerDesc& desc);
    void Release();
    PxdHandle GetHandle() const;
    void SetDynamicFriction(float friction) { DynamicFriction = friction; }    // 82a74770
    float GetDynamicFriction() const { return DynamicFriction; }
    void SetStaticFriction(float friction) { StaticFriction = friction; }  // 82a74778
    float GetStaticFriction() const { return StaticFriction; }
    void SetRestitution(float restitution) { Restitution = restitution; }    // 82a74780
    float GetRestitution() const { return Restitution; }                     // 82a74788
    void SetRestOffset(float offset) { RestOffset = offset; }                // 82a74828
    float GetRestOffset() const { return RestOffset; }                       // 82a74820
    void SetMatchDistance(float distance) { MatchDistance = distance; }      // 82a74838
    float GetMatchDistance() const { return MatchDistance; }                 // 82a74830
    bool ReportsTouch() const { return (Flags & PXS_CM_REPORT_TOUCH) != 0; }          // 82a74790
    bool ReportsForce() const { return (Flags & PXS_CM_REPORT_FORCE) != 0; }          // 82a747a0
    bool ModifiesContacts() const { return (Flags & PXS_CM_MODIFY_CONTACTS) != 0; }   // 82a747b0
    bool IsTouching() const { return (Flags & PXS_CM_TOUCHING) != 0; }                // 82a747c8
    bool IsActive() const { return (Flags & PXS_CM_ACTIVE) != 0; }                    // 82a748b0
    bool HasNoResponse() const { return (Flags & PXS_CM_NO_RESPONSE) != 0; }          // 82a748d0
    static u32 GetMaxContacts() { return 0x40000000; }                                // 82a747c0
    void GetAtoms(PxsAtom*& a, PxsAtom*& b) const;
    u32 GetContactCount() const { return Unit->GetContactCount(); }                   // 82a747d8
    void GetContacts(PxdHandle* handles) { Unit->GetContacts(handles); }              // 82a747f0
    PxsContactView* GetContact(u32 index) { return Unit->GetContact(index); }         // 82a748e0
    void Activate();
    void Deactivate();
    bool UpdateTouch(PxsThreadContext& thread, bool& touching);
    void PrepareRows(PxsSolverRows& rows, float dt, PxsThreadContext& thread);
    u32 GetUserData() const { return UserData; }                                      // 82a748c0
    void SetUserData(u32 data) { UserData = data; }                                   // 82a748c8

    PxsContext* GetContext() const { return Context; }
    u32 GetIndex() const { return Index; }
    u32 GetFlags() const { return Flags; }
    void SetFlag(u32 flag) { Flags |= flag; }
    PxsWorkUnit* GetUnit() const { return Unit; }
    PxcContactMethod GetMethod() const { return Method; }
    PxcPairCache& GetPairCache() { return PairCache; }

private:
    PxsContext* Context;                  // 4
    u32 Index;                            // 8
    PxsAtom* AtomA = nullptr;             // c
    PxsAtom* AtomB = nullptr;             // 10
    u32 TestStamp = 0;                    // 14, stamp of the context at the last test
    u32 DynamicsStamp = 0;                // 18
    float DynamicFriction = 0.0f;          // 1c
    float StaticFriction = 0.0f;         // 20
    float Restitution = 0.0f;             // 24
    float RestOffset = 0.2f;              // 28
    float MatchDistance = 0.1f;           // 2c
    PxcListLink<PxsContactManager> Link;  // 30
    PxcContactMethod Method = nullptr;    // 3c
    PxsWorkUnit* Unit = nullptr;          // 40
    u32 Flags = PXS_CM_PATCH_FRICTION;    // 44
    u32 UserData = 0;                     // 48
    PxcPairCache PairCache;               // 4c
};

// a contact of an island, the index is its place in the contact manager.
struct PxsIslandContact
{
    PxsContactManager* Manager;  // 0
    u32 Index;                   // 4
};

// moves the bodies: finds the islands, solves each and integrates.
class PxsDynamicsContext
{
public:
    // 82a6fdd8
    explicit PxsDynamicsContext(PxsContext* context)
        : Context(context), Bodies(this, 0x80, 0x800), RowConstraints(this, 0x200, 0x800), PointConstraints(this, 0x200, 0x800),
          Joints(this, 0x10, 0x800), Solver(PxsCreateSolverCore())
    {
    }
    // 82a6fea8
    ~PxsDynamicsContext() { delete Solver; }

    PxsBody* CreateBody(const PxsBodyDesc& desc);
    PxsBody* FindBody(PxdHandle handle);
    void ReleaseBody(PxsBody* body);
    void BodyActivated(PxsBody* body);
    void BodyDeactivated(PxsBody* body);
    // sets the length of the step and does it.
    bool SetTimeStep(float dt);
    void IntegrateVelocity(PxsBody& body) const;
    void IntegratePose(PxsBody& body) const;
    void ClearIslands() { Contacts.Clear(); }  // 82a6e4a0
    PxdHandle AddContact(PxsContactManager* manager, u32 index);
    float GetBounceThreshold() const { return BounceThreshold; }
    float GetInvTimeStep() const { return InvTimeStep; }
    PxsRowConstraint* CreateConstraint(const PxsRowConstraintDesc& desc);
    PxsPointConstraint* CreateConstraint(const PxsPointConstraintDesc& desc);
    PxsJoint* CreateConstraint(const PxsJointDesc& desc);
    PxsPointConstraint* FindPointConstraint(PxdHandle handle) { return PointConstraints.Find(handle & 0xfffff); }
    PxsJoint* FindJoint(PxdHandle handle) { return Joints.Find(handle & 0xfffff); }                                // 82a6f3f0
    void ReleaseConstraint(PxsJoint* joint) { Joints.Put(joint); }                                                 // 82a6f380
    PxsRowConstraint* FindRowConstraint(PxdHandle handle) { return RowConstraints.Find(handle & 0xfffff); }        // 82a6f168
    void ReleaseConstraint(PxsRowConstraint* constraint) { RowConstraints.Put(constraint); }                       // 82a6f0f8
    void ReleaseConstraint(PxsPointConstraint* constraint) { PointConstraints.Put(constraint); }                   // 82a6f228
    // the contact behind a handle from a contact manager, null when the islands are gone.
    PxsContactView* FindContact(PxdHandle handle)
    {
        const PxsIslandContact& contact = Contacts[handle & 0xfffff];
        return contact.Manager->GetContact(contact.Index);
    }
    PxsContext* GetContext() const { return Context; }

private:
    void BuildIslands(PxcSet<PxsBody*>& islands);
    void SolveIslands();
    void SolveIsland(PxsBody* island, PxsThreadContext& thread);
    static void RunIslandTask(void* data);

    PxsContext* Context;                         // 0
    PxcPool<PxsBody, PxsDynamicsContext> Bodies; // 4
    PxcBitMap ActiveBodies;                      // 2c
    PxcUnionFind IslandRoots;                    // 34
    float TimeStep = 0.0f;                       // 3c
    float InvTimeStep = 0.0f;                    // 40
    PxcPool<PxsRowConstraint, PxsDynamicsContext> RowConstraints;      // 48
    PxcPool<PxsPointConstraint, PxsDynamicsContext> PointConstraints;  // 70
    PxcPool<PxsJoint, PxsDynamicsContext> Joints;                      // 98
    PxsSolverCore* Solver;                       // 44
    PxsTaskPool<PxsIslandTask> Tasks;            // cc
    PxcArray<PxsIslandContact> Contacts;         // c0
    float BounceThreshold = -2.0f;               // f8

    friend class PxsContext;
};

// zones of the profile.
enum PxsZone : u32
{
    PXS_ZONE_BROAD_PHASE = 0,
    PXS_ZONE_CONTACTS = 1,
    PXS_ZONE_DYNAMICS = 2,
    PXS_ZONE_ISLANDS = 3,
};

// a pair that began or stopped to touch.
struct PxsTouchChange
{
    PxdHandle Manager;  // 0
    u32 UserData;       // 4
};

class PxsContext
{
public:
    explicit PxsContext(u32 index);
    ~PxsContext() { DestroyThreads(); }

    u32 UpdateBroadPhase();
    u32 UpdateContacts(float dt);
    u32 UpdateDynamics(float dt);
    bool GetTouchChanges(PxsTouchChange* found, PxsTouchChange* lost);
    void SetTaskCallback(PxdTaskCallback callback, void* user)  // 82a63fa0
    {
        TaskCallback = callback;
        TaskUser = user;
    }
    void GetProfile(PxcProfileResult* results) { Profiler.GetResults(results, true); }  // 82a63fc8
    PxsTaskHandle* FindTask(PxdHandle handle) { return &Tasks[handle & 0xfffff]; }      // 82a63e28
    PxsThreadContext* GetThread();
    void PutThread(PxsThreadContext* thread) { Threads.Push(&thread->Entry); }

    PxsShape* CreateShape(const PxsShapeDesc& desc);
    PxsAtom* CreateAtom(const PxsAtomDesc& desc);
    PxsShape* FindShape(PxdHandle handle);
    PxsAtom* FindAtom(PxdHandle handle);
    PxdHandle GetHandle() const;
    void ReleaseShape(PxsShape* shape);
    void ReleaseAtom(PxsAtom* atom);
    PxsContactManager* CreateContactManager(const PxsContactManagerDesc& desc);
    PxsContactManager* FindContactManager(PxdHandle handle);
    void ReleaseContactManager(PxsContactManager* manager);
    void ContactManagerActivated(PxsContactManager* manager);
    void ContactManagerDeactivated(PxsContactManager* manager);
    PxsWorkUnit* CreateWorkUnit(PxsContactManager* manager);
    void DestroyWorkUnit(PxsWorkUnit* unit, bool patchUnit);
    float GetBounceThreshold() const { return Dynamics.BounceThreshold; }                  // 82a64098
    void SetBounceThreshold(float threshold) { Dynamics.BounceThreshold = threshold; }     // 82a640a8
    void ClearChanged();
    void GetTouchCounts(u32* found, u32* lost) const;

    PxsBody* CreateBody(const PxsBodyDesc& desc) { return Dynamics.CreateBody(desc); }  // 82a63d48
    PxsBody* FindBody(PxdHandle handle) { return Dynamics.FindBody(handle); }          // 82a63e00
    PxsRowConstraint* CreateConstraint(const PxsRowConstraintDesc& desc) { return Dynamics.CreateConstraint(desc); }      // 82a63d58
    PxsPointConstraint* CreateConstraint(const PxsPointConstraintDesc& desc) { return Dynamics.CreateConstraint(desc); }  // 82a63d90
    PxsJoint* CreateConstraint(const PxsJointDesc& desc) { return Dynamics.CreateConstraint(desc); }                      // 82a63dc8
    PxsRowConstraint* FindRowConstraint(PxdHandle handle) { return Dynamics.FindRowConstraint(handle); }                  // 82a63e10
    PxsJoint* FindJoint(PxdHandle handle) { return Dynamics.FindJoint(handle); }                                          // 82a63e20
    PxsDynamicsContext& GetDynamics() { return Dynamics; }
    u32 GetIndex() const { return Index; }
    u32 GetStamp() const { return Stamp; }
    u32 GetDynamicsStamp() const { return DynamicsStamp; }
    PxcBitMap& GetChangedAtoms() { return ChangedAtoms; }
    PxcBitMap& GetChangedShapes() { return ChangedShapes; }
    void MarkShapeChanged(const PxsShape& shape) { ChangedShapes.Set(shape.GetIndex()); }  // 82a70a08
    PxsBroadPhaseContext& GetBroadPhase() { return BroadPhase; }

private:
    friend class PxsDynamicsContext;

    void DestroyThreads();
    void PrepareThreads();
    void StartContactTasks(float dt);
    static void RunContactTask(void* data);

    PxcProfiler Profiler;                   // 8
    u32 Index;                              // 30
    PxdTaskCallback TaskCallback = PxdRunTaskNow;  // 3c
    void* TaskUser = nullptr;               // 40
    PxsTaskPool<PxsContactTask> ContactTasks;  // 44
    PxcSList Threads;                       // 70
    PxcPool<PxsShape, PxsContext> Shapes;   // 74
    PxcPool<PxsAtom, PxsContext> Atoms;     // 9c
    PxcPool<PxsContactManager, PxsContext> ContactManagers;  // c4
    PxcBitMap ActiveManagers;               // ec
    PxcBitMap TouchChanges;                 // f4
    u32 TouchFoundCount = 0;                // fc
    u32 TouchLostCount = 0;                 // 100
    PxcFreePool<PxsPatchUnit, 0x20> PatchUnits;  // 104
    PxcFreePool<PxsPointUnit, 0x20> PointUnits;  // 11c
    PxcBitMap ChangedAtoms;                 // 134
    PxcBitMap ChangedShapes;                // 13c
    u32 Stamp = 1;                          // 144
    u32 DynamicsStamp = 1;                  // 148
    PxsTaskHandle Tasks[3];                 // 14c, broad phase, contacts, dynamics
    PxsBroadPhaseContext BroadPhase;        // 34, its own allocation on the console
    PxsDynamicsContext Dynamics;            // 38, the same
};
