// the joints between bodies. they go to the sdk as d6 joints, or as pulleys.
#include "NxContactReport.h"
#include "NxJoints.h"
#include "UnAnim.h"
#include "UnAnimUnwritten.h"
#include "UnClass.h"
#include "UnPhysicsScene.h"
#include "UnParticle.h"
#include "UnScript.h"
#include "UnSkelControl.h"
#include "UnStaticMeshRender.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>

// a limit below these is a lock
constexpr FLOAT MinSizeToLockDOF = 5.f;
constexpr FLOAT MinAngleToLockDOF = 5.f;
constexpr FLOAT DegreesToRadians = 0.017453292f;

// what an actor hears when one of its joints breaks
static void SendConstraintBroken(URB_ConstraintInstance* instance, URB_ConstraintSetup* setup)
{
    AActor* const owner = instance->Owner;
    struct {
        AActor* ConOwner;
        URB_ConstraintSetup* ConSetup;
        URB_ConstraintInstance* ConInstance;
    } parms = { owner, setup, instance };
    owner->ProcessEvent(owner->FindFunctionChecked(ENGINE_ConstraintBrokenNotify), &parms);
}

void URB_ConstraintInstance::FireBrokenEvent()
{
    URB_ConstraintSetup* setup = nullptr;
    if (const ARB_ConstraintActor* const constraint = Cast<ARB_ConstraintActor>(Owner))
        setup = constraint->ConstraintSetup;
    else if (const USkeletalMeshComponent* const component = Cast<USkeletalMeshComponent>(OwnerComponent);
             component && component->PhysicsAsset && ConstraintIndex < component->PhysicsAsset->ConstraintSetup.Num())
        setup = component->PhysicsAsset->ConstraintSetup(ConstraintIndex);
    if (Owner && !Owner->bDeleteMe)
        SendConstraintBroken(this, setup);
}

// a joint does not need a body on both sides. what is static or held still is not given to the joint, its side is in the world
static NxActor* SetJointSide(NxJointDesc& desc, INT side, NxActor* actor, NxVec3 anchor, NxVec3 axis, NxVec3 normal)
{
    if (actor && (!actor->isDynamic() || actor->readBodyFlag(NX_BF_FROZEN))) {
        const NxMat34 pose = actor->getGlobalPose();
        axis = pose.M.Multiply(axis);
        normal = pose.M.Multiply(normal);
        anchor = pose.Multiply(anchor);
        actor = nullptr;
    }
    desc.localAnchor[side] = anchor;
    desc.localAxis[side] = axis;
    desc.localNormal[side] = normal;
    return actor;
}

// 8245f068: the first body of the setup is the second one of the joint
static void SetJointFrames(NxJointDesc& desc, NxActor* actor1, NxActor* actor2, const URB_ConstraintSetup* setup, FLOAT scale)
{
    desc.jointFlags = NX_JF_COLLISION_ENABLED;
    desc.actor[1] = SetJointSide(desc, 1, actor1, U2NVector(setup->Pos1 * scale), U2NVector(setup->PriAxis1), U2NVector(setup->SecAxis1));
    desc.actor[0] = SetJointSide(desc, 0, actor2, U2NVector(setup->Pos2 * scale), U2NVector(setup->PriAxis2), U2NVector(setup->SecAxis2));
}

static NxD6JointMotion LimitedOrLocked(FLOAT limit, FLOAT least) { return least <= limit ? NX_D6JOINT_MOTION_LIMITED : NX_D6JOINT_MOTION_LOCKED; }

// the sdk has one limit for the three axes, the largest is taken
static void SetLinearLimits(NxD6JointDesc& desc, const URB_ConstraintSetup* setup)
{
    FLOAT limit = 0.f;
    const auto setAxis = [&limit](NxD6JointMotion& motion, const FLinearDOFSetup& axis) {
        if (!axis.bLimited)
            return;
        motion = LimitedOrLocked(axis.LimitSize, MinSizeToLockDOF);
        limit = std::max(limit, axis.LimitSize);
    };
    setAxis(desc.xMotion, setup->LinearXSetup);
    setAxis(desc.yMotion, setup->LinearYSetup);
    setAxis(desc.zMotion, setup->LinearZSetup);
    desc.linearLimit.value = limit * U2PScale;
    if (setup->bLinearLimitSoft) {
        desc.linearLimit.spring = setup->LinearLimitStiffness;
        desc.linearLimit.damping = setup->LinearLimitDamping;
    }
}

