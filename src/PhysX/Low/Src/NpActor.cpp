#include "NpActorImpl.h"

#include "NpJoint.h"

#include <cmath>
#include <string>

#define NX_ACTOR_FILE NX_SOURCE_FILE("Physics\\src\\NpActor.cpp")

template<class Body>
void NpActorImpl::Locked(const char* function, int line, const Body& body)
{
    const NpWriteScope scope(Lock);
    if (scope)
        body();
    else
        NxReportError(NXE_INVALID_OPERATION, NX_ACTOR_FILE, line, nullptr, NX_WRITE_LOCK_MESSAGE,
                      (std::string("NpActor::") + function).c_str());
}

template<class... Args>
void NpActorImpl::Report(int line, const char* format, Args... args) const
{
    NxReportError(NXE_INVALID_PARAMETER, NX_ACTOR_FILE, line, nullptr, format, args...);
}

bool NpActorImpl::HasBody(int line, const char* function) const
{
    if (!Core.SimulatedBody)
        Report(line, "Actor::%s: Actor must be dynamic!", function);
    return Core.SimulatedBody != nullptr;
}

bool NpActorImpl::CanBeMoved(int line, const char* function) const
{
    if (Core.SimulatedBody && !(Core.SimulatedBody->GetFlags() & NX_BF_KINEMATIC))
        return true;
    Report(line, "Actor::%s: Actor must be (non-kinematic) dynamic!", function);
    return false;
}

bool NpActorImpl::IsKinematic(int line, const char* function) const
{
    if (Core.SimulatedBody && Core.SimulatedBody->GetFlags() & NX_BF_KINEMATIC)
        return true;
    Report(line, "Actor::%s: Actor must be kinematic!", function);
    return false;
}

bool NpActorImpl::HasMassFrame(int line, const char* function) const
{
    if (!Core.SimulatedBody)
        Report(line, "Actor::%s: Cannot be called on a static actor!", function);
    return Core.SimulatedBody != nullptr;
}

void NpActorImpl::WriteFrame()
{
    if (GNxRemoteDebugger->isConnected())
        Write("Frame", getGlobalPose(), NX_DBG_EVENTMASK_OBJECTS);
}

void NpActorImpl::WriteMassFrame()
{
    if (!Core.SimulatedBody || !GNxRemoteDebugger->isConnected())
        return;
    Write("Mass space inertia tensor", NxReciprocal(Core.SimulatedBody->GetInverseInertia()));
    NxMat33 orientation;
    orientation.FromQuat(Core.SimulatedBody->GetCMassLocalOrientation());
    Write("Mass local orientation", orientation);
    Write("Center of mass", Core.SimulatedBody->GetCMassLocalPosition());
}

void NpActorImpl::WriteMass()
{
    if (GNxRemoteDebugger->isConnected())
        Write("Mass", getMass());
}

// 82974f40: the debugger gets every value once, LoadFromDesc sends the real ones.
NpActorImpl::NpActorImpl(SceneCore* scene) : Core(scene)
{
    Core.Api = this;
    NxActor* const self = this;
    NxRemoteDebugger& debugger = *GNxRemoteDebugger;
    debugger.createObject(self, NX_DBG_OBJECTTYPE_ACTOR, "NxActor", NX_DBG_EVENTMASK_OBJECTS);
    debugger.addChild(scene->GetNpScene(), self, NX_DBG_EVENTMASK_OBJECTS);
    const auto create = [&](const char* name, const auto& value, u32 mask) {
        debugger.writeParameter(value, self, true, name, mask);
    };
    // the console sends the vectors and the matrix below without setting them.
    const NxVec3 zero;
    constexpr u32 details = NX_DBG_EVENTMASK_OBJECT_DETAILS;
    create("Frame", NxMat34(), NX_DBG_EVENTMASK_OBJECTS);
    create("Name", "", NX_DBG_EVENTMASK_OBJECTS);
    create("Velocity", zero, NX_DBG_EVENTMASK_DYNAMICS);
    create("Angular velocity", zero, NX_DBG_EVENTMASK_DYNAMICS);
    create("World space center of mass", zero, NX_DBG_EVENTMASK_DYNAMICS);
    create("Sleeping", true, NX_DBG_EVENTMASK_DYNAMICS);
    create("Actor group", 0u, details);
    create("Density", 0.0f, details);
    create("Actor flags", 0u, details);
    create("Mass space inertia tensor", zero, details);
    create("Mass local orientation", NxMat33(), details);
    create("Mass", 0.0f, details);
    create("Center of mass", zero, details);
    for (const char* name : {"Linear damping", "Angular damping", "Linear velocity sleep threshold",
                             "Angular velocity sleep threshold", "Max angular velocity", "CCD motion threshold"})
        create(name, 0.0f, details);
}

// 82975608 8297aef8
NpActorImpl::~NpActorImpl()
{
    GNxRemoteDebugger->removeObject(static_cast<NxActor*>(this), NX_DBG_EVENTMASK_OBJECTS);
}

