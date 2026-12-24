// joint descriptors of the physx 2.5 sdk interface. console offsets are in the comments.
#pragma once

#include "NxMath.h"

class NxActor;

enum NxJointState
{
    NX_JS_UNBOUND,
    NX_JS_SIMULATING,
    NX_JS_BROKEN,
};

enum NxJointType
{
    NX_JOINT_PRISMATIC,
    NX_JOINT_REVOLUTE,
    NX_JOINT_CYLINDRICAL,
    NX_JOINT_SPHERICAL,
    NX_JOINT_POINT_ON_LINE,
    NX_JOINT_POINT_IN_PLANE,
    NX_JOINT_DISTANCE,
    NX_JOINT_PULLEY,
    NX_JOINT_FIXED,
    NX_JOINT_D6,
};

enum NxJointFlag
{
    NX_JF_COLLISION_ENABLED = 1,
    NX_JF_VISUALIZATION = 2,
};

enum NxJointProjectionMode
{
    NX_JPM_NONE,
    NX_JPM_POINT_MINDIST,
};

enum NxDistanceJointFlag
{
    NX_DJF_MAX_DISTANCE_ENABLED = 1,
    NX_DJF_MIN_DISTANCE_ENABLED = 2,
    NX_DJF_SPRING_ENABLED = 4,
};

enum NxPulleyJointFlag
{
    NX_PJF_IS_RIGID = 1,
    NX_PJF_MOTOR_ENABLED = 2,
};

enum NxRevoluteJointFlag
{
    NX_RJF_LIMIT_ENABLED = 1,
    NX_RJF_MOTOR_ENABLED = 2,
    NX_RJF_SPRING_ENABLED = 4,
};

enum NxSphericalJointFlag
{
    NX_SJF_TWIST_LIMIT_ENABLED = 1,
    NX_SJF_SWING_LIMIT_ENABLED = 2,
    NX_SJF_TWIST_SPRING_ENABLED = 4,
    NX_SJF_SWING_SPRING_ENABLED = 8,
    NX_SJF_JOINT_SPRING_ENABLED = 16,
};

enum NxD6JointFlag
{
    NX_D6JOINT_SLERP_DRIVE = 1,
    NX_D6JOINT_GEAR_ENABLED = 2,
};

enum NxD6JointDriveType : u32
{
    NX_D6JOINT_DRIVE_POSITION = 1,
    NX_D6JOINT_DRIVE_VELOCITY = 2,
};

enum NxD6JointMotion
{
    NX_D6JOINT_MOTION_LOCKED,
    NX_D6JOINT_MOTION_LIMITED,
    NX_D6JOINT_MOTION_FREE,
};

struct NxSpringDesc
{
    NxReal spring = 0.0f;
    NxReal damper = 0.0f;
    NxReal targetValue = 0.0f;
};

struct NxMotorDesc
{
    NxReal velTarget = NX_MAX_REAL;
    NxReal maxForce = 0.0f;
    u32 freeSpin = 0;
};

struct NxJointLimitDesc
{
    NxReal value = 0.0f;
    NxReal restitution = 0.0f;
    NxReal hardness = 1.0f;
};

struct NxJointLimitPairDesc
{
    NxJointLimitDesc low;
    NxJointLimitDesc high;
};

struct NxJointLimitSoftDesc
{
    NxReal value = 0.0f;
    NxReal restitution = 0.0f;
    NxReal spring = 0.0f;
    NxReal damping = 0.0f;
};

struct NxJointLimitSoftPairDesc
{
    NxJointLimitSoftDesc low;
    NxJointLimitSoftDesc high;
};

struct NxJointDriveDesc
{
    u32 driveType = 0;
    NxReal spring = 0.0f;
    NxReal damping = 0.0f;
    NxReal forceLimit = NX_MAX_REAL;
};

class NxJointDesc
{
public:
    virtual ~NxJointDesc() = default;
    virtual void setToDefault() = 0;
    virtual bool isValid() const = 0;

    // both turn a frame of the world into the ones of the actors.
    void setGlobalAnchor(const NxVec3& anchor);         // 82956108
    void setGlobalAxis(const NxVec3& axis);             // 829561f0

    NxJointType type;                                   // 04
    NxActor* actor[2] = {};                             // 08
    NxVec3 localNormal[2] = {{1, 0, 0}, {1, 0, 0}};     // 10
    NxVec3 localAxis[2] = {{0, 0, 1}, {0, 0, 1}};       // 28
    NxVec3 localAnchor[2];                              // 40
    NxReal maxForce = NX_MAX_REAL;                      // 58
    NxReal maxTorque = NX_MAX_REAL;                     // 5c
    void* userData = nullptr;                           // 60
    const char* name = nullptr;                         // 64
    u32 jointFlags = NX_JF_VISUALIZATION;                    // 68

protected:
    explicit NxJointDesc(NxJointType inType) : type(inType) {}
    bool isBaseValid() const;                           // 82413618
};

class NxPrismaticJointDesc : public NxJointDesc
{
protected:
    NxPrismaticJointDesc() : NxJointDesc(NX_JOINT_PRISMATIC) {}
};

