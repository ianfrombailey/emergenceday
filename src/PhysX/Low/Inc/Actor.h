// the part of an api actor that ties the simulated body and the simulation shapes together. console offsets.
#pragma once

#include "NpScene.h"
#include "NpShapes.h"
#include "NxActorDescs.h"

// what the simulation builds a shape from. each type adds its own values at 5c.
struct ShapeCoreDesc
{
    NxShapeType type = NX_SHAPE_PLANE;      // 00
    BodyCore* body = nullptr;               // 04
    Shape* compound = nullptr;              // 08: the shape the actor has already
    CCDSkeleton* ccdSkeleton = nullptr;     // 0c
    NxActor* actor = nullptr;               // 10
    NxShape* apiShape = nullptr;            // 14
    NpShape* apiBase = nullptr;             // 18
    u16 actorGroup = 0;                     // 1c
    u32 actorFlags = 0;                     // 20
    NxVec3 position;                        // 24: in the body, or in the world without one
    NxQuat orientation;                     // 30
    u16 group = 0;                          // 40
    u16 material = 0;                       // 42
    u32 shapeFlags = 0;                     // 44
    NxReal skinWidth = 0.0f;                // 48
    NxGroupsMask groupsMask;                // 4c
};

struct PlaneCoreDesc : ShapeCoreDesc { NxPlane plane; };
struct SphereCoreDesc : ShapeCoreDesc { NxReal radius = 0.0f; };
struct BoxCoreDesc : ShapeCoreDesc { NxVec3 dimensions; };
struct CapsuleCoreDesc : ShapeCoreDesc { NxReal radius = 0.0f, height = 0.0f; u32 flags = 0; };
struct ConvexCoreDesc : ShapeCoreDesc { ConvexMesh* mesh = nullptr; u32 meshFlags = 0; NxReal scale = 0.0f; };
struct TriangleMeshCoreDesc : ShapeCoreDesc { CoreTriangleMesh* mesh = nullptr; u32 meshFlags = 0, pagingMode = 0; NxReal scale = 0.0f; };
struct HeightFieldCoreDesc : ShapeCoreDesc
{
    HeightField* heightField = nullptr;
    NxReal heightScale = 0.0f, rowScale = 0.0f, columnScale = 0.0f;
    u16 materialIndexHighBits = 0, holeMaterial = 0;
    u32 meshFlags = 0;
};
struct CompoundCoreDesc : ShapeCoreDesc { u32 capacity = 0; };
struct WheelCoreDesc : ShapeCoreDesc
{
    NxReal radius = 0.0f, suspensionTravel = 0.0f;
    NxSpringDesc suspension;
    NxTireFunctionDesc longitudalTireForceFunction, lateralTireForceFunction;
    NxReal inverseWheelMass = 0.0f;
    u32 wheelFlags = 0;
    NxReal motorTorque = 0.0f, brakeTorque = 0.0f, steerAngle = 0.0f;
};

class NxDebugRenderable;

// the simulation scene as the actor uses it.
class SceneCore
{
public:
    virtual NpScene* GetNpScene() const = 0;                    // 04
    // null when the scene is out of space.
    virtual Shape* CreateShape(const ShapeCoreDesc& desc) = 0;  // 2c
    virtual BodyCore* CreateBody(const BodyCoreDesc& desc) = 0; // 3c
    // called with the material of a new shape before the shape is made. what it does is not known yet.
    virtual void UseMaterial(u16 material) = 0;                 // 8c

protected:
    ~SceneCore() = default;
};

enum class ActorMassResult : u32
{
    Done = 0,
    NoInertia = 1,      // a mesh shape has no inertia tensor
    NoSolidShape = 2,
};

class Actor
{
public:
    explicit Actor(SceneCore* scene);
    virtual ~Actor();
    Actor(const Actor&) = delete;
    Actor& operator=(const Actor&) = delete;

    u32 GetShapeCount() const;
    Shape* const* GetShapes() const;
    Shape* CreateShape(const NxShapeDesc& desc);
    NxShape* const* GetNxShapes() const;
    bool Load(const NxActorDesc& desc);
    // creates the shape and puts it among the others.
    Shape* AddShape(const NxShapeDesc& desc);
    void RemoveShape(Shape* shape);
    // sums the solid shapes. a positive density scales the result, else a positive mass sets the scale.
    // mass takes the total when it is not positive. pose is the frame of the principal axes, its position is kept on keepCenter.
    ActorMassResult ComputeMass(NxReal density, NxReal& mass, NxMat34& pose, NxVec3& inertia, bool keepCenter) const;
    // moves the shapes of an actor without a body from StaticPose to the new pose.
    void MoveStaticShapes(const NxMat34& pose);
    void SetFlags(u32 flags);
    void SetGroup(u16 group);
    void MarkChanged(bool thisFrame);

    NxMat34 GetGlobalPose() const;
    NxVec3 LocalToGlobal(const NxVec3& point) const;
    NxVec3 RotateToGlobal(const NxVec3& vector) const;
    NxMat33 GetCMassGlobalOrientation() const;
    NxMat34 GetCMassGlobalPose() const;
    // moves the body so that its centre of mass frame gets there.
    void SetCMassGlobalPose(const NxMat34& pose);
    NxReal ComputeKineticEnergy() const;
    void WakeUp();
    void Visualize(NxDebugRenderable& renderable) const;

    NxActor* Api = nullptr;         // 04
    SceneCore* Scene;               // 08
    BodyCore* SimulatedBody = nullptr;  // 0c
    Shape* RootShape = nullptr;     // 10: the only shape or the compound
    u32 Id;                         // 14
    u32 Flags = 0;                  // 18
    u32 ChangeStamp = 0xffffffff;   // 1c
    NxReal Density = 0.0f;          // 20
    u16 Group = 0;                  // 24
    void* Compartment = nullptr;    // 28
    NxMat34 StaticPose;             // 30: where an actor without a body stands

private:
    // the wrapper around several shapes.
    Shape* CreateCompound(u32 capacity) const;
    bool LoadShapes(const NxActorDesc& desc);
    bool ComputeBodyMass(const NxActorDesc& desc);
};

// 1 / v by component, or zero when one of them has no finite reciprocal.
NxVec3 NxReciprocal(const NxVec3& v);
bool NxSegmentBoundsOverlap(const NxVec3& start, const NxVec3& end, const NxVec3& min, const NxVec3& max);
