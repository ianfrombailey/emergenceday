// the rigid body of a vehicle: its wheels, the engine and the tracks.
#include "NpShapes.h"
#include "NxShapeDescs.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnInterpCurve.h"
#include "UnMatrix.h"
#include "UnPhysicsScene.h"
#include "UnScript.h"
#include "UnSkeletalMesh.h"
#include "UnWorld.h"
#include "WheelShapeSim.h"

#include <cmath>

constexpr FLOAT WheelDegreesToRadians = 0.01745329f;
constexpr FLOAT RadiansToDegrees = 57.29578f;
constexpr FLOAT UnrealToRadians = 9.587526e-05f;
constexpr FLOAT ThrottleDeadZone = 0.01f;
constexpr u32 WheelFlagAxleSpeedOverride = 0x10;
constexpr u32 WheelFlagEmulateLegacyWheel = 0x8;
constexpr u32 WheelFlagAxisContactNormal = 0x1;

static FLOAT ClampToUnit(FLOAT value) { return value < -1.f ? -1.f : value < 1.f ? value : 1.f; }
static FLOAT DrawScaleOnAxis(const AActor* actor, const UPrimitiveComponent* component)
{
    return actor->DrawScale3D.X * component->Scale3D.X * component->Scale * actor->DrawScale;
}
// a driver holds the wheel, or a handbrake is on when the vehicle is told to rise
static void UpdateHandbrake(ASVehicle* vehicle)
{
    if (!vehicle->bHoldingDownHandbrake)
        vehicle->bOutputHandbrake = vehicle->Rise > 0.f;
}
static void SetChassisTorque(USVehicleWheel* wheel, FLOAT chassisTorqueScale)
{
    wheel->ChassisTorque = wheel->bWheelOnGround ? wheel->MotorTorque * chassisTorqueScale * -1.f : 0.f;
}

// 82478fc0
void USVehicleSimBase::ProcessWheel(void* shape, USVehicleWheel* wheel)
{
    NxWheelShape* const wheelShape = static_cast<NxWheelShape*>(shape);
    if (bWheelSpeedOverride)
        wheelShape->setWheelFlags(WheelFlagAxleSpeedOverride);
    wheelShape->setRadius(wheel->WheelRadius * U2PScale);
    wheelShape->setSuspensionTravel(wheel->SuspensionTravel * U2PScale);
    wheelShape->setInverseWheelMass(1.f / WheelInertia);

    NxSpringDesc suspension;
    suspension.spring = WheelSuspensionStiffness;
    suspension.damper = WheelSuspensionDamping;
    suspension.targetValue = WheelSuspensionBias;
    wheelShape->setSuspension(suspension);

    const ASVehicle* const vehicle = Cast<ASVehicle>(Owner);
    const bool bHandbrake = vehicle && vehicle->bOutputHandbrake;
    NxTireFunctionDesc tire;
    tire.extremumSlip = WheelLongExtremumSlip;
    tire.extremumValue = WheelLongExtremumValue;
    tire.asymptoteSlip = WheelLongAsymptoteSlip;
    tire.asymptoteValue = WheelLongAsymptoteValue;
    tire.stiffnessFactor = bHandbrake ? wheel->HandbrakeLongSlipFactor : wheel->LongSlipFactor;
    wheelShape->setLongitudalTireForceFunction(tire);
    tire.extremumSlip = WheelLatExtremumSlip;
    tire.extremumValue = WheelLatExtremumValue;
    tire.asymptoteSlip = WheelLatAsymptoteSlip;
    tire.asymptoteValue = WheelLatAsymptoteValue;
    tire.stiffnessFactor = bHandbrake ? wheel->HandbrakeLatSlipFactor : wheel->LatSlipFactor;
    wheelShape->setLateralTireForceFunction(tire);
}

// 824791a8: the frame of a wheel seen from the mesh. x is the axle, y is up and z goes forward
static NxMat33 GetWheelFrame(const FMatrix& actorToWorld, const FMatrix& meshToWorld)
{
    NxMat33 frame;
    for (INT axis = 0; axis < 3; axis++) {
        const FVector direction = MatrixRow(actorToWorld, (axis + 1) % 3);
        frame.SetColumn(axis, { Dot(direction, MatrixRow(meshToWorld, 0)), Dot(direction, MatrixRow(meshToWorld, 1)),
                                Dot(direction, MatrixRow(meshToWorld, 2)) });
    }
    return frame;
}

