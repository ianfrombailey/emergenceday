// the simulated body as far as the joints and effectors use it. the numbers are console offsets.
#pragma once

#include "InteractionScene.h"
#include "NpActor.h"
#include "Observer.h"
#include "Pose.h"
#include "PxdConstraint.h"

class BodyShape;
class JointSim;
class NxDebugRenderable;
class ProjectionForest;
class Scene;
struct BodyCoreDesc;

enum BodyFlag : u32
{
    BODY_NO_GRAVITY = 0x1,
    BODY_FROZEN_POSITION_X = 0x2,
    BODY_FROZEN_POSITION_Y = 0x4,
    BODY_FROZEN_POSITION_Z = 0x8,
    BODY_FROZEN_ROTATION_X = 0x10,
    BODY_FROZEN_ROTATION_Y = 0x20,
    BODY_FROZEN_ROTATION_Z = 0x40,
    BODY_FROZEN_ROTATION = 0x70,
    BODY_FROZEN = 0x7e,
    BODY_KINEMATIC = 0x80,
    BODY_VISUALIZATION = 0x100,
    BODY_FILTER_SLEEP_VELOCITY = 0x400,
    BODY_ENERGY_SLEEP_TEST = 0x800,
};

enum BodyState : u32
{
    BODY_ISLAND_CHANGED = 0x2,
    BODY_IN_PROJECTION_TREE = 0x8,
    BODY_STATE_20 = 0x20,
    BODY_HAS_CCD_SHAPES = 0x100,
    BODY_MOVES_FAST = 0x200,
    BODY_TURNS_FAST = 0x400,
    BODY_AT_IMPACT = 0x800,
    BODY_NO_STEP_TURN = 0x1000,
    BODY_INERTIA_OUTDATED = 0x2000,
    BODY_SHAPE_QUEUED = 0x4000,
    BODY_SHAPE_FOLLOWS = 0x8000,
    BODY_FORCES_WERE_SHARED = 0x10000,
};

enum BodyForceMode : u32
{
    BODY_FORCE = 0,
    BODY_IMPULSE = 1,
    BODY_VELOCITY_CHANGE = 2,
    BODY_SMOOTH_IMPULSE = 3,
    BODY_SMOOTH_VELOCITY_CHANGE = 4,
    BODY_ACCELERATION = 5,
};

enum BodyTargetBits : u32
{
    BODY_TARGET_POSITION = 1,
    BODY_TARGET_ORIENTATION = 2,
};

// where a kinematic body goes in the next step.
struct BodyTarget : CoreObject
{
    NxVec3 position;                                    // 00
    u32 set = 0;                                        // 0c
    NxQuat orientation;                                 // 10
};

class Body : public PxActor, public Observable, public BodyCore
{
    friend class Cloth;

public:
    using PxActor::PxActor;
    Body(Scene* scene, const BodyCoreDesc& desc, BodyShape* shape);
    ~Body() override;

    // takes the body out of the scene, which deletes it later.
    void Destroy() override;
    void Release() override;
    bool CanBeActive() override { return true; }
    bool IsReadyForSleeping() override;
    void OnActivate() override;
    void OnDeactivate() override;
    void OnInteractionsChanged(bool noneActive) override;

