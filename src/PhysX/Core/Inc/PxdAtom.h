// the low level bodies (atoms) as the core uses them. numbers are console slots.
#pragma once

#include "PxdBroadPhase.h"

enum PxdAtomInt
{
    PXD_ATOM_ENABLED = 6,
    PXD_ATOM_SLEEPING = 7,
    PXD_ATOM_SOLVER_ITERATIONS = 8,
    PXD_ATOM_CCD_MOTION = 9,
};

enum PxdAtomVector
{
    PXD_ATOM_MASS = 0,                  // inverse mass, inverse inertia
    PXD_ATOM_VELOCITY = 2,              // linear, angular
    PXD_ATOM_ACCELERATION = 3,          // linear, angular
    PXD_ATOM_DAMPING = 4,               // linear, angular
    PXD_ATOM_MAX_VELOCITY = 5,          // linear, angular
    PXD_ATOM_STATE = 10,                // position, orientation, linear and angular velocity
};

// 829ab7f0
struct PxdAtomDesc
{
    u32 type = 0;                       // 00: 3 for a body
    NxVec3 position;                    // 04
    NxQuat orientation;                 // 10
    NxVec3 linearVelocity;              // 20
    NxVec3 angularVelocity;             // 2c
    NxVec3 linearAcceleration;          // 38
    NxVec3 angularAcceleration;         // 44
    NxVec3 inverseInertia;              // 50
    NxReal inverseMass = 0.0f;          // 5c
    NxReal maxLinearVelocity = NX_MAX_REAL;     // 60
    NxReal maxAngularVelocity = NX_MAX_REAL;    // 64
    NxReal linearDamping = 0.0f;        // 68
    NxReal angularDamping = 0.0f;       // 6c
    u32 solverIterations = 4;           // 70
};

// the position comes first here.
struct PxdAtomPose
{
    NxVec3 position;                    // 00
    NxQuat orientation;                 // 0c
};

class PxdAtom
{
public:
    virtual const NxReal* GetPose() const = 0;                                  // 00
    virtual void SetPose(const NxReal* pose) = 0;                               // 04
    virtual const NxReal* GetVelocity() const = 0;                              // 08
    virtual void SetVelocity(const NxReal* velocity) = 0;                       // 0c
    virtual const NxReal* GetAcceleration() const = 0;                          // 10
    virtual void SetAcceleration(const NxReal* acceleration) = 0;               // 14
    virtual void GetDamping(NxReal& linear, NxReal& angular) const = 0;         // 18
    virtual void SetDamping(NxReal linear, NxReal angular) = 0;                 // 1c
    virtual void GetMaxVelocity(NxReal& linear, NxReal& angular) const = 0;     // 20
    virtual void SetMaxVelocity(NxReal linear, NxReal angular) = 0;             // 24
    virtual void GetMass(NxReal* inverseInertia, NxReal& inverseMass) const = 0;        // 28
    virtual void SetMass(NxReal inverseMass, const NxReal* inverseInertia) = 0; // 2c
    virtual void SetSleeping(bool sleeping) = 0;                                // 34
    virtual void Enable() = 0;                                                  // 38
    virtual void Disable() = 0;                                                 // 3c
    virtual void SetSolverIterations(u32 count) = 0;                            // 44
    virtual void SetCCDMotion(bool enabled) = 0;                                // 4c
    virtual PxdHandle GetHandle() const = 0;                                    // 54
    virtual void Release() = 0;                                                 // 58

protected:
    ~PxdAtom() = default;
};

PxdHandle PxdAtomCreate(PxdHandle context, const PxdAtomDesc& desc);
void PxdAtomRelease(PxdHandle atom);
void PxdAtomSetInt(PxdHandle atom, int parameter, u32 value);
// values has two floats, four for the mass, six for velocities and 13 for the state.
void PxdAtomSetVector(PxdHandle atom, int parameter, const NxReal* values);
void PxdAtomGetVector(PxdHandle atom, int parameter, NxReal* values);        // 829abb78
void PxdAtomSetPose(PxdHandle atom, const PxdAtomPose& pose);
