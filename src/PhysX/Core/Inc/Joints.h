// the simulation joint types.
#pragma once

#include "JointSim.h"
#include "NxJointDescs.h"

// keeps the anchors together along Count axes of the first body: one for the plane, two for the line.
template<int Count>
class AxisJoint : public JointSim
{
public:
    explicit AxisJoint(const JointCoreDesc& desc) : JointSim(desc)
    {
        Constraints = AxisConstraints;
        ConstraintCount = Count;
    }
    ~AxisJoint() override { AxisJoint::InvalidateConstraints(); }

    void Release() override { delete this; }                    // 829f9c40
    void InvalidateConstraints() override
    {
        for (PxdHandle& constraint : AxisConstraints)
        {
            if (constraint)
                PxdConstraintRelease(constraint);
            constraint = 0;
        }
        JointSim::InvalidateConstraints();
    }

protected:
    void UpdateAxes(const NxVec3* const (&axes)[Count]);

    PxdHandle AxisConstraints[Count] = {};                      // 128
};

class PointInPlaneJoint final : public AxisJoint<1>
{
public:
    using AxisJoint::AxisJoint;
    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const PointInPlaneCoreDesc& pointInPlane) override;
    void UpdateConstraints(NxReal timeStep) override;
    void Visualize(NxDebugRenderable& renderable) override;
};

class PointOnLineJoint final : public AxisJoint<2>
{
public:
    using AxisJoint::AxisJoint;
    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const PointOnLineCoreDesc& pointOnLine) override;
    void UpdateConstraints(NxReal timeStep) override;
    void Visualize(NxDebugRenderable& renderable) override;
    // 829f8f50: calls its own slot, as on the console. nothing uses the slot.
    void Unknown1D0() override { static_cast<JointSim*>(this)->Unknown1D0(); }
};

// keeps two points of the common axis on the axes of both bodies, so only sliding and turning along it are free.
template<int Count>
class SlidingJoint : public JointSim
{
public:
    explicit SlidingJoint(const JointCoreDesc& desc) : JointSim(desc)
    {
        Constraints = Rows;
        ConstraintCount = Count;
    }
    ~SlidingJoint() override { SlidingJoint::InvalidateConstraints(); }

    void Release() override { delete this; }
    void InvalidateConstraints() override;
    void Visualize(NxDebugRenderable& renderable) override;

protected:
    void UpdateLine();

    PxdHandle Rows[Count] = {};                                 // 128 cylindrical, 138 prismatic
};

class CylindricalJoint final : public SlidingJoint<4>
{
public:
    using SlidingJoint::SlidingJoint;
    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const CylindricalCoreDesc& cylindrical) override;
    void UpdateConstraints(NxReal timeStep) override { UpdateLine(); }
};

// a cylindrical joint with three more rows that hold the rotation.
class PrismaticJoint final : public SlidingJoint<7>
{
public:
    explicit PrismaticJoint(const JointCoreDesc& desc);
    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const PrismaticCoreDesc& prismatic) override;
    void UpdateConstraints(NxReal timeStep) override;

private:
    void StoreRelativeRotation();

    NxQuat RelativeRotation;                                    // 128: from the second body to the first
};

// holds the pose the bodies had to each other when the joint was made.
class FixedJoint final : public JointSim
{
public:
    explicit FixedJoint(const JointCoreDesc& desc);
    ~FixedJoint() override { FixedJoint::InvalidateConstraints(); }

    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const FixedCoreDesc& fixed) override;
    void Release() override { delete this; }
    void OnFramesChanged() override;
    void InvalidateConstraints() override;
    void Visualize(NxDebugRenderable& renderable) override { BeginVisualize(); }
    void UpdateConstraints(NxReal timeStep) override;

private:
    void SelectBodies();

    NxVec3 RelativePosition;                                    // 128: of the second body in the first
    NxQuat RelativeRotation;                                    // 134: from the second body to the first
    PxdHandle Rows[6] = {};                                     // 144: three linear, three angular
    // the first body is null when the joint holds only one.
    Body* First;                                                // 15c
    Body* Second;                                               // 160
};