// 8297a908
bool NpActorImpl::LoadFromDesc(const NxActorDesc& desc)
{
    const bool loaded = Core.Load(desc);
    if (!GNxRemoteDebugger->isConnected())
        return loaded;
    Write("Name", desc.name, NX_DBG_EVENTMASK_OBJECTS);
    Write("Actor group", static_cast<u32>(desc.group));
    Write("Density", desc.density);
    Write("Actor flags", desc.flags);
    if (Core.SimulatedBody)
    {
        Write("Mass space inertia tensor", getMassSpaceInertiaTensor());
        Write("Mass local orientation", getCMassLocalOrientation());
        Write("Center of mass", getCMassLocalPosition());
        Write("Linear damping", getLinearDamping());
        Write("Angular damping", getAngularDamping());
        Write("Linear velocity sleep threshold", getSleepLinearVelocity());
        Write("Angular velocity sleep threshold", getSleepAngularVelocity());
        Write("Max angular velocity", getMaxAngularVelocity());
        Write("CCD motion threshold", getCCDMotionThreshold());
    }
    Write("Mass", getMass());
    Write("Frame", getGlobalPose(), NX_DBG_EVENTMASK_OBJECTS);
    Write("Sleeping", isSleeping(), NX_DBG_EVENTMASK_DYNAMICS);
    return loaded;
}

// 8297af68
void NpActorImpl::saveToDesc(NxActorDesc& desc)
{
    Locked("saveToDesc", 65, [&] {
        desc.globalPose = Core.GetGlobalPose();
        desc.density = Core.Density;
        desc.group = Core.Group;
        desc.flags = Core.Flags;
        desc.compartment = Core.Compartment;
        desc.userData = userData;
    });
}

// 82975738: false for an actor without a body.
bool NpActorImpl::saveBodyToDesc(NxBodyDesc& desc) const
{
    const BodyCore* body = Core.SimulatedBody;
    if (!body)
        return false;
    desc.massLocalPose.t = body->GetCMassLocalPosition();
    desc.massLocalPose.M.FromQuat(body->GetCMassLocalOrientation());
    desc.massSpaceInertia = NxReciprocal(body->GetInverseInertia());
    desc.mass = 1.0f / body->GetInverseMass();
    desc.linearVelocity = body->GetLinearVelocity();
    desc.angularVelocity = body->GetAngularVelocity();
    desc.wakeUpCounter = body->GetWakeCounter();
    if (desc.wakeUpCounter < 0.0f)
        desc.wakeUpCounter = 0.0f;
    desc.linearDamping = body->GetLinearDamping();
    desc.angularDamping = body->GetAngularDamping();
    desc.maxAngularVelocity = std::sqrt(body->GetMaxAngularVelocitySquared());
    desc.flags = body->GetFlags();
    desc.sleepLinearVelocity = std::sqrt(body->GetSleepLinearVelocitySquared());
    desc.sleepAngularVelocity = std::sqrt(body->GetSleepAngularVelocitySquared());
    desc.solverIterationCount = body->GetSolverIterationCount();
    desc.CCDMotionThreshold = body->GetCCDMotionThreshold();
    return true;
}

// 8297b090
void NpActorImpl::updateMassFromShapes(NxReal density, NxReal totalMass)
{
    Locked("updateMassFromShapes", 127, [&] {
        const auto fail = [&](int line, const char* message) { Report(line, message); };
        if (density < 0.0f || totalMass < 0.0f)
            return fail(129, "Actor::updateMassFromShapes: density and total Mass of a shape have to be nonnegative!");
        if (!HasBody(132, "updateMassFromShapes"))
            return;
        if (!Core.RootShape && !(totalMass > 0.0f))
            return fail(133, "Actor::updateMassFromShapes: Actor must have shapes or a fixed weight!");
        if (density == 0.0f && totalMass == 0.0f)
            return fail(134, "Actor::updateMassFromShapes: density or total mass must be nonzero!");
        if (density != 0.0f && totalMass != 0.0f)
            return fail(135, "Actor::updateMassFromShapes: density and total mass may not both be nonzero!");
        BodyCore& body = *Core.SimulatedBody;
        NxMat34 pose;
        if (Core.RootShape)
        {
            NxReal mass = totalMass;
            NxVec3 inertia;
            const ActorMassResult result = Core.ComputeMass(density, mass, pose, inertia, false);
            if (result == ActorMassResult::NoInertia)
                return fail(146, "Actor::updateMassFromShapes: Compute mesh inertia tensor failed for one of the "
                                 "actor's mesh shapes! Please change mesh geometry or supply a tensor manually!");
            if (result == ActorMassResult::NoSolidShape)
                return fail(147, "Actor::updateMassFromShapes: Can't compute mass from shapes: must have at least one "
                                 "non-trigger shape!");
            body.SetInverseMass(1.0f / mass);
            body.SetInverseInertia(NxReciprocal(inertia));
        }
        else
        {
            body.SetInverseMass(1.0f / totalMass);
            body.SetInverseInertia({1.0f, 1.0f, 1.0f});
        }
        body.SetCMassLocalPose(pose.t, pose.M.ToQuat());
        WriteMassFrame();
        WriteMass();
    });
}