// the two swings change places, as the sides of the joint do
static void SetAngularLimits(NxD6JointDesc& desc, const URB_ConstraintSetup* setup)
{
    const FLOAT swing1 = setup->Swing1LimitAngle;
    const FLOAT swing2 = setup->Swing2LimitAngle;
    const FLOAT twist = setup->TwistLimitAngle;
    if (setup->bSwingLimited) {
        desc.swing2Motion = LimitedOrLocked(swing1, MinAngleToLockDOF);
        desc.swing1Motion = LimitedOrLocked(swing2, MinAngleToLockDOF);
        desc.swing2Limit.value = swing1 * DegreesToRadians;
        desc.swing1Limit.value = swing2 * DegreesToRadians;
    }
    if (setup->bTwistLimited) {
        desc.twistMotion = LimitedOrLocked(twist, MinAngleToLockDOF);
        desc.twistLimit.high.value = twist * DegreesToRadians;
        desc.twistLimit.low.value = -desc.twistLimit.high.value;
    }
}

static void SetSoftAngularLimits(NxD6JointDesc& desc, const URB_ConstraintSetup* setup)
{
    if (setup->bSwingLimited && setup->bSwingLimitSoft)
        for (NxJointLimitSoftDesc* const limit : { &desc.swing1Limit, &desc.swing2Limit }) {
            limit->spring = setup->SwingLimitStiffness;
            limit->damping = setup->SwingLimitDamping;
        }
    if (setup->bTwistLimited && setup->bTwistLimitSoft)
        for (NxJointLimitSoftDesc* const limit : { &desc.twistLimit.low, &desc.twistLimit.high }) {
            limit->spring = setup->TwistLimitStiffness;
            limit->damping = setup->TwistLimitDamping;
        }
}

static void SetBreakLimits(NxJointDesc& desc, const URB_ConstraintSetup* setup)
{
    if (setup->bLinearBreakable)
        desc.maxForce = setup->LinearBreakThreshold;
    if (setup->bAngularBreakable)
        desc.maxTorque = setup->AngularBreakThreshold;
}

static FLOAT GetPulleyDistance(const NxActor* actor, const FVector& position, FLOAT scale, const NxVec3& pivot)
{
    const NxMat34 pose = actor->getGlobalPose();
    const NxVec3 rope = pose.Multiply(U2NVector(position * scale)) - pivot;
    return std::sqrt(rope.Dot(rope));
}

static NxJoint* CreatePulley(NxScene* scene, NxActor* actor1, NxActor* actor2, const URB_ConstraintSetup* setup, FLOAT scale)
{
    NxPulleyJointDesc desc;
    SetJointFrames(desc, actor1, actor2, setup, scale);
    if (setup->bMaintainMinDistance)
        desc.flags = NX_PJF_IS_RIGID;
    desc.pulley[1] = U2NPosition(setup->PulleyPivot1);
    desc.pulley[0] = U2NPosition(setup->PulleyPivot2);
    desc.ratio = setup->PulleyRatio;
    if (actor1)
        desc.distance = GetPulleyDistance(actor1, setup->Pos1, scale, desc.pulley[1]);
    if (actor2)
        desc.distance += GetPulleyDistance(actor2, setup->Pos2, scale, desc.pulley[0]) * setup->PulleyRatio;
    SetBreakLimits(desc, setup);
    return scene->createJoint(desc);
}

static NxJoint* CreateD6(NxScene* scene, NxActor* actor1, NxActor* actor2, const URB_ConstraintSetup* setup, FLOAT scale, UBOOL bSlerpDrive)
{
    NxD6JointDesc desc;
    SetJointFrames(desc, actor1, actor2, setup, scale);
    SetAngularLimits(desc, setup);
    SetSoftAngularLimits(desc, setup);
    SetLinearLimits(desc, setup);
    // the drive over all angles needs all of them to move
    if (bSlerpDrive && desc.swing1Motion != NX_D6JOINT_MOTION_LOCKED && desc.swing2Motion != NX_D6JOINT_MOTION_LOCKED
        && desc.twistMotion != NX_D6JOINT_MOTION_LOCKED)
        desc.flags = NX_D6JOINT_SLERP_DRIVE;
    SetBreakLimits(desc, setup);
    return desc.isValid() ? scene->createJoint(desc) : nullptr;
}