// keeps the distance of the anchors between a minimum and a maximum.
class DistanceJoint final : public JointSim
{
public:
    DistanceJoint(const JointCoreDesc& desc, const DistanceCoreDesc& distance);
    ~DistanceJoint() override { DistanceJoint::InvalidateConstraints(); }

    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const DistanceCoreDesc& distance) override;
    void Release() override { delete this; }
    void SetMaxDistance(NxReal distance) { Distance.maxDistance = distance; }       // 829ffaf8
    void SetMinDistance(NxReal distance) { Distance.minDistance = distance; }       // 829ffb00
    void SetDistanceFlags(u32 flags) { Distance.flags = flags; }                    // 829ffb28
    NxReal GetMaxDistance() const override { return Distance.maxDistance; }         // 829ffb30
    NxReal GetMinDistance() const override { return Distance.minDistance; }         // 829ffb38
    u32 GetDistanceFlags() const override { return Distance.flags; }                // 829ffb68
    void SetSpring(const NxSpringDesc& spring) override { Distance.spring = spring; }   // 829ffb08
    bool GetSpring(NxSpringDesc& spring) const override;
    void InvalidateConstraints() override;
    void Visualize(NxDebugRenderable& renderable) override { BeginVisualize(); }
    void UpdateConstraints(NxReal timeStep) override;

private:
    struct Drive
    {
        NxReal offset;
        NxReal minForce;
        NxReal maxForce;
    };
    // false when no limit is passed.
    bool ComputeDrive(NxReal distance, Drive& drive) const;

    // the console has the maximum at 128, before the minimum.
    DistanceCoreDesc Distance;                                  // 128
    PxdHandle Constraint = 0;                                   // 140
};

class RevoluteJoint : public JointSim
{
public:
    RevoluteJoint(const JointCoreDesc& desc, const RevoluteCoreDesc& revolute);
    ~RevoluteJoint() override { RevoluteJoint::InvalidateConstraints(); }

    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const RevoluteCoreDesc& revolute) override;
    void Release() override { delete this; }
    void SetLimits(const NxJointLimitPairDesc& limits) override;
    bool GetLimits(NxJointLimitPairDesc& limits) const override;
    void SetMotor(const NxMotorDesc& motor) override;
    bool GetMotor(NxMotorDesc& motor) const override;
    void SetSpring(const NxSpringDesc& spring) override;
    bool GetSpring(NxSpringDesc& spring) const override;
    void SetRevoluteProjection(NxReal distance, NxReal angle);
    void GetRevoluteProjection(NxReal& distance, NxReal& angle) const override;
    void SetFlags(u32 flags) override { RevoluteFlags = flags; }    // 829fb7a0
    u32 GetFlags() const override { return RevoluteFlags; }
    NxReal GetAngle() const override;
    void InvalidateConstraints() override;
    void Visualize(NxDebugRenderable& renderable) override { BeginVisualize(); }
    void UpdateConstraints(NxReal timeStep) override;
    void UpdateLimitPlanes(NxReal timeStep) override;
    void ProjectBody(Body* body) override;

private:
    NxReal GetCurrentAngle();
    NxReal GetAngleBetween(const NxQuat& rotation0, const NxQuat& rotation1) const;
    void CreateDrive(PxdConstraintDesc& desc, const NxVec3& axis1);
    void SetParameters(const RevoluteCoreDesc& revolute);

    NxJointLimitPairDesc Limits;                                // 128
    NxMotorDesc Motor;                                          // 140
    NxSpringDesc Spring;                                        // 14c
    NxReal ProjectionDistance;                                  // 158
    NxReal ProjectionCos;                                       // 15c
    NxReal ProjectionSin;                                       // 160
    u32 RevoluteFlags;                                          // 164
    // the locked axes, then the motor or spring about the joint axis.
    PxdHandle Rows[2] = {};                                     // 168
};

