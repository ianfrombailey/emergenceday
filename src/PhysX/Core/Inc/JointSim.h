// base of the simulation joints: frames, limit planes, breaking and the link to the scene.
#pragma once

#include "CoreArray.h"
#include "Joint.h"
#include "Pose.h"
#include "PxdConstraint.h"

class JointInteraction;
class NxDebugRenderable;
class Scene;

enum JointSimFlag : u32
{
    JOINT_IN_SCENE = 0x1,
    JOINT_LIMIT_POINT_ON_BODY0 = 0x2,
    JOINT_STATE_MASK = 0x18,
    JOINT_STATE_SHIFT = 3,
    JOINT_COLLISION_ENABLED = 0x100,
    JOINT_VISUALIZATION = 0x200,
};

class JointSim : public Joint, public CoreObject
{
public:
    struct LimitPlane
    {
        NxVec3 normal;                  // 00: in the space of the other body
        NxReal d;                       // 0c
        PxdHandle constraint;           // 10
        LimitPlane* next;               // 14
    };

    explicit JointSim(const JointCoreDesc& desc);
    virtual ~JointSim();

    using Joint::LoadFromDesc;
    // descriptors of other joint types are ignored.
    void LoadFromDesc(const JointCoreDesc&, const D6CoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const PulleyCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const DistanceCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const SphericalCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const RevoluteCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const FixedCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const PointInPlaneCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const PointOnLineCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const CylindricalCoreDesc&) override {}
    void LoadFromDesc(const JointCoreDesc&, const PrismaticCoreDesc&) override {}

    Scene* GetScene() const { return OwnerScene; }
    void SetApiJoint(NpJoint* joint) { ApiJoint = joint; }
    NpJoint* GetApiJoint() const { return ApiJoint; }

    NxVec3 GetLocalAnchor(int index) const override { return LocalAnchor[index]; }
    NxQuat GetLocalFrame(int index) const override { return LocalFrame[index]; }
    void SetLocalAnchor(int index, const NxVec3& anchor) override;
    void SetLocalFrame(int index, const NxQuat& frame) override;
    virtual void SetLocalPose(int index, const NxVec3& anchor, const NxQuat& frame);
    void GetBreakable(NxReal& maxForce, NxReal& maxTorque) const override;
    void SetBreakable(NxReal maxForce, NxReal maxTorque) override;
    virtual void Break();
    NxJointState GetState() const override { return static_cast<NxJointState>(Flags >> JOINT_STATE_SHIFT & 3); }
    Body* GetBody(int index) const override { return Bodies[index]; }
    NxJointType GetType() const override { return Type; }
    virtual void SetJointFlags(u32 flags);
    u32 GetJointFlags() const override;
    void SetProjectionMode(NxJointProjectionMode mode) override { ProjectionMode = mode; }
    NxJointProjectionMode GetProjectionMode() const override { return ProjectionMode; }

    void SetLimitPoint(const NxVec3& point, bool pointIsOnActor2) override;
    bool GetLimitPoint(NxVec3& worldLimitPoint) const override;
    bool AddLimitPlane(const NxVec3& normal, const NxVec3& pointInPlane) override;
    void PurgeLimitPlanes() override;
    void ResetLimitPlaneIterator() override;
    bool HasMoreLimitPlanes() const override;
    bool GetNextLimitPlane(NxVec3& planeNormal, NxReal& planeD) override;

    NxReal GetMaxDistance() const override { return 0.0f; }
    NxReal GetMinDistance() const override { return 0.0f; }
    u32 GetDistanceFlags() const override { return 0; }
    NxVec3 GetPulley(int) const override { return {}; }
    NxReal GetPulleyDistance() const override { return 0.0f; }
    NxReal GetPulleyStiffness() const override { return 0.0f; }
    NxReal GetPulleyRatio() const override { return 0.0f; }
    void SetLimits(const NxJointLimitPairDesc&) override {}
    bool GetLimits(NxJointLimitPairDesc&) const override { return false; }
    void SetMotor(const NxMotorDesc&) override {}
    bool GetMotor(NxMotorDesc&) const override { return false; }
    void SetSpring(const NxSpringDesc&) override {}
    bool GetSpring(NxSpringDesc&) const override { return false; }
    void GetRevoluteProjection(NxReal&, NxReal&) const override {}
    NxReal GetAngle() const override { return 0.0f; }
    NxJointLimitPairDesc GetTwistLimit() const override { return {}; }
    NxJointLimitDesc GetSwingLimit() const override { return {}; }
    void SetFlags(u32) override {}
    u32 GetFlags() const override { return 0; }
    NxSpringDesc GetTwistSpring() const override { return {}; }
    NxSpringDesc GetSwingSpring() const override { return {}; }
    NxSpringDesc GetJointSpring() const override { return {}; }
    NxVec3 GetSwingAxis() const override { return {}; }
    NxReal GetSphericalProjectionDistance() const override { return 0.0f; }
    NxD6JointMotion GetLinearMotion(int) const override { return NX_D6JOINT_MOTION_LOCKED; }
    NxD6JointMotion GetAngularMotion(int) const override { return NX_D6JOINT_MOTION_LOCKED; }
    NxJointLimitSoftDesc GetLinearLimit() const override { return {}; }
    NxJointLimitSoftDesc GetSwing1Limit() const override { return {}; }
    NxJointLimitSoftDesc GetSwing2Limit() const override { return {}; }
    NxJointLimitSoftPairDesc GetSoftTwistLimit() const override { return {}; }
    NxJointDriveDesc GetLinearDrive(int) const override { return {}; }
    NxJointDriveDesc GetSwingDrive() const override { return {}; }
    NxJointDriveDesc GetTwistDrive() const override { return {}; }
    NxJointDriveDesc GetSlerpDrive() const override { return {}; }
    void GetDrivePose(NxVec3&, NxQuat&) const override {}
    void GetDriveVelocity(NxVec3&, NxVec3&) const override {}
    void GetD6Projection(NxReal&, NxReal&) const override {}
    void SetDrivePosition(const NxVec3&) override {}
    void SetDriveOrientation(const NxQuat&) override {}
    void SetDriveLinearVelocity(const NxVec3&) override {}
    void SetDriveAngularVelocity(const NxVec3&) override {}
    NxReal GetGearRatio() const override { return 0.0f; }

