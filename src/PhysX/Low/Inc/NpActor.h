// the public interface of an actor and what it calls on its simulated body.
#pragma once

#include "NxActorDescs.h"
#include "NxMath.h"

class NxScene;
class Body;

enum NxForceMode : u32
{
    NX_FORCE = 0,
    NX_IMPULSE = 1,
    NX_VELOCITY_CHANGE = 2,
    NX_SMOOTH_IMPULSE = 3,
    NX_SMOOTH_VELOCITY_CHANGE = 4,
    NX_ACCELERATION = 5,
};

// what the api calls on a simulated body. the simulation's Body implements it.
class BodyCore
{
public:
    // the body for the descriptors of joints and shapes.
    virtual Body* GetSimulationBody() = 0;
    virtual void Release() = 0;                         // 00: the scene deletes the body later
    virtual NxVec3 GetPosition() const = 0;             // 04
    virtual NxQuat GetOrientation() const = 0;          // 08
    virtual void SetPosition(const NxVec3& position) = 0;           // 0c
    virtual void SetOrientation(const NxQuat& orientation) = 0;     // 10
    virtual void SetPose(const NxVec3& position, const NxQuat& orientation) = 0;    // 14
    virtual NxVec3 GetLinearVelocity() const = 0;       // 18
    virtual void SetLinearVelocity(const NxVec3& velocity) = 0;     // 1c
    virtual NxVec3 GetAngularVelocity() const = 0;      // 20
    virtual void SetAngularVelocity(const NxVec3& velocity) = 0;    // 24
    virtual void AddForceAtPosition(const NxVec3& force, const NxVec3& position, NxForceMode mode) = 0;     // 28
    // either may be null.
    virtual void AddForce(const NxVec3* force, const NxVec3* torque, NxForceMode mode) = 0;     // 2c
    virtual NxReal GetWakeCounter() const = 0;          // 30
    virtual void WakeUp(NxReal wakeCounter) = 0;        // 34
    virtual bool IsSleeping() const = 0;                // 38
    virtual NxReal GetInverseMass() const = 0;          // 3c
    virtual void SetInverseMass(NxReal inverseMass) = 0;    // 40
    virtual NxVec3 GetInverseInertia() const = 0;       // 44: about the principal axes
    virtual void SetInverseInertia(const NxVec3& inverseInertia) = 0;   // 48
    virtual NxVec3 GetCMassLocalPosition() const = 0;   // 4c
    virtual NxQuat GetCMassLocalOrientation() const = 0;    // 50
    virtual void SetCMassLocalPosition(const NxVec3& position) = 0;         // 54
    virtual void SetCMassLocalOrientation(const NxQuat& orientation) = 0;   // 58
    virtual void SetCMassLocalPose(const NxVec3& position, const NxQuat& orientation) = 0;  // 5c
    virtual NxReal GetLinearDamping() const = 0;        // 60
    virtual void SetLinearDamping(NxReal damping) = 0;  // 64
    virtual NxReal GetAngularDamping() const = 0;       // 68
    virtual void SetAngularDamping(NxReal damping) = 0; // 6c
    virtual u32 GetFlags() const = 0;                   // 70
    virtual void SetFlags(u32 flags) = 0;               // 74
    virtual NxReal GetSleepLinearVelocitySquared() const = 0;   // 78
    virtual void SetSleepLinearVelocitySquared(NxReal value) = 0;   // 7c
    virtual NxReal GetSleepAngularVelocitySquared() const = 0;  // 80
    virtual void SetSleepAngularVelocitySquared(NxReal value) = 0;  // 84
    virtual NxReal GetMaxAngularVelocitySquared() const = 0;    // 88
    virtual void SetMaxAngularVelocitySquared(NxReal value) = 0;    // 8c
    virtual u32 GetSolverIterationCount() const = 0;    // 90
    virtual void SetSolverIterationCount(u32 count) = 0;    // 94
    virtual NxReal GetCCDMotionThreshold() const = 0;   // 98
    virtual void SetCCDMotionThreshold(NxReal threshold) = 0;   // 9c
    virtual void SetKinematic(bool kinematic) = 0;      // a0
    virtual void MovePosition(const NxVec3& position) = 0;      // a4
    virtual void MoveOrientation(const NxQuat& orientation) = 0;    // a8
    virtual void MovePose(const NxVec3& position, const NxQuat& orientation) = 0;   // ac

protected:
    ~BodyCore() = default;
};