// 8245f3a0
void URB_ConstraintInstance::InitConstraint(UPrimitiveComponent* component1, UPrimitiveComponent* component2, URB_ConstraintSetup* setup, FLOAT scale,
                                            AActor* inOwner, UPrimitiveComponent* inComponent)
{
    TermConstraint(nullptr, 0);
    Owner = inOwner;
    OwnerComponent = inComponent;

    NxActor* const actor1 = component1 ? component1->GetNxActor(setup->ConstraintBone1) : nullptr;
    NxActor* const actor2 = component2 ? component2->GetNxActor(setup->ConstraintBone2) : nullptr;
    if (!actor1 && !actor2)
        return;
    NxScene* const scene1 = actor1 ? actor1->getScene() : nullptr;
    NxScene* const scene2 = actor2 ? actor2->getScene() : nullptr;
    if (scene1 && scene2 && scene1 != scene2)
        return;
    NxScene* const scene = scene1 ? scene1 : scene2;

    NxJoint* const joint = setup->bIsPulley ? CreatePulley(scene, actor1, actor2, setup, scale)
                                            : CreateD6(scene, actor1, actor2, setup, scale, bAngularSlerpDrive);
    if (!joint)
        return;
    joint->userData = this;
    SceneIndex = static_cast<FRBPhysScene*>(scene->userData)->SceneIndex;
    bInHardware = IsHardwareScene(*scene);
    ConstraintData = joint;

    // what scripts have set before there was a joint
    SetLinearPositionTarget(LinearPositionTarget);
    SetLinearVelocityTarget(LinearVelocityTarget);
    SetLinearPositionDrive(bLinearXPositionDrive, bLinearYPositionDrive, bLinearZPositionDrive);
    SetLinearVelocityDrive(bLinearXVelocityDrive, bLinearYVelocityDrive, bLinearZVelocityDrive);
    SetLinearDriveParams(LinearDriveSpring, LinearDriveDamping, LinearDriveForceLimit);
    SetAngularPositionTarget(AngularPositionTarget);
    SetAngularVelocityTarget(AngularVelocityTarget);
    SetAngularPositionDrive(bSwingPositionDrive, bTwistPositionDrive);
    SetAngularVelocityDrive(bSwingVelocityDrive, bTwistVelocityDrive);
    SetAngularDriveParams(AngularDriveSpring, AngularDriveDamping, AngularDriveForceLimit);
}

// 82460010: false when the joint is in another scene
UBOOL URB_ConstraintInstance::TermConstraint(FRBPhysScene* scene, UBOOL bFireBrokenEvent)
{
    if (!ConstraintData)
        return 1;
    if (scene && SceneIndex != scene->SceneIndex)
        return 0;
    if (NxScene* const nxScene = FindNxScene(SceneIndex, bInHardware)) {
        // (taken out first: the script of the event can end this constraint or its whole ragdoll itself)
        auto* const joint = ConstraintData;
        ConstraintData = nullptr;
        URB_ConstraintInstance* const instance = static_cast<URB_ConstraintInstance*>(joint->userData);
        if (bFireBrokenEvent && instance) {
            const USkeletalMeshComponent* const component = Cast<USkeletalMeshComponent>(instance->OwnerComponent);
            if (component && component->PhysicsAsset && instance->Owner && !instance->Owner->bDeleteMe && !instance->Owner->IsPendingKill()
                && instance->ConstraintIndex < component->PhysicsAsset->ConstraintSetup.Num())
                SendConstraintBroken(instance, component->PhysicsAsset->ConstraintSetup(instance->ConstraintIndex));
        }
        nxScene->releaseJoint(*joint);
    }
    ConstraintData = nullptr;
    bTerminated = 1;
    return 1;
}

// 82460170
void URB_ConstraintInstance::FinishDestroy()
{
    TermConstraint(nullptr, 0);
    Super::FinishDestroy();
}

// 82460200
void URB_ConstraintInstance::execTermConstraint(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    TermConstraint(nullptr, 1);
}

// 82460278
FVector URB_ConstraintInstance::GetConstraintLocation()
{
    SettleRBPhys();
    return ConstraintData ? N2UPosition(ConstraintData->getGlobalAnchor()) : MakeVector(0.f, 0.f, 0.f);
}

// changes the settings of a joint that is still whole
template <class Change>
static void ChangeD6(NxJoint* data, Change change)
{
    if (!data || data->getState() == NX_JS_BROKEN)
        return;
    NxD6Joint* const joint = GetD6Joint(data);
    if (!joint)
        return;
    NxD6JointDesc desc;
    joint->saveToDesc(desc);
    change(desc);
    joint->loadFromDesc(desc);
}

static void SetDrive(NxJointDriveDesc& drive, u32 type, UBOOL bEnabled) { drive.driveType = bEnabled ? drive.driveType | type : drive.driveType & ~type; }

static void SetLinearDrives(NxJoint* joint, u32 type, UBOOL bX, UBOOL bY, UBOOL bZ)
{
    ChangeD6(joint, [=](NxD6JointDesc& desc) {
        SetDrive(desc.xDrive, type, bX);
        SetDrive(desc.yDrive, type, bY);
        SetDrive(desc.zDrive, type, bZ);
    });
}

static void SetAngularDrives(NxJoint* joint, u32 type, UBOOL bSwing, UBOOL bTwist)
{
    ChangeD6(joint, [=](NxD6JointDesc& desc) {
        SetDrive(desc.swingDrive, type, bSwing);
        SetDrive(desc.twistDrive, type, bTwist);
        SetDrive(desc.slerpDrive, type, bSwing && bTwist);
    });
}