    // slots 178 and up are internal to the simulation.
    virtual void LoadBase(const JointCoreDesc& desc);           // 178
    virtual void PreSolve(NxReal timeStep);                     // 1b8
    virtual void UpdateLimitPlanes(NxReal timeStep);            // 1c0
    virtual void UpdateConstraints(NxReal timeStep) = 0;        // 1b8 of the joint types
    virtual void Visualize(NxDebugRenderable& renderable) {}    // 1bc
    // moves the body back when it went too far from the other one.
    virtual void ProjectBody(Body* body) {}                     // 1c4
    virtual void OnFramesChanged() { InvalidateConstraints(); } // 1c8
    virtual void InvalidateConstraints();                       // 1cc
    virtual void Unknown1D0() {}                                // 1d0

    void SetScene(Scene* scene);
    void SetBodies(Body* body0, Body* body1);
    void OnBodyRemoved(Body* body);
    // breaks the joint when a constraint went over the force or torque limit.
    void CheckBreaking();

    void GetWorldAnchor(NxVec3& anchor);
    void GetWorldAxis(NxVec3& axis);
    // the distance between two points that are given in the mass spaces of the bodies.
    void GetWorldDelta(const NxVec3& point0, const NxVec3& point1, NxVec3& delta) const;

    JointSim* Next = nullptr;                                   // 04: in the scene's joint list or the broken list
    u32 Flags = 0;                                              // 20
    // the joint lists of the bodies: the first is for the body with the lower id, or the only one.
    JointSim* NextOfBody[2] = {};                               // 28

protected:
    // brings the frames up to date, false when the joint is not to be drawn.
    bool BeginVisualize();
    void UpdateFrame(int index);
    void UpdateFrames();
    NxReal LimitPlaneToWorld(const LimitPlane& plane, const NxVec3& point, NxVec3& normal, NxReal& d);
    void SetState(NxJointState state) { Flags = (Flags & ~JOINT_STATE_MASK) | static_cast<u32>(state) << JOINT_STATE_SHIFT; }
    void BreakWithForce(NxReal force);
    void ReleaseBodies();
    // a joint without a body that can move is not simulated.
    bool HasDynamicBody() const;

    NxVec3 LimitPoint;                                          // 08
    LimitPlane* LimitPlanes = nullptr;                          // 14
    Body* LimitPointBody;                                       // 18
    Body* LimitPlaneBody;                                       // 1c
    Scene* OwnerScene = nullptr;                                // 24
    NxReal MaxForce;                                            // 30
    NxReal MaxTorque;                                           // 34
    NxJointProjectionMode ProjectionMode = NX_JPM_NONE;         // 38
    NpJoint* ApiJoint = nullptr;                                // 3c
    int ConstraintCount = 0;                                    // 40
    int CompoundCount = 0;                                      // 44: the first constraints report force and torque at once
    PxdHandle* Constraints = nullptr;                           // 48
    NxVec3 LocalAnchor[2];                                      // 4c
    NxQuat LocalFrame[2];                                       // 64
    // the frames in the mass spaces of the bodies.
    NxVec3 Normal[2];                                           // 84
    NxVec3 Binormal[2];                                         // 9c
    NxVec3 Axis[2];                                             // b4
    NxVec3 Anchor[2];                                           // cc
    NxQuat Frame[2];                                            // e4
    u32 FrameStamp[2];                                          // 104
    NxVec3 AccumulatedForce;                                    // 10c
    NxJointType Type;                                           // 118
    JointInteraction* Interaction = nullptr;                    // 11c
    Body* Bodies[2];                                            // 120
};
