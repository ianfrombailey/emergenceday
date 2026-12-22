#include "NpJoints.h"

namespace
{
constexpr u32 ColorWhite = 0x00ffffff;
constexpr u32 ColorGrey = 0x00f0f0f0;

bool DrawsWorldAxes() { return GNxParameters->getParameter(NX_VISUALIZE_JOINT_WORLD_AXES) != 0.0f; }
bool DrawsAnyAxes()
{
    return DrawsWorldAxes() || GNxParameters->getParameter(NX_VISUALIZE_JOINT_LOCAL_AXES) != 0.0f;
}
NxReal WorldAxesScale()
{
    return GNxParameters->getParameter(NX_VISUALIZATION_SCALE) *
           GNxParameters->getParameter(NX_VISUALIZE_JOINT_WORLD_AXES);
}
}

// 8298c118
void NpPrismaticJoint::loadFromDesc(const NxPrismaticJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, PrismaticCoreDesc()); });
}

// 82988ac8
void NpCylindricalJoint::loadFromDesc(const NxCylindricalJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, CylindricalCoreDesc()); });
}

// 829864f0
void NpPointOnLineJoint::loadFromDesc(const NxPointOnLineJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, PointOnLineCoreDesc()); });
}

// 82985708
void NpPointInPlaneJoint::loadFromDesc(const NxPointInPlaneJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, PointInPlaneCoreDesc()); });
}

// 82984940
void NpFixedJoint::loadFromDesc(const NxFixedJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, FixedCoreDesc()); });
}

// 8298bb68, one function for both classes.
void NpPrismaticJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (DrawsWorldAxes())
        renderable.AddArrow(GetGlobalAnchor(), GetGlobalAxis(), 1.0f, WorldAxesScale(), ColorWhite);
}
void NpCylindricalJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (DrawsWorldAxes())
        renderable.AddArrow(GetGlobalAnchor(), GetGlobalAxis(), 1.0f, WorldAxesScale(), ColorWhite);
}

// 82985e28
void NpPointOnLineJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (!DrawsWorldAxes())
        return;
    const NxVec3 anchor = GetGlobalAnchor();
    const NxVec3 axis = GetGlobalAxis() * WorldAxesScale();
    DrawAxes(renderable, anchor, WorldAxesScale());
    renderable.AddLine(anchor - axis, anchor + axis, ColorWhite);
}

// 82985058
void NpPointInPlaneJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (!DrawsWorldAxes())
        return;
    const NxVec3 anchor = GetGlobalAnchor();
    DrawAxes(renderable, anchor, WorldAxesScale());
    renderable.AddLine(anchor, anchor + GetGlobalAxis() * WorldAxesScale(), ColorWhite);
}

// 82986f80, one function for both classes.
void NpSphericalJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (DrawsWorldAxes())
        DrawAxes(renderable, GetGlobalAnchor(), WorldAxesScale());
}
void NpD6Joint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (DrawsWorldAxes())
        DrawAxes(renderable, GetGlobalAnchor(), WorldAxesScale());
}

void NpRevoluteJoint::Visualize(NxDebugRenderable& renderable) const { NOT_DECOMPILED(0x8298a128); }

// 829838a0
void NpDistanceJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (DrawsAnyAxes())
        renderable.AddLine(GetWorldAnchor(0), GetWorldAnchor(1), ColorGrey);
}

// 829825c8
void NpPulleyJoint::Visualize(NxDebugRenderable& renderable) const
{
    NpJoint::Visualize(renderable);
    if (!DrawsAnyAxes())
        return;
    for (int i = 0; i < 2; ++i)
        renderable.AddLine(GetWorldAnchor(i), Core->GetPulley(i), ColorGrey);
}

// 82983a28
void NpDistanceJoint::loadFromDesc(const NxDistanceJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, DistanceCoreDesc{desc.minDistance, desc.maxDistance, desc.spring, desc.flags});
        if (!GNxRemoteDebugger->isConnected())
            return;
        NxSpringDesc spring;
        Core->GetSpring(spring);
        const u32 flags = Core->GetDistanceFlags();
        NpWriteJoint(this, "Max distance enabled", (flags & NX_DJF_MAX_DISTANCE_ENABLED) != 0);
        NpWriteJoint(this, "Min distance enabled", (flags & NX_DJF_MIN_DISTANCE_ENABLED) != 0);
        NpWriteJoint(this, "Spring enabled", (flags & NX_DJF_SPRING_ENABLED) != 0);
        NpWriteJoint(this, "Max distance", Core->GetMaxDistance());
        NpWriteJoint(this, "Min distance", Core->GetMinDistance());
        WriteSpring(spring);
    });
}