// 82460308
void URB_ConstraintInstance::SetLinearPositionDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive)
{
    SetLinearDrives(ConstraintData, NX_D6JOINT_DRIVE_POSITION, bEnableXDrive, bEnableYDrive, bEnableZDrive);
    bLinearXPositionDrive = bEnableXDrive & 1;
    bLinearYPositionDrive = bEnableYDrive & 1;
    bLinearZPositionDrive = bEnableZDrive & 1;
}

// 82460620
void URB_ConstraintInstance::SetLinearVelocityDrive(UBOOL bEnableXDrive, UBOOL bEnableYDrive, UBOOL bEnableZDrive)
{
    SetLinearDrives(ConstraintData, NX_D6JOINT_DRIVE_VELOCITY, bEnableXDrive, bEnableYDrive, bEnableZDrive);
    bLinearXVelocityDrive = bEnableXDrive & 1;
    bLinearYVelocityDrive = bEnableYDrive & 1;
    bLinearZVelocityDrive = bEnableZDrive & 1;
}

// 82460938
void URB_ConstraintInstance::SetAngularPositionDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive)
{
    SetAngularDrives(ConstraintData, NX_D6JOINT_DRIVE_POSITION, bEnableSwingDrive, bEnableTwistDrive);
    bSwingPositionDrive = bEnableSwingDrive & 1;
    bTwistPositionDrive = bEnableTwistDrive & 1;
}

// 82460c38
void URB_ConstraintInstance::SetAngularVelocityDrive(UBOOL bEnableSwingDrive, UBOOL bEnableTwistDrive)
{
    SetAngularDrives(ConstraintData, NX_D6JOINT_DRIVE_VELOCITY, bEnableSwingDrive, bEnableTwistDrive);
    bSwingVelocityDrive = bEnableSwingDrive & 1;
    bTwistVelocityDrive = bEnableTwistDrive & 1;
}

// 82460f38
void URB_ConstraintInstance::SetLinearPositionTarget(FVector inPosTarget)
{
    if (NxD6Joint* const joint = GetD6Joint(ConstraintData))
        joint->setDrivePosition(U2NPosition(inPosTarget));
    LinearPositionTarget = inPosTarget;
}

// 82460ff8
void URB_ConstraintInstance::SetLinearVelocityTarget(FVector inVelTarget)
{
    if (NxD6Joint* const joint = GetD6Joint(ConstraintData))
        joint->setDriveLinearVelocity(U2NPosition(inVelTarget));
    LinearVelocityTarget = inVelTarget;
}

// 824613d8
void URB_ConstraintInstance::SetAngularPositionTarget(FQuat inPosTarget)
{
    if (NxD6Joint* const joint = GetD6Joint(ConstraintData)) {
        joint->setDriveOrientation(U2NQuat(inPosTarget));
    }
    AngularPositionTarget = inPosTarget;
}

// 82461498: scripts count in turns
void URB_ConstraintInstance::SetAngularVelocityTarget(FVector inVelTarget)
{
    if (AngularVelocityTarget == inVelTarget)
        return;
    if (NxD6Joint* const joint = GetD6Joint(ConstraintData))
        joint->setDriveAngularVelocity(U2NVector(inVelTarget * 2.f * 3.1415927f));
    AngularVelocityTarget = inVelTarget;
}

// 824610b8: a ragdoll can weaken all its joints at once
void URB_ConstraintInstance::SetLinearDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit)
{
    const UPhysicsAssetInstance* const asset = Cast<UPhysicsAssetInstance>(Outer);
    ChangeD6(ConstraintData, [=](NxD6JointDesc& desc) {
        for (NxJointDriveDesc* const drive : { &desc.xDrive, &desc.yDrive, &desc.zDrive }) {
            drive->spring = asset ? asset->LinearSpringScale * inSpring : inSpring;
            drive->damping = asset ? asset->LinearDampingScale * inDamping : inDamping;
            drive->forceLimit = asset ? asset->LinearForceLimitScale * inForceLimit : inForceLimit;
        }
    });
    LinearDriveSpring = inSpring;
    LinearDriveDamping = inDamping;
    LinearDriveForceLimit = inForceLimit;
}

// 824615a8
void URB_ConstraintInstance::SetAngularDriveParams(FLOAT inSpring, FLOAT inDamping, FLOAT inForceLimit)
{
    const UPhysicsAssetInstance* const asset = Cast<UPhysicsAssetInstance>(Outer);
    ChangeD6(ConstraintData, [=](NxD6JointDesc& desc) {
        for (NxJointDriveDesc* const drive : { &desc.swingDrive, &desc.twistDrive, &desc.slerpDrive }) {
            drive->spring = asset ? asset->AngularSpringScale * inSpring : inSpring;
            drive->damping = asset ? asset->AngularDampingScale * inDamping : inDamping;
            drive->forceLimit = asset ? asset->AngularForceLimitScale * inForceLimit : inForceLimit;
        }
    });
    AngularDriveSpring = inSpring;
    AngularDriveDamping = inDamping;
    AngularDriveForceLimit = inForceLimit;
}