// 82479360: the wheels become shapes of the body
void ASVehicle::ModifyNxActorDesc(NxActorDesc& desc, UPrimitiveComponent* component)
{
    if (!Mesh->bUseSingleBodyPhysics || component != CollisionComponent)
        return;
    const FLOAT scale = Mesh->Scale * DrawScale;
    const FVector scale3D = MakeVector(Mesh->Scale3D.X * scale * DrawScale3D.X, DrawScale3D.Y * Mesh->Scale3D.Y * scale, DrawScale3D.Z * Mesh->Scale3D.Z * scale);
    if (!(std::fabs(scale3D.X - scale3D.Y) < KINDA_SMALL_NUMBER && std::fabs(scale3D.Y - scale3D.Z) < KINDA_SMALL_NUMBER))
        return;
    NumPoweredWheels = 0;
    for (INT i = 0; i < Wheels.Num(); i++)
        if (Wheels(i)->bPoweredWheel)
            NumPoweredWheels++;
    for (u32 i = 0; i < desc.shapes.Size(); i++)
        desc.shapes[i]->group = Mesh->RigidBodyIgnorePawns ? RBGROUP_IgnorePawns : RBGROUP_Vehicle;

    FMatrix actorToWorld = LocalToWorld();
    RemoveScaling(actorToWorld);
    FMatrix meshToWorld = Mesh->LocalToWorld;
    RemoveScaling(meshToWorld);
    const FMatrix meshToActor = meshToWorld * MatrixInverse(actorToWorld);
    const NxMat33 wheelFrame = GetWheelFrame(actorToWorld, meshToWorld);
    USkeletalMesh* const mesh = Mesh->SkeletalMesh;
    for (INT i = 0; i < Wheels.Num(); i++) {
        USVehicleWheel* const wheel = Wheels(i);
        const FVector bone = RefSkeleton(mesh)(mesh->MatchRefBone(wheel->BoneName)).BonePos.Position + wheel->BoneOffset;
        wheel->WheelPosition = MakeVector(bone.X * scale3D.X, bone.Y * scale3D.Y, bone.Z * scale3D.Z);
        wheel->WheelPosition.Z += wheel->SuspensionTravel;

        NxWheelShapeDesc* const shape = new NxWheelShapeDesc;
        shape->localPose.M = wheelFrame;
        shape->localPose.t = U2NPosition(wheel->WheelPosition);
        shape->suspensionTravel = wheel->SuspensionTravel * U2PScale;
        shape->wheelFlags = WheelFlagEmulateLegacyWheel | (bUseSuspensionAxis ? WheelFlagAxisContactNormal : 0);
        shape->group = Mesh->RigidBodyIgnorePawns ? RBGROUP_IgnorePawns : wheel->bHoverWheel ? RBGROUP_HoverWheel : RBGROUP_Vehicle;
        shape->userData = wheel;
        desc.shapes.PushBack(shape);

        if (!wheel->WheelParticleSystem || !wheel->WheelPSCClass)
            continue;
        wheel->WheelParticleComp = static_cast<UParticleSystemComponent*>(StaticConstructObject(wheel->WheelPSCClass, this));
        if (!wheel->WheelParticleComp)
            continue;
        wheel->WheelParticleComp->Template = wheel->WheelParticleSystem;
        FVector place = TransformPoint(meshToActor, wheel->WheelPosition);
        place.Z -= wheel->WheelRadius;
        wheel->WheelParticleComp->Translation = MakeVector(place.X / scale3D.X, place.Y / scale3D.Y, place.Z / scale3D.Z);
        Components.AddItem(wheel->WheelParticleComp);
    }
}

// 82479c80
void ASVehicle::OnRigidBodyCollision(const FRigidBodyCollisionInfo& info0, const FRigidBodyCollisionInfo& info1, const TArray<FRigidBodyContactInfo>& contacts)
{
    Super::OnRigidBodyCollision(info0, info1, contacts);
    bChassisTouchingGround = 1;
}