// 8297b880
void NpActorImpl::setMassSpaceInertiaTensor(const NxVec3& inertia)
{
    Locked("setMassSpaceInertiaTensor", 198, [&] {
        if (!HasBody(199, "setMassSpaceInertiaTensor"))
            return;
        Core.SimulatedBody->SetInverseInertia(NxReciprocal(inertia));
        WriteMassFrame();
    });
}

// 8297bbb8
NxShape* NpActorImpl::createShape(const NxShapeDesc& desc)
{
    NxShape* shape = nullptr;
    Locked("createShape", 529, [&] {
        if (!desc.isValid())
        {
            Report(530, "Actor::createShape: desc.isValid() fails!");
            return;
        }
        Core.Scene->UseMaterial(desc.materialIndex);
        const Shape* simulated = Core.AddShape(desc);
        WriteMassFrame();
        WriteMass();
        if (simulated)
            shape = simulated->GetNxShape();
    });
    return shape;
}

// 82977be8
void NpActorImpl::releaseShape(NxShape& shape)
{
    Locked("releaseShape", 559, [&] { Core.RemoveShape(shape.GetSimulationShape()); });
}

// 82978208
NxShape* const* NpActorImpl::getShapes() const
{
    return Core.GetNxShapes();
}

// 82975a50
NxReal NpActorImpl::getMass() const
{
    return Core.SimulatedBody ? 1.0f / Core.SimulatedBody->GetInverseMass() : 0.0f;
}

// 82975ab8
void NpActorImpl::setMass(NxReal mass)
{
    Locked("setMass", 185, [&] {
        if (!HasBody(186, "setMass"))
            return;
        if (!(mass > 0.0f))
        {
            Report(187, "Body::setMass: mass is %f, should be positive!", static_cast<f64>(mass));
            return;
        }
        Core.SimulatedBody->SetInverseMass(1.0f / mass);
        Write("Mass", mass);
    });
}

// 82975c58
void NpActorImpl::setLinearDamping(NxReal damping)
{
    Locked("setLinearDamping", 218, [&] {
        if (damping < 0.0f)
        {
            Report(219, "Actor::setLinearDamping: The linear damping must be nonnegative!");
            return;
        }
        if (!HasBody(220, "setLinearDamping"))
            return;
        Core.SimulatedBody->SetLinearDamping(damping);
        Write("Linear damping", damping);
    });
}

// 82975de0: the message names the setter.
NxReal NpActorImpl::getLinearDamping() const
{
    return HasBody(228, "setLinearDamping") ? Core.SimulatedBody->GetLinearDamping() : 0.0f;
}

// 82976058
void NpActorImpl::setLinearVelocity(const NxVec3& velocity)
{
    Locked("setLinearVelocity", 255, [&] {
        if (!CanBeMoved(256, "setLinearVelocity"))
            return;
        Core.SimulatedBody->SetLinearVelocity(velocity);
        // a speed under the sleep threshold leaves the actor asleep.
        if (!(velocity.Dot(velocity) < Core.SimulatedBody->GetSleepLinearVelocitySquared()))
            Core.WakeUp();
    });
}

// 829761d0
void NpActorImpl::setAngularVelocity(const NxVec3& velocity)
{
    Locked("setAngularVelocity", 264, [&] {
        if (!CanBeMoved(265, "setAngularVelocity"))
            return;
        Core.SimulatedBody->SetAngularVelocity(velocity);
        // a speed under the sleep threshold leaves the actor asleep.
        if (!(velocity.Dot(velocity) < Core.SimulatedBody->GetSleepAngularVelocitySquared()))
            Core.WakeUp();
    });
}

// 82976348
void NpActorImpl::setMaxAngularVelocity(NxReal velocity)
{
    Locked("setMaxAngularVelocity", 275, [&] {
        if (!HasBody(276, "setMaxAngularVelocity"))
            return;
        Core.SimulatedBody->SetMaxAngularVelocitySquared(velocity * velocity);
        Write("Max angular velocity", velocity);
    });
}

// 82976490
NxReal NpActorImpl::getMaxAngularVelocity() const
{
    return HasBody(284, "getMaxAngularVelocity") ? std::sqrt(Core.SimulatedBody->GetMaxAngularVelocitySquared()) : 0.0f;
}

