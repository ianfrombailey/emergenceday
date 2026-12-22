// creation and removal of a body, its flags, and the forces the api puts on it.
#include "Body.h"
#include "NxActorDescs.h"
#include "NxInertia.h"
#include "ProjectionTree.h"
#include "PxdAtom.h"
#include "Scene.h"

// 829b1a68
Body::Body(Scene* scene, const BodyCoreDesc& desc, BodyShape* shape)
    : PxActor(&scene->Framework, desc.wakeUpCounter > 0.0f, PX_ACTOR_BODY), RootShape(shape), OwnerSimulation(scene)
{
    // the console sets BODY_SHAPE_FOLLOWS here for some shapes and clears it again. kept.
    Id = scene->BodyIds.Take();
    ResetIsland(false);
    ApiActor = desc.actor;
    Load(desc);
}

// 829b1620
Body::~Body() = default;

// 829b1110
void Body::Load(const BodyCoreDesc& desc)
{
    const bool awake = desc.wakeUpCounter > 0.0f;
    Sleeping = !awake;
    PxdAtomDesc atom;
    atom.type = 3;
    atom.linearVelocity = LinearVelocity = SetLinear = desc.linearVelocity;
    atom.angularVelocity = AngularVelocity = SetAngular = desc.angularVelocity;
    InverseMass = desc.inverseMass;
    InverseInertia = desc.inverseInertia;
    SleepEnergyThreshold = desc.sleepEnergyThreshold;
    SleepDamping = desc.sleepDamping;
    LinearDamping = desc.linearDamping;
    AngularDamping = desc.angularDamping;
    MaxAngularVelocitySquared = desc.maxAngularVelocitySquared;
    if (!(desc.flags & BODY_KINEMATIC))
    {
        atom.inverseMass = InverseMass;
        atom.inverseInertia = InverseInertia;
        atom.linearDamping = LinearDamping;
        atom.angularDamping = AngularDamping;
        atom.maxAngularVelocity = std::sqrt(MaxAngularVelocitySquared);
        if (!(desc.flags & BODY_NO_GRAVITY))
            atom.linearAcceleration = OwnerSimulation->Gravity;
    }
    atom.solverIterations = SolverIterations = desc.solverIterationCount;
    LowLevelBody = PxdAtomCreate(OwnerSimulation->LowLevel, atom);
    if (LowLevelBody)
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_ENABLED, Active);
    // no entry in the scene's list, the low level gets both below.
    VelocityChanged = PoseChanged = true;
    ActorPose = SetPoseValue = {desc.orientation, desc.position};
    ++PoseStamp;
    WakeCounter = desc.wakeUpCounter;
    SetActive(awake);
    if (LowLevelBody)
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_SLEEPING, !awake);
    SleepLinearVelocitySquared = desc.sleepLinearVelocitySquared;
    SleepAngularVelocitySquared = desc.sleepAngularVelocitySquared;
    CCDMotionThreshold = desc.CCDMotionThreshold;
    OnMassFrameSet();
    SetKinematic(desc.flags & BODY_KINEMATIC);
    SetFlags(desc.flags);
    MarkIslandChanged();
    if (LowLevelBody)
        SendChanges();
}

void Body::SendChanges()
{
    if (PoseChanged)
        PxdAtomSetPose(LowLevelBody, {MassPose.p, MassPose.q});
    PoseChanged = false;
    if (VelocityChanged)
    {
        const NxVec3 values[2] = {LinearVelocity, AngularVelocity};
        PxdAtomSetVector(LowLevelBody, PXD_ATOM_VELOCITY, &values[0].x);
    }
    VelocityChanged = false;
}

// 829aded0
void Body::Release()
{
    OwnerSimulation->RemoveBody(this);
    // 82905928
    for (Observer* observer : Observers)
        observer->OnObservedEvent(OBSERVED_OBJECT_DELETED, this);
    Destroy();
}

// 829b19b8
void Body::Destroy()
{
    OwnerSimulation->BodyIds.Return(Id);
    ResetIsland(true);
    delete Target;
    Target = nullptr;
    if (LowLevelBody)
        PxdAtomRelease(LowLevelBody);
    PxActor::Destroy();
}

// 829b1740
bool Body::IsReadyForSleeping() { return WakeCounter == 0.0f; }

// 829ae428
void Body::OnActivate()
{
    if (LowLevelBody)
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_ENABLED, 1);
    if (OwnerSimulation)
        OwnerSimulation->AddWokenBody(this);
}

// 829ae480: a kinematic body stays enabled for the bodies that touch it.
void Body::OnDeactivate()
{
    if (LowLevelBody && !((Flags & BODY_KINEMATIC) && ActiveInteractionCount != 0))
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_ENABLED, 0);
    if (OwnerSimulation)
        OwnerSimulation->AddSleepingBody(this);
}