// a ball joint with limits and springs for the swing cone and the twist about the axis.
class SphericalJoint final : public JointSim
{
public:
    SphericalJoint(const JointCoreDesc& desc, const SphericalCoreDesc& spherical);
    ~SphericalJoint() override { SphericalJoint::InvalidateConstraints(); }

    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const SphericalCoreDesc& spherical) override;
    void Release() override { delete this; }
    void SetSwingLimit(const NxJointLimitDesc& limit);
    void SetTwistLimit(const NxJointLimitPairDesc& limit);
    void SetTwistSpring(const NxSpringDesc& spring);
    void SetSwingSpring(const NxSpringDesc& spring);
    void SetJointSpring(const NxSpringDesc& spring);
    void SetSwingAxis(const NxVec3& axis);
    void SetSphericalProjectionDistance(NxReal distance);
    void SetFlags(u32 flags) override;
    NxJointLimitDesc GetSwingLimit() const override { return Spherical.swingLimit; }                    // 829fd998
    NxJointLimitPairDesc GetTwistLimit() const override { return Spherical.twistLimit; }                // 829fd970
    NxSpringDesc GetTwistSpring() const override { return Spherical.twistSpring; }                      // 829fda48
    NxSpringDesc GetSwingSpring() const override { return Spherical.swingSpring; }                      // 829fda68
    NxSpringDesc GetJointSpring() const override { return Spherical.jointSpring; }                      // 829fda88
    NxVec3 GetSwingAxis() const override { return Spherical.swingAxis; }                                // 829fdaa8
    NxReal GetSphericalProjectionDistance() const override { return Spherical.projectionDistance; }     // 829fdae0
    u32 GetFlags() const override { return Spherical.flags; }                                           // 829fd930

    void InvalidateConstraints() override;
    void UpdateConstraints(NxReal timeStep) override;
    void Visualize(NxDebugRenderable& renderable) override;
    void ProjectBody(Body* body) override;

private:
    void UpdateSwing();
    // the twist angle, and the axis half way between the axes of both bodies.
    NxReal GetTwistAngle(NxVec3& halfAxis, NxReal& scale);
    void VisualizeTwistLimit(NxDebugRenderable& renderable, NxReal scale);
    void VisualizeSwingLimit(NxDebugRenderable& renderable, NxReal scale);

    // the console has the twist limit first and the flags at 18c.
    SphericalCoreDesc Spherical;                                // 128
    NxVec3 MassSwingAxis;                                       // 17c: in the mass space of the first body
    NxReal SwingCos = 1.0f;                                     // 188
    // the last three are only ever released.
    PxdHandle Rows[4] = {};                                     // 194
};

// 82a01f28: rotation = swing * twist, the twist is about x.
void SplitSwingTwist(const NxQuat& rotation, NxQuat& swing, NxQuat& twist);

// every axis is free, limited or locked, and can be driven.
class D6Joint final : public JointSim
{
public:
    D6Joint(const JointCoreDesc& desc, const D6CoreDesc& d6);
    ~D6Joint() override { D6Joint::InvalidateConstraints(); }

    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const D6CoreDesc& d6) override;
    void Release() override { delete this; }

    // changes to the axes, limits and drives make the constraint again.
    void SetLinearMotion(int axis, NxD6JointMotion motion);
    void SetAngularMotion(int axis, NxD6JointMotion motion);
    void SetLinearLimit(const NxJointLimitSoftDesc& limit);
    void SetSwing1Limit(const NxJointLimitSoftDesc& limit);
    void SetSwing2Limit(const NxJointLimitSoftDesc& limit);
    void SetTwistLimit(const NxJointLimitSoftPairDesc& limit);
    void SetLinearDrive(int axis, const NxJointDriveDesc& drive);
    void SetSwingDrive(const NxJointDriveDesc& drive);
    void SetTwistDrive(const NxJointDriveDesc& drive);
    void SetSlerpDrive(const NxJointDriveDesc& drive);
    void SetFlags(u32 flags) override;
    // the goals of the drives go to the constraint directly.
    void SetDrivePosition(const NxVec3& position) override;
    void SetDriveOrientation(const NxQuat& orientation) override;
    void SetDriveLinearVelocity(const NxVec3& velocity) override;
    void SetDriveAngularVelocity(const NxVec3& velocity) override;
    void SetDrivePose(const NxVec3& position, const NxQuat& orientation);
    void SetDriveVelocity(const NxVec3& linear, const NxVec3& angular);
    void SetD6Projection(NxReal distance, NxReal angle);
    void SetGearRatio(NxReal ratio);

    NxD6JointMotion GetLinearMotion(int axis) const override { return D6.linearMotion[axis]; }              // 82a02f30
    NxD6JointMotion GetAngularMotion(int axis) const override { return D6.angularMotion[axis]; }            // 82a02f40
    NxJointLimitSoftDesc GetLinearLimit() const override { return D6.linearLimit; }                         // 82a02f50
    NxJointLimitSoftDesc GetSwing1Limit() const override { return D6.swing1Limit; }                         // 82a02f78
    NxJointLimitSoftDesc GetSwing2Limit() const override { return D6.swing2Limit; }                         // 82a02fa0
    NxJointLimitSoftPairDesc GetSoftTwistLimit() const override { return D6.twistLimit; }                   // 82a02fc8
    NxJointDriveDesc GetLinearDrive(int axis) const override { return D6.linearDrive[axis]; }               // 82a03428
    NxJointDriveDesc GetSwingDrive() const override { return D6.swingDrive; }                               // 82a03458
    NxJointDriveDesc GetTwistDrive() const override { return D6.twistDrive; }                               // 82a03480
    NxJointDriveDesc GetSlerpDrive() const override { return D6.slerpDrive; }                               // 82a034a8
    u32 GetFlags() const override { return D6.flags; }                                                      // 82a02ff0
    void GetDrivePose(NxVec3& position, NxQuat& orientation) const override;
    void GetDriveVelocity(NxVec3& linear, NxVec3& angular) const override;
    void GetD6Projection(NxReal& distance, NxReal& angle) const override;
    NxReal GetGearRatio() const override { return D6.gearRatio; }                                           // 82a03098

    void OnFramesChanged() override;
    void InvalidateConstraints() override;
    void UpdateConstraints(NxReal timeStep) override;
    void Visualize(NxDebugRenderable& renderable) override;
    void ProjectBody(Body* body) override;

