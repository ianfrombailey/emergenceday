#include "Body.h"

#include "BodyShape.h"
#include "PxdAtom.h"
#include "Scene.h"
#include "ShapeSim.h"

void Body::MarkChanged()
{
    if (!PoseChanged && !VelocityChanged)
        OwnerSimulation->QueueChangedBody(this);
}

// 829ace88
void Body::SetRootShape(BodyShape* shape)
{
    RootShape = shape;
    if (shape && shape->FollowsBodyAtOnce())
        State |= BODY_SHAPE_FOLLOWS;
}

// 829ad870
void Body::SetBoundingSphere(const NxSphere* sphere)
{
    BoundingRadius = sphere ? Length(sphere->center - MassPose.p) + sphere->radius : 0.0f;
}

// 829ad980
void Body::AddForceAtPosition(const NxVec3& force, const NxVec3& position, NxForceMode mode)
{
    const NxVec3 torque = (position - MassPose.p).Cross(force);
    AddForce(&force, &torque, mode);
}

// 829adba8
void Body::UpdateActorPose()
{
    ActorPose.q = MultiplyQuat(MassPose.q, Conjugate(LocalMassPose.q));
    ActorPose.p = MassPose.p - Rotate(ActorPose.q, LocalMassPose.p);
    ++PoseStamp;
}

// 829addc0
void Body::OnMassPoseChanged()
{
    UpdateActorPose();
    if (!RootShape)
        return;
    if (State & BODY_SHAPE_FOLLOWS)
    {
        RootShape->OnBodyMoved();
        return;
    }
    if (!(State & BODY_SHAPE_QUEUED) && ((OwnerSimulation->BroadPhaseFlags & BROAD_PHASE_BOXES_ONLY) || (State & BODY_HAS_CCD_SHAPES)))
    {
        OwnerSimulation->Broad.MovedShapes.PushBack(static_cast<ShapeSim*>(RootShape));
        State |= BODY_SHAPE_QUEUED;
    }
    OwnerSimulation->MovedShapes.PushBack(RootShape);
}

void Body::SetMassPoseFromActor()
{
    PreviousRotation = MultiplyQuat(SetPoseValue.q, LocalMassPose.q);
    PreviousMassPosition = SetPoseValue.Transform(LocalMassPose.p);
}

// 829afb98
void Body::OnActorPoseSet()
{
    SetMassPoseFromActor();
    MarkChanged();
    MassPose = {PreviousRotation, PreviousMassPosition};
    PoseChanged = true;
    State |= BODY_INERTIA_OUTDATED;
    if (RootShape)
        RootShape->OnBodyMoved();
}

// 829afd90
void Body::OnMassFrameSet()
{
    SetMassPoseFromActor();
    PreviousRotation.Normalize();
    MarkChanged();
    MassPose = {PreviousRotation, PreviousMassPosition};
    PoseChanged = true;
    State |= BODY_INERTIA_OUTDATED;
    if (!RootShape)
        return;
    NxSphere sphere;
    RootShape->GetWorldSphere(sphere);
    BoundingRadius = Length(sphere.center - MassPose.p) + sphere.radius;
    RootShape->OnMassFrameChanged();
}

// 829b0030
void Body::SetPosition(const NxVec3& position)
{
    ActorPose.p = SetPoseValue.p = position;
    ++PoseStamp;
    OnActorPoseSet();
}

// 829b0078
void Body::SetOrientation(const NxQuat& orientation)
{
    ActorPose.q = SetPoseValue.q = orientation;
    ++PoseStamp;
    OnActorPoseSet();
}

// 829b00d0
void Body::SetPose(const NxVec3& position, const NxQuat& orientation)
{
    ActorPose = SetPoseValue = {orientation, position};
    ++PoseStamp;
    OnActorPoseSet();
}

// 829b0158
void Body::SetCMassLocalPosition(const NxVec3& position)
{
    LocalMassPose.p = position;
    ++FrameStamp;
    OnMassFrameSet();
}

// 829b0180: the way through a matrix also normalizes the rotation.
void Body::SetCMassLocalOrientation(const NxQuat& orientation)
{
    NxMat33 rotation;
    rotation.FromQuat(orientation);
    LocalMassPose.q = rotation.ToQuat();
    ++FrameStamp;
    OnMassFrameSet();
}

// 829b03b8
void Body::SetCMassLocalPose(const NxVec3& position, const NxQuat& orientation)
{
    NxMat33 rotation;
    rotation.FromQuat(orientation);
    LocalMassPose = {rotation.ToQuat(), position};
    FrameStamp += 2;
    OnMassFrameSet();
}

void Body::SendMass()
{
    if (Flags & BODY_KINEMATIC)
        return;
    const NxReal values[4] = {InverseMass, InverseInertia.x, InverseInertia.y, InverseInertia.z};
    PxdAtomSetVector(LowLevelBody, PXD_ATOM_MASS, values);
}