// 82479cb8: the descriptions of the wheels were only made for this body
void ASVehicle::PostInitRigidBody(NxActor* actor, NxActorDesc& desc, UPrimitiveComponent*)
{
    if (!Mesh->bUseSingleBodyPhysics)
        return;
    NxShape* const* const shapes = actor->getShapes();
    for (u32 i = 0; i < actor->getNbShapes(); i++) {
        USVehicleWheel* const wheel = static_cast<USVehicleWheel*>(shapes[i]->userData);
        if (!wheel)
            continue;
        wheel->WheelShape = shapes[i];
        delete desc.shapes[i];
        desc.shapes[i] = nullptr;
    }
    for (INT i = 0; i < Wheels.Num(); i++)
        if (SimObj)
            SimObj->ProcessWheel(Wheels(i)->WheelShape, Wheels(i));

    actor->setCMassOffsetLocalPosition(U2NPosition(COMOffset * DrawScaleOnAxis(this, Mesh)));
    if (InertiaTensorMultiplier.X != 1.f || InertiaTensorMultiplier.Y != 1.f || InertiaTensorMultiplier.Z != 1.f) {
        const NxVec3 inertia = actor->getMassSpaceInertiaTensor();
        actor->setMassSpaceInertiaTensor({ inertia.x * InertiaTensorMultiplier.X, inertia.y * InertiaTensorMultiplier.Y, inertia.z * InertiaTensorMultiplier.Z });
    }
    if (bStayUpright) {
        URB_StayUprightSetup* const setup = StayUprightConstraintSetup;
        setup->PriAxis1 = MakeVector(0.f, 0.f, 1.f);
        setup->SecAxis1 = MakeVector(0.f, 1.f, 0.f);
        setup->PriAxis2 = MakeVector(0.f, 0.f, 1.f);
        setup->SecAxis2 = MakeVector(0.f, 1.f, 0.f);
        setup->Swing1LimitAngle = StayUprightRollResistAngle;
        setup->Swing2LimitAngle = StayUprightPitchResistAngle;
        setup->SwingLimitStiffness = StayUprightStiffness;
        setup->SwingLimitDamping = StayUprightDamping;
        StayUprightConstraintInstance->InitConstraint(nullptr, CollisionComponent, setup, 1.f, this, nullptr);
    }
    actor->setMaxAngularVelocity(MaxAngularVelocity * UnrealToRadians);
}

// 8247a038
void ASVehicle::PreTermRigidBody(NxActor*)
{
    for (INT i = 0; i < Wheels.Num(); i++) {
        USVehicleWheel* const wheel = Wheels(i);
        if (GWorld && GWorld->RBPhysScene && wheel->WheelMaterialIndex) {
            GWorld->RBPhysScene->UnusedMaterials.AddItem(wheel->WheelMaterialIndex);
            wheel->WheelMaterialIndex = 0;
        }
        wheel->WheelShape = nullptr;
    }
}

// 8247a0c8
void ASVehicle::TermRBPhys(FRBPhysScene* scene)
{
    if (StayUprightConstraintInstance)
        StayUprightConstraintInstance->TermConstraint(scene, 0);
    AActor::TermRBPhys(scene);
    SetPushesRigidBodies(0);
}

// 8247a140: a vehicle is a body or stands still
void ASVehicle::SetPhysics(BYTE newPhysics, AActor* newFloor, FVector newFloorNormal)
{
    if (newPhysics == PHYS_RigidBody || newPhysics == PHYS_None)
        AActor::SetPhysics(newPhysics, newFloor, newFloorNormal);
}

// 8247a180: other machines hear of a vehicle as long as it moves
void ASVehicle::TickAuthoritative(FLOAT deltaSeconds)
{
    eventTick(deltaSeconds);
    ProcessState(deltaSeconds);
    UpdateTimers(deltaSeconds);
    if (LifeSpan != 0.f) {
        LifeSpan -= deltaSeconds;
        if (!(LifeSpan > 0.0001f)) {
            GWorld->DestroyActor(this);
            return;
        }
    }
    if (!bDeleteMe && Physics != PHYS_None)
        performPhysics(deltaSeconds);
    const NxActor* const actor = CollisionComponent ? CollisionComponent->GetNxActor() : nullptr;
    if (actor && !actor->isSleeping())
        NetUpdateTime = GWorld->GetTimeSeconds() - 1.f;
}

// 8247b698: a number from -1 to 1 in a byte
static BYTE PackInput(FLOAT value)
{
    const FLOAT scaled = value >= 0.f ? (value * 127.f - 127.f >= 0.f ? 127.f : value * 127.f) : (value * 128.f + 128.f >= 0.f ? value * 128.f : -128.f);
    return static_cast<BYTE>(static_cast<INT>(std::floor(scaled + 128.5f)));
}
// 8247b630
static FLOAT UnpackInput(BYTE value) { return (value - 128.f) * (value < 128 ? 0.0078125f : 0.007874016f); }

