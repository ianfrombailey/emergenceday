// something that holds two bodies together or limits one: it adds rows to the island its bodies are in. the numbers are console offsets.
#pragma once

#include "PxsSolver.h"
#include "PxsWorkUnit.h"

class PxsBody;
class PxsDynamicsContext;

// port: a contact deeper than 3 m or a joint pulled apart by more than 5 m is no longer a push but a throw: said in the log and held
float PxsHoldError(float error, float most, const char* of, u32 bodyA, u32 bodyB);

class PxsConstraint
{
public:
    virtual ~PxsConstraint() = default;
    virtual void PrepareRows(PxsSolverRows& rows, float dt) = 0;

    u32 GetIndex() const { return Index; }
    // 82a7a028
    void GetBodies(PxsBody*& a, PxsBody*& b) const
    {
        a = BodyA;
        b = BodyB;
    }

    PxsBody* BodyA = nullptr;  // 4, null for the world
    PxsBody* BodyB = nullptr;  // 8

protected:
    PxsConstraint(PxsDynamicsContext* dynamics, u32 index) : Dynamics(dynamics), Index(index), Link(this) {}
    // finds the bodies and links the constraint in the one with the lower index. at least one of them is not the world.
    void SetBodies(PxdHandle a, PxdHandle b);

    PxsDynamicsContext* Dynamics;       // 10
    u32 Index;                          // 14
    PxcListLink<PxsConstraint> Link;    // behind the members of each type on the console
};

struct PxsRowConstraintDesc
{
    s32 Type = 1;                       // 0, 1 linear, 2 angular
    PxdHandle BodyA = 0;                // 4
    PxdHandle BodyB = 0;                // 8
    PxcVec3 PointA = {};                // c
    PxcVec3 PointB = {};                // 18
    PxcVec3 AxisA = {};                 // 24
    PxcVec3 AxisB = {};                 // 30
    float Error = 0.0f;                 // 3c
    float BounceVelocity = 0.0f;        // 40
    float MinForce = 0.0f;              // 44
    float MaxForce = 0.0f;              // 48
    float Spring = 3.40282347e+38f;     // 4c
    float Damping = 0.0f;               // 50
    s32 ReportForce = 0;                // 54
    s32 ReportRelaxed = 0;              // 58
};

// one row along an axis or around one, 80 bytes.
class PxsRowConstraint final : public PxsConstraint
{
public:
    PxsRowConstraint(PxsDynamicsContext* dynamics, u32 index) : PxsConstraint(dynamics, index) {}

    void Initialize(const PxsRowConstraintDesc& desc);
    void PrepareRows(PxsSolverRows& rows, float dt) override;
    PxdHandle GetHandle() const;
    void Release();
    const PxcVec3& GetPointA() const { return PointA; }
    void SetPointA(const PxcVec3& point) { PointA = point; }  // 82a784e8
    const PxcVec3& GetPointB() const { return PointB; }
    void SetPointB(const PxcVec3& point) { PointB = point; }  // 82a78508
    const PxcVec3& GetAxisA() const { return AxisA; }         // 82a7a080
    void SetAxisA(const PxcVec3& axis) { AxisA = axis; }      // 82a78528
    const PxcVec3& GetAxisB() const { return AxisB; }         // 82a78548
    void SetAxisB(const PxcVec3& axis) { AxisB = axis; }      // 82a78550
    float GetBounceVelocity() const { return BounceVelocity; }  // 82a78570
    void SetBounceVelocity(float velocity) { BounceVelocity = velocity; }  // 82a78578
    float GetForce() const;
    s32 GetType() const { return Type; }
    float GetError() const { return Error; }
    void SetError(float error) { Error = error; }
    float GetMinForce() const { return MinForce; }
    void SetMinForce(float force) { MinForce = force; }
    float GetMaxForce() const { return MaxForce; }
    void SetMaxForce(float force) { MaxForce = force; }
    float GetSpring() const { return Spring; }
    void SetSpring(float spring) { Spring = spring; }
    float GetDamping() const { return Damping; }
    void SetDamping(float damping) { Damping = damping; }

private:
    s32 Type = 0;                 // 18, 1 linear, 2 angular
    PxcVec3 PointA = {};          // 1c
    PxcVec3 PointB = {};          // 28
    PxcVec3 AxisA = {};           // 34
    PxcVec3 AxisB = {};           // 40
    float BounceVelocity = 0.0f;  // 4c
    float MinForce = 0.0f;        // 50
    float MaxForce = 0.0f;        // 54
    float Error = 0.0f;           // 58
    float Spring = 0.0f;          // 5c
    float Damping = 0.0f;         // 60
    u8 ReportForce = 0;           // 64
    PxsContactForce Force;        // 74
};

