// joint classes of the physx 2.5 sdk interface.
#pragma once

#include "NxJointDescs.h"

class NxScene;

class NxJoint
{
public:
    virtual ~NxJoint() = default;
    virtual void getActors(NxActor** actor1, NxActor** actor2) = 0;
    virtual void setGlobalAnchor(const NxVec3& anchor) = 0;
    virtual void setGlobalAxis(const NxVec3& axis) = 0;
    virtual NxVec3 getGlobalAnchor() const = 0;
    virtual NxVec3 getGlobalAxis() const = 0;
    virtual NxJointState getState() = 0;
    virtual void setBreakable(NxReal maxForce, NxReal maxTorque) = 0;
    virtual void getBreakable(NxReal& maxForce, NxReal& maxTorque) = 0;
    virtual void setLimitPoint(const NxVec3& point, bool pointIsOnActor2 = true) = 0;
    virtual bool getLimitPoint(NxVec3& worldLimitPoint) = 0;
    virtual bool addLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane) = 0;
    virtual void purgeLimitPlanes() = 0;
    virtual void resetLimitPlaneIterator() = 0;
    virtual bool hasMoreLimitPlanes() = 0;
    virtual bool getNextLimitPlane(NxVec3& planeNormal, NxReal& planeD) = 0;
    virtual NxJointType getType() const = 0;
    virtual void setName(const char* name) = 0;
    virtual const char* getName() const = 0;
    virtual NxScene* getScene() const = 0;

    void* userData = nullptr;
    void* appData = nullptr;
};

template<class Desc>
class NxTypedJoint : public NxJoint
{
public:
    virtual void loadFromDesc(const Desc& desc) = 0;
    virtual void saveToDesc(Desc& desc) = 0;
};

using NxPrismaticJoint = NxTypedJoint<NxPrismaticJointDesc>;
using NxCylindricalJoint = NxTypedJoint<NxCylindricalJointDesc>;
using NxPointOnLineJoint = NxTypedJoint<NxPointOnLineJointDesc>;
using NxPointInPlaneJoint = NxTypedJoint<NxPointInPlaneJointDesc>;
using NxFixedJoint = NxTypedJoint<NxFixedJointDesc>;
using NxDistanceJoint = NxTypedJoint<NxDistanceJointDesc>;

class NxPulleyJoint : public NxTypedJoint<NxPulleyJointDesc>
{
public:
    virtual void setMotor(const NxMotorDesc& motor) = 0;
    virtual bool getMotor(NxMotorDesc& motor) = 0;
    virtual void setFlags(NxU32 flags) = 0;
    virtual NxU32 getFlags() = 0;
};

class NxRevoluteJoint : public NxTypedJoint<NxRevoluteJointDesc>
{
public:
    virtual void setLimits(const NxJointLimitPairDesc& limits) = 0;
    virtual bool getLimits(NxJointLimitPairDesc& limits) = 0;
    virtual void setMotor(const NxMotorDesc& motor) = 0;
    virtual bool getMotor(NxMotorDesc& motor) = 0;
    virtual void setSpring(const NxSpringDesc& spring) = 0;
    virtual bool getSpring(NxSpringDesc& spring) = 0;
    virtual NxReal getAngle() = 0;
    virtual NxReal getVelocity() = 0;
    virtual void setFlags(NxU32 flags) = 0;
    virtual NxU32 getFlags() = 0;
    virtual void setProjectionMode(NxJointProjectionMode mode) = 0;
    virtual NxJointProjectionMode getProjectionMode() = 0;
};

class NxSphericalJoint : public NxTypedJoint<NxSphericalJointDesc>
{
public:
    virtual void setFlags(NxU32 flags) = 0;
    virtual NxU32 getFlags() = 0;
    virtual void setProjectionMode(NxJointProjectionMode mode) = 0;
    virtual NxJointProjectionMode getProjectionMode() = 0;
};

class NxD6Joint : public NxTypedJoint<NxD6JointDesc>
{
public:
    virtual void setDrivePosition(const NxVec3& position) = 0;
    virtual void setDriveOrientation(const NxQuat& orientation) = 0;
    virtual void setDriveLinearVelocity(const NxVec3& velocity) = 0;
    virtual void setDriveAngularVelocity(const NxVec3& velocity) = 0;
};