// 8247afd8
void ASVehicle::VehiclePackRBState()
{
    if (GetCurrentRBState(VState.RBState))
        VState.RBState.bNewData = 1;
}

// 8247b018
void ASVehicle::VehicleUnpackRBState()
{
    if (VState.RBState.bNewData != 1)
        return;
    if (Physics == PHYS_RigidBody)
        ApplyNewRBState(VState.RBState);
    VState.RBState.bNewData = 0;
}

// what the wheels touch
static void ReadWheelContacts(ASVehicle* vehicle, bool bIsSleeping)
{
    vehicle->bVehicleOnGround = 0;
    for (INT i = 0; i < vehicle->Wheels.Num(); i++) {
        USVehicleWheel* const wheel = vehicle->Wheels(i);
        const NxWheelShape* const shape = static_cast<const NxWheelShape*>(wheel->WheelShape);
        wheel->SpinVel = shape->getAxleSpeed();
        NxWheelContactData contact;
        const NxShape* const ground = shape->getContact(contact);
        if (!ground) {
            if (!bIsSleeping) {
                wheel->DesiredSuspensionPosition = 0.f;
                wheel->LatSlipAngle = 0.f;
                wheel->LongSlipRatio = 0.f;
                wheel->bWheelOnGround = 0;
            }
            continue;
        }
        vehicle->bVehicleOnGround = 1;
        vehicle->bVehicleOnWater = ground->getGroup() == RBGROUP_Water;
        wheel->bWheelOnGround = 1;
        const NxMat34 pose = shape->getGlobalPose();
        wheel->DesiredSuspensionPosition =
            (wheel->SuspensionTravel + wheel->WheelRadius) - pose.M.GetColumn(1).Dot(contact.contactPoint - pose.t) * -P2UScale;
        wheel->LatSlipAngle = contact.lateralSlip;
        wheel->LongSlipRatio = contact.longitudalSlip;
        wheel->ContactNormal = N2UVector(contact.contactNormal);
        wheel->LongDirection = N2UVector(contact.longitudalDirection);
        wheel->LatDirection = N2UVector(contact.lateralDirection);
        wheel->ContactForce = contact.contactForce;
        wheel->LongImpulse = contact.longitudalImpulse;
        wheel->LatImpulse = contact.lateralImpulse;
    }
}

// the machine that has the driver sends what the vehicle was told to do
static void ReplicateInput(ASVehicle* vehicle)
{
    FVehicleState& state = vehicle->VState;
    if (vehicle->Role == ROLE_Authority) {
        vehicle->Throttle = ClampToUnit(vehicle->Throttle);
        vehicle->Steering = ClampToUnit(vehicle->Steering);
        vehicle->Rise = ClampToUnit(vehicle->Rise);
        if (vehicle->SimObj)
            vehicle->SimObj->ProcessCarInput(vehicle);
        state.ServerBrake = PackInput(vehicle->OutputBrake);
        state.ServerGas = PackInput(vehicle->OutputGas);
        state.ServerGear = static_cast<BYTE>(vehicle->OutputGear);
        state.ServerSteering = PackInput(vehicle->OutputSteering);
        state.ServerRise = PackInput(vehicle->OutputRise);
        state.ServerViewPitch = vehicle->DriverViewPitch;
        state.ServerViewYaw = vehicle->DriverViewYaw;
        state.bServerHandbrake = vehicle->bOutputHandbrake;
    } else {
        vehicle->OutputBrake = UnpackInput(state.ServerBrake);
        vehicle->OutputGas = UnpackInput(state.ServerGas);
        vehicle->OutputGear = state.ServerGear;
        vehicle->OutputSteering = UnpackInput(state.ServerSteering);
        vehicle->OutputRise = UnpackInput(state.ServerRise);
        vehicle->DriverViewPitch = state.ServerViewPitch;
        vehicle->DriverViewYaw = state.ServerViewYaw;
        vehicle->bOutputHandbrake = state.bServerHandbrake;
    }
}