struct PxsPointConstraintDesc
{
    PxdHandle BodyA = 0;                             // 0
    PxdHandle BodyB = 0;                             // 4
    PxcTransform FrameA = {{0, 0, 0}, {0, 0, 0, 1}};  // 8
    PxcTransform FrameB = {{0, 0, 0}, {0, 0, 0, 1}};  // 24
    PxcVec3 Error = {};                              // 40
    PxcVec3 Velocity = {};                           // 4c
    float MinForce = 0.0f;                           // 58
    float MaxForce = 0.0f;                           // 5c
    float StaticFriction = 0.0f;                     // 60
    float StaticFriction2 = 0.0f;                    // 64
    float DynamicFriction = 0.0f;                    // 68
    float DynamicFriction2 = 0.0f;                   // 6c
    float Restitution = 0.0f;                        // 70
    s32 Anisotropic = 0;                             // 74
    s32 ReportForce = 0;                             // 78
};

// a point that slides with friction in the plane of its frame, a4 bytes. x is the normal of the frame.
class PxsPointConstraint final : public PxsConstraint
{
public:
    PxsPointConstraint(PxsDynamicsContext* dynamics, u32 index) : PxsConstraint(dynamics, index) {}

    void Initialize(const PxsPointConstraintDesc& desc);
    void PrepareRows(PxsSolverRows& rows, float dt) override;
    PxdHandle GetHandle() const;
    void Release();
    PxcTransform GetFrameA() const { return FrameA; }                   // 82a793a0
    void SetFrameA(const PxcTransform& frame) { FrameA = frame; }       // 82a7a040
    PxcTransform GetFrameB() const { return FrameB; }                   // 82a793c8
    void SetFrameB(const PxcTransform& frame) { FrameB = frame; }       // 82a7a088
    const PxcVec3& GetError() const { return Error; }                   // 82a793f0
    void SetError(const PxcVec3& error) { Error = error; }              // 82a793f8
    const PxcVec3& GetVelocity() const { return Velocity; }             // 82a79418
    void SetVelocity(const PxcVec3& velocity) { Velocity = velocity; }  // 82a79420
    const PxcVec3& GetForce() const { return Force.Force; }             // 82a79440
    float GetMinForce() const { return MinForce; }
    void SetMinForce(float force) { MinForce = force; }
    float GetMaxForce() const { return MaxForce; }
    void SetMaxForce(float force) { MaxForce = force; }
    float GetStaticFriction() const { return StaticFriction; }
    void SetStaticFriction(float friction) { StaticFriction = friction; }
    float GetStaticFriction2() const { return StaticFriction2; }              // 82a79448
    void SetStaticFriction2(float friction) { StaticFriction2 = friction; }   // 82a79450
    float GetDynamicFriction() const { return DynamicFriction; }              // 82a79458
    void SetDynamicFriction(float friction) { DynamicFriction = friction; }   // 82a79460
    float GetDynamicFriction2() const { return DynamicFriction2; }            // 82a79468
    void SetDynamicFriction2(float friction) { DynamicFriction2 = friction; } // 82a79470
    float GetRestitution() const { return Restitution; }                      // 82a79478
    void SetRestitution(float restitution) { Restitution = restitution; }     // 82a79480
    u8 IsAnisotropic() const { return Anisotropic; }                          // 82a79488
    void SetAnisotropic(u8 anisotropic) { Anisotropic = anisotropic; }        // 82a79490
    u8 ReportsForce() const { return ReportForce; }                           // 82a79498
    void SetReportForce(u8 report) { ReportForce = report; }                  // 82a794a0

private:
    PxcTransform FrameA = {{0, 0, 0}, {0, 0, 0, 1}};  // 18
    PxcTransform FrameB = {{0, 0, 0}, {0, 0, 0, 1}};  // 34
    PxcVec3 Error = {};                               // 50
    PxcVec3 Velocity = {};                            // 5c, only x is used
    float MinForce = 0.0f;                            // 68
    float MaxForce = 0.0f;                            // 6c
    float StaticFriction = 0.0f;                      // 70
    float StaticFriction2 = 0.0f;                     // 74
    float DynamicFriction = 0.0f;                     // 78
    float DynamicFriction2 = 0.0f;                    // 7c
    float Restitution = 0.0f;                         // 80
    u8 Anisotropic = 0;                               // 84
    u8 ReportForce = 0;                               // 85
    PxsJointForce Force;                              // 94
};

