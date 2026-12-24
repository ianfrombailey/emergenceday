// what an actor and its body are made from. console offsets.
#pragma once

#include "NxArray.h"
#include "NxShapeDescs.h"

enum NxBodyFlag : u32
{
    NX_BF_FROZEN = 0x7e,        // the six directions a body cannot move in
    NX_BF_KINEMATIC = 0x80,
    NX_BF_VISUALIZATION = 0x100,
    NX_BF_ENERGY_SLEEP_TEST = 0x800,
};

struct NxBodyDesc
{
    bool isValid() const;

    NxMat34 massLocalPose;                  // 00
    NxVec3 massSpaceInertia;                // 30: zero to work it out from the shapes
    NxReal mass = 0.0f;                     // 3c
    NxVec3 linearVelocity;                  // 40
    NxVec3 angularVelocity;                 // 4c
    NxReal wakeUpCounter = 0.39999998f;     // 58
    NxReal linearDamping = 0.0f;            // 5c
    NxReal angularDamping = 0.05f;          // 60
    NxReal maxAngularVelocity = -1.0f;      // 64: this and the two below: the sdk's parameter unless positive
    NxReal CCDMotionThreshold = 0.0f;       // 68
    u32 flags = NX_BF_VISUALIZATION | NX_BF_ENERGY_SLEEP_TEST;    // 6c
    NxReal sleepLinearVelocity = -1.0f;     // 70
    NxReal sleepAngularVelocity = -1.0f;    // 74
    u32 solverIterationCount = 4;           // 78
    NxReal sleepEnergyThreshold = 0.005f;   // 7c
    NxReal sleepDamping = 0.0f;             // 80
};

enum NxActorFlag : u32
{
    NX_AF_DISABLE_COLLISION = 0x1,
    NX_AF_LOCK_COM = 0x4,       // keeps the centre of mass when the mass is worked out from the shapes
};

enum NxActorDescType : u32
{
    NX_ADT_SHAPELESS = 0,
    NX_ADT_DEFAULT = 1,
    NX_ADT_ALLOCATOR = 2,
};

struct NxActorDesc
{
    bool isValid() const;

    NxMat34 globalPose;                     // 00
    const NxBodyDesc* body = nullptr;       // 30: null for a static actor
    NxReal density = 0.0f;                  // 34
    u32 flags = 0;                          // 38
    u16 group = 0;                          // 3c
    void* compartment = nullptr;            // 40
    void* userData = nullptr;               // 44
    const char* name = nullptr;             // 48
    NxActorDescType type = NX_ADT_DEFAULT;  // 4c
    NxArray<NxShapeDesc*> shapes;           // 50
};

// what the simulation builds a body from.
struct BodyCoreDesc
{
    NxQuat orientation;                     // 00
    NxVec3 position;                        // 10
    NxQuat massLocalOrientation;            // 1c
    NxVec3 massLocalPosition;               // 2c
    NxVec3 linearVelocity;                  // 38
    NxVec3 angularVelocity;                 // 44
    NxReal wakeUpCounter = 0.0f;            // 50
    NxReal linearDamping = 0.0f;            // 54
    NxReal angularDamping = 0.0f;           // 58
    NxReal inverseMass = 1.0f;              // 5c
    NxVec3 inverseInertia;                  // 60
    NxReal sleepLinearVelocitySquared = 0.0f;   // 6c
    NxReal sleepAngularVelocitySquared = 0.0f;  // 70
    NxReal maxAngularVelocitySquared = 0.0f;    // 74
    NxReal CCDMotionThreshold = 0.0f;       // 78
    NxReal sleepEnergyThreshold = 0.0f;     // 7c
    NxReal sleepDamping = 0.0f;             // 80
    u32 flags = 0;                          // 84
    u32 solverIterationCount = 0;           // 88
    NxActor* actor = nullptr;               // 8c
};
