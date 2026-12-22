// the simulation side of a joint. the api joints (Np*) hold one and forward to it.
// the numbers are the console vtable offsets.
#pragma once

#include "NxJointDescs.h"

class Body;
class NpJoint;

// what every joint type hands to its simulation joint, in the order the console builds it.
struct JointCoreDesc
{
    NxQuat localFrame[2];                               // 00: columns normal, axis x normal, axis
    NxVec3 localAnchor[2];                              // 20
    Body* body[2] = {};                                 // 38
    NpJoint* apiJoint = nullptr;                        // 40
    NxReal maxForce = 0.0f;                             // 44
    NxReal maxTorque = 0.0f;                            // 48
    u32 jointFlags = 0;                                 // 4c
    NxJointType type = NX_JOINT_PRISMATIC;              // 50
};

struct PrismaticCoreDesc {};
struct CylindricalCoreDesc {};
struct PointOnLineCoreDesc {};
struct PointInPlaneCoreDesc {};
struct FixedCoreDesc {};

struct DistanceCoreDesc
{
    NxReal minDistance;
    NxReal maxDistance;
    NxSpringDesc spring;
    u32 flags;
};

struct PulleyCoreDesc
{
    NxVec3 pulley[2];
    NxReal distance;
    NxReal stiffness;
    NxReal ratio;
    NxMotorDesc motor;
    u32 flags;
};

struct RevoluteCoreDesc
{
    NxJointLimitPairDesc limit;
    NxMotorDesc motor;
    NxSpringDesc spring;
    NxJointProjectionMode projectionMode;
    NxReal projectionDistance;
    NxReal projectionAngle;
    u32 flags;
};

struct SphericalCoreDesc
{
    NxJointLimitDesc swingLimit;
    NxJointLimitPairDesc twistLimit;
    NxSpringDesc twistSpring;
    NxSpringDesc swingSpring;
    NxSpringDesc jointSpring;
    NxVec3 swingAxis;
    NxJointProjectionMode projectionMode;
    NxReal projectionDistance;
    u32 flags;
};

struct D6CoreDesc
{
    NxD6JointMotion linearMotion[3];                    // x, y, z
    NxD6JointMotion angularMotion[3];                   // twist, swing 1, swing 2
    NxJointLimitSoftDesc linearLimit;
    NxJointLimitSoftDesc swing1Limit;
    NxJointLimitSoftDesc swing2Limit;
    NxJointLimitSoftPairDesc twistLimit;
    NxJointDriveDesc linearDrive[3];
    NxJointDriveDesc twistDrive;
    NxJointDriveDesc swingDrive;
    NxJointDriveDesc slerpDrive;
    NxVec3 drivePosition;
    NxQuat driveOrientation;
    NxVec3 driveLinearVelocity;
    NxVec3 driveAngularVelocity;
    NxJointProjectionMode projectionMode;
    NxReal projectionDistance;
    NxReal projectionAngle;
    NxReal gearRatio;
    u32 flags;
};

class Joint
{
public:
    virtual void LoadFromDesc(const JointCoreDesc& desc, const D6CoreDesc& d6) = 0;                       // 000
    virtual void LoadFromDesc(const JointCoreDesc& desc, const PulleyCoreDesc& pulley) = 0;               // 004
    virtual void LoadFromDesc(const JointCoreDesc& desc, const DistanceCoreDesc& distance) = 0;           // 008
    virtual void LoadFromDesc(const JointCoreDesc& desc, const SphericalCoreDesc& spherical) = 0;         // 00c
    virtual void LoadFromDesc(const JointCoreDesc& desc, const RevoluteCoreDesc& revolute) = 0;           // 010
    virtual void LoadFromDesc(const JointCoreDesc& desc, const FixedCoreDesc& fixed) = 0;                 // 014
    virtual void LoadFromDesc(const JointCoreDesc& desc, const PointInPlaneCoreDesc& pointInPlane) = 0;   // 018
    virtual void LoadFromDesc(const JointCoreDesc& desc, const PointOnLineCoreDesc& pointOnLine) = 0;     // 01c
    virtual void LoadFromDesc(const JointCoreDesc& desc, const CylindricalCoreDesc& cylindrical) = 0;     // 020
    virtual void LoadFromDesc(const JointCoreDesc& desc, const PrismaticCoreDesc& prismatic) = 0;         // 024
    virtual void Release() = 0;                                                                           // 028

    virtual NxVec3 GetLocalAnchor(int index) const = 0;                                                   // 038
    virtual NxQuat GetLocalFrame(int index) const = 0;                                                    // 03c
    virtual void SetLocalAnchor(int index, const NxVec3& anchor) = 0;                                     // 040
    virtual void SetLocalFrame(int index, const NxQuat& frame) = 0;                                       // 044
    virtual void GetBreakable(NxReal& maxForce, NxReal& maxTorque) const = 0;                             // 04c
    virtual void SetBreakable(NxReal maxForce, NxReal maxTorque) = 0;                                     // 050
    virtual NxJointState GetState() const = 0;                                                            // 058
    virtual Body* GetBody(int index) const = 0;                                                           // 05c
    virtual NxJointType GetType() const = 0;                                                              // 060
    virtual u32 GetJointFlags() const = 0;                                                                // 068
    virtual void SetProjectionMode(NxJointProjectionMode mode) = 0;                                       // 06c
    virtual NxJointProjectionMode GetProjectionMode() const = 0;                                          // 070