// 829ae508
void Body::OnInteractionsChanged(bool noneActive)
{
    if ((Flags & BODY_KINEMATIC) && LowLevelBody && !Active)
        PxdAtomSetInt(LowLevelBody, PXD_ATOM_ENABLED, !noneActive);
}

void Body::MarkForcesChanged()
{
    if (!ForcesChanged)
        ForcesChanged = 1;
}

void Body::SetVelocities(const NxVec3& linear, const NxVec3& angular)
{
    MarkChanged();
    VelocityChanged = true;
    LinearVelocity = linear;
    AngularVelocity = angular;
}

void Body::RefilterContacts()
{
    for (Interaction* interaction : Interactions)
        if (interaction->Type == 0 || interaction->Type == 1)
            OwnerSimulation->QueueRefilter(interaction);
}

void Body::SendZeros(int parameter)
{
    const NxReal values[6] = {};
    if (LowLevelBody)
        PxdAtomSetVector(LowLevelBody, parameter, values);
}

// 829b1768: Flags keeps the old value until the end.
void Body::SetFlags(u32 flags)
{
    if ((flags ^ Flags) & BODY_KINEMATIC)
    {
        const bool kinematic = flags & BODY_KINEMATIC;
        if (LowLevelBody)
        {
            const NxReal maxVelocity[2] = {NX_MAX_REAL, kinematic ? NX_MAX_REAL : std::sqrt(MaxAngularVelocitySquared)};
            PxdAtomSetVector(LowLevelBody, PXD_ATOM_MAX_VELOCITY, maxVelocity);
            const NxReal damping[2] = {kinematic ? 0.0f : LinearDamping, kinematic ? 0.0f : AngularDamping};
            PxdAtomSetVector(LowLevelBody, PXD_ATOM_DAMPING, damping);
        }
        MarkForcesChanged();
        RefilterContacts();
        if (Active || (kinematic && ActiveInteractionCount != 0))
            OnActivate();
        else
            OnDeactivate();
    }
    const bool gravityChanged = (flags ^ Flags) & BODY_NO_GRAVITY;
    Flags = flags;
    if (gravityChanged)
        MarkForcesChanged();
}

// 829af900
void Body::SetKinematic(bool kinematic)
{
    if (kinematic == !CanMove())
        return;
    if (kinematic)
    {
        SendZeros(PXD_ATOM_MASS);
        SendZeros(PXD_ATOM_DAMPING);
        const NxReal maxVelocity[2] = {NX_MAX_REAL, std::sqrt(NX_MAX_REAL)};
        if (LowLevelBody)
            PxdAtomSetVector(LowLevelBody, PXD_ATOM_MAX_VELOCITY, maxVelocity);
        SendZeros(PXD_ATOM_ACCELERATION);
        MarkIslandChanged();
        SetFlags(Flags | BODY_KINEMATIC);
        if (!Target)
            Target = new BodyTarget;
        Target->set = 0;
        MarkChanged();
        return;
    }
    MarkIslandChanged();
    SetFlags(Flags & ~BODY_KINEMATIC);
    delete Target;
    Target = nullptr;
    if (LowLevelBody)
        SendMass();
    SetLinearDamping(LinearDamping);
    SetAngularDamping(AngularDamping);
    SetMaxAngularVelocitySquared(MaxAngularVelocitySquared);
    MarkForcesChanged();
}

const NxMat33& Body::GetWorldInverseInertia()
{
    if (State & BODY_INERTIA_OUTDATED)
    {
        NxMat33 rotation;
        rotation.FromQuat(MassPose.q);
        WorldInverseInertia = NxRotateDiagonal(rotation, InverseInertia);
        State &= ~BODY_INERTIA_OUTDATED;
    }
    return WorldInverseInertia;
}

// 829b0990
void Body::AddForce(const NxVec3* force, const NxVec3* torque, NxForceMode mode)
{
    const u32 kind = mode;
    if (kind > BODY_ACCELERATION)
        return;
    const bool withMass = kind == BODY_FORCE || kind == BODY_IMPULSE || kind == BODY_SMOOTH_IMPULSE;
    NxVec3 linear;
    NxVec3 angular;
    if (force)
        linear = withMass ? *force * InverseMass : *force;
    if (torque)
        angular = withMass ? GetWorldInverseInertia().Multiply(*torque) : *torque;
    if (kind == BODY_IMPULSE || kind == BODY_VELOCITY_CHANGE)
    {
        if (force || torque)
            SetVelocities(LinearVelocity + linear, AngularVelocity + angular);
        return;
    }
    const bool smooth = kind == BODY_SMOOTH_IMPULSE || kind == BODY_SMOOTH_VELOCITY_CHANGE;
    (smooth ? SmoothForce : Force) += linear;
    (smooth ? SmoothTorque : Torque) += angular;
    ForcesChanged = 2;
}