void Body::SendDamping()
{
    if ((Flags & BODY_KINEMATIC) || !LowLevelBody)
        return;
    const NxReal values[2] = {LinearDamping, AngularDamping};
    PxdAtomSetVector(LowLevelBody, PXD_ATOM_DAMPING, values);
}

// 829adfc0
void Body::SetInverseMass(NxReal inverseMass)
{
    InverseMass = inverseMass;
    SendMass();
}

// 829ae040
void Body::SetInverseInertia(const NxVec3& inverseInertia)
{
    InverseInertia = inverseInertia;
    SendMass();
}

// 829ae6e8
void Body::SetLinearDamping(NxReal damping)
{
    LinearDamping = damping;
    SendDamping();
}

// 829ae750
void Body::SetAngularDamping(NxReal damping)
{
    AngularDamping = damping;
    SendDamping();
}

// 829ae5a0
void Body::SetLinearVelocity(const NxVec3& velocity)
{
    SetLinear = velocity;
    MarkChanged();
    VelocityChanged = true;
    LinearVelocity = velocity;
}

// 829ae650
void Body::SetAngularVelocity(const NxVec3& velocity)
{
    SetAngular = velocity;
    MarkChanged();
    VelocityChanged = true;
    AngularVelocity = velocity;
}

// 829ae7e0
void Body::SetMaxAngularVelocitySquared(NxReal value)
{
    MaxAngularVelocitySquared = value;
    if ((Flags & BODY_KINEMATIC) || !LowLevelBody)
        return;
    const NxReal values[2] = {NX_MAX_REAL, std::sqrt(value)};
    PxdAtomSetVector(LowLevelBody, PXD_ATOM_MAX_VELOCITY, values);
}

// 829ae848
void Body::SetSolverIterationCount(u32 count)
{
    SolverIterations = count;
    PxdAtomSetInt(LowLevelBody, PXD_ATOM_SOLVER_ITERATIONS, count);
}

// 829ada10
void Body::MovePosition(const NxVec3& position)
{
    Target->position = position;
    Target->set |= BODY_TARGET_POSITION;
}

// 829ada40
void Body::MoveOrientation(const NxQuat& orientation)
{
    Target->orientation = orientation;
    Target->set |= BODY_TARGET_ORIENTATION;
}

// 829ada78
void Body::MovePose(const NxVec3& position, const NxQuat& orientation)
{
    MovePosition(position);
    MoveOrientation(orientation);
}

// 829adf28
NxVec3 Body::GetPosition() const { return SetPoseValue.p; }

// 829adf48
NxQuat Body::GetOrientation() const { return SetPoseValue.q; }

// 829ae580
NxVec3 Body::GetLinearVelocity() const { return SetLinear; }

// 829ae630
NxVec3 Body::GetAngularVelocity() const { return SetAngular; }

// 829ada08
bool Body::IsSleeping() const { return Sleeping; }

// 829ae0c0
NxReal Body::GetWakeCounter() const { return WakeCounter; }

// 829adfb8
NxReal Body::GetInverseMass() const { return InverseMass; }

// 829ae020
NxVec3 Body::GetInverseInertia() const { return InverseInertia; }

// 829adf70
NxVec3 Body::GetCMassLocalPosition() const { return LocalMassPose.p; }

// 829adf90
NxQuat Body::GetCMassLocalOrientation() const { return LocalMassPose.q; }

// 829ae6e0
NxReal Body::GetLinearDamping() const { return LinearDamping; }

// 829ae748
NxReal Body::GetAngularDamping() const { return AngularDamping; }

// 829ae7b0
u32 Body::GetFlags() const { return Flags; }

// 829ae7b8
NxReal Body::GetSleepLinearVelocitySquared() const { return SleepLinearVelocitySquared; }

// 829ae7c8
NxReal Body::GetSleepAngularVelocitySquared() const { return SleepAngularVelocitySquared; }

// 829ae7d8
NxReal Body::GetMaxAngularVelocitySquared() const { return MaxAngularVelocitySquared; }

// 829ae840
u32 Body::GetSolverIterationCount() const { return SolverIterations; }

// 829ae860
NxReal Body::GetCCDMotionThreshold() const { return CCDMotionThreshold; }

// 829ae7c0
void Body::SetSleepLinearVelocitySquared(NxReal value) { SleepLinearVelocitySquared = value; }

// 829ae7d0
void Body::SetSleepAngularVelocitySquared(NxReal value) { SleepAngularVelocitySquared = value; }

// 829ae868
void Body::SetCCDMotionThreshold(NxReal value) { CCDMotionThreshold = value; }

void Body::PublishState()
{
    SetPoseValue = ActorPose;
    ++PoseStamp;
    SetLinear = LinearVelocity;
    SetAngular = AngularVelocity;
    Sleeping = !Active;
}

void Body::StopAsleep()
{
    MarkChanged();
    VelocityChanged = true;
    LinearVelocity = AngularVelocity = {};
    SendChanges();
}