struct NxActorDesc;
struct NxBodyDesc;
struct NxShapeDesc;
class NxShape;

// the numbers are console offsets.
class NxActor
{
public:
    virtual ~NxActor() = default;                                                                              // 00
    virtual NxScene* getScene() const = 0;
    virtual void saveToDesc(NxActorDesc& desc) = 0;                                                            // 08
    virtual void setName(const char* name) = 0;                                                                // 0c
    virtual const char* getName() const = 0;                                                                   // 10
    virtual void setGlobalPose(const NxMat34& pose) = 0;                                                       // 14
    virtual void setGlobalPosition(const NxVec3& position) = 0;                                                // 18
    virtual void setGlobalOrientation(const NxMat33& orientation) = 0;                                         // 1c
    virtual void setGlobalOrientationQuat(const NxQuat& orientation) = 0;                                      // 20
    virtual NxMat34 getGlobalPose() const = 0;                                                                 // 24
    virtual NxVec3 getGlobalPosition() const = 0;                                                              // 28
    virtual NxMat33 getGlobalOrientation() const = 0;                                                          // 2c
    virtual NxQuat getGlobalOrientationQuat() const = 0;                                                       // 30
    virtual void moveGlobalPose(const NxMat34& pose) = 0;                                                      // 34
    virtual void moveGlobalPosition(const NxVec3& position) = 0;                                               // 38
    virtual void moveGlobalOrientation(const NxMat33& orientation) = 0;                                        // 3c
    virtual void moveGlobalOrientationQuat(const NxQuat& orientation) = 0;                                     // 40
    virtual NxShape* createShape(const NxShapeDesc& desc) = 0;                                                 // 44
    virtual void releaseShape(NxShape& shape) = 0;                                                             // 48
    virtual u32 getNbShapes() const = 0;                                                                       // 4c
    virtual NxShape* const* getShapes() const = 0;                                                             // 50
    virtual void setGroup(u16 group) = 0;                                                                      // 54
    virtual u16 getGroup() const = 0;                                                                          // 58
    virtual void raiseActorFlag(u32 flag) = 0;                                                                 // 5c
    virtual void clearActorFlag(u32 flag) = 0;                                                                 // 60
    virtual bool readActorFlag(u32 flag) const = 0;                                                            // 64
    virtual bool isDynamic() const = 0;                                                                        // 68
    virtual void setCMassOffsetLocalPose(const NxMat34& pose) = 0;                                             // 6c
    virtual void setCMassOffsetLocalPosition(const NxVec3& position) = 0;                                      // 70
    virtual void setCMassOffsetLocalOrientation(const NxMat33& orientation) = 0;                               // 74
    virtual void setCMassOffsetGlobalPose(const NxMat34& pose) = 0;                                            // 78
    virtual void setCMassOffsetGlobalPosition(const NxVec3& position) = 0;                                     // 7c
    virtual void setCMassOffsetGlobalOrientation(const NxMat33& orientation) = 0;                              // 80
    virtual void setCMassGlobalPose(const NxMat34& pose) = 0;                                                  // 84
    virtual void setCMassGlobalPosition(const NxVec3& position) = 0;                                           // 88
    virtual void setCMassGlobalOrientation(const NxMat33& orientation) = 0;                                    // 8c
    virtual NxMat34 getCMassLocalPose() const = 0;                                                             // 90
    virtual NxVec3 getCMassLocalPosition() const = 0;                                                          // 94
    virtual NxMat33 getCMassLocalOrientation() const = 0;                                                      // 98
    virtual NxMat34 getCMassGlobalPose() const = 0;                                                            // 9c
    virtual NxVec3 getCMassGlobalPosition() const = 0;                                                         // a0
    virtual NxMat33 getCMassGlobalOrientation() const = 0;                                                     // a4
    virtual void setMass(NxReal mass) = 0;                                                                     // a8
    virtual NxReal getMass() const = 0;                                                                        // ac
    virtual void setMassSpaceInertiaTensor(const NxVec3& inertia) = 0;                                         // b0
    virtual NxVec3 getMassSpaceInertiaTensor() const = 0;                                                      // b4
    virtual NxMat33 getGlobalInertiaTensor() const = 0;                                                        // b8
    virtual NxMat33 getGlobalInertiaTensorInverse() const = 0;                                                 // bc
    virtual void updateMassFromShapes(NxReal density, NxReal totalMass) = 0;                                   // c0
    virtual void setLinearDamping(NxReal damping) = 0;                                                         // c4
    virtual NxReal getLinearDamping() const = 0;                                                               // c8
    virtual void setAngularDamping(NxReal damping) = 0;                                                        // cc
    virtual NxReal getAngularDamping() const = 0;                                                              // d0
    virtual void setLinearVelocity(const NxVec3& velocity) = 0;                                                // d4
    virtual void setAngularVelocity(const NxVec3& velocity) = 0;                                               // d8
    virtual NxVec3 getLinearVelocity() const = 0;                                                              // dc
    virtual NxVec3 getAngularVelocity() const = 0;                                                             // e0
    virtual void setMaxAngularVelocity(NxReal velocity) = 0;                                                   // e4
    virtual NxReal getMaxAngularVelocity() const = 0;                                                          // e8
    virtual void setCCDMotionThreshold(NxReal threshold) = 0;                                                  // ec
    virtual NxReal getCCDMotionThreshold() const = 0;                                                          // f0
    virtual void setLinearMomentum(const NxVec3& momentum) = 0;                                                // f4
    virtual void setAngularMomentum(const NxVec3& momentum) = 0;                                               // f8
    virtual NxVec3 getLinearMomentum() const = 0;                                                              // fc
    virtual NxVec3 getAngularMomentum() const = 0;                                                             // 100
    virtual void addForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode = NX_FORCE) = 0;  // 104
    virtual void addForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode = NX_FORCE) = 0; // 108
    virtual void addLocalForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode = NX_FORCE) = 0; // 10c
    virtual void addLocalForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode = NX_FORCE) = 0; // 110
    virtual void addForce(const NxVec3& force, NxForceMode mode = NX_FORCE) = 0;                               // 114
    virtual void addLocalForce(const NxVec3& force, NxForceMode mode = NX_FORCE) = 0;                          // 118
    virtual void addTorque(const NxVec3& torque, NxForceMode mode = NX_FORCE) = 0;                             // 11c
    virtual void addLocalTorque(const NxVec3& torque, NxForceMode mode = NX_FORCE) = 0;                        // 120
    virtual NxReal computeKineticEnergy() const = 0;                                                           // 124
    virtual NxVec3 getPointVelocity(const NxVec3& point) const = 0;                                            // 128
    virtual NxVec3 getLocalPointVelocity(const NxVec3& point) const = 0;                                       // 12c
    virtual bool isGroupSleeping() const = 0;                                                                  // 130
    virtual bool isSleeping() const = 0;                                                                       // 134
    virtual NxReal getSleepLinearVelocity() const = 0;                                                         // 138
    virtual void setSleepLinearVelocity(NxReal velocity) = 0;                                                  // 13c
    virtual NxReal getSleepAngularVelocity() const = 0;                                                        // 140
    virtual void setSleepAngularVelocity(NxReal velocity) = 0;                                                 // 144
    virtual void wakeUp(NxReal wakeCounter = 0.39999998f) = 0;                                                 // 148
    virtual void putToSleep() = 0;                                                                             // 14c
    virtual void raiseBodyFlag(u32 flag) = 0;                                                                  // 150
    virtual void clearBodyFlag(u32 flag) = 0;                                                                  // 154
    virtual bool readBodyFlag(u32 flag) const = 0;                                                             // 158
    virtual bool saveBodyToDesc(NxBodyDesc& desc) const = 0;                                                   // 15c
    virtual void setSolverIterationCount(u32 count) = 0;                                                       // 160
    virtual u32 getSolverIterationCount() const = 0;                                                           // 164

    virtual BodyCore* GetBody() const = 0;
    // where an actor without a body stands.
    virtual const NxMat34& GetStaticPose() const = 0;
    // keeps a dynamic actor awake after something it touches has changed.
    virtual void WakeUp() = 0;

    void* userData = nullptr;                           // 04
};
