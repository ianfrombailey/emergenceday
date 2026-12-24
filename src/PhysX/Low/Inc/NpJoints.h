// the ten api joint classes.
#pragma once

#include "NpJointT.h"

NP_JOINT_INFO(PrismaticJoint, 0xf, "PrismaticJoint", 0x13, 0x14);
NP_JOINT_INFO(CylindricalJoint, 0xf, "CylindricalJoint", 0x14, 0x15);
NP_JOINT_INFO(PointOnLineJoint, 0x10, "NxPointOnLineJoint", 0x14, 0x15);
NP_JOINT_INFO(PointInPlaneJoint, 0xe, "NxPointInPlaneJoint", 0x15, 0x16);
NP_JOINT_INFO(FixedJoint, 0x10, "NxFixedJoint", 0x14, 0x15);
NP_JOINT_INFO(DistanceJoint, 0xf, "DistanceJoint", 0x13, 0x14);
NP_JOINT_INFO(PulleyJoint, 0x10, "NxPulleyJoint", 0x14, 0x15);
NP_JOINT_INFO(RevoluteJoint, 0xe, "NxRevoluteJoint", 0x12, 0x13);
NP_JOINT_INFO(SphericalJoint, 0x12, "NxSphericalJoint", 0x16, 0x17);
NP_JOINT_INFO(D6Joint, 0x10, "D6Joint", 0x14, 0x16);

// what the simulation joint gets from the descriptor.
inline PrismaticCoreDesc ToCoreDesc(const NxPrismaticJointDesc&) { return {}; }
inline CylindricalCoreDesc ToCoreDesc(const NxCylindricalJointDesc&) { return {}; }
inline PointOnLineCoreDesc ToCoreDesc(const NxPointOnLineJointDesc&) { return {}; }
inline PointInPlaneCoreDesc ToCoreDesc(const NxPointInPlaneJointDesc&) { return {}; }
inline FixedCoreDesc ToCoreDesc(const NxFixedJointDesc&) { return {}; }
DistanceCoreDesc ToCoreDesc(const NxDistanceJointDesc& desc);
PulleyCoreDesc ToCoreDesc(const NxPulleyJointDesc& desc);
RevoluteCoreDesc ToCoreDesc(const NxRevoluteJointDesc& desc);
SphericalCoreDesc ToCoreDesc(const NxSphericalJointDesc& desc);
D6CoreDesc ToCoreDesc(const NxD6JointDesc& desc);

class NpPrismaticJoint : public NpJointT<NxPrismaticJoint, NxPrismaticJointDesc, NpPrismaticJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxPrismaticJointDesc& desc) override;
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpCylindricalJoint : public NpJointT<NxCylindricalJoint, NxCylindricalJointDesc, NpCylindricalJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxCylindricalJointDesc& desc) override;
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpPointOnLineJoint : public NpJointT<NxPointOnLineJoint, NxPointOnLineJointDesc, NpPointOnLineJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxPointOnLineJointDesc& desc) override;
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpPointInPlaneJoint : public NpJointT<NxPointInPlaneJoint, NxPointInPlaneJointDesc, NpPointInPlaneJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxPointInPlaneJointDesc& desc) override;
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpFixedJoint : public NpJointT<NxFixedJoint, NxFixedJointDesc, NpFixedJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxFixedJointDesc& desc) override;
};

class NpDistanceJoint : public NpJointT<NxDistanceJoint, NxDistanceJointDesc, NpDistanceJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxDistanceJointDesc& desc) override;
    // the values of this joint type for the debugger.
    void WriteDetails(bool create);
    void saveToDesc(NxDistanceJointDesc& desc) override;
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpPulleyJoint : public NpJointT<NxPulleyJoint, NxPulleyJointDesc, NpPulleyJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxPulleyJointDesc& desc) override;
    // the values of this joint type for the debugger.
    void WriteDetails(bool create);
    void saveToDesc(NxPulleyJointDesc& desc) override;
    void setMotor(const NxMotorDesc& motor) override;
    bool getMotor(NxMotorDesc& motor) override { return Core->GetMotor(motor); }  // 82981fb8
    void setFlags(NxU32 flags) override;
    NxU32 getFlags() override { return Core->GetFlags(); }          // 829820d0
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpRevoluteJoint : public NpJointT<NxRevoluteJoint, NxRevoluteJointDesc, NpRevoluteJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxRevoluteJointDesc& desc) override;
    // the values of this joint type for the debugger.
    void WriteDetails(bool create);
    void saveToDesc(NxRevoluteJointDesc& desc) override;
    void setLimits(const NxJointLimitPairDesc& limits) override;
    bool getLimits(NxJointLimitPairDesc& limits) override { return Core->GetLimits(limits); }  // 829896a8
    void setMotor(const NxMotorDesc& motor) override;
    bool getMotor(NxMotorDesc& motor) override { return Core->GetMotor(motor); }  // 82981fb8
    void setSpring(const NxSpringDesc& spring) override;
    bool getSpring(NxSpringDesc& spring) override { return Core->GetSpring(spring); }  // 82989ad8
    NxReal getAngle() override { return Core->GetAngle(); }  // 82989b20
    NxReal getVelocity() override;
    void setFlags(NxU32 flags) override;
    NxU32 getFlags() override { return Core->GetFlags(); }          // 829820d0
    void setProjectionMode(NxJointProjectionMode mode) override { SetProjectionModeLocked(mode, 0x63); }  // 829893c0
    NxJointProjectionMode getProjectionMode() override { return Core->GetProjectionMode(); }          // 82986f68
    void Visualize(NxDebugRenderable& renderable) const override;

private:
    void WriteLimits(const NxJointLimitPairDesc& limits, bool create = false);
};

class NpSphericalJoint : public NpJointT<NxSphericalJoint, NxSphericalJointDesc, NpSphericalJointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxSphericalJointDesc& desc) override;
    // the values of this joint type for the debugger.
    void WriteDetails(bool create);
    void saveToDesc(NxSphericalJointDesc& desc) override;
    void setFlags(NxU32 flags) override;
    NxU32 getFlags() override { return Core->GetFlags(); }          // 829820d0
    void setProjectionMode(NxJointProjectionMode mode) override { SetProjectionModeLocked(mode, 0x7a); }  // 82986ea8
    NxJointProjectionMode getProjectionMode() override { return Core->GetProjectionMode(); }          // 82986f68
    void Visualize(NxDebugRenderable& renderable) const override;
};

class NpD6Joint : public NpJointT<NxD6Joint, NxD6JointDesc, NpD6JointInfo>
{
public:
    using NpJointT::NpJointT;
    void loadFromDesc(const NxD6JointDesc& desc) override;
    // the values of this joint type for the debugger.
    void WriteDetails(bool create);
    void saveToDesc(NxD6JointDesc& desc) override;
    void setDrivePosition(const NxVec3& value) override;
    void setDriveOrientation(const NxQuat& value) override;
    void setDriveLinearVelocity(const NxVec3& value) override;
    void setDriveAngularVelocity(const NxVec3& value) override;
    void Visualize(NxDebugRenderable& renderable) const override;

private:
    void WriteMotion(const char* name, NxD6JointMotion motion);
    void WriteSoftLimit(const std::string& name, const NxJointLimitSoftDesc& limit);
};
