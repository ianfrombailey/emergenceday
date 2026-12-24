// components that push and hold bodies: impulses around a point, a handle that carries a body, a spring between two.
#include "NxEffectors.h"
#include "UnClass.h"
#include "UnInterpCurve.h"
#include "UnMemStack.h"
#include "UnPhysicsScene.h"
#include "UnWorld.h"

#include <algorithm>
#include <cmath>

// 82419878
void URB_RadialImpulseComponent::Attach()
{
    Super::Attach();
    if (PreviewSphere)
        PreviewSphere->SphereRadius = ImpulseRadius;
}

// 824198b8
void URB_RadialImpulseComponent::FireImpulse(FVector origin)
{
    if (!Owner)
        return;
    FMemMark mark(GMem);
    for (const FCheckResult* hit = GWorld->Hash->ActorOverlapCheck(GMem, Owner, origin, ImpulseRadius); hit; hit = hit->Next) {
        UPrimitiveComponent* const component = hit->Component;
        if (component && component->Owner && !component->Owner->bStatic)
            component->AddRadialImpulse(origin, ImpulseRadius, ImpulseStrength, ImpulseFalloff, bVelChange);
    }
}

// 824199b0
void URB_Handle::Attach()
{
    Super::Attach();
    HandleData = nullptr;
}

static void ReleaseHandle(URB_Handle* handle)
{
    if (!handle->HandleData)
        return;
    if (NxScene* const scene = FindNxScene(handle->SceneIndex, handle->bInHardware)) {
        scene->releaseJoint(*handle->HandleData);
        scene->releaseActor(*handle->KinActorData);
    }
    handle->HandleData = nullptr;
    handle->KinActorData = nullptr;
}

// 82419a08
void URB_Handle::Detach()
{
    if (GrabbedComponent)
        ReleaseComponent();
    ReleaseHandle(this);
    Super::Detach();
}

// 82419ae0
void URB_Handle::TermComponentRBPhys(FRBPhysScene* scene)
{
    if (HandleData && (!scene || SceneIndex == scene->SceneIndex))
        ReleaseComponent();
}

static void SetSpring(NxJointDriveDesc& drive, FLOAT stiffness, FLOAT damping)
{
    drive.driveType = NX_D6JOINT_DRIVE_POSITION;
    drive.spring = stiffness;
    drive.damping = damping;
}

// the same axis in the world for both sides of a joint
static void SetGlobalAxis(NxJointDesc& desc, const NxVec3& axis)
{
    NxVec3 binormal;
    NxVec3 normal;
    NxNormalToTangents(axis, binormal, normal);
    for (INT i = 0; i < 2; i++) {
        const NxMat33 rotation = desc.actor[i]->getGlobalPose().M;
        desc.localAxis[i] = rotation.MultiplyByTranspose(axis);
        desc.localNormal[i] = rotation.MultiplyByTranspose(normal);
    }
}

// 82419b18: the body hangs on a small body without weight that only the handle moves
void URB_Handle::GrabComponent(UPrimitiveComponent* component, FName inBoneName, FVector grabLocation, UBOOL bConstrainRotation)
{
    bInterpolating = 0;
    if (GrabbedComponent)
        ReleaseComponent();
    if (!component)
        return;
    NxActor* const actor = component->GetNxActor(inBoneName);
    if (!actor || !actor->isDynamic())
        return;
    NxScene* const scene = actor->getScene();
    const NxMat34 pose = actor->getGlobalPose();
    Location = N2UPosition(pose.t);

    if (!HandleData) {
        const NxVec3 grabPoint = U2NPosition(grabLocation);
        NxSphereShapeDesc sphere;
        sphere.radius = 1.f;
        NxBodyDesc body;
        body.flags |= NX_BF_KINEMATIC;
        NxActorDesc actorDesc;
        actorDesc.shapes.PushBack(&sphere);
        actorDesc.body = &body;
        actorDesc.density = 1.f;
        actorDesc.globalPose.M = pose.M;
        actorDesc.globalPose.t = grabPoint;
        KinActorData = scene->createActor(actorDesc);
        KinActorData->userData = nullptr;

        NxD6JointDesc desc;
        desc.actor[0] = actor;
        desc.actor[1] = KinActorData;
        desc.localAnchor[0] = pose.M.MultiplyByTranspose(grabPoint - pose.t);
        desc.localAnchor[1] = NxVec3(0.f, 0.f, 0.f);
        for (NxJointDriveDesc* const drive : { &desc.xDrive, &desc.yDrive, &desc.zDrive })
            SetSpring(*drive, LinearStiffness, LinearDamping);
        bRotationConstrained = bConstrainRotation & 1;
        if (bRotationConstrained) {
            SetSpring(desc.swingDrive, AngularStiffness, AngularDamping);
            SetSpring(desc.twistDrive, AngularStiffness, AngularDamping);
            SetGlobalAxis(desc, NxVec3(0.f, 0.f, 1.f));
        }
        HandleData = scene->createJoint(desc);
        HandleData->userData = nullptr;
        SceneIndex = static_cast<FRBPhysScene*>(scene->userData)->SceneIndex;
        bInHardware = IsHardwareScene(*scene) & 1;
    }
    GrabbedComponent = component;
    GrabbedBoneName = inBoneName;
}