// 824618c8: limits every angle, the ones that were free too
void URB_ConstraintInstance::SetAngularDOFLimitScale(FLOAT inSwing1LimitScale, FLOAT inSwing2LimitScale, FLOAT inTwistLimitScale,
                                                     USkeletalMeshComponent* skelMeshComp)
{
    if (!skelMeshComp || !skelMeshComp->PhysicsAsset)
        return;
    const URB_ConstraintSetup* const setup = skelMeshComp->PhysicsAsset->ConstraintSetup(ConstraintIndex);
    ChangeD6(ConstraintData, [=](NxD6JointDesc& desc) {
        const FLOAT swing1 = setup->Swing1LimitAngle * inSwing1LimitScale;
        const FLOAT swing2 = setup->Swing2LimitAngle * inSwing2LimitScale;
        const FLOAT twist = setup->TwistLimitAngle * inTwistLimitScale;
        desc.swing2Motion = LimitedOrLocked(swing1, MinAngleToLockDOF);
        desc.swing1Motion = LimitedOrLocked(swing2, MinAngleToLockDOF);
        desc.twistMotion = LimitedOrLocked(twist, MinAngleToLockDOF);
        desc.swing2Limit.value = swing1 * DegreesToRadians;
        desc.swing1Limit.value = swing2 * DegreesToRadians;
        desc.twistLimit.high.value = twist * DegreesToRadians;
        desc.twistLimit.low.value = -desc.twistLimit.high.value;
    });
}

// 8245df78: where the bone of an actor is, or its component when it is no ragdoll
static FMatrix GetActorBoneTransform(const AActor* actor, FName boneName)
{
    if (!actor || !actor->CollisionComponent)
        return MatrixIdentity;
    FMatrix transform;
    const USkeletalMeshComponent* const component = Cast<USkeletalMeshComponent>(actor->CollisionComponent);
    if (component && !component->bUseSingleBodyPhysics) {
        const INT bone = boneName == FName() ? INDEX_NONE : component->MatchRefBone(boneName);
        if (bone == INDEX_NONE)
            return MatrixIdentity;
        transform = component->GetBoneMatrix(bone);
    } else {
        transform = actor->CollisionComponent->LocalToWorld;
    }
    RemoveScaling(transform);
    return transform;
}

// 8245e178: the box of a bone, or of the whole actor. it is not valid when there is no such bone
FBox GetActorBoneBox(AActor* actor, FName boneName)
{
    if (!actor)
        return FBox{};
    const USkeletalMeshComponent* const component = Cast<USkeletalMeshComponent>(actor->CollisionComponent);
    if (!component || !component->PhysicsAsset)
        return actor->GetComponentsBoundingBox(1);
    const INT bone = component->MatchRefBone(boneName);
    const INT body = component->PhysicsAsset->FindBodyIndex(boneName);
    if (bone == INDEX_NONE || body == INDEX_NONE)
        return FBox{};
    const FLOAT scale = component->Scale3D.X * component->Scale * actor->DrawScale3D.X * actor->DrawScale;
    FMatrix transform = component->GetBoneMatrix(bone);
    RemoveScaling(transform);
    return CalcGeomAABB(component->PhysicsAsset->BodySetup(body)->AggGeom, transform, MakeVector(scale, scale, scale));
}

// the place and the axes of the constraint as one of its actors has them
static void SetRefFrame(const FMatrix& frame, const AActor* actor, FName boneName, FVector& position, FVector& primaryAxis, FVector& secondaryAxis)
{
    FMatrix transform = GetActorBoneTransform(actor, boneName);
    MatrixRow(transform, 3) = MatrixRow(transform, 3) * U2PScale;
    const FMatrix toLocal = MatrixInverse(transform);
    position = TransformPoint(toLocal, MatrixRow(frame, 3));
    primaryAxis = TransformNormal(toLocal, MatrixRow(frame, 0));
    secondaryAxis = TransformNormal(toLocal, MatrixRow(frame, 1));
}

// 8245e310
void UpdateConstraintFramesFromActor(ARB_ConstraintActor* constraint)
{
    URB_ConstraintSetup* const setup = constraint->ConstraintSetup;
    const FMatrix frame = MakeTransform(constraint->Rotation, constraint->Location * U2PScale);
    if (constraint->bUpdateActor1RefFrame)
        SetRefFrame(frame, constraint->ConstraintActor1, setup->ConstraintBone1, setup->Pos1, setup->PriAxis1, setup->SecAxis1);
    if (constraint->bUpdateActor2RefFrame)
        SetRefFrame(frame, constraint->ConstraintActor2, setup->ConstraintBone2, setup->Pos2, setup->PriAxis2, setup->SecAxis2);
    if (constraint->PulleyPivotActor1)
        setup->PulleyPivot1 = constraint->PulleyPivotActor1->Location;
    if (constraint->PulleyPivotActor2)
        setup->PulleyPivot2 = constraint->PulleyPivotActor2->Location;
}