// 82983318
void NpDistanceJoint::saveToDesc(NxDistanceJointDesc& desc)
{
    desc.maxDistance = Core->GetMaxDistance();
    desc.minDistance = Core->GetMinDistance();
    Core->GetSpring(desc.spring);
    desc.flags = Core->GetDistanceFlags();
    SaveBase(desc, userData);
}

// 829827a0
void NpPulleyJoint::loadFromDesc(const NxPulleyJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, PulleyCoreDesc{{desc.pulley[0], desc.pulley[1]}, desc.distance, desc.stiffness, desc.ratio,
                                          desc.motor, desc.flags});
        if (!GNxRemoteDebugger->isConnected())
            return;
        NxMotorDesc motor;
        Core->GetMotor(motor);
        WriteFlag("Motor enabled", NX_PJF_MOTOR_ENABLED);
        WriteFlag("Rigid", NX_PJF_IS_RIGID);
        NpWriteJoint(this, "Pulley point 1", Core->GetPulley(0));
        NpWriteJoint(this, "Pulley point 2", Core->GetPulley(1));
        NpWriteJoint(this, "Pulley ratio", Core->GetPulleyRatio());
        WriteMotor(motor);
    });
}

// 82981cc8
void NpPulleyJoint::saveToDesc(NxPulleyJointDesc& desc)
{
    SaveBase(desc, userData);
    desc.pulley[0] = Core->GetPulley(0);
    desc.pulley[1] = Core->GetPulley(1);
    desc.distance = Core->GetPulleyDistance();
    desc.stiffness = Core->GetPulleyStiffness();
    desc.ratio = Core->GetPulleyRatio();
    desc.flags = Core->GetFlags();
    Core->GetMotor(desc.motor);
}

// 82981dc0
void NpPulleyJoint::setMotor(const NxMotorDesc& motor)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        return ReportLocked("setMotor", 0x53);
    if (!CheckBroken("NpPulleyJoint::setMotor: Joint is broken. Broken joints can't be manipulated!", 0x54))
        return;
    Core->SetMotor(motor);
    WakeActors();
    WriteMotor(motor);
}

// 82982008
void NpPulleyJoint::setFlags(NxU32 flags)
{
    SetAndWake("setFlags", 0x64, [&] { Core->SetFlags(flags); });
}

void NpRevoluteJoint::WriteLimits(const NxJointLimitPairDesc& limits)
{
    NpWriteJoint(this, "Limit high", limits.high.value);
    NpWriteJoint(this, "Limit high restitution", limits.high.restitution);
    NpWriteJoint(this, "Limit low", limits.low.value);
    NpWriteJoint(this, "Limit low restitution", limits.low.restitution);
}

// 8298af60
void NpRevoluteJoint::loadFromDesc(const NxRevoluteJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, RevoluteCoreDesc{desc.limit, desc.motor, desc.spring, desc.projectionMode,
                                            desc.projectionDistance, desc.projectionAngle, desc.flags});
        if (!GNxRemoteDebugger->isConnected())
            return;
        NxJointLimitPairDesc limits;
        NxMotorDesc motor;
        NxSpringDesc spring;
        Core->GetLimits(limits);
        Core->GetMotor(motor);
        Core->GetSpring(spring);
        WriteFlag("Limit enabled", NX_RJF_LIMIT_ENABLED);
        WriteFlag("Motor enabled", NX_RJF_MOTOR_ENABLED);
        WriteFlag("Spring enabled", NX_RJF_SPRING_ENABLED);
        WriteLimits(limits);
        WriteMotor(motor);
        WriteSpring(spring);
    });
}

// 82989210
void NpRevoluteJoint::saveToDesc(NxRevoluteJointDesc& desc)
{
    SaveBase(desc, userData);
    Core->GetLimits(desc.limit);
    Core->GetMotor(desc.motor);
    Core->GetSpring(desc.spring);
    Core->GetRevoluteProjection(desc.projectionDistance, desc.projectionAngle);
    desc.flags = Core->GetFlags();
    desc.projectionMode = Core->GetProjectionMode();
}

// 82989488
void NpRevoluteJoint::setLimits(const NxJointLimitPairDesc& limits)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        return ReportLocked("setLimits", 0x6f);
    if (!CheckBroken("NxRevoluteJoint::setLimits: Joint is broken. Broken joints can't be saved!", 0x70))
        return;
    Core->SetLimits(limits);
    WakeActors();
    WriteLimits(limits);
}

// 829896f8
void NpRevoluteJoint::setMotor(const NxMotorDesc& motor)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        return ReportLocked("setMotor", 0x81);
    if (!CheckBroken("RevoluteJoint::setMotor: Joint is broken. Broken joints can't be manipulated!", 0x82))
        return;
    Core->SetMotor(motor);
    WakeActors();
    WriteMotor(motor);
}

