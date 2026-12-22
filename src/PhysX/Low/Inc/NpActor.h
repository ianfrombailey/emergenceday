// api actor. only the parts the joints need so far.
#pragma once

#include "NxMath.h"

class NxScene;
class Body;

enum NxForceMode : u32
{
    NX_FORCE = 0,
};

enum NxBodyFlag : u32
{
    NX_BF_KINEMATIC = 0x80,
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

class NxActor
{
public:
    virtual NxMat34 getGlobalPose() const = 0;          // 24
    virtual NxVec3 getGlobalPosition() const = 0;       // 28
    virtual NxScene* getScene() const = 0;
    virtual BodyCore* GetBody() const = 0;
    // where an actor without a body stands.
    virtual const NxMat34& GetStaticPose() const = 0;
    // keeps a dynamic actor awake after something it touches has changed.
    virtual void WakeUp() = 0;

    void* userData = nullptr;                           // 04

protected:
    ~NxActor() = default;
};