// the suspension of the mesh follows the one of the body at the speed of the wheel
static void MoveWheelBone(USVehicleWheel* wheel, USkelControlWheel* control, FLOAT deltaTime)
{
    const FLOAT distance = wheel->DesiredSuspensionPosition - wheel->SuspensionPosition;
    const FLOAT step = wheel->SuspensionSpeed * deltaTime;
    if (std::fabs(distance) < step || wheel->SuspensionSpeed == 0.f)
        wheel->SuspensionPosition = wheel->DesiredSuspensionPosition;
    else
        wheel->SuspensionPosition += distance > 0.f ? step : -step;
    control->WheelDisplacement = wheel->SuspensionPosition;
    control->WheelSteering = wheel->Steer;
    control->WheelRoll = wheel->CurrentRotation;
}

static void UpdateSqueal(const ASVehicle* vehicle, USVehicleWheel* wheel)
{
    if (!wheel->bWheelOnGround || !vehicle->SquealSound)
        return;
    const FLOAT slip = std::fabs(wheel->LongSlipRatio);
    if (slip <= vehicle->SquealThreshold) {
        if (wheel->bIsSquealing) {
            wheel->bIsSquealing = 0;
            vehicle->SquealSound->Stop();
        }
        return;
    }
    vehicle->SquealSound->SetFloatParameter(FName(TEXT("VolumeModulationParam")), slip);
    if (!wheel->bIsSquealing) {
        wheel->bIsSquealing = 1;
        vehicle->SquealSound->Play();
    }
}

static void LimitSpeed(NxActor* actor, FLOAT maxSpeed)
{
    NxVec3 velocity = actor->getLinearVelocity();
    const FLOAT speedSquared = velocity.Dot(velocity);
    if (!(maxSpeed * maxSpeed < speedSquared))
        return;
    const FLOAT speed = std::sqrt(speedSquared);
    if (speed != 0.f)
        velocity = velocity * (1.f / speed);
    const FLOAT length = std::sqrt(velocity.Dot(velocity));
    if (length != 0.f)
        velocity = velocity * (maxSpeed / length);
    actor->setLinearVelocity(velocity);
}

// 8247a2d0
void ASVehicle::physRigidBody(FLOAT deltaTime)
{
    if (Role == ROLE_Authority)
        VehiclePackRBState();
    else
        VehicleUnpackRBState();
    Super::physRigidBody(deltaTime);
    if (!Mesh || Mesh != CollisionComponent || !Mesh->bUseSingleBodyPhysics)
        return;
    NxActor* const actor = Mesh->GetNxActor();
    if (!actor)
        return;

    const FLOAT scale = Mesh->Scale * DrawScale;
    const FVector scale3D = MakeVector(Mesh->Scale3D.X * scale * DrawScale3D.X, DrawScale3D.Y * Mesh->Scale3D.Y * scale, DrawScale3D.Z * Mesh->Scale3D.Z * scale);
    FMatrix actorToWorld = LocalToWorld();
    RemoveScaling(actorToWorld);
    FMatrix meshToWorld = Mesh->LocalToWorld;
    RemoveScaling(meshToWorld);
    const FMatrix meshToActor = meshToWorld * MatrixInverse(actorToWorld);
    const FVector forward = MatrixRow(actorToWorld, 0);
    const FVector right = MatrixRow(actorToWorld, 1);

    bIsInverted = MatrixRow(actorToWorld, 2).Z < 0.2f;
    ForwardVel = Dot(Velocity, forward);
    if (Driver)
        CollisionComponent->WakeRigidBody();
    const bool bIsSleeping = actor->isSleeping();
    ReadWheelContacts(this, bIsSleeping);
    ReplicateInput(this);
    if (SimObj && !bIsSleeping)
        SimObj->UpdateVehicle(this, deltaTime);

    bool bIsRolling = false;
    for (INT i = 0; i < Wheels.Num(); i++) {
        USVehicleWheel* const wheel = Wheels(i);
        NxWheelShape* const shape = static_cast<NxWheelShape*>(wheel->WheelShape);
        shape->setSteerAngle(wheel->Steer * WheelDegreesToRadians);
        shape->setMotorTorque(wheel->MotorTorque);
        shape->setBrakeTorque(wheel->BrakeTorque);
        if (KINDA_SMALL_NUMBER < std::fabs(wheel->ChassisTorque))
            actor->addTorque(U2NVector(right * wheel->ChassisTorque), NX_FORCE);
        wheel->CurrentRotation = std::fmod(wheel->SpinVel * deltaTime * RadiansToDegrees + wheel->CurrentRotation, 360.f);

        if (UAnimTree* const tree = Cast<UAnimTree>(Mesh->Animations))
            if (USkelControlWheel* const control = Cast<USkelControlWheel>(tree->FindSkelControl(wheel->SkelControlName)))
                MoveWheelBone(wheel, control, deltaTime);

        if (UParticleSystemComponent* const particles = wheel->WheelParticleComp) {
            particles->SetFloatParameter(FName(TEXT("WheelSlip")), wheel->bWheelOnGround ? wheel->WheelRadius * wheel->SpinVel - ForwardVel : 0.f);
            FVector place = TransformPoint(meshToActor, wheel->WheelPosition);
            place.Z -= wheel->WheelRadius - wheel->SuspensionPosition;
            particles->Translation = MakeVector(place.X / scale3D.X, place.Y / scale3D.Y, place.Z / scale3D.Z);
        }
        if (0.01f <= std::fabs(wheel->SpinVel))
            bIsRolling = true;
        UpdateSqueal(this, wheel);
    }
    if (bIsRolling)
        Mesh->WakeRigidBody();

    if (bIsUprighting) {
        if (WorldInfo->TimeSeconds - UprightStartTime <= UprightTime) {
            actor->addForce({ 0.f, 0.f, UprightLiftStrength }, NX_FORCE);
            actor->addTorque(U2NVector(forward * UprightTorqueStrength * (bFlipRight ? -1.f : 1.f)), NX_FORCE);
        } else {
            bIsUprighting = 0;
        }
    }
    if (EngineSound)
        EngineSound->SetFloatParameter(FName(TEXT("PitchModulationParam")), SimObj->GetEngineOutput(this));
    bWasChassisTouchingGroundLastTick = bChassisTouchingGround;
    if (!bIsSleeping)
        bChassisTouchingGround = 0;
    LimitSpeed(actor, MaxSpeed * U2PScale);
}