    virtual void SetLimitPoint(const NxVec3& point, bool pointIsOnActor2) = 0;                            // 078
    // true when the point is on the second actor.
    virtual bool GetLimitPoint(NxVec3& worldLimitPoint) const = 0;                                        // 07c
    virtual bool AddLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane) = 0;                     // 080
    virtual void PurgeLimitPlanes() = 0;                                                                  // 084
    virtual void ResetLimitPlaneIterator() = 0;                                                           // 088
    virtual bool HasMoreLimitPlanes() const = 0;                                                          // 08c
    virtual bool GetNextLimitPlane(NxVec3& planeNormal, NxReal& planeD) = 0;                              // 090

    virtual NxReal GetMaxDistance() const = 0;                                                            // 0a0
    virtual NxReal GetMinDistance() const = 0;                                                            // 0a4
    virtual u32 GetDistanceFlags() const = 0;                                                             // 0a8
    virtual NxVec3 GetPulley(int index) const = 0;                                                        // 0bc
    virtual NxReal GetPulleyDistance() const = 0;                                                         // 0c0
    virtual NxReal GetPulleyStiffness() const = 0;                                                        // 0c4
    virtual NxReal GetPulleyRatio() const = 0;                                                            // 0c8

    virtual void SetLimits(const NxJointLimitPairDesc& limits) = 0;                                       // 0cc
    virtual bool GetLimits(NxJointLimitPairDesc& limits) const = 0;                                       // 0d0
    virtual void SetMotor(const NxMotorDesc& motor) = 0;                                                  // 0d4
    virtual bool GetMotor(NxMotorDesc& motor) const = 0;                                                  // 0d8
    virtual void SetSpring(const NxSpringDesc& spring) = 0;                                               // 0dc
    virtual bool GetSpring(NxSpringDesc& spring) const = 0;                                               // 0e0
    virtual void GetRevoluteProjection(NxReal& distance, NxReal& angle) const = 0;                        // 0e8
    virtual NxReal GetAngle() const = 0;                                                                  // 0ec

    virtual NxJointLimitPairDesc GetTwistLimit() const = 0;                                               // 0f4
    virtual NxJointLimitDesc GetSwingLimit() const = 0;                                                   // 0fc
    virtual void SetFlags(u32 flags) = 0;                                                                 // 100
    virtual u32 GetFlags() const = 0;                                                                     // 104
    virtual NxSpringDesc GetTwistSpring() const = 0;                                                      // 114
    virtual NxSpringDesc GetSwingSpring() const = 0;                                                      // 118
    virtual NxSpringDesc GetJointSpring() const = 0;                                                      // 11c
    virtual NxVec3 GetSwingAxis() const = 0;                                                              // 124
    virtual NxReal GetSphericalProjectionDistance() const = 0;                                            // 12c

    virtual NxD6JointMotion GetLinearMotion(int axis) const = 0;                                          // 130
    virtual NxD6JointMotion GetAngularMotion(int axis) const = 0;                                         // 134
    virtual NxJointLimitSoftDesc GetLinearLimit() const = 0;                                              // 138
    virtual NxJointLimitSoftDesc GetSwing1Limit() const = 0;                                              // 13c
    virtual NxJointLimitSoftDesc GetSwing2Limit() const = 0;                                              // 140
    virtual NxJointLimitSoftPairDesc GetSoftTwistLimit() const = 0;                                       // 144
    virtual NxJointDriveDesc GetLinearDrive(int axis) const = 0;                                          // 148
    virtual NxJointDriveDesc GetSwingDrive() const = 0;                                                   // 14c
    virtual NxJointDriveDesc GetTwistDrive() const = 0;                                                   // 150
    virtual NxJointDriveDesc GetSlerpDrive() const = 0;                                                   // 154
    virtual void GetDrivePose(NxVec3& position, NxQuat& orientation) const = 0;                           // 158
    virtual void GetDriveVelocity(NxVec3& linear, NxVec3& angular) const = 0;                             // 15c
    virtual void GetD6Projection(NxReal& distance, NxReal& angle) const = 0;                              // 160
    virtual void SetDrivePosition(const NxVec3& position) = 0;                                            // 164
    virtual void SetDriveOrientation(const NxQuat& orientation) = 0;                                      // 168
    virtual void SetDriveLinearVelocity(const NxVec3& velocity) = 0;                                      // 16c
    virtual void SetDriveAngularVelocity(const NxVec3& velocity) = 0;                                     // 170
    virtual NxReal GetGearRatio() const = 0;                                                              // 174

protected:
    ~Joint() = default;
};