// 82976510
void NpActorImpl::setCCDMotionThreshold(NxReal threshold)
{
    Locked("setCCDMotionThreshold", 292, [&] {
        if (!HasBody(293, "setCCDMotionThreshold"))
            return;
        if (threshold < 0.0f)
        {
            Report(294, "Actor::setCCDMotionThreshold: Threshold must be nonnegative!");
            return;
        }
        Core.SimulatedBody->SetCCDMotionThreshold(threshold);
        Write("CCD motion threshold", threshold);
    });
}

// 82976698
NxReal NpActorImpl::getCCDMotionThreshold() const
{
    return HasBody(302, "getCCDMotionThreshold") ? Core.SimulatedBody->GetCCDMotionThreshold() : 0.0f;
}

// 82976710
void NpActorImpl::setSolverIterationCount(u32 count)
{
    Locked("setSolverIterationCount", 310, [&] {
        if (!HasBody(311, "setSolverIterationCount"))
            return;
        if (count == 0)
        {
            Report(312, "Actor::setSolverIterationCount: Iteration count must be more than zero!");
            return;
        }
        Core.SimulatedBody->SetSolverIterationCount(count > 255 ? 255 : count);
    });
}

// 82976858
u32 NpActorImpl::getSolverIterationCount() const
{
    return HasBody(319, "getSolverIterationCount") ? Core.SimulatedBody->GetSolverIterationCount() : 0;
}

// 82976d80
void NpActorImpl::addForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode)
{
    Locked("addForceAtPos", 374, [&] {
        if (!CanBeMoved(375, "addForceAtPos"))
            return;
        Core.SimulatedBody->AddForceAtPosition(force, position, mode);
        Core.WakeUp();
    });
}

// 82976ec0
void NpActorImpl::addForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode)
{
    Locked("addForceAtLocalPos", 382, [&] {
        if (!CanBeMoved(383, "addForceAtLocalPos"))
            return;
        Core.SimulatedBody->AddForceAtPosition(force, Core.LocalToGlobal(position), mode);
        Core.WakeUp();
    });
}

// 82977018
void NpActorImpl::addLocalForceAtPos(const NxVec3& force, const NxVec3& position, NxForceMode mode)
{
    Locked("addLocalForceAtPos", 392, [&] {
        if (!CanBeMoved(393, "addLocalForceAtPos"))
            return;
        Core.SimulatedBody->AddForceAtPosition(Core.RotateToGlobal(force), position, mode);
        Core.WakeUp();
    });
}

// 82977170
void NpActorImpl::addLocalForceAtLocalPos(const NxVec3& force, const NxVec3& position, NxForceMode mode)
{
    Locked("addLocalForceAtLocalPos", 401, [&] {
        if (!CanBeMoved(402, "addLocalForceAtLocalPos"))
            return;
        Core.SimulatedBody->AddForceAtPosition(Core.RotateToGlobal(force), Core.LocalToGlobal(position), mode);
        Core.WakeUp();
    });
}

// 829772d8
void NpActorImpl::addForce(const NxVec3& force, NxForceMode mode)
{
    Locked("addForce", 410, [&] {
        if (!CanBeMoved(411, "addForce"))
            return;
        Core.SimulatedBody->AddForce(&force, nullptr, mode);
        Core.WakeUp();
    });
}

// 82977560
void NpActorImpl::addTorque(const NxVec3& torque, NxForceMode mode)
{
    Locked("addTorque", 429, [&] {
        if (!CanBeMoved(430, "addTorque"))
            return;
        Core.SimulatedBody->AddForce(nullptr, &torque, mode);
        Core.WakeUp();
    });
}

// 82977410
void NpActorImpl::addLocalForce(const NxVec3& force, NxForceMode mode)
{
    Locked("addLocalForce", 419, [&] {
        if (!CanBeMoved(420, "addLocalForce"))
            return;
        const NxVec3 world = Core.RotateToGlobal(force);
        Core.SimulatedBody->AddForce(&world, nullptr, mode);
        Core.WakeUp();
    });
}

// 82977698
void NpActorImpl::addLocalTorque(const NxVec3& torque, NxForceMode mode)
{
    Locked("addLocalTorque", 438, [&] {
        if (!CanBeMoved(439, "addLocalTorque"))
            return;
        const NxVec3 world = Core.RotateToGlobal(torque);
        Core.SimulatedBody->AddForce(nullptr, &world, mode);
        Core.WakeUp();
    });
}

// 829777e0
NxReal NpActorImpl::computeKineticEnergy() const
{
    return Core.SimulatedBody ? Core.ComputeKineticEnergy() : 0.0f;
}

// 82977800: an actor without a body always sleeps.
bool NpActorImpl::isSleeping() const
{
    return !Core.SimulatedBody || Core.SimulatedBody->IsSleeping();
}

// 82977828
NxReal NpActorImpl::getSleepLinearVelocity() const
{
    return Core.SimulatedBody ? std::sqrt(Core.SimulatedBody->GetSleepLinearVelocitySquared()) : 0.0f;
}