// what an axis of a joint does.
enum PxsJointMotion : u32
{
    PXS_JOINT_FREE = 0,
    PXS_JOINT_LIMITED = 1,
    PXS_JOINT_LOCKED = 2,
};

enum PxsJointDriveFlags : u32
{
    PXS_JOINT_DRIVE_POSITION = 1,
    PXS_JOINT_DRIVE_VELOCITY = 2,
};

// order of the motions: x, y, z, twist, first swing, second swing.
enum PxsJointLimitIndex : u32
{
    PXS_JOINT_LIMIT_LINEAR = 0,
    PXS_JOINT_LIMIT_SWING1 = 1,
    PXS_JOINT_LIMIT_SWING2 = 2,
    PXS_JOINT_LIMIT_TWIST_HIGH = 3,
    PXS_JOINT_LIMIT_TWIST_LOW = 4,
};

enum PxsJointDriveIndex : u32
{
    PXS_JOINT_DRIVE_TWIST = 3,
    PXS_JOINT_DRIVE_SWING = 4,
    PXS_JOINT_DRIVE_SLERP = 5,
};

// limits are in the order of PxsJointLimitIndex, drives x, y, z and then as PxsJointDriveIndex.
struct PxsJointDesc
{
    PxdHandle BodyA = 0;                                  // 0
    PxdHandle BodyB = 0;                                  // 4
    PxcTransform FrameA = {{0, 0, 0}, {0, 0, 0, 1}};      // 8
    PxcTransform FrameB = {{0, 0, 0}, {0, 0, 0, 1}};      // 24
    u32 Motions = 0;                                      // 40, two bits each
    u32 Drives = 0;                                       // 44, two bits each
    float LimitValue[5] = {};                             // 48
    float LimitSpring[5] = {};                            // 5c
    float LimitDamping[5] = {};                           // 70
    float LimitRestitution[5] = {};                       // 84
    float DriveSpring[6] = {};                            // 98
    float DriveDamping[6] = {};                           // b0
    float DriveMaxForce[6] = {};                          // c8
    float GearRatio = 0.0f;                               // e0
    PxcTransform DrivePose = {{0, 0, 0}, {0, 0, 0, 1}};   // e4
    PxcVec3 DriveLinearVelocity = {};                     // 100
    PxcVec3 DriveAngularVelocity = {};                    // 10c
    float MaxLinearForce = 3.40282347e+38f;               // 118
    float MaxAngularForce = 3.40282347e+38f;              // 11c
    s32 ReportForce = 0;                                  // 120
};

// a joint with six axes that are free, limited or locked, and drives on them. 1b0 bytes.
class PxsJoint final : public PxsConstraint
{
public:
    PxsJoint(PxsDynamicsContext* dynamics, u32 index) : PxsConstraint(dynamics, index), Force(*this) {}