    Body* GetSimulationBody() override { return this; }
    u32 GetFlags() const override;
    NxVec3 GetPosition() const override;
    NxQuat GetOrientation() const override;
    void SetPosition(const NxVec3& position) override;
    void SetOrientation(const NxQuat& orientation) override;
    void SetPose(const NxVec3& position, const NxQuat& orientation) override;
    NxVec3 GetLinearVelocity() const override;
    void SetLinearVelocity(const NxVec3& velocity) override;
    NxVec3 GetAngularVelocity() const override;
    void SetAngularVelocity(const NxVec3& velocity) override;
    void AddForceAtPosition(const NxVec3& force, const NxVec3& position, NxForceMode mode) override;
    void AddForce(const NxVec3* force, const NxVec3* torque, NxForceMode mode) override;
    NxReal GetWakeCounter() const override;
    bool IsSleeping() const override;
    NxReal GetInverseMass() const override;
    void SetInverseMass(NxReal inverseMass) override;
    NxVec3 GetInverseInertia() const override;
    void SetInverseInertia(const NxVec3& inverseInertia) override;
    NxVec3 GetCMassLocalPosition() const override;
    NxQuat GetCMassLocalOrientation() const override;
    void SetCMassLocalPosition(const NxVec3& position) override;
    void SetCMassLocalOrientation(const NxQuat& orientation) override;
    void SetCMassLocalPose(const NxVec3& position, const NxQuat& orientation) override;
    NxReal GetLinearDamping() const override;
    void SetLinearDamping(NxReal damping) override;
    NxReal GetAngularDamping() const override;
    void SetAngularDamping(NxReal damping) override;
    void SetFlags(u32 flags) override;
    NxReal GetSleepLinearVelocitySquared() const override;
    void SetSleepLinearVelocitySquared(NxReal value) override;
    NxReal GetSleepAngularVelocitySquared() const override;
    void SetSleepAngularVelocitySquared(NxReal value) override;
    NxReal GetMaxAngularVelocitySquared() const override;
    void SetMaxAngularVelocitySquared(NxReal value) override;
    u32 GetSolverIterationCount() const override;
    void SetSolverIterationCount(u32 count) override;
    NxReal GetCCDMotionThreshold() const override;
    void SetCCDMotionThreshold(NxReal threshold) override;
    void SetKinematic(bool kinematic) override;
    void MovePosition(const NxVec3& position) override;
    void MoveOrientation(const NxQuat& orientation) override;
    void MovePose(const NxVec3& position, const NxQuat& orientation) override;

    void WakeUp(NxReal wakeCounter) override;
    // only ever makes the counter longer, and not right after the body was put to sleep.
    void KeepAwake(NxReal wakeCounter);
    // also stores the turn from the previous rotation as a velocity.
    void SetMassPose(const NxVec3& position, const NxQuat& rotation);
    void SetMassPosition(const NxVec3& position);
    void SetRootShape(BodyShape* shape);
    void SetBoundingSphere(const NxSphere* sphere);
    void UpdateActorPose();
    // the actor's pose has changed, tells the shapes.
    void OnMassPoseChanged();

    // the parts of a simulation step.
    // the new pose and velocity to the low level.
    void SendChanges();
    // the result of the solver.
    void ReadStep();
    void UpdateKinematicVelocity(NxReal timeStep, NxReal inverseTimeStep);
    // share divides the force between the contacts of the body, always sends it when nothing has changed too.
    void SendForces(NxReal timeStep, NxReal inverseTimeStep, bool always, bool share);
    void UpdateFastMotion(NxReal timeStep, NxReal inverseTimeStep);
    bool GetSweptBounds(NxBounds3& bounds) const;
    // to a point of the last step, for the continuous collision. false when an earlier impact is known.
    bool AdvancePosition(NxReal fraction);
    // stops the motion against the normal and leaves with speed 1.
    void LeaveAlong(const NxVec3& normal);              // 82a1fdb8
    bool AdvanceRotation(NxReal fraction);
    void Turn(NxReal timeStep);
    void ApplyFrozenAxes(NxReal timeStep, NxReal inverseTimeStep);
    // the api sees the state of this step from now on.
    void PublishState();
    // the velocity of a body that fell asleep is gone.
    void StopAsleep();
    void UpdateSleep(NxReal timeStep);

    // the bodies that joints hold together form an island.
    Body* GetIslandRoot();
    void MarkIslandChanged();
    void ResetIsland(bool wake);
    void AddJoint(JointSim* joint);
    void UpdateProjection();
    // takes all joints out of the island, they go to the list except one.
    void DissolveIsland(const JointSim* except, CoreArray<JointSim*>& joints);
    bool IsCollisionDisabledWith(const Body* other) const;
    void VisualizeIsland(NxDebugRenderable& renderable);