// 8247b068: the changes of the editor reach the body at once
void ASVehicle::PostEditChange(UProperty* property)
{
    if (GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay) {
        if (SimObj)
            for (INT i = 0; i < Wheels.Num(); i++)
                SimObj->ProcessWheel(Wheels(i)->WheelShape, Wheels(i));
        if (NxActor* const actor = CollisionComponent->GetNxActor())
            actor->setCMassOffsetLocalPosition(U2NPosition(COMOffset * DrawScaleOnAxis(this, CollisionComponent)));
    }
    Super::PostEditChange(property);
}

// 8247b1b0
void ASVehicle::AddForce(FVector force)
{
    if (NxActor* const actor = Mesh->GetNxActor())
        actor->addForce(U2NVector(force), NX_FORCE);
}

// 8247b238
void ASVehicle::AddTorque(FVector torque)
{
    if (NxActor* const actor = Mesh->GetNxActor())
        actor->addTorque(U2NVector(torque), NX_FORCE);
}

// 8247b2c0
UBOOL ASVehicle::IsSleeping()
{
    const NxActor* const actor = Mesh->GetNxActor();
    return !actor || actor->isSleeping();
}

// 82245158
void ASVehicle::execSetWheelCollision(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(wheelNum);
    P_GET_UBOOL(bCollision);
    P_FINISH;
    if (wheelNum < Wheels.Num())
        static_cast<NxWheelShape*>(Wheels(wheelNum)->WheelShape)->setFlag(static_cast<NxShapeFlag>(NX_SF_DISABLE_COLLISION), !bCollision);
}

// the brakes for what the driver does with the throttle. true when the vehicle goes backwards
static bool UpdateBrake(USVehicleSimCar* car, ASVehicle* vehicle)
{
    const FLOAT threshold = car->StopThreshold;
    if (vehicle->Throttle > ThrottleDeadZone) {
        vehicle->OutputBrake = vehicle->ForwardVel < -threshold ? 1.f : 0.f;
        car->TimeSinceThrottle = GWorld->GetTimeSeconds();
    } else if (vehicle->Throttle < -ThrottleDeadZone) {
        if (vehicle->ForwardVel < threshold) {
            vehicle->OutputBrake = 0.f;
            return true;
        }
        if (vehicle->ForwardVel >= threshold || vehicle->IsHumanControlled())
            vehicle->OutputBrake = std::fabs(vehicle->Throttle);
    } else if (std::fabs(vehicle->ForwardVel) < threshold) {
        vehicle->OutputBrake = 1.f;
    } else {
        vehicle->OutputGas = 0.f;
        vehicle->OutputBrake = 0.f;
    }
    return false;
}