// 829779e8
NxReal NpActorImpl::getSleepAngularVelocity() const
{
    return Core.SimulatedBody ? std::sqrt(Core.SimulatedBody->GetSleepAngularVelocitySquared()) : 0.0f;
}

// 82977ca8
void NpActorImpl::raiseActorFlag(u32 flag)
{
    Locked("raiseActorFlag", 567, [&] {
        Core.SetFlags(Core.Flags | flag);
        Write("Actor flags", Core.Flags);
    });
}

// 82977db8
void NpActorImpl::clearActorFlag(u32 flag)
{
    Locked("clearActorFlag", 574, [&] {
        Core.SetFlags(Core.Flags & ~flag);
        Write("Actor flags", Core.Flags);
    });
}

// 82977ec0
bool NpActorImpl::readActorFlag(u32 flag) const
{
    return (Core.Flags & flag) != 0;
}

// 82977ee8
void NpActorImpl::raiseBodyFlag(u32 flag)
{
    Locked("raiseBodyFlag", 589, [&] {
        if (!HasBody(590, "raiseBodyFlag"))
            return;
        if (flag & NX_BF_KINEMATIC)
            Core.SimulatedBody->SetKinematic(true);
        Core.SimulatedBody->SetFlags(Core.SimulatedBody->GetFlags() | flag);
    });
}

// 82978030
void NpActorImpl::clearBodyFlag(u32 flag)
{
    Locked("clearBodyFlag", 598, [&] {
        if (!HasBody(599, "clearBodyFlag"))
            return;
        if (flag & NX_BF_KINEMATIC)
            Core.SimulatedBody->SetKinematic(false);
        Core.SimulatedBody->SetFlags(Core.SimulatedBody->GetFlags() & ~flag);
    });
}

// 82978170
bool NpActorImpl::readBodyFlag(u32 flag) const
{
    return HasBody(608, "readBodyFlag") && (Core.SimulatedBody->GetFlags() & flag) != 0;
}

// 82978220
void NpActorImpl::setName(const char* name)
{
    Locked("setName", 636, [&] {
        NpSetObjectName(&Core, name);
        Write("Name", name, NX_DBG_EVENTMASK_OBJECTS);
    });
}

// 82978320
void NpActorImpl::wakeUp(NxReal wakeCounter)
{
    Locked("wakeUp", 645, [&] {
        if (wakeCounter < 0.0f)
        {
            Report(646, "Actor::wakeUp(): wakeCounterValue must be nonnegative!");
            return;
        }
        if (Core.SimulatedBody)
        {
            Core.SimulatedBody->WakeUp(wakeCounter);
            Core.MarkChanged(wakeCounter == 0.0f);
        }
    });
}

// 82978460
void NpActorImpl::putToSleep()
{
    Locked("putToSleep", 668, [&] {
        if (Core.SimulatedBody)
        {
            Core.SimulatedBody->WakeUp(-1.0f);
            Core.MarkChanged(true);
        }
    });
}

// 82979720
void NpActorImpl::moveGlobalPosition(const NxVec3& position)
{
    Locked("moveGlobalPosition", 920, [&] {
        if (!IsKinematic(923, "moveGlobalPosition"))
            return;
        Core.SimulatedBody->MovePosition(position);
        Core.WakeUp();
    });
}

// 82979bb0
void NpActorImpl::moveGlobalOrientationQuat(const NxQuat& orientation)
{
    Locked("moveGlobalOrientationQuat", 944, [&] {
        if (!IsKinematic(946, "moveGlobalOrientationQuat"))
            return;
        Core.SimulatedBody->MoveOrientation(orientation);
        Core.WakeUp();
    });
}

// 8297a7b0
void NpActorImpl::setGroup(u16 group)
{
    Locked("setGroup", 1334, [&] {
        Core.SetGroup(group);
        Write("Actor group", static_cast<u32>(group));
    });
}

// 8297a790
bool NpActorImpl::isDynamic() const
{
    return Core.SimulatedBody != nullptr;
}

// 82979cd8
NxVec3 NpActorImpl::getGlobalPosition() const
{
    return Core.SimulatedBody ? Core.SimulatedBody->GetPosition() : Core.StaticPose.t;
}

// 8297a178
NxVec3 NpActorImpl::getCMassLocalPosition() const
{
    if (!Core.SimulatedBody)
    {
        Report(1011, "Actor::getCMassLocalPosition: Cannot be called on a static actor!");
        return {};
    }
    return Core.SimulatedBody->GetCMassLocalPosition();
}

// 8297a338
NxVec3 NpActorImpl::getLinearVelocity() const
{
    return HasBody(1101, "getLinearVelocity") ? Core.SimulatedBody->GetLinearVelocity() : NxVec3();
}