// 829898f8
void NpRevoluteJoint::setSpring(const NxSpringDesc& spring)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        return ReportLocked("setSpring", 0x92);
    if (!CheckBroken("RevoluteJoint::setSpring: Joint is broken. Broken joints can't be manipulated!", 0x93))
        return;
    Core->SetSpring(spring);
    WakeActors();
    WriteSpring(spring);
}

// 82989b38: the relative angular velocity about the joint axis.
NxReal NpRevoluteJoint::getVelocity()
{
    NxVec3 velocity;
    if (const BodyCore* body = Actor[0] ? Actor[0]->GetBody() : nullptr)
        velocity = body->GetAngularVelocity();
    if (const BodyCore* body = Actor[1] ? Actor[1]->GetBody() : nullptr)
        velocity = velocity - body->GetAngularVelocity();
    return GetGlobalAxis().Dot(velocity);
}

// 829892f0
void NpRevoluteJoint::setFlags(NxU32 flags)
{
    SetAndWake("setFlags", 0x56, [&] { Core->SetFlags(flags); });
}

// 829875c8
void NpSphericalJoint::loadFromDesc(const NxSphericalJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, SphericalCoreDesc{desc.swingLimit, desc.twistLimit, desc.twistSpring, desc.swingSpring,
                                             desc.jointSpring, desc.swingAxis, desc.projectionMode,
                                             desc.projectionDistance, desc.flags});
        if (!GNxRemoteDebugger->isConnected())
            return;
        NxSpringDesc spring;
        Core->GetSpring(spring);
        WriteFlag("Swing limit enabled", NX_SJF_SWING_LIMIT_ENABLED);
        WriteFlag("Swing spring enabled", NX_SJF_SWING_SPRING_ENABLED);
        WriteFlag("Twist limit enabled", NX_SJF_TWIST_LIMIT_ENABLED);
        WriteFlag("Twist spring enabled", NX_SJF_TWIST_SPRING_ENABLED);
        WriteFlag("Spring enabled", NX_SJF_JOINT_SPRING_ENABLED);
        const NxJointLimitDesc swing = Core->GetSwingLimit();
        NpWriteJoint(this, "Swing limit", swing.value);
        NpWriteJoint(this, "Swing limit restitution", swing.restitution);
        NpWriteJoint(this, "Swing axis", Core->GetSwingAxis());
        const NxSpringDesc swingSpring = Core->GetSwingSpring();
        NpWriteJoint(this, "Swing spring value", swingSpring.spring);
        NpWriteJoint(this, "Swing spring damper", swingSpring.damper);
        NpWriteJoint(this, "Swing spring target", swingSpring.targetValue);
        const NxJointLimitPairDesc twist = Core->GetTwistLimit();
        NpWriteJoint(this, "Twist limit high", twist.high.value);
        NpWriteJoint(this, "Twist limit high restitution", twist.high.restitution);
        NpWriteJoint(this, "Twist limit low", twist.low.value);
        NpWriteJoint(this, "Twist limit low restitution", twist.low.restitution);
        const NxSpringDesc twistSpring = Core->GetTwistSpring();
        NpWriteJoint(this, "Twist spring value", twistSpring.spring);
        NpWriteJoint(this, "Twist spring damper", twistSpring.damper);
        NpWriteJoint(this, "Twist spring target", twistSpring.targetValue);
        WriteSpring(spring);
    });
}

// 82986bf8
void NpSphericalJoint::saveToDesc(NxSphericalJointDesc& desc)
{
    SaveBase(desc, userData);
    desc.twistLimit = Core->GetTwistLimit();
    desc.swingLimit = Core->GetSwingLimit();
    desc.swingSpring = Core->GetSwingSpring();
    desc.twistSpring = Core->GetTwistSpring();
    desc.jointSpring = Core->GetJointSpring();
    desc.swingAxis = Core->GetSwingAxis();
    desc.flags = Core->GetFlags();
    desc.projectionMode = Core->GetProjectionMode();
    desc.projectionDistance = Core->GetSphericalProjectionDistance();
}

// 82986de0: unlike the other joints this does not wake the actors.
void NpSphericalJoint::setFlags(NxU32 flags)
{
    const NpWriteScope scope(Lock);
    if (scope)
        Core->SetFlags(flags);
    else
        ReportLocked("setFlags", 0x6d);
}

void NpD6Joint::WriteMotion(const char* name, NxD6JointMotion motion)
{
    static const char* const names[] = {"Locked", "Limited", "Free"};
    GNxRemoteDebugger->writeParameter(names[motion], this, true, name, NX_DBG_EVENTMASK_JOINT_DETAILS);
}