static void UpdateGas(const USVehicleSimCar* car, ASVehicle* vehicle)
{
    if (vehicle->OutputBrake > 0.f)
        vehicle->OutputGas = 0.f;
    else if (vehicle->Throttle > ThrottleDeadZone)
        vehicle->OutputGas = vehicle->Throttle;
    else
        vehicle->OutputGas = vehicle->Throttle < -ThrottleDeadZone ? car->ReverseThrottle : 0.f;
}

// 8247bc78
void USVehicleSimCar::ProcessCarInput(ASVehicle* vehicle)
{
    if (vehicle->bIsInverted)
        vehicle->ForwardVel = StopThreshold * 2.f;
    if (!vehicle->Driver) {
        vehicle->bOutputHandbrake = 0;
        vehicle->OutputBrake = 1.f;
        vehicle->OutputGas = 0.f;
        return;
    }
    UpdateBrake(this, vehicle);
    UpdateHandbrake(vehicle);
    UpdateGas(this, vehicle);
    vehicle->OutputSteering = vehicle->Steering;
    vehicle->CollisionComponent->WakeRigidBody();
}

// 8247bbd0: gear 0 is the reverse one
void USVehicleSimCarTransmission::ChangeGear(ASVehicle* vehicle, UBOOL bReverse)
{
    if (bReverse)
        vehicle->OutputGear = 0;
    else if (vehicle->OutputGear == 0)
        vehicle->OutputGear = 1;
    else
        vehicle->OutputGear = static_cast<INT>(EvalCurve(ShiftCurve, vehicle->ForwardVel));
}

// 8247be78
void USVehicleSimCarTransmission::ProcessCarInput(ASVehicle* vehicle)
{
    if (vehicle->bIsInverted)
        vehicle->ForwardVel = StopThreshold * 2.f;
    if (!vehicle->Driver) {
        vehicle->OutputBrake = 1.f;
        vehicle->bOutputHandbrake = 0;
        vehicle->OutputGas = 0.f;
        ChangeGear(vehicle, 0);
        return;
    }
    const bool bReverse = UpdateBrake(this, vehicle);
    UpdateHandbrake(vehicle);
    UpdateGas(this, vehicle);
    ChangeGear(vehicle, bReverse);
    vehicle->OutputSteering = vehicle->Steering;
}

// 8247c0b0
FLOAT USVehicleSimCarTransmission::GetEngineOutput(ASVehicle*) { return EngineRPM <= IdleRPM ? IdleRPM : EngineRPM; }