private:
    void VisualizeLinearLimit(NxDebugRenderable& renderable, const Pose& frame) const;
    void VisualizeAngularLimits(NxDebugRenderable& renderable, const Pose& frame0, const Pose& frame1, NxReal scale) const;
    void ProjectPosition(NxVec3& position) const;
    void ProjectTwist(NxQuat& twist) const;
    void ProjectSwing(NxQuat& swing) const;
    void UpdateDrivePose();
    void UpdateDriveVelocity();

    // the console has the twist drive at 1d0 behind the swing drive, and the projection mode in the base only.
    D6CoreDesc D6;                                              // 128
    // tangents of parts of the limits, for the projection.
    NxReal Swing1TanQuarter = 0.0f;                             // 230
    NxReal Swing2TanQuarter = 0.0f;                             // 234
    NxReal Swing1TanHalf = 0.0f;                                // 238
    NxReal Swing2TanHalf = 0.0f;                                // 23c
    NxReal TwistLowTanQuarter = 0.0f;                           // 240
    NxReal TwistHighTanQuarter = 0.0f;                          // 244
    NxReal ProjectionTanQuarter = 0.0f;                         // 248
    bool HasAngularLimit = false;                               // 250
    bool HasLinearLimit = false;                                // 251
    // when all axes are locked the anchor is moved to the center of the second body.
    bool AllLocked = false;                                     // 252
    NxVec3 LockedAnchor;                                        // 254
    PxdHandle AxesConstraint = 0;                               // 278
};

// a rope over two fixed points of the world, with a gear ratio between the bodies.
class PulleyJoint final : public JointSim
{
public:
    PulleyJoint(const JointCoreDesc& desc, const PulleyCoreDesc& pulley);
    ~PulleyJoint() override { PulleyJoint::InvalidateConstraints(); }

    using JointSim::LoadFromDesc;
    void LoadFromDesc(const JointCoreDesc& desc, const PulleyCoreDesc& pulley) override;
    void Release() override { delete this; }

    void SetPulley(int index, const NxVec3& position);
    void SetPulleyDistance(NxReal distance);
    void SetPulleyStiffness(NxReal stiffness);
    void SetPulleyRatio(NxReal ratio);
    void SetFlags(u32 flags) override;
    void SetMotor(const NxMotorDesc& motor) override;
    NxVec3 GetPulley(int index) const override { return Pulley.pulley[index]; }         // 82a00710
    NxReal GetPulleyDistance() const override { return Pulley.distance; }               // 82a00740
    NxReal GetPulleyStiffness() const override { return Pulley.stiffness; }             // 82a00748
    NxReal GetPulleyRatio() const override { return Pulley.ratio; }                     // 82a00750
    u32 GetFlags() const override { return Pulley.flags; }
    bool GetMotor(NxMotorDesc& motor) const override;

    void InvalidateConstraints() override;
    void Visualize(NxDebugRenderable& renderable) override { BeginVisualize(); }
    void UpdateConstraints(NxReal timeStep) override;

private:
    void UpdateMotor(const NxVec3 (&direction)[2], NxReal length0, NxReal slack);

    // the console has the flags at 14c, before the motor.
    PulleyCoreDesc Pulley;                                      // 128
    NxReal Error = 0.0f;                                        // 15c: the free length times the stiffness
    // the rope, then the motor for each body.
    PxdHandle Rows[3] = {};                                     // 160
};