// 8245e7f0
void ARB_ConstraintActor::PostEditMove(UBOOL bFinished)
{
    UpdateConstraintFramesFromActor(this);
    Super::PostEditMove(bFinished);
}

// 822454c8
void ARB_ConstraintActor::execInitConstraint(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, actor1);
    P_GET_OBJECT(AActor, actor2);
    P_GET_OPTX(FName, actor1Bone, FName());
    P_GET_OPTX(FName, actor2Bone, FName());
    P_GET_OPTX(FLOAT, breakThreshold, 0.f);
    P_FINISH;
    if (!ConstraintSetup)
        return;
    ConstraintActor1 = actor1;
    ConstraintActor2 = actor2;
    ConstraintSetup->ConstraintBone1 = actor1Bone;
    ConstraintSetup->ConstraintBone2 = actor2Bone;
    if (breakThreshold > 0.f) {
        ConstraintSetup->bLinearBreakable = 1;
        ConstraintSetup->LinearBreakThreshold = breakThreshold;
    }
    UpdateConstraintFramesFromActor(this);
    InitRBPhys();
}

// 8245ec00: the bodies have to be there before the joint
void ARB_ConstraintActor::InitRBPhys()
{
    if (ConstraintActor1 == this)
        ConstraintActor1 = nullptr;
    if (ConstraintActor2 == this)
        ConstraintActor2 = nullptr;
    UPrimitiveComponent* component1 = nullptr;
    if (ConstraintActor1) {
        ConstraintActor1->InitRBPhys();
        component1 = ConstraintActor1->CollisionComponent;
    }
    UPrimitiveComponent* component2 = nullptr;
    if (ConstraintActor2) {
        ConstraintActor2->InitRBPhys();
        component2 = ConstraintActor2->CollisionComponent;
    }
    if (!ConstraintSetup || (!component1 && !component2))
        return;
    ConstraintInstance->InitConstraint(component1, component2, ConstraintSetup, 1.f, this, nullptr);
    SetDisableCollision(bDisableCollision);
}

// 8245ecd8
void ARB_ConstraintActor::TermRBPhys(FRBPhysScene* scene) { ConstraintInstance->TermConstraint(scene, 0); }

// 8245ece8: the pair gets the setting from before the call, as in the original. a second call makes it right
void ARB_ConstraintActor::SetDisableCollision(UBOOL newDisableCollision)
{
    UPrimitiveComponent* const component1 = ConstraintActor1 ? ConstraintActor1->CollisionComponent : nullptr;
    UPrimitiveComponent* const component2 = ConstraintActor2 ? ConstraintActor2->CollisionComponent : nullptr;
    NxActor* const actor1 = component1 ? component1->GetNxActor(ConstraintSetup->ConstraintBone1) : nullptr;
    NxActor* const actor2 = component2 ? component2->GetNxActor(ConstraintSetup->ConstraintBone2) : nullptr;
    if (!actor1 || !actor2)
        return;
    NxScene* const scene = actor1->getScene();
    const u32 flags = scene->getActorPairFlags(*actor1, *actor2);
    scene->setActorPairFlags(*actor1, *actor2, bDisableCollision ? flags | NX_IGNORE_PAIR : flags & ~NX_IGNORE_PAIR);
    bDisableCollision = newDisableCollision & 1;
}

// 8245ee08: the actor of the constraint sets everything up again
void URB_ConstraintSetup::PostEditChange(UProperty* property)
{
    for (FActorIterator it; it; ++it) {
        ARB_ConstraintActor* const constraint = Cast<ARB_ConstraintActor>(*it);
        if (constraint && constraint->ConstraintSetup == this) {
            constraint->PostEditChange(nullptr);
            return;
        }
    }
    Super::PostEditChange(property);
}

// 8245eeb8: 0 for the first body, anything else for the second
FMatrix URB_ConstraintSetup::GetRefFrameMatrix(INT bodyIndex) const
{
    const FVector& primary = bodyIndex ? PriAxis2 : PriAxis1;
    const FVector& secondary = bodyIndex ? SecAxis2 : SecAxis1;
    FMatrix frame = MatrixIdentity;
    MatrixRow(frame, 0) = primary;
    MatrixRow(frame, 1) = secondary;
    MatrixRow(frame, 2) = Cross(primary, secondary);
    MatrixRow(frame, 3) = (bodyIndex ? Pos2 : Pos1) * P2UScale;
    return frame;
}