    void Initialize(const PxsJointDesc& desc);
    void PrepareRows(PxsSolverRows& rows, float dt) override;
    PxdHandle GetHandle() const;
    void Release();
    PxcTransform GetFrameA() const { return FrameA; }
    void SetFrameA(const PxcTransform& frame) { FrameA = frame; }
    PxcTransform GetFrameB() const { return FrameB; }
    void SetFrameB(const PxcTransform& frame) { FrameB = frame; }
    u32 GetMotions() const;
    void SetMotions(u32 motions);
    u32 GetDrives() const;
    void SetDrives(u32 drives);
    float GetLimitValue(u32 limit) const { return Limits[limit].Value; }  // 82a7a200
    // 82a7a210
    void SetLimitValue(u32 limit, float value)
    {
        Limits[limit].Value = value;
        Changed = 1;
    }
    float GetLimitSpring(u32 limit) const { return Limits[limit].Spring; }                          // 82a7a228
    void SetLimitSpring(u32 limit, float spring) { Limits[limit].Spring = spring; }                 // 82a7a238
    float GetLimitDamping(u32 limit) const { return Limits[limit].Damping; }                        // 82a7a248
    void SetLimitDamping(u32 limit, float damping) { Limits[limit].Damping = damping; }             // 82a7a258
    float GetLimitRestitution(u32 limit) const { return Limits[limit].Restitution; }                // 82a7a268
    void SetLimitRestitution(u32 limit, float restitution) { Limits[limit].Restitution = restitution; }  // 82a7a278
    // the drives count from 5 here.
    float GetDriveSpring(u32 drive) const { return Drives[DriveOf(drive)].Spring; }                 // 82a7a288
    void SetDriveSpring(u32 drive, float spring) { Drives[DriveOf(drive)].Spring = spring; }        // 82a7a2a8
    float GetDriveDamping(u32 drive) const { return Drives[DriveOf(drive)].Damping; }               // 82a7a2c8
    void SetDriveDamping(u32 drive, float damping) { Drives[DriveOf(drive)].Damping = damping; }    // 82a7a2e8
    float GetDriveMaxForce(u32 drive) const { return Drives[DriveOf(drive)].MaxForce; }             // 82a7a308
    void SetDriveMaxForce(u32 drive, float force) { Drives[DriveOf(drive)].MaxForce = force; }      // 82a7a328
    void SetGearRatio(float ratio) { GearRatio = ratio; }                                           // 82a7a348
    const PxcTransform& GetDrivePose() const { return DrivePose; }                                  // 82a7a350
    void SetDrivePose(const PxcTransform& pose) { DrivePose = pose; }                               // 82a7a358
    // 82a7a398
    void GetDriveVelocity(PxcVec3& linear, PxcVec3& angular) const
    {
        linear = DriveLinearVelocity;
        angular = DriveAngularVelocity;
    }
    // 82a7a3d8
    void SetDriveVelocity(const PxcVec3& linear, const PxcVec3& angular)
    {
        DriveLinearVelocity = linear;
        DriveAngularVelocity = angular;
    }
    void SetMaxLinearForce(float force) { MaxLinearForce = force; }    // 82a7a410
    void SetMaxAngularForce(float force) { MaxAngularForce = force; }  // 82a7a418
    // 82a7a420
    void GetForce(PxcVec3& linear, PxcVec3& angular) const
    {
        linear = Force.Linear;
        angular = Force.Angular;
    }
    u8 ReportsForce() const { return ReportForce; }           // 82a7a460
    void SetReportForce(u8 report) { ReportForce = report; }  // 82a7a468
    u8 IsBroken() const { return Broken; }                    // 82a7a470

private:
    // the console keeps the value first, then restitution, spring and damping.
    struct Limit
    {
        float Value = 0.0f;
        float Restitution = 0.0f;
        float Spring = 0.0f;
        float Damping = 0.0f;
    };
    struct Drive
    {
        u32 Flags = 0;
        float Spring = 0.0f;
        float Damping = 0.0f;
        float MaxForce = 0.0f;
    };
    // sums the impulses and finds out when the joint breaks.
    struct JointForce final : PxsRowFeedback
    {
        explicit JointForce(PxsJoint& joint) : Joint(joint) {}
        void Update(const PxsSolverRow& row) override;

        PxcVec3 Linear = {};   // 4
        PxcVec3 Angular = {};  // 10
        PxsJoint& Joint;       // 1c
    };
    // both bodies during PrepareRows.
    struct Pose
    {
        PxcQuat RotationA;
        PxcQuat RotationB;
        PxcVec3 ArmA;
        PxcVec3 ArmB;
        PxcVec3 AxesA[3];
        PxcVec3 AxesB[3];
        PxcVec3 Offset;    // of B in the frame of A
        PxcQuat Rotation;  // of B in the frame of A
        float Dt;
        float InvDt;
    };

