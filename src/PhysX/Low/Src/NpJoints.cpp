#include "NpJoints.h"

#include <cmath>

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
    LoadChecked(desc, [&] { LoadFromDesc(desc, ToCoreDesc(desc)); });
}

// 82988ac8
void NpCylindricalJoint::loadFromDesc(const NxCylindricalJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, ToCoreDesc(desc)); });
}

// 829864f0
void NpPointOnLineJoint::loadFromDesc(const NxPointOnLineJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, ToCoreDesc(desc)); });
}

// 82985708
void NpPointInPlaneJoint::loadFromDesc(const NxPointInPlaneJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, ToCoreDesc(desc)); });
}

// 82984940
void NpFixedJoint::loadFromDesc(const NxFixedJointDesc& desc)
{
    LoadChecked(desc, [&] { LoadFromDesc(desc, ToCoreDesc(desc)); });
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

// 8298a128: the axis, the frame of the joint on both actors, and the limits as a fan.
void NpRevoluteJoint::Visualize(NxDebugRenderable& renderable) const
{
    constexpr u32 Yellow = 0x00ffff00;
    constexpr u32 FanColor = 0x00ff0000;
    constexpr u32 HitLimitColor = 0x0000d000;   // is added to the fan's color
    constexpr u32 FanSteps = 12;

    NpJoint::Visualize(renderable);
    if (DrawsWorldAxes())
        renderable.AddArrow(GetGlobalAnchor(), GetGlobalAxis(), 1.0f, WorldAxesScale(), ColorWhite);

    // the frame of the joint in the world. its columns are the normal, the binormal and the axis.
    const auto toWorld = [this](int index, const NxQuat& local) {
        NxMat33 frame;
        frame.FromQuat(local);
        return Actor[index] ? Actor[index]->getGlobalPose().M * frame : frame;
    };

    const NxReal localScale = GNxParameters->getParameter(NX_VISUALIZE_JOINT_LOCAL_AXES);
    if (localScale != 0.0f)
    {
        static constexpr u32 colors[2][3] = {{0x00902020, 0x00209020, 0x00202090}, {0x00e05050, 0x0050e050, 0x005050e0}};
        const NxReal scale = localScale * GNxParameters->getParameter(NX_VISUALIZATION_SCALE);
        NxVec3 anchors[2];
        NxVec3 tips[2];
        for (int i = 0; i < 2; ++i)
        {
            const NxMat33 frame = toWorld(i, Core->GetLocalFrame(i));
            anchors[i] = GetWorldAnchor(i);
            tips[i] = anchors[i] + frame.GetColumn(2) * scale;
            renderable.AddArrow(anchors[i], frame.GetColumn(0), 1.0f, scale, colors[i][0]);
            renderable.AddArrow(anchors[i], frame.GetColumn(1) * -1.0f, 1.0f, scale, colors[i][1]);
            renderable.AddArrow(anchors[i], frame.GetColumn(2), 1.0f, scale, colors[i][2]);
        }
        renderable.AddLine(anchors[0], anchors[1], Yellow);
        renderable.AddLine(tips[0], tips[1], Yellow);
    }

    NxJointLimitPairDesc limits;
    Core->GetLimits(limits);
    const NxReal limitScale = GNxParameters->getParameter(NX_VISUALIZE_JOINT_LIMITS);
    if (!(limits.low.value < limits.high.value) || limitScale == 0.0f)
        return;
    const NxReal radius = limitScale * GNxParameters->getParameter(NX_VISUALIZATION_SCALE);
    const NxVec3 center = GetGlobalAnchor();
    const NxReal angle = Core->GetAngle();
    const bool hitsLimit[2] = {angle < limits.low.value, limits.high.value < angle};
    const NxMat33 frame = toWorld(0, Core->GetLocalFrame(0));
    // the console takes the first actor's frame when the second is the world.
    const NxVec3 normal = toWorld(1, Core->GetLocalFrame(Actor[1] ? 1 : 0)).GetColumn(0);

    NxVec3 last;
    for (u32 i = 0; i <= FanSteps; ++i)
    {
        const NxReal t = NxReal(i) * (1.0f / FanSteps);
        const NxReal step = (1.0f - t) * limits.low.value + t * limits.high.value;
        const NxVec3 point = center + (frame.GetColumn(0) * std::cos(step) - frame.GetColumn(1) * std::sin(step)) * radius;
        if (i == 0 || i == FanSteps)
            renderable.AddLine(center, point, FanColor + (hitsLimit[i / FanSteps] ? HitLimitColor : 0));
        if (i != 0)
            renderable.AddLine(last, point, FanColor);
        last = point;
    }
    renderable.AddArrow(center, normal, 1.0f, radius, 0x00ff00d0);
}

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

DistanceCoreDesc ToCoreDesc(const NxDistanceJointDesc& desc)
{
    return {desc.minDistance, desc.maxDistance, desc.spring, desc.flags};
}

void NpDistanceJoint::WriteDetails(bool create)
{
    if (!GNxRemoteDebugger->isConnected())
        return;
    NxSpringDesc spring;
    Core->GetSpring(spring);
    const u32 flags = Core->GetDistanceFlags();
    NpWriteJoint(this, "Max distance enabled", (flags & NX_DJF_MAX_DISTANCE_ENABLED) != 0, create);
    NpWriteJoint(this, "Min distance enabled", (flags & NX_DJF_MIN_DISTANCE_ENABLED) != 0, create);
    NpWriteJoint(this, "Spring enabled", (flags & NX_DJF_SPRING_ENABLED) != 0, create);
    NpWriteJoint(this, "Max distance", Core->GetMaxDistance(), create);
    NpWriteJoint(this, "Min distance", Core->GetMinDistance(), create);
    WriteSpring(spring, create);
}

// 82983a28
void NpDistanceJoint::loadFromDesc(const NxDistanceJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, ToCoreDesc(desc));
        WriteDetails(false);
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

PulleyCoreDesc ToCoreDesc(const NxPulleyJointDesc& desc)
{
    return {{desc.pulley[0], desc.pulley[1]}, desc.distance, desc.stiffness, desc.ratio,
             desc.motor, desc.flags};
}

void NpPulleyJoint::WriteDetails(bool create)
{
    if (!GNxRemoteDebugger->isConnected())
        return;
    NxMotorDesc motor;
    Core->GetMotor(motor);
    WriteFlag("Motor enabled", NX_PJF_MOTOR_ENABLED, create);
    WriteFlag("Rigid", NX_PJF_IS_RIGID, create);
    NpWriteJoint(this, "Pulley point 1", Core->GetPulley(0), create);
    NpWriteJoint(this, "Pulley point 2", Core->GetPulley(1), create);
    NpWriteJoint(this, "Pulley ratio", Core->GetPulleyRatio(), create);
    WriteMotor(motor, create);
}

// 829827a0
void NpPulleyJoint::loadFromDesc(const NxPulleyJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, ToCoreDesc(desc));
        WriteDetails(false);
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

void NpRevoluteJoint::WriteLimits(const NxJointLimitPairDesc& limits, bool create)
{
    NpWriteJoint(this, "Limit high", limits.high.value, create);
    NpWriteJoint(this, "Limit high restitution", limits.high.restitution, create);
    NpWriteJoint(this, "Limit low", limits.low.value, create);
    NpWriteJoint(this, "Limit low restitution", limits.low.restitution, create);
}

RevoluteCoreDesc ToCoreDesc(const NxRevoluteJointDesc& desc)
{
    return {desc.limit, desc.motor, desc.spring, desc.projectionMode,
             desc.projectionDistance, desc.projectionAngle, desc.flags};
}

void NpRevoluteJoint::WriteDetails(bool create)
{
    if (!GNxRemoteDebugger->isConnected())
        return;
    NxJointLimitPairDesc limits;
    NxMotorDesc motor;
    NxSpringDesc spring;
    Core->GetLimits(limits);
    Core->GetMotor(motor);
    Core->GetSpring(spring);
    WriteFlag("Limit enabled", NX_RJF_LIMIT_ENABLED, create);
    WriteFlag("Motor enabled", NX_RJF_MOTOR_ENABLED, create);
    WriteFlag("Spring enabled", NX_RJF_SPRING_ENABLED, create);
    WriteLimits(limits, create);
    WriteMotor(motor, create);
    WriteSpring(spring, create);
}

// 8298af60
void NpRevoluteJoint::loadFromDesc(const NxRevoluteJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, ToCoreDesc(desc));
        WriteDetails(false);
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

SphericalCoreDesc ToCoreDesc(const NxSphericalJointDesc& desc)
{
    return {desc.swingLimit, desc.twistLimit, desc.twistSpring, desc.swingSpring,
             desc.jointSpring, desc.swingAxis, desc.projectionMode,
             desc.projectionDistance, desc.flags};
}

void NpSphericalJoint::WriteDetails(bool create)
{
    if (!GNxRemoteDebugger->isConnected())
        return;
    NxSpringDesc spring;
    Core->GetSpring(spring);
    WriteFlag("Swing limit enabled", NX_SJF_SWING_LIMIT_ENABLED, create);
    WriteFlag("Swing spring enabled", NX_SJF_SWING_SPRING_ENABLED, create);
    WriteFlag("Twist limit enabled", NX_SJF_TWIST_LIMIT_ENABLED, create);
    WriteFlag("Twist spring enabled", NX_SJF_TWIST_SPRING_ENABLED, create);
    WriteFlag("Spring enabled", NX_SJF_JOINT_SPRING_ENABLED, create);
    const NxJointLimitDesc swing = Core->GetSwingLimit();
    NpWriteJoint(this, "Swing limit", swing.value, create);
    NpWriteJoint(this, "Swing limit restitution", swing.restitution, create);
    NpWriteJoint(this, "Swing axis", Core->GetSwingAxis(), create);
    const NxSpringDesc swingSpring = Core->GetSwingSpring();
    NpWriteJoint(this, "Swing spring value", swingSpring.spring, create);
    NpWriteJoint(this, "Swing spring damper", swingSpring.damper, create);
    NpWriteJoint(this, "Swing spring target", swingSpring.targetValue, create);
    const NxJointLimitPairDesc twist = Core->GetTwistLimit();
    NpWriteJoint(this, "Twist limit high", twist.high.value, create);
    NpWriteJoint(this, "Twist limit high restitution", twist.high.restitution, create);
    NpWriteJoint(this, "Twist limit low", twist.low.value, create);
    NpWriteJoint(this, "Twist limit low restitution", twist.low.restitution, create);
    const NxSpringDesc twistSpring = Core->GetTwistSpring();
    NpWriteJoint(this, "Twist spring value", twistSpring.spring, create);
    NpWriteJoint(this, "Twist spring damper", twistSpring.damper, create);
    NpWriteJoint(this, "Twist spring target", twistSpring.targetValue, create);
    WriteSpring(spring, create);
}

// 829875c8
void NpSphericalJoint::loadFromDesc(const NxSphericalJointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, ToCoreDesc(desc));
        WriteDetails(false);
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

D6CoreDesc ToCoreDesc(const NxD6JointDesc& desc)
{
    return {{desc.xMotion, desc.yMotion, desc.zMotion},
             {desc.twistMotion, desc.swing1Motion, desc.swing2Motion},
             desc.linearLimit, desc.swing1Limit, desc.swing2Limit, desc.twistLimit,
             {desc.xDrive, desc.yDrive, desc.zDrive},
             desc.twistDrive, desc.swingDrive, desc.slerpDrive,
             desc.drivePosition, desc.driveOrientation,
             desc.driveLinearVelocity, desc.driveAngularVelocity,
             desc.projectionMode, desc.projectionDistance, desc.projectionAngle,
             desc.gearRatio, desc.flags};
}

// the parameters are made anew at every load.
void NpD6Joint::WriteDetails(bool)
{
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
}

// 82980898
void NpD6Joint::loadFromDesc(const NxD6JointDesc& desc)
{
    LoadChecked(desc, [&] {
        LoadFromDesc(desc, ToCoreDesc(desc));
        WriteDetails(false);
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