void NpD6Joint::WriteSoftLimit(const std::string& name, const NxJointLimitSoftDesc& limit)
{
    NpWriteJoint(this, name.c_str(), limit.value, true);
    NpWriteJoint(this, (name + " damper").c_str(), limit.damping, true);
    NpWriteJoint(this, (name + " spring").c_str(), limit.spring, true);
    NpWriteJoint(this, (name + " restitution").c_str(), limit.restitution, true);
}

// 82980898
void NpD6Joint::loadFromDesc(const NxD6JointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, D6CoreDesc{{desc.xMotion, desc.yMotion, desc.zMotion},
                                      {desc.twistMotion, desc.swing1Motion, desc.swing2Motion},
                                      desc.linearLimit, desc.swing1Limit, desc.swing2Limit, desc.twistLimit,
                                      {desc.xDrive, desc.yDrive, desc.zDrive},
                                      desc.twistDrive, desc.swingDrive, desc.slerpDrive,
                                      desc.drivePosition, desc.driveOrientation,
                                      desc.driveLinearVelocity, desc.driveAngularVelocity,
                                      desc.projectionMode, desc.projectionDistance, desc.projectionAngle,
                                      desc.gearRatio, desc.flags});
        if (!GNxRemoteDebugger->isConnected())
            return;
        WriteMotion("Motion freedom X", Core->GetLinearMotion(0));
        WriteMotion("Motion freedom Y", Core->GetLinearMotion(1));
        WriteMotion("Motion freedom Z", Core->GetLinearMotion(2));
        WriteMotion("Motion freedom swing 1", Core->GetAngularMotion(1));
        WriteMotion("Motion freedom swing 2", Core->GetAngularMotion(2));
        WriteMotion("Motion freedom twist", Core->GetAngularMotion(0));
        WriteSoftLimit("Linear limit", Core->GetLinearLimit());
        WriteSoftLimit("Swing limit 1", Core->GetSwing1Limit());
        WriteSoftLimit("Swing limit 2", Core->GetSwing2Limit());
        const NxJointLimitSoftPairDesc twist = Core->GetSoftTwistLimit();
        WriteSoftLimit("Twist limit low", twist.low);
        WriteSoftLimit("Twist limit high", twist.high);
    });
}

// 8297fc80
void NpD6Joint::saveToDesc(NxD6JointDesc& desc)
{
    SaveBase(desc, userData);
    desc.xMotion = Core->GetLinearMotion(0);
    desc.yMotion = Core->GetLinearMotion(1);
    desc.zMotion = Core->GetLinearMotion(2);
    desc.twistMotion = Core->GetAngularMotion(0);
    desc.swing1Motion = Core->GetAngularMotion(1);
    desc.swing2Motion = Core->GetAngularMotion(2);
    desc.linearLimit = Core->GetLinearLimit();
    desc.swing1Limit = Core->GetSwing1Limit();
    desc.swing2Limit = Core->GetSwing2Limit();
    desc.twistLimit = Core->GetSoftTwistLimit();
    desc.xDrive = Core->GetLinearDrive(0);
    desc.yDrive = Core->GetLinearDrive(1);
    desc.zDrive = Core->GetLinearDrive(2);
    desc.twistDrive = Core->GetTwistDrive();
    desc.swingDrive = Core->GetSwingDrive();
    desc.slerpDrive = Core->GetSlerpDrive();
    Core->GetDrivePose(desc.drivePosition, desc.driveOrientation);
    Core->GetDriveVelocity(desc.driveLinearVelocity, desc.driveAngularVelocity);
    desc.projectionMode = Core->GetProjectionMode();
    Core->GetD6Projection(desc.projectionDistance, desc.projectionAngle);
    desc.gearRatio = Core->GetGearRatio();
    desc.flags = Core->GetFlags();
}

// 82980078
void NpD6Joint::setDrivePosition(const NxVec3& value)
{
    SetAndWake("setDrivePosition", 0xa7, [&] { Core->SetDrivePosition(value); });
}

// 82980148
void NpD6Joint::setDriveOrientation(const NxQuat& value)
{
    SetAndWake("setDriveOrientation", 0xae, [&] { Core->SetDriveOrientation(value); });
}

// 82980218
void NpD6Joint::setDriveLinearVelocity(const NxVec3& value)
{
    SetAndWake("setDriveLinearVelocity", 0xb5, [&] { Core->SetDriveLinearVelocity(value); });
}

// 829802e8
void NpD6Joint::setDriveAngularVelocity(const NxVec3& value)
{
    SetAndWake("setDriveAngularVelocity", 0xbc, [&] { Core->SetDriveAngularVelocity(value); });
}