// 8241a240
void URB_Handle::ReleaseComponent()
{
    bInterpolating = 0;
    if (!GrabbedComponent)
        return;
    ReleaseHandle(this);
    bRotationConstrained = 0;
    GrabbedComponent = nullptr;
    GrabbedBoneName = FName();
}

// 8241a2e8
void URB_Handle::SetLocation(FVector newLocation)
{
    if (!KinActorData)
        return;
    Location = newLocation;
    KinActorData->moveGlobalPosition(U2NPosition(newLocation));
}

// 8241a378
void URB_Handle::SetSmoothLocation(FVector newLocation, FLOAT moveTime)
{
    bInterpolating = 1;
    Destination = newLocation;
    StepSize = (Destination - Location) * (1.f / moveTime);
}

// 8241a410: stops where it would go past the end
void URB_Handle::Tick(FLOAT deltaTime)
{
    if (!bInterpolating)
        return;
    FVector next = Location + StepSize * deltaTime;
    if (Dot(Destination - next, Destination - Location) <= 0.f) {
        next = Destination;
        bInterpolating = 0;
    }
    SetLocation(next);
}

// 8241a508
void URB_Handle::SetOrientation(FQuat newOrientation)
{
    if (!KinActorData)
        return;
    NxMat33 orientation;
    orientation.FromQuat(U2NQuat(newOrientation));
    KinActorData->moveGlobalOrientation(orientation);
}

// 8241a600
FQuat URB_Handle::GetOrientation()
{
    if (!KinActorData)
        return MakeQuat(0.f, 0.f, 0.f, 0.f);
    const NxQuat q = KinActorData->getGlobalOrientationQuat();
    return MakeQuat(q.x, q.y, q.z, q.w);
}

static void UpdateSpring(URB_Spring* spring)
{
    FLOAT maxForce = spring->SpringMaxForce;
    if (spring->bEnableForceMassRatio)
        maxForce = std::min(spring->MaxForceMassRatio * spring->MinBodyMass, maxForce);
    maxForce *= EvalCurve(spring->SpringMaxForceTimeScale, spring->TimeSinceActivation, 1.f);
    spring->SpringData->setLinearSpring(0.f, 0.f, spring->SpringSaturateDist, 0.f, maxForce);
    spring->SpringData->setLinearDamper(-spring->DampSaturateVel, spring->DampSaturateVel, spring->DampMaxForce, spring->DampMaxForce);
}

// 8241a6b0
void URB_Spring::SetComponents(UPrimitiveComponent* inComponent1, FName inBoneName1, FVector position1, UPrimitiveComponent* inComponent2,
                               FName inBoneName2, FVector position2)
{
    if (!Owner)
        return;
    Clear();
    Component1 = inComponent1;
    BoneName1 = inBoneName1;
    Component2 = inComponent2;
    BoneName2 = inBoneName2;
    MinBodyMass = 3.4e38f;

    NxActor* const body1 = inComponent1 ? inComponent1->GetNxActor(inBoneName1) : nullptr;
    NxActor* const body2 = inComponent2 ? inComponent2->GetNxActor(inBoneName2) : nullptr;
    for (const NxActor* const body : { body1, body2 })
        if (body && body->isDynamic())
            MinBodyMass = std::min(body->getMass(), MinBodyMass);
    if (!(body1 && body1->isDynamic()) && !(body2 && body2->isDynamic()))
        return;

    NxScene* const scene = (body1 ? body1 : body2)->getScene();
    SpringData = scene->createSpringAndDamperEffector(NxSpringAndDamperEffectorDesc());
    SpringData->setBodies(body1, U2NPosition(position1), body2, U2NPosition(position2));
    SceneIndex = static_cast<FRBPhysScene*>(scene->userData)->SceneIndex;
    bInHardware = IsHardwareScene(*scene) & 1;
    TimeSinceActivation = 0.f;
    UpdateSpring(this);
    for (NxActor* const body : { body1, body2 })
        if (body)
            body->wakeUp(0.4f);
}

// 8241aa88
void URB_Spring::Clear()
{
    if (Component1)
        Component1->WakeRigidBody(BoneName1);
    if (Component2)
        Component2->WakeRigidBody(BoneName2);
    Component1 = nullptr;
    BoneName1 = FName();
    Component2 = nullptr;
    BoneName2 = FName();
    if (!Owner || !SpringData)
        return;
    if (NxScene* const scene = FindNxScene(SceneIndex, bInHardware))
        scene->releaseEffector(*SpringData);
    SpringData = nullptr;
}

// 8241ab60
void URB_Spring::Tick(FLOAT deltaTime)
{
    TimeSinceActivation += deltaTime;
    if (SpringData)
        UpdateSpring(this);
    if (Component1)
        Component1->WakeRigidBody(BoneName1);
    if (Component2)
        Component2->WakeRigidBody(BoneName2);
}

// 8241ac88
void URB_Spring::TermComponentRBPhys(FRBPhysScene* scene)
{
    if (SpringData && (!scene || SceneIndex == scene->SceneIndex))
        Clear();
}