    static u32 DriveOf(u32 drive) { return drive >= 5 ? drive - 5 : 0; }
    void UpdateModes();
    PxsSolverRow& AddRow(PxsSolverRows& rows, PxsRowType type);
    void FinishRow(PxsSolverRow& row, const Limit* limit, float dt);
    void AddLinear(PxsSolverRows& rows, bool oneSided, const Pose& pose, const PxcVec3& axis, float bias, const Limit* limit, u32 remaining = 0);
    void AddAngular(PxsSolverRows& rows, bool oneSided, const Pose& pose, const PxcVec3& axis, float bias, const Limit* limit, u32 remaining = 0);
    void AddAngularRange(PxsSolverRows& rows, const Pose& pose, const PxcVec3& axis, float angle, float low, float high, const Limit& limitLow,
                         const Limit& limitHigh, float margin);
    void AddLinearDrives(PxsSolverRows& rows, const Pose& pose);
    void AddAngularDrives(PxsSolverRows& rows, const Pose& pose);
    void AddSlerpDrive(PxsSolverRows& rows, const Pose& pose, const PxcQuat& target, const PxcQuat& goal);
    void AddTwistDrive(PxsSolverRows& rows, const Pose& pose, const PxcQuat& goal);
    void AddSwingDrives(PxsSolverRows& rows, const Pose& pose, const PxcQuat& goal);
    void AddAngularLocks(PxsSolverRows& rows, const Pose& pose, const PxcQuat& rotation, bool flipped);
    void AddAngularLimits(PxsSolverRows& rows, const Pose& pose, const PxcQuat& rotation);
    void AddLinearLimit(PxsSolverRows& rows, const Pose& pose);
    void AddLinearLocks(PxsSolverRows& rows, const Pose& pose);

    PxcTransform FrameA = {{0, 0, 0}, {0, 0, 0, 1}};     // 18
    PxcTransform FrameB = {{0, 0, 0}, {0, 0, 0, 1}};     // 34
    u32 Motions[6] = {};                                 // 50
    Limit Limits[5];                                     // 68
    Drive Drives[6];                                     // b8
    PxcTransform DrivePose = {{0, 0, 0}, {0, 0, 0, 1}};  // 118
    PxcVec3 DriveLinearVelocity = {};                    // 134
    PxcVec3 DriveAngularVelocity = {};                   // 140
    float GearRatio = 0.0f;                              // 14c
    float MaxLinearForce = 0.0f;                         // 150
    float MaxAngularForce = 0.0f;                        // 154
    u8 ReportForce = 0;                                  // 158
    float SwingQuarter[2] = {};                          // 15c, tangents of a quarter of the limits
    float SwingHalf[2] = {};                             // 164, tangents of half the limits
    float TwistLow = 0.0f;                               // 16c
    float TwistHigh = 0.0f;                              // 170
    u8 LockedLinear = 0;                                 // 174
    u8 LockedAngular = 0;                                // 175
    u8 HasLinearLimit = 0;                               // 176
    u8 HasAngularLimit = 0;                              // 177
    u8 HasLinearDrive = 0;                               // 178
    u8 HasAngularDrive = 0;                              // 179
    u8 Changed = 0;                                      // 17a
    u8 Broken = 0;                                       // 17b
    PxsSolverBody* SolverA = nullptr;                    // 17c
    PxsSolverBody* SolverB = nullptr;                    // 180
    JointForce Force;                                    // 190
};

// what two bodies do to a row along axisA and axisB through the points at armA and armB.
void PxsSetLinearRow(PxsSolverRow& row, const PxcVec3& armA, const PxcVec3& axisA, const PxcVec3& armB, const PxcVec3& axisB);
void PxsSetAngularRow(PxsSolverRow& row, const PxcVec3& axisA, const PxcVec3& axisB);
// turns the row into a spring that is solved at the end of the step.
void PxsSetRowSpring(PxsSolverRow& row, float spring, float damping, float dt);