// 8247b860: the engine turns as fast as the powered wheels make it
void USVehicleSimCarTransmission::UpdateVehicle(ASVehicle* vehicle, FLOAT deltaTime)
{
    constexpr FLOAT RadiansPerSecondToRPM = 9.549296f;
    constexpr FLOAT OverRev = 1.1f;
    constexpr FLOAT MinUpright = 0.7f;
    const FLOAT maxSteer = EvalCurve(MaxSteerAngleCurve, std::sqrt(Dot(vehicle->Velocity, vehicle->Velocity)));
    const FLOAT maxTurn = SteerSpeed * deltaTime;
    const FLOAT turn = -(vehicle->OutputSteering * maxSteer) - ActualSteering;
    ActualSteering += turn < -maxTurn ? -maxTurn : turn < maxTurn ? turn : maxTurn;

    FLOAT ratio = GearRatios[vehicle->OutputGear] * TransRatio;
    if (std::fabs(ratio) < 1e-8f)
        ratio = 1.f;
    EngineRPM = 0.f;
    FLOAT totalSpin = 0.f;
    for (INT i = 0; i < vehicle->Wheels.Num(); i++) {
        const USVehicleWheel* const wheel = vehicle->Wheels(i);
        totalSpin += wheel->SpinVel;
        if (wheel->bPoweredWheel)
            EngineRPM += std::fabs(wheel->SpinVel / ratio);
    }
    const FLOAT numPowered = static_cast<FLOAT>(vehicle->NumPoweredWheels);
    EngineRPM = EngineRPM / numPowered * RadiansPerSecondToRPM;
    if (!(EngineRPM - 0.01f >= 0.f))
        EngineRPM = 0.01f;
    const bool bCutOff = EngineRPM > RedlineRPM * OverRev && vehicle->OutputGas != 0.f;
    FLOAT torque = vehicle->OutputGas * EvalCurve(TorqueCurve, EngineRPM);
    if (vehicle->OutputGas == 0.f) {
        const FLOAT engineBrake = EngineBrakeFactor * EngineRPM;
        torque = totalSpin * ratio < 0.f ? engineBrake + torque : torque - engineBrake;
    }

    // a limited slip differential gives the slower wheels more
    for (INT i = 0; i < vehicle->Wheels.Num(); i++) {
        USVehicleWheel* const wheel = vehicle->Wheels(i);
        if (MakeRotationMatrix(vehicle->Rotation).ZPlane.Z < MinUpright)
            vehicle->bOutputHandbrake = 1;
        wheel->BrakeTorque = vehicle->OutputBrake * MaxBrakeTorque;
        ProcessWheel(wheel->WheelShape, wheel);
        const FLOAT evenShare = 1.f / numPowered;
        const FLOAT slipShare = TotalSpinVel > 0.1f ? (TotalSpinVel - wheel->SpinVel) / ((numPowered - 1.f) * TotalSpinVel) : evenShare;
        if (wheel->bPoweredWheel)
            wheel->MotorTorque = bCutOff ? 0.f : torque / ratio * ((1.f - LSDFactor) * evenShare + LSDFactor * slipShare);
        SetChassisTorque(wheel, ChassisTorqueScale);
        wheel->Steer = wheel->SteerFactor * ActualSteering;
    }
    TotalSpinVel = totalSpin;
}

// 824cd018
void USVehicleSimTank::ProcessCarInput(ASVehicle* vehicle)
{
    if (!vehicle->Driver) {
        vehicle->OutputGas = 0.f;
        vehicle->OutputSteering = 0.f;
        vehicle->bOutputHandbrake = 0;
        return;
    }
    vehicle->OutputGas = vehicle->Throttle;
    if (vehicle->OutputGas > -ThrottleDeadZone && vehicle->OutputGas < ThrottleDeadZone && vehicle->Steering != 0.f)
        vehicle->OutputGas = TurnInPlaceThrottle;
    vehicle->OutputSteering = vehicle->Steering;
    vehicle->CollisionComponent->WakeRigidBody();
}

// 824cce10: a tank turns by the difference of its tracks
void USVehicleSimTank::UpdateVehicle(ASVehicle* vehicle, FLOAT deltaTime)
{
    FLOAT torque = vehicle->OutputGas * MaxEngineTorque;
    if (MakeRotationMatrix(vehicle->Rotation).ZPlane.Z < SlopeLimitFactor)
        torque = 0.f;
    if (vehicle->OutputSteering == 0.f) {
        LeftTrackTorque = torque * 0.5f;
        RightTrackTorque = torque * 0.5f;
    } else {
        const FLOAT inside = ClampToUnit(EvalCurve(InsideTrackTorqueCurve, vehicle->ForwardVel));
        const FLOAT outside = 1.f - std::fabs(inside);
        const bool bInsideIsLeft = vehicle->OutputSteering >= 0.f;
        LeftTrackTorque = (bInsideIsLeft ? inside : outside) * torque;
        RightTrackTorque = (bInsideIsLeft ? outside : inside) * torque;
    }
    LeftTrackVel += (LeftTrackTorque - LeftTrackVel * EngineDamping) * deltaTime;
    RightTrackVel += (RightTrackTorque - RightTrackVel * EngineDamping) * deltaTime;

    for (INT i = 0; i < vehicle->Wheels.Num(); i++) {
        USVehicleWheel* const wheel = vehicle->Wheels(i);
        static_cast<NxWheelShape*>(wheel->WheelShape)->setAxleSpeed((wheel->Side == SIDE_Left ? LeftTrackVel : RightTrackVel) * U2PScale);
        // the wheels that steer may slide sideways in a turn
        vehicle->bOutputHandbrake = wheel->SteerFactor > 0.f && vehicle->OutputSteering != 0.f;
        ProcessWheel(wheel->WheelShape, wheel);
        SetChassisTorque(wheel, ChassisTorqueScale);
    }
}