    bool CanMove() const { return !(Flags & BODY_KINEMATIC); }
    NxVec3 GetVelocityAt(const NxVec3& point) const { return AngularVelocity.Cross(point - MassPose.p) + LinearVelocity; }

private:
    void Load(const BodyCoreDesc& desc);
    void MarkChanged();
    void MarkForcesChanged();
    void MovedByStep(const Pose& pose);
    void SetVelocities(const NxVec3& linear, const NxVec3& angular);
    void RefilterContacts();
    void SendZeros(int parameter);
    const NxMat33& GetWorldInverseInertia();
    void MergeIslands(Body* other);
    void FallAsleep();
    void UpdateSleepByEnergy(NxReal timeStep);
    void UpdateSleepByVelocity(NxReal timeStep);
    // from the previous rotation to the current one as a velocity, for small turns.
    NxVec3 GetStepTurn(NxReal rate) const;
    void SetMassPoseFromActor();
    void OnActorPoseSet();
    void OnMassFrameSet();
    void SendMass();
    void SendDamping();

public:
    // the observers are at 58.
    NxVec3 LinearVelocity;                              // 74
    NxVec3 AngularVelocity;                             // 80
    Pose MassPose;                                      // 8c: center of mass in the world
    bool VelocityChanged = false;                       // a8
    bool PoseChanged = false;                           // a9
    PxdHandle LowLevelBody = 0;                         // ac
    NxQuat PreviousRotation;                            // b0
    Pose LocalMassPose;                                 // cc: center of mass in the actor
    NxVec3 PreviousMassPosition;                        // c0
    Pose ActorPose;                                     // e8
    u32 State = 0;                                      // 104
    u32 Flags = 0;                                      // 108
    u32 PoseStamp = 0;                                  // 10c
    BodyShape* RootShape = nullptr;                     // 110
    Scene* OwnerSimulation = nullptr;                   // 114
    int SleepStamp = -1;                                // 118: step in which the body was put to sleep
    NxReal SleepEnergyThreshold = 0.0f;                 // 11c
    NxReal SleepDamping = 0.0f;                         // 120
    NxVec3 SleepLinearSum;                              // 124: over the steps since the last wake up
    NxVec3 SleepAngularSum;                             // 130
    NxReal WakeCounter = 0.0f;                          // 13c
    ProjectionForest* Projection = nullptr;             // 140: only in the root of an island
    u32 FrameStamp = 0;                                 // 144: changes with the local mass pose
    Body* IslandRoot = this;                            // 148
    Body* IslandTail = this;                            // 14c
    u32 IslandRank = 0;                                 // 154
    Body* NextInIsland = nullptr;                       // 158
    u32 IslandSize = 1;                                 // 15c
    JointSim* Joints[2] = {};                           // 160
    NxVec3 SetLinear;                                   // 168: velocities and pose as the api set or read them
    NxVec3 SetAngular;                                  // 174
    bool Sleeping = false;                              // 180
    Pose SetPoseValue;                                  // 184
    NxReal LinearDamping = 0.0f;                        // 1a0
    NxReal AngularDamping = 0.0f;                       // 1a4
    NxReal InverseMass = 0.0f;                          // 1a8
    NxVec3 InverseInertia;                              // 1ac
    NxReal SleepLinearVelocitySquared = 0.0f;           // 1b8
    NxReal SleepAngularVelocitySquared = 0.0f;          // 1bc
    NxReal MaxAngularVelocitySquared = 0.0f;            // 1c0
    NxReal CCDMotionThreshold = 0.0f;                   // 1c4
    u32 SolverIterations = 0;                           // 1c8
    // accelerations for the next step. the smooth ones are spread over the steps of one simulate call.
    NxVec3 Force;                                       // 1cc
    NxVec3 Torque;                                      // 1d8
    NxVec3 SmoothForce;                                 // 1e4
    NxVec3 SmoothTorque;                                // 1f0
    u32 ContactCount = 0;                               // 1fc
    u32 PreviousContactCount = 0xffffffff;              // 200
    u8 ForcesChanged = 0;                               // 204: 2 with new forces, 1 to send that they are gone
    NxReal ImpactTime = NX_MAX_REAL;                    // 208
    NxVec3 StepLinearVelocity;                          // 20c
    NxVec3 StepAngularVelocity;                         // 218
    NxReal BoundingRadius = 0.0f;                       // 224: around the center of mass
    BodyTarget* Target = nullptr;                       // 228: only while kinematic
    NxActor* ApiActor = nullptr;                        // 22c
    u32 Id = 0;                                         // 230
    NxVec3 FilteredLinear;                              // 234
    NxVec3 FilteredAngular;                             // 240
    NxMat33 WorldInverseInertia;                        // 24c
};