class NxCylindricalJointDesc : public NxJointDesc
{
protected:
    NxCylindricalJointDesc() : NxJointDesc(NX_JOINT_CYLINDRICAL) {}
};

class NxPointOnLineJointDesc : public NxJointDesc
{
protected:
    NxPointOnLineJointDesc() : NxJointDesc(NX_JOINT_POINT_ON_LINE) {}
};

class NxPointInPlaneJointDesc : public NxJointDesc
{
protected:
    NxPointInPlaneJointDesc() : NxJointDesc(NX_JOINT_POINT_IN_PLANE) {}
};

class NxFixedJointDesc : public NxJointDesc
{
protected:
    NxFixedJointDesc() : NxJointDesc(NX_JOINT_FIXED) {}
};

class NxDistanceJointDesc : public NxJointDesc
{
public:
    NxDistanceJointDesc() : NxJointDesc(NX_JOINT_DISTANCE) {}
    void setToDefault() override { *this = NxDistanceJointDesc(); }  // 82413598
    bool isValid() const override;                      // 8295b828

    NxReal maxDistance = 0.0f;                          // 6c
    NxReal minDistance = 0.0f;                          // 70
    NxSpringDesc spring;                                // 74
    u32 flags = 0;                                      // 80
};

class NxPulleyJointDesc : public NxJointDesc
{
public:
    NxPulleyJointDesc() : NxJointDesc(NX_JOINT_PULLEY) {}
    void setToDefault() override { *this = NxPulleyJointDesc(); }    // 8245dcc8
    bool isValid() const override;                      // 8245dd78

    NxVec3 pulley[2];                                   // 6c
    NxReal distance = 0.0f;                             // 84
    NxReal stiffness = 1.0f;                            // 88
    NxReal ratio = 1.0f;                                // 8c
    u32 flags = 0;                                      // 90
    NxMotorDesc motor;                                  // 94
};

class NxRevoluteJointDesc : public NxJointDesc
{
public:
    NxJointLimitPairDesc limit;                         // 6c
    NxMotorDesc motor;                                  // 84
    NxSpringDesc spring;                                // 90
    NxReal projectionDistance = 1.0f;                   // 9c
    NxReal projectionAngle = 0.0872f;                   // a0
    u32 flags = 0;                                      // a4
    NxJointProjectionMode projectionMode = NX_JPM_NONE; // a8

protected:
    NxRevoluteJointDesc() : NxJointDesc(NX_JOINT_REVOLUTE) {}
};

class NxSphericalJointDesc : public NxJointDesc
{
public:
    NxVec3 swingAxis = {0, 0, 1};                       // 6c
    NxReal projectionDistance = 1.0f;                   // 78
    NxJointLimitPairDesc twistLimit;                    // 7c
    NxJointLimitDesc swingLimit;                        // 94
    NxSpringDesc twistSpring;                           // a0
    NxSpringDesc swingSpring;                           // ac
    NxSpringDesc jointSpring;                           // b8
    u32 flags = 0;                                      // c4
    NxJointProjectionMode projectionMode = NX_JPM_NONE; // c8

protected:
    NxSphericalJointDesc() : NxJointDesc(NX_JOINT_SPHERICAL) {}
};

class NxD6JointDesc : public NxJointDesc
{
public:
    NxD6JointDesc() : NxJointDesc(NX_JOINT_D6) {}
    void setToDefault() override { *this = NxD6JointDesc(); }    // 82413788
    bool isValid() const override;                      // 82413878

    NxD6JointMotion xMotion = NX_D6JOINT_MOTION_FREE;   // 6c
    NxD6JointMotion yMotion = NX_D6JOINT_MOTION_FREE;   // 70
    NxD6JointMotion zMotion = NX_D6JOINT_MOTION_FREE;   // 74
    NxD6JointMotion swing1Motion = NX_D6JOINT_MOTION_FREE; // 78
    NxD6JointMotion swing2Motion = NX_D6JOINT_MOTION_FREE; // 7c
    NxD6JointMotion twistMotion = NX_D6JOINT_MOTION_FREE;  // 80
    NxJointLimitSoftDesc linearLimit;                   // 84
    NxJointLimitSoftDesc swing1Limit;                   // 94
    NxJointLimitSoftDesc swing2Limit;                   // a4
    NxJointLimitSoftPairDesc twistLimit;                // b4
    NxJointDriveDesc xDrive;                            // d4
    NxJointDriveDesc yDrive;                            // e4
    NxJointDriveDesc zDrive;                            // f4
    NxJointDriveDesc swingDrive;                        // 104
    NxJointDriveDesc twistDrive;                        // 114
    NxJointDriveDesc slerpDrive;                        // 124
    NxVec3 drivePosition;                               // 134
    NxQuat driveOrientation;                            // 140
    NxVec3 driveLinearVelocity;                         // 150
    NxVec3 driveAngularVelocity;                        // 15c
    NxJointProjectionMode projectionMode = NX_JPM_NONE; // 168
    NxReal projectionDistance = 0.1f;                   // 16c
    NxReal projectionAngle = 0.0872f;                   // 170
    NxReal gearRatio = 1.0f;                            // 174
    u32 flags = 0;                                      // 178
};