// 82975e58
void NpActorImpl::setAngularDamping(NxReal damping)
{
    Locked("setAngularDamping", 234, [&] {
        if (damping < 0.0f)
        {
            Report(235, "Actor::setAngularDamping: The angular damping must be nonnegative!");
            return;
        }
        if (!HasBody(236, "setAngularDamping"))
            return;
        Core.SimulatedBody->SetAngularDamping(damping);
        Write("Angular damping", damping);
    });
}

// 82975fe0
NxReal NpActorImpl::getAngularDamping() const
{
    return HasBody(244, "getAngularDamping") ? Core.SimulatedBody->GetAngularDamping() : 0.0f;
}

// 8297a2a8
NxVec3 NpActorImpl::getMassSpaceInertiaTensor() const
{
    if (!Core.SimulatedBody)
    {
        Report(1074, "Actor::getMassSpaceInertiaTensorVal: Cannot be called on a static actor!");
        return {};
    }
    return NxReciprocal(Core.SimulatedBody->GetInverseInertia());
}

// 829768d0
void NpActorImpl::setLinearMomentum(const NxVec3& momentum)
{
    Locked("setLinearMomentum", 329, [&] {
        if (!HasBody(330, "setLinearMomentum"))
            return;
        BodyCore& body = *Core.SimulatedBody;
        body.SetLinearVelocity(NxClampMagnitude(momentum * body.GetInverseMass(), NX_HALF_MAX_REAL));
        const NxVec3 velocity = body.GetLinearVelocity();
        if (!(velocity.Dot(velocity) < body.GetSleepLinearVelocitySquared()))
            Core.WakeUp();
    });
}

// 82976ad0
void NpActorImpl::setAngularMomentum(const NxVec3& momentum)
{
    Locked("setAngularMomentum", 344, [&] {
        if (!CanBeMoved(345, "setAngularMomentum"))
            return;
        BodyCore& body = *Core.SimulatedBody;
        const NxMat33 inverse = NxRotateDiagonal(Core.GetCMassGlobalOrientation(), body.GetInverseInertia());
        // keeps the product below from overflowing.
        const NxReal determinant = inverse.Determinant();
        const NxReal limit = NX_MAX_REAL / (1.0f - determinant >= 0.0f ? 1.0f : determinant);
        body.SetAngularVelocity(inverse.Multiply(NxClampMagnitude(momentum, limit)));
        const NxVec3 velocity = body.GetAngularVelocity();
        if (!(velocity.Dot(velocity) < body.GetSleepAngularVelocitySquared()))
            Core.WakeUp();
    });
}

// 8297a3c0
NxVec3 NpActorImpl::getAngularVelocity() const
{
    return HasBody(1108, "getAngularVelocity") ? Core.SimulatedBody->GetAngularVelocity() : NxVec3();
}

// 8297a448
NxVec3 NpActorImpl::getLinearMomentum() const
{
    if (!HasMassFrame(1117, "getLinearMomentumVal"))
        return {};
    return Core.SimulatedBody->GetLinearVelocity() * (1.0f / Core.SimulatedBody->GetInverseMass());
}

// 8297a528
NxVec3 NpActorImpl::getAngularMomentum() const
{
    if (!HasMassFrame(1124, "getAngularMomentumVal"))
        return {};
    const NxVec3 inertia = NxReciprocal(Core.SimulatedBody->GetInverseInertia());
    return NxRotateDiagonal(Core.GetCMassGlobalOrientation(), inertia).Multiply(Core.SimulatedBody->GetAngularVelocity());
}

// 8297d558
NxVec3 NpActorImpl::getPointVelocity(const NxVec3& point) const
{
    if (!Core.SimulatedBody)
        return {};
    const NxVec3 arm = point - Core.GetCMassGlobalPose().t;
    return Core.SimulatedBody->GetLinearVelocity() + Core.SimulatedBody->GetAngularVelocity().Cross(arm);
}

// 8297a650
NxVec3 NpActorImpl::getLocalPointVelocity(const NxVec3& point) const
{
    if (!Core.SimulatedBody)
        return {};
    const NxVec3 arm = Core.GetCMassGlobalOrientation().Multiply(point);
    return Core.SimulatedBody->GetLinearVelocity() + Core.SimulatedBody->GetAngularVelocity().Cross(arm);
}

// 82977888
void NpActorImpl::setSleepLinearVelocity(NxReal velocity)
{
    Locked("setSleepLinearVelocity", 482, [&] {
        if (!Core.SimulatedBody)
            return;
        Core.SimulatedBody->SetSleepLinearVelocitySquared(
            velocity < 0.0f ? GNxParameters->getParameter(NX_DEFAULT_SLEEP_LIN_VEL_SQUARED) : velocity * velocity);
        Write("Linear velocity sleep threshold", velocity);
    });
}

