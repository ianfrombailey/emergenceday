// the objects behind the handles of the low level. numbers are console slots.
#pragma once

#include "PxdBroadPhase.h"
#include "PxdContact.h"
#include "PxdStep.h"

class PxdContact
{
public:
    virtual u32 GetPointCount() const = 0;                                      // 30
    virtual void GetPoints(PxdHandle* points) const = 0;                        // 34
    virtual u32 AddPage(PxdHandle page) = 0;                                    // 4c
    virtual u32 RemovePage(PxdHandle page) = 0;                                 // 50
    virtual void WakeUp() = 0;                                                  // 54
    virtual void PutToSleep() = 0;                                              // 58
    virtual PxdHandle GetHandle() const = 0;                                    // 68
    virtual void Release() = 0;                                                 // 6c

protected:
    ~PxdContact() = default;
};

// one row of the solver.
class PxdConstraint
{
public:
    virtual PxdHandle GetHandle() const = 0;                                    // 00
    virtual void Release() = 0;                                                 // 04
    virtual int GetForceKind() const = 0;                                       // 0c
    virtual void SetAnchor0(const NxVec3& anchor) = 0;                          // 14
    virtual void SetAnchor1(const NxVec3& anchor) = 0;                          // 1c
    virtual void SetAxis0(const NxVec3& axis) = 0;                              // 24
    virtual void SetAxis1(const NxVec3& axis) = 0;                              // 2c
    virtual NxReal GetOffset() const = 0;                                       // 30
    virtual void SetOffset(NxReal offset) = 0;                                  // 34
    virtual NxReal GetVelocity() const = 0;                                     // 38
    virtual void SetVelocity(NxReal velocity) = 0;                              // 3c
    virtual NxReal GetMinForce() const = 0;                                     // 40
    virtual void SetMinForce(NxReal force) = 0;                                 // 44
    virtual NxReal GetMaxForce() const = 0;                                     // 48
    virtual void SetMaxForce(NxReal force) = 0;                                 // 4c
    virtual NxReal GetAppliedForce() const = 0;                                 // 50
    virtual NxReal GetSpring() const = 0;                                       // 54
    virtual void SetSpring(NxReal spring) = 0;                                  // 58
    virtual NxReal GetDamping() const = 0;                                      // 5c
    virtual void SetDamping(NxReal damping) = 0;                                // 60

protected:
    ~PxdConstraint() = default;
};

class PxdContactPoint
{
public:
    virtual PxdHandle GetHandle() const = 0;                                    // 00
    virtual void Release() = 0;                                                 // 04
    virtual PxdContactPointPose GetPose0() const = 0;                           // 0c
    virtual void SetPose0(const PxdContactPointPose& pose) = 0;                 // 10
    virtual PxdContactPointPose GetPose1() const = 0;                           // 14
    virtual void SetPose1(const PxdContactPointPose& pose) = 0;                 // 18
    virtual NxVec3 GetError() const = 0;                                        // 1c
    virtual void SetError(const NxVec3& error) = 0;                             // 20
    virtual NxVec3 GetTarget() const = 0;                                       // 24
    virtual void SetTarget(const NxVec3& target) = 0;                           // 28
    virtual NxVec3 GetForce() const = 0;                                        // 2c
    virtual NxReal GetMinImpulse() const = 0;                                   // 30
    virtual void SetMinImpulse(NxReal impulse) = 0;                             // 34
    virtual NxReal GetMaxImpulse() const = 0;                                   // 38
    virtual void SetMaxImpulse(NxReal impulse) = 0;                             // 3c
    virtual NxReal GetFriction(int index) const = 0;                            // 40, 48, 50, 58
    virtual void SetFriction(int index, NxReal friction) = 0;                   // 44, 4c, 54, 5c
    virtual NxReal GetRestitution() const = 0;                                  // 60
    virtual void SetRestitution(NxReal restitution) = 0;                        // 64
    virtual bool IsAnisotropic() const = 0;                                     // 68
    virtual void SetAnisotropic(bool anisotropic) = 0;                          // 6c
    virtual bool ReportsForces() const = 0;                                     // 70
    virtual void SetReportsForces(bool reports) = 0;                            // 74
    virtual u32 GetFeature0() const = 0;                                        // 78
    virtual u32 GetFeature1() const = 0;                                        // 7c

protected:
    ~PxdContactPoint() = default;
};

class PxdJointAxes
{
public:
    virtual PxdHandle GetHandle() const = 0;                                    // 00
    virtual void Release() = 0;                                                 // 04
    virtual void SetFrame0(const PxdJointDrivePose& frame) = 0;                 // 10
    virtual void SetFrame1(const PxdJointDrivePose& frame) = 0;                 // 18
    virtual u32 GetMotion() const = 0;                                          // 1c
    virtual u32 GetDrives() const = 0;                                          // 24
    virtual void SetGearRatio(NxReal ratio) = 0;                                // 68
    virtual void SetDrivePose(const PxdJointDrivePose& pose) = 0;               // 70
    virtual void GetDriveVelocity(NxVec3& linear, NxVec3& angular) const = 0;   // 74
    virtual void SetDriveVelocity(const NxVec3& linear, const NxVec3& angular) = 0;     // 78
    virtual void SetMaxForce(NxReal force) = 0;                                 // 80
    virtual void SetMaxTorque(NxReal torque) = 0;                               // 88
    virtual void GetForceTorque(NxVec3& force, NxVec3& torque) const = 0;       // 8c
    virtual bool ReportsForces() const = 0;                                     // 90
    virtual bool IsBroken() const = 0;                                          // 98

protected:
    ~PxdJointAxes() = default;
};

class PxdTask
{
public:
    virtual void Release() = 0;                                                 // 04
    virtual int Wait() = 0;                                                     // 08

protected:
    ~PxdTask() = default;
};