// how the editor shows a constraint. units of the world
namespace {

constexpr FLOAT MinSizeToDrawFree = 1.45f; // a limit below this is drawn as a lock
constexpr FLOAT LinearArrowLength = 24.f;
constexpr FLOAT LinearCapSize = 3.2f;
constexpr FLOAT TwistLineStart = 19.2f;
constexpr FLOAT TwistLineLength = 16.f;

constexpr FColor MakeOpaqueColor(BYTE r, BYTE g, BYTE b) { return FColor{ b, g, r, 255 }; }

const FColor Frame1Color = MakeOpaqueColor(255, 0, 0);     // 82bc1bd8
const FColor Frame2Color = MakeOpaqueColor(0, 0, 255);     // 82bc1bdc
const FColor LimitColor = MakeOpaqueColor(0, 255, 0);      // 82bc1be0
const FColor ReferenceColor = MakeOpaqueColor(255, 255, 0); // 82bc1be4
const FColor LockedColor = MakeOpaqueColor(255, 128, 10);  // 82bc1be8

struct FLineDrawer {
    FPrimitiveDrawInterface* PDI;
    void operator()(const FVector& start, const FVector& end, const FColor& color) const { PDI->DrawLine(start, end, MakeLinearColor(color), SDPG_World); }
};

// 8259fc30
void DrawFrameAxes(const FLineDrawer& drawLine, const FMatrix& frame, FLOAT size, const FColor& color)
{
    const FVector origin = MatrixRow(frame, 3);
    for (INT i = 0; i < 3; i++) {
        const FVector axis = MatrixRow(frame, i) * size;
        drawLine(origin + axis, origin - axis, color);
    }
}

// 8259fe18: an arc between two angles in degrees
void DrawLimitArc(const FLineDrawer& drawLine, const FVector& base, const FVector& x, const FVector& y, FLOAT minAngle, FLOAT maxAngle, FLOAT radius,
                  const FColor& color)
{
    constexpr INT Sections = 8;
    const auto point = [&](FLOAT angle) {
        const FLOAT radians = angle * DegreesToRadians;
        return base + (x * std::cos(radians) + y * std::sin(radians)) * radius;
    };
    const FLOAT step = (maxAngle - minAngle) / Sections;
    FLOAT angle = minAngle;
    FVector last = point(angle);
    for (INT i = 0; i < Sections; i++) {
        angle += step;
        const FVector next = point(angle);
        drawLine(last, next, color);
        last = next;
    }
}

// 8259fff8: a free axis gets arrow heads, a limited one a bar at each end
void DrawLinearLimit(const FLineDrawer& drawLine, const FVector& origin, const FVector& axis, const FVector& side, FLOAT limitSize, UBOOL bLimited)
{
    const FVector along = axis * LinearCapSize, across = side * LinearCapSize;
    if (bLimited) {
        const FVector start = origin - axis * limitSize, end = origin + axis * limitSize;
        drawLine(start, end, LimitColor);
        drawLine(start - across, start + across, LimitColor);
        drawLine(end - across, end + across, LimitColor);
        return;
    }
    const FVector start = origin - axis * LinearArrowLength, end = origin + axis * LinearArrowLength;
    drawLine(start, end, ReferenceColor);
    drawLine(start, start + along + across, LimitColor);
    drawLine(start, start + along - across, LimitColor);
    drawLine(end, end - along + across, LimitColor);
    drawLine(end, end - along - across, LimitColor);
}

// 825a0490
void DrawConstraint(const URB_ConstraintSetup* setup, FPrimitiveDrawInterface* pdi, const UMaterialInstance* limitMaterial, const FMatrix& frame1,
                    const FMatrix& frame2)
{
    const FLineDrawer drawLine{ pdi };
    DrawFrameAxes(drawLine, frame1, 5.f, Frame1Color);
    DrawFrameAxes(drawLine, frame2, 5.f, Frame2Color);

    const FVector x1 = MatrixRow(frame1, 0), y1 = MatrixRow(frame1, 1), z1 = MatrixRow(frame1, 2), origin1 = MatrixRow(frame1, 3);
    const FVector x2 = MatrixRow(frame2, 0), y2 = MatrixRow(frame2, 1), z2 = MatrixRow(frame2, 2), origin2 = MatrixRow(frame2, 3);

    // the largest limit counts for every axis
    const auto isLocked = [](const FLinearDOFSetup& dof) { return dof.bLimited && dof.LimitSize < MinSizeToDrawFree; };
    FLOAT limitSize = 0.f;
    for (const FLinearDOFSetup* dof : { &setup->LinearXSetup, &setup->LinearYSetup, &setup->LinearZSetup })
        if (dof->bLimited && limitSize < dof->LimitSize)
            limitSize = dof->LimitSize;
    const UBOOL bLimited = MinSizeToDrawFree < limitSize;
    if (!isLocked(setup->LinearXSetup))
        DrawLinearLimit(drawLine, origin2, x2, z2, limitSize, bLimited);
    if (!isLocked(setup->LinearYSetup))
        DrawLinearLimit(drawLine, origin2, y2, z2, limitSize, bLimited);
    if (!isLocked(setup->LinearZSetup))
        DrawLinearLimit(drawLine, origin2, z2, x2, limitSize, bLimited);

    const UBOOL bLockTwist = setup->bTwistLimited && setup->TwistLimitAngle < MinAngleToLockDOF;
    const UBOOL bLockSwing1 = setup->bSwingLimited && setup->Swing1LimitAngle < MinAngleToLockDOF;
    const UBOOL bLockSwing2 = setup->bSwingLimited && setup->Swing2LimitAngle < MinAngleToLockDOF;
    const UBOOL bLockAllSwing = bLockSwing1 && bLockSwing2;
    const FVector twistBase = origin1 + x1 * TwistLineStart;
    UBOOL bTwistLineDrawn = 0;

    if (setup->bSwingLimited) {
        if (bLockAllSwing) {
            drawLine(origin1, origin1 + x2 * 4.8f + y2 * 4.8f, LockedColor);
            drawLine(origin1, origin1 + x2 * 4.8f - y2 * 4.8f, LockedColor);
        } else {
            FMatrix cone = frame2;
            for (INT i = 0; i < 3; i++)
                MatrixRow(cone, i) = MatrixRow(cone, i) * 16.f;
            MatrixRow(cone, 3) = origin1;
            DrawCone(pdi, cone, bLockSwing1 ? 0.f : setup->Swing1LimitAngle * DegreesToRadians, bLockSwing2 ? 0.f : setup->Swing2LimitAngle * DegreesToRadians,
                     LimitColor, limitMaterial->GetInstance(0), SDPG_World);
            drawLine(origin1, twistBase, ReferenceColor);
            bTwistLineDrawn = 1;
        }
    }

    if (!setup->bTwistLimited) {
        if (bLockAllSwing)
            drawLine(origin2 - x2 * TwistLineLength, origin2 + x2 * TwistLineLength, LimitColor);
        return;
    }
    if (bLockTwist) {
        if (!bTwistLineDrawn)
            drawLine(origin1, twistBase, LockedColor);
        drawLine(twistBase - (y1 + z1) * 2.4f, twistBase + (y1 + z1) * 2.4f, LockedColor);
        drawLine(twistBase + (y1 - z1) * 2.4f, twistBase + (z1 - y1) * 2.4f, LockedColor);
        return;
    }
    if (!bTwistLineDrawn)
        drawLine(origin1, twistBase, ReferenceColor);
    drawLine(twistBase, twistBase + y1 * TwistLineLength, ReferenceColor);
    // the second body's direction, turned so that both twist axes agree
    const FVector reference = RotateVector(FindQuatBetween(x2, x1), y2);
    const FLOAT limit = setup->TwistLimitAngle;
    for (const FLOAT angle : { limit, -limit })
        drawLine(twistBase, twistBase + RotateVector(QuatFromAxisAngle(x1, angle * DegreesToRadians), reference) * TwistLineLength, LimitColor);
    DrawLimitArc(drawLine, twistBase, reference, Cross(x1, reference), -limit, limit, 12.8f, LimitColor);
}

} // namespace

