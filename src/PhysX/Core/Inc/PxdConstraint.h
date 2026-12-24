// the low level constraint interface (Pxd) that the joints use. a handle packs context, type and index.
#pragma once

#include "NxMath.h"

using PxdHandle = u32;

enum PxdConstraintType
{
    PXD_CONSTRAINT_PLANE_POINT = 1,
    PXD_CONSTRAINT_ANGULAR = 2,
};

enum PxdConstraintVector
{
    PXD_CONSTRAINT_ANCHOR_0,
    PXD_CONSTRAINT_ANCHOR_1,
    PXD_CONSTRAINT_AXIS_0,
    PXD_CONSTRAINT_AXIS_1,
};

enum PxdConstraintFloat
{
    PXD_CONSTRAINT_LINEAR_OFFSET = 4,
    PXD_CONSTRAINT_VELOCITY = 5,
    PXD_CONSTRAINT_MIN_FORCE = 6,
    PXD_CONSTRAINT_MAX_FORCE = 7,
    PXD_CONSTRAINT_APPLIED_FORCE = 8,
    PXD_CONSTRAINT_SPRING = 9,
    PXD_CONSTRAINT_DAMPING = 10,
};

enum PxdConstraintInt
{
    PXD_CONSTRAINT_BROKEN = 0x12,
};

enum PxdConstraintForceKind
{
    PXD_FORCE_NONE,
    PXD_FORCE_LINEAR,
    PXD_FORCE_ANGULAR,
};

// console offsets. the constructor is 829abdc0, all but the spring is zero.
struct PxdConstraintDesc
{
    u32 type = 0;                       // 00
    PxdHandle body[2] = {};             // 04
    NxVec3 anchor[2];                   // 0c
    NxVec3 axis[2];                     // 24
    NxReal offset = 0.0f;               // 3c
    NxReal velocity = 0.0f;             // 40
    NxReal minForce = 0.0f;             // 44
    NxReal maxForce = 0.0f;             // 48
    NxReal spring = NX_MAX_REAL;        // 4c: rigid by default
    NxReal damping = 0.0f;              // 50
    u32 forceLimited = 0;               // 54
    u32 contact = 0;                    // 58: only the wheel sets it, for the rows that push
};

enum PxdJointMotion
{
    PXD_MOTION_FREE,
    PXD_MOTION_LIMITED,
    PXD_MOTION_LOCKED,
};

// two bits for every axis of a joint. the order is x, y, z, twist, swing 1, swing 2 (drives: swing, slerp).
constexpr u32 PxdAxisBits(u32 value, int axis) { return (value & 3) << axis * 2; }

// the limits of a joint, in the order of the low level.
struct PxdJointLimits
{
    NxReal linear = 0.0f;
    NxReal swing1 = 0.0f;
    NxReal swing2 = 0.0f;
    NxReal twistHigh = 0.0f;
    NxReal twistLow = 0.0f;
};

// all six axes between two bodies in one constraint. console offsets, the constructor is 829ac980.
struct PxdJointDesc
{
    PxdHandle body[2] = {};             // 00
    NxVec3 anchor0;                     // 08
    NxQuat frame0;                      // 14: x is the joint axis, y the normal
    NxVec3 anchor1;                     // 24
    NxQuat frame1;                      // 30
    u32 motion = 0;                     // 40
    u32 drives = 0;                     // 44
    PxdJointLimits value;               // 48
    PxdJointLimits spring;              // 5c
    PxdJointLimits damping;             // 70
    PxdJointLimits restitution;         // 84
    // x, y, z, twist, swing, slerp
    NxReal driveSpring[6] = {};         // 98
    NxReal driveDamping[6] = {};        // b0
    NxReal driveForceLimit[6] = {NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}; // c8
    NxReal gearRatio = 0.0f;            // e0
    NxVec3 drivePosition;               // e4
    NxQuat driveOrientation;            // f0
    NxVec3 driveLinearVelocity;         // 100
    NxVec3 driveAngularVelocity;        // 10c
    NxReal maxForce = 0.0f;             // 118
    NxReal maxTorque = 0.0f;            // 11c
    u32 forceLimited = 0;               // 120
};
static_assert(sizeof(PxdJointDesc) == 0x124);

struct PxdForceTorque
{
    NxVec3 force;
    NxVec3 torque;
};



enum NxSdkParameter
{
    SDK_SKIN_WIDTH = 1,
    SDK_CCD_EPSILON = 70,
    SDK_VISUALIZATION_SCALE = 9,
    VISUALIZE_COLLISION_SHAPES = 39,
    NX_VISUALIZE_COLLISION_VERTEX_NORMALS = 42,
    NX_VISUALIZE_COLLISION_FACE_NORMALS = 43,
    NX_VISUALIZE_COLLISION_EDGES = 44,
    VISUALIZE_COLLISION_SKELETONS = 51,
};
// 82bd2cb8: the parameters of the sdk.
extern NxReal GNxSdkParameters[];
// 82bd2a54: counts the changes of the parameters.
extern u32 GNxSdkParameterChanges;

PxdHandle PxdConstraintCreate(PxdHandle context, const PxdConstraintDesc& desc);          // 829abe00
void PxdConstraintRelease(PxdHandle constraint);                                            // 829abe70
PxdHandle PxdJointAxesCreate(PxdHandle context, const PxdJointDesc& desc);                // 829ac9e8
void PxdJointAxesRelease(PxdHandle constraint);                                             // 829aca58
int PxdConstraintGetForceKind(PxdHandle constraint);                                        // 829abec0
void PxdConstraintSetFloat(PxdHandle constraint, int parameter, NxReal value);              // 829abf10
NxReal PxdConstraintGetFloat(PxdHandle constraint, int parameter);                          // 829abff8
void PxdConstraintSetVec3(PxdHandle constraint, int parameter, const NxVec3& value);        // 829ac118
int PxdConstraintGetInt(PxdHandle constraint, int parameter);                               // 829acb48
void PxdConstraintGetForceTorque(PxdHandle constraint, int parameter, PxdForceTorque& out); // 829accb0

enum PxdJointAxesParameter
{
    PXD_JOINT_FRAME_0 = 0,
    PXD_JOINT_FRAME_1 = 1,
    PXD_JOINT_MOTION = 2,
    PXD_JOINT_DRIVES = 3,
    PXD_JOINT_GEAR_RATIO = 0xb,
    PXD_JOINT_DRIVE_POSE = 0xc,
    PXD_JOINT_DRIVE_VELOCITY = 0xd,
    PXD_JOINT_FORCE_TORQUE = 0xe,
    PXD_JOINT_MAX_FORCE = 0xf,
    PXD_JOINT_MAX_TORQUE = 0x10,
    PXD_JOINT_REPORTS_FORCES = 0x11,
};

struct PxdJointDrivePose
{
    NxVec3 position;
    NxQuat orientation;
};

struct PxdJointDriveVelocity
{
    NxVec3 linear;
    NxVec3 angular;
};

void PxdJointAxesSetFloat(PxdHandle constraint, int parameter, NxReal value);                           // 829acaa8
void PxdJointAxesSetVelocity(PxdHandle constraint, int parameter, const PxdJointDriveVelocity& value);  // 829acc58
void PxdJointAxesSetPose(PxdHandle constraint, int parameter, const PxdJointDrivePose& value);          // 829acd20