// 82977a48
void NpActorImpl::setSleepAngularVelocity(NxReal velocity)
{
    Locked("setSleepAngularVelocity", 505, [&] {
        if (!Core.SimulatedBody)
            return;
        const bool useDefault = velocity < 0.0f;
        const NxReal squared =
            useDefault ? GNxParameters->getParameter(NX_DEFAULT_SLEEP_ANG_VEL_SQUARED) : velocity * velocity;
        Write("Angular velocity sleep threshold", useDefault ? std::sqrt(squared) : velocity);
        Core.SimulatedBody->SetSleepAngularVelocitySquared(squared);
    });
}

namespace
{
bool Differs(const NxVec3& a, const NxVec3& b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z;
}

bool Differs(const NxMat33& a, const NxMat33& b)
{
    return Differs(a.GetColumn(0), b.GetColumn(0)) || Differs(a.GetColumn(1), b.GetColumn(1)) ||
           Differs(a.GetColumn(2), b.GetColumn(2));
}

bool Differs(const NxQuat& a, const NxQuat& b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

NxQuat ToUnitQuat(const NxMat33& rotation)
{
    NxQuat q = rotation.ToQuat();
    q.Normalize();
    return q;
}
}

// 82978540: the pose setters do nothing when the actor is there already.
void NpActorImpl::setGlobalPose(const NxMat34& pose)
{
    const NxMat34 current = getGlobalPose();
    if (!Differs(current.M, pose.M) && !Differs(current.t, pose.t))
        return;
    Locked("setGlobalPose", 696, [&] {
        if (Core.SimulatedBody)
        {
            Core.SimulatedBody->SetPose(pose.t, ToUnitQuat(pose.M));
            Core.WakeUp();
        }
        else
        {
            Core.MoveStaticShapes(pose);
            Core.StaticPose = pose;
        }
        WriteFrame();
    });
}

// 82978a10
void NpActorImpl::setGlobalPosition(const NxVec3& position)
{
    if (!Differs(getGlobalPosition(), position))
        return;
    Locked("setGlobalPosition", 730, [&] {
        if (Core.SimulatedBody)
        {
            Core.SimulatedBody->SetPosition(position);
            Core.WakeUp();
        }
        else
        {
            Core.MoveStaticShapes({Core.StaticPose.M, position});
            Core.StaticPose.t = position;
        }
        WriteFrame();
    });
}

// 82978c30
void NpActorImpl::setGlobalOrientation(const NxMat33& orientation)
{
    if (!Differs(getGlobalOrientation(), orientation))
        return;
    Locked("setGlobalOrientation", 769, [&] {
        if (Core.SimulatedBody)
        {
            Core.SimulatedBody->SetOrientation(ToUnitQuat(orientation));
            Core.WakeUp();
        }
        else
        {
            Core.MoveStaticShapes({orientation, Core.StaticPose.t});
            Core.StaticPose.M = orientation;
        }
        WriteFrame();
    });
}

// 829790f0
void NpActorImpl::setGlobalOrientationQuat(const NxQuat& orientation)
{
    if (!Differs(getGlobalOrientationQuat(), orientation))
        return;
    Locked("setGlobalOrientationQuat", 805, [&] {
        if (Core.SimulatedBody)
        {
            Core.SimulatedBody->SetOrientation(orientation);
            Core.WakeUp();
        }
        else
        {
            NxMat34 pose = Core.StaticPose;
            pose.M.FromQuat(orientation);
            Core.MoveStaticShapes(pose);
            Core.StaticPose.M = pose.M;
        }
        WriteFrame();
    });
}

// 829793b8
void NpActorImpl::moveGlobalPose(const NxMat34& pose)
{
    Locked("moveGlobalPose", 907, [&] {
        if (!IsKinematic(909, "moveGlobalPose"))
            return;
        Core.SimulatedBody->MovePose(pose.t, ToUnitQuat(pose.M));
        Core.WakeUp();
    });
}

// 82979850
void NpActorImpl::moveGlobalOrientation(const NxMat33& orientation)
{
    Locked("moveGlobalOrientation", 932, [&] {
        if (IsKinematic(934, "moveGlobalOrientation"))
            moveGlobalOrientationQuat(ToUnitQuat(orientation));
    });
}

// 82979d50
NxQuat NpActorImpl::getGlobalOrientationQuat() const
{
    return Core.SimulatedBody ? Core.SimulatedBody->GetOrientation() : Core.StaticPose.M.ToQuat();
}

// 8297cbb8
NxMat33 NpActorImpl::getGlobalOrientation() const
{
    return Core.GetGlobalPose().M;
}

// 8297bf90
void NpActorImpl::setCMassGlobalPose(const NxMat34& pose)
{
    if (!CanBeMoved(832, "setCMassGlobalPose"))
        return;
    Locked("setCMassGlobalPose", 833, [&] {
        Core.SetCMassGlobalPose(pose);
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297c2c0
void NpActorImpl::setCMassGlobalPosition(const NxVec3& position)
{
    if (!CanBeMoved(851, "setCMassGlobalPosition"))
        return;
    Locked("setCMassGlobalPosition", 852, [&] {
        Core.SetCMassGlobalPose({Core.GetCMassGlobalOrientation(), position});
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297c668
void NpActorImpl::setCMassGlobalOrientation(const NxMat33& orientation)
{
    if (!CanBeMoved(873, "setCMassGlobalOrientation"))
        return;
    Locked("setCMassGlobalOrientation", 874, [&] {
        Core.SetCMassGlobalPose({orientation, Core.GetCMassGlobalPose().t});
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297d860
void NpActorImpl::setCMassOffsetLocalPose(const NxMat34& pose)
{
    Locked("setCMassOffsetLocalPose", 1181, [&] {
        if (!HasBody(1182, "setCMassOffsetLocalPose"))
            return;
        Core.SimulatedBody->SetCMassLocalPose(pose.t, pose.M.ToQuat());
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297dd68
void NpActorImpl::setCMassOffsetLocalPosition(const NxVec3& position)
{
    Locked("setCMassOffsetLocalPosition", 1204, [&] {
        if (!HasBody(1205, "setCMassOffsetLocalPosition"))
            return;
        Core.SimulatedBody->SetCMassLocalPosition(position);
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297e090
void NpActorImpl::setCMassOffsetLocalOrientation(const NxMat33& orientation)
{
    Locked("setCMassOffsetLocalOrientation", 1225, [&] {
        if (!HasBody(1226, "setCMassOffsetLocalOrientation"))
            return;
        Core.SimulatedBody->SetCMassLocalOrientation(orientation.ToQuat());
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297e590
void NpActorImpl::setCMassOffsetGlobalPose(const NxMat34& pose)
{
    Locked("setCMassOffsetGlobalPose", 1249, [&] {
        if (!HasBody(1250, "setCMassOffsetGlobalPose"))
            return;
        const NxMat34 local = Core.GetGlobalPose().InverseTimes(pose);
        Core.SimulatedBody->SetCMassLocalPose(local.t, local.M.ToQuat());
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297ec20
void NpActorImpl::setCMassOffsetGlobalPosition(const NxVec3& position)
{
    Locked("setCMassOffsetGlobalPosition", 1278, [&] {
        if (!HasBody(1279, "setCMassOffsetGlobalPosition"))
            return;
        Core.SimulatedBody->SetCMassLocalPosition(Core.GetGlobalPose().MultiplyByInverse(position));
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 8297f060
void NpActorImpl::setCMassOffsetGlobalOrientation(const NxMat33& orientation)
{
    Locked("setCMassOffsetGlobalOrientation", 1305, [&] {
        if (!HasBody(1306, "setCMassOffsetGlobalOrientation"))
            return;
        const NxMat33 local = Core.GetGlobalPose().M.Transposed() * orientation;
        Core.SimulatedBody->SetCMassLocalOrientation(local.ToQuat());
        Core.WakeUp();
        WriteMassFrame();
    });
}

// 82979f88
NxMat34 NpActorImpl::getCMassLocalPose() const
{
    if (!HasMassFrame(999, "getCMassLocalPose"))
        return {};
    NxMat34 pose;
    pose.t = Core.SimulatedBody->GetCMassLocalPosition();
    pose.M.FromQuat(Core.SimulatedBody->GetCMassLocalOrientation());
    return pose;
}

// 8297cd00
NxMat33 NpActorImpl::getCMassLocalOrientation() const
{
    NxMat33 orientation;
    if (HasMassFrame(1018, "getCMassLocalOrientation"))
        orientation.FromQuat(Core.SimulatedBody->GetCMassLocalOrientation());
    return orientation;
}

// 8297a200
NxMat34 NpActorImpl::getCMassGlobalPose() const
{
    return HasMassFrame(1028, "getCMassGlobalPose") ? Core.GetCMassGlobalPose() : NxMat34();
}

// 8297ce70
NxVec3 NpActorImpl::getCMassGlobalPosition() const
{
    return HasMassFrame(1040, "getCMassGlobalPosition") ? Core.GetCMassGlobalPose().t : NxVec3();
}

// 8297d118
NxMat33 NpActorImpl::getCMassGlobalOrientation() const
{
    return HasMassFrame(1059, "getCMassGlobalOrientation") ? Core.GetCMassGlobalOrientation() : NxMat33();
}

// 8297d360
NxMat33 NpActorImpl::getGlobalInertiaTensor() const
{
    if (!HasMassFrame(1081, "getGlobalInertiaTensorVal"))
        return {};
    return NxRotateDiagonal(Core.GetCMassGlobalOrientation(), NxReciprocal(Core.SimulatedBody->GetInverseInertia()));
}

// 8297d460
NxMat33 NpActorImpl::getGlobalInertiaTensorInverse() const
{
    if (!HasMassFrame(1090, "getGlobalInertiaTensorInverseVal"))
        return {};
    return NxRotateDiagonal(Core.GetCMassGlobalOrientation(), Core.SimulatedBody->GetInverseInertia());
}