// 825a11f0
void URB_ConstraintDrawComponent::Render(const FSceneView* view, FPrimitiveDrawInterface* pdi)
{
    const ARB_ConstraintActor* const constraint = Cast<ARB_ConstraintActor>(Owner);
    if (!constraint)
        return;
    const URB_ConstraintSetup* const setup = constraint->ConstraintSetup;
    const FMatrix frame1 = setup->GetRefFrameMatrix(0) * GetActorBoneTransform(constraint->ConstraintActor1, setup->ConstraintBone1);
    const FMatrix frame2 = setup->GetRefFrameMatrix(1) * GetActorBoneTransform(constraint->ConstraintActor2, setup->ConstraintBone2);
    if (!LimitMaterial)
        LimitMaterial = static_cast<UMaterialInstance*>(
            StaticFindObject(UMaterialInstance::StaticClass(), nullptr, TEXT("EditorMaterials.PhAT_JointLimitMaterial")));
    DrawConstraint(setup, pdi, LimitMaterial, frame1, frame2);

    // a line to the middle of each body
    const auto drawBody = [&](AActor* actor, FName boneName, const FMatrix& frame, const FColor& color) {
        const FBox box = GetActorBoneBox(actor, boneName);
        if (!box.IsValid)
            return;
        pdi->DrawLine(MatrixRow(frame, 3), (box.Max + box.Min) * 0.5f, MakeLinearColor(color), SDPG_World);
        DrawWireBox(pdi, box, color, SDPG_World);
    };
    drawBody(constraint->ConstraintActor1, setup->ConstraintBone1, frame1, Frame1Color);
    drawBody(constraint->ConstraintActor2, setup->ConstraintBone2, frame2, Frame2Color);
}
