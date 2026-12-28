// the steps of a scene, its results and what the debugger shows of them.
#include "NpSceneImpl.h"

#include "Body.h"
#include "JointSim.h"
#include "NpActorImpl.h"
#include "NpCloth.h"
#include "NpJoint.h"
#include "NpSceneFile.h"
#include "NxParameters.h"
#include "Scene.h"
#include "ShapeSim.h"
#include "WheelShapeSim.h"

#include <algorithm>
#include <vector>

namespace
{
constexpr u32 SCENE_DETAILS = NX_DBG_EVENTMASK_OBJECT_DETAILS;
constexpr u32 ALL_RESULTS_READY = 1;

// from the world into the frame.
NxVec3 RotateBack(const NxMat33& frame, const NxVec3& v)
{
    return {frame.m[0][0] * v.x + frame.m[1][0] * v.y + frame.m[2][0] * v.z, frame.m[0][1] * v.x + frame.m[1][1] * v.y + frame.m[2][1] * v.z,
            frame.m[0][2] * v.x + frame.m[1][2] * v.y + frame.m[2][2] * v.z};
}
}

// inside of 82961250
void NpSceneImpl::CreateDebuggerObjects()
{
    static constexpr NxReal zero = 0.0f;
    NpScene* self = this;
    auto* statistics = &ActorCounter;
    void* profiler = reinterpret_cast<u8*>(self) + 1;
    NxRemoteDebugger& debugger = *GNxRemoteDebugger;
    // 82957f98
    debugger.createObject(statistics, NX_DBG_OBJECTTYPE_GENERIC, "Scene stats", SCENE_DETAILS);
    for (const char* name : {"Number of actors", "Max actors", "Number of dynamic actors", "Max dynamic actors", "Number of joints", "Max joints"})
        debugger.writeParameter(NxU32(0), statistics, true, name, SCENE_DETAILS);

    debugger.createObject(self, NX_DBG_OBJECTTYPE_GENERIC, "NxScene", NX_DBG_EVENTMASK_OBJECTS);
    debugger.writeParameter(NxVec3(0.0f, 0.0f, 0.0f), self, true, "Gravity", SCENE_DETAILS);
    debugger.writeParameter(zero, self, true, "Time step", SCENE_DETAILS);
    debugger.writeParameter(zero, self, true, "Time elapsed", SCENE_DETAILS);
    WriteMaterialCount(true);
    debugger.writeParameter(NxU32(FrameStamp), self, true, "Simulate counter", SCENE_DETAILS);
    debugger.createObject(profiler, NX_DBG_OBJECTTYPE_GENERIC, "Profiler", NX_DBG_EVENTMASK_OBJECTS);
    debugger.addChild(self, statistics, SCENE_DETAILS);
    debugger.addChild(self, profiler, SCENE_DETAILS);
}

// zones that were not called are taken out again.
void NpSceneImpl::WriteProfile(const NxProfileData& data)
{
    NxRemoteDebugger& debugger = *GNxRemoteDebugger;
    const auto object = [](const char* name) { return const_cast<char*>(name); };
    const auto write = [&](const NxProfileZone& zone, bool create) {
        debugger.writeParameter(zone.hierTime, object(zone.name), create, "Cycles", NX_DBG_EVENTMASK_PROFILE);
        debugger.writeParameter(zone.recursionLevel, object(zone.name), create, "Recursion level", NX_DBG_EVENTMASK_PROFILE);
        debugger.writeParameter(zone.callCount, object(zone.name), create, "Calls", NX_DBG_EVENTMASK_PROFILE);
    };
    const NxProfileZone* const zones = data.profileZones;
    for (u32 i = 0; i < data.nbZones; ++i)
    {
        const NxProfileZone& zone = zones[i];
        if (std::find(ProfileZones.begin(), ProfileZones.end(), zone.name) != ProfileZones.end())
        {
            if (zone.callCount)
                write(zone, false);
            continue;
        }
        ProfileZones.PushBack(zone.name);
        debugger.createObject(object(zone.name), NX_DBG_OBJECTTYPE_GENERIC, zone.name, NX_DBG_EVENTMASK_PROFILE);
        debugger.addChild(reinterpret_cast<u8*>(static_cast<NpScene*>(this)) + 1, object(zone.name), NX_DBG_EVENTMASK_PROFILE);
        write(zone, true);
    }
    for (u32 i = 0; i < ProfileZones.Size();)
    {
        const char* const name = ProfileZones[i];
        const NxProfileZone* const zone = std::find_if(zones, zones + data.nbZones, [&](const NxProfileZone& z) { return z.name == name; });
        if (zone != zones + data.nbZones && zone->callCount)
        {
            ++i;
            continue;
        }
        debugger.removeObject(object(name), NX_DBG_EVENTMASK_PROFILE);
        ProfileZones.ReplaceWithLast(i);
    }
}

void NpSceneImpl::WriteMaterialCount(bool create)
{
    GNxRemoteDebugger->writeParameter(NxU32(MaterialCount), static_cast<NpScene*>(this), create, "Number of materials", SCENE_DETAILS);
}

// 82958218 829583e8
void NpSceneImpl::Counter::Increase(NpSceneImpl& scene, const char* name, const char* maximumName)
{
    if (++Value.current > Value.maximum)
    {
        Value.maximum = Value.current;
        GNxRemoteDebugger->writeParameter(NxU32(Value.maximum), &scene.ActorCounter, false, maximumName, SCENE_DETAILS);
    }
    GNxRemoteDebugger->writeParameter(NxU32(Value.current), &scene.ActorCounter, false, name, SCENE_DETAILS);
}

void NpSceneImpl::Counter::Decrease(NpSceneImpl& scene, const char* name)
{
    --Value.current;
    GNxRemoteDebugger->writeParameter(NxU32(Value.current), &scene.ActorCounter, false, name, SCENE_DETAILS);
}

// 8295a478
bool NpSceneImpl::isWritable()
{
    const NpWriteScope scope(Lock);
    return static_cast<bool>(scope);
}

// 8295bd88
void NpSceneImpl::simulate(NxReal elapsedTime)
{
    if (!(elapsedTime >= 0.0f))
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x72b, nullptr, "Scene::simulate: The elapsed time must be non-negative!");
        return;
    }
    if (Simulating)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x72c, nullptr,
                      "Scene::simulate: Simulation is still processing last simulate call, you should call fetchResults()!");
        return;
    }
    resetPollForWork();
    ElapsedTime = elapsedTime;
    ++FrameStamp;
    GNxRemoteDebugger->writeParameter(ElapsedTime, static_cast<NpScene*>(this), false, "Time step", SCENE_DETAILS);
    GNxRemoteDebugger->writeParameter(NxU32(FrameStamp), static_cast<NpScene*>(this), false, "Simulate counter", SCENE_DETAILS);
    Simulating = true;
    if (Desc.flags & NX_SF_SIMULATE_SEPARATE_THREAD)
        SimulationStart.Set();
    else
        RunSimulation();
}

void NpSceneImpl::RunSimulation()
{
    const bool isAlone = !(Desc.flags & NX_SF_DISABLE_SCENE_MUTEX);
    if (isAlone)
        GNpPhysicsSDK->SimulationLock.Lock();
    Lock->Lock();
    NxReal step;
    if (Desc.timeStepMethod == NX_TIMESTEP_VARIABLE)
    {
        step = ElapsedTime;
        SubStepCount = 1;
    }
    else
    {
        step = Desc.maxTimestep;
        const NxReal time = ElapsedTime + TimeLeft;
        // a little more, so that a time of whole steps does not lose one.
        SubStepCount = std::min(static_cast<u32>(1.0f / step * time + 1e-6f), Desc.maxIter);
        TimeLeft = time - SubStepCount * step;
        if (step < TimeLeft)
            TimeLeft = step;
    }
    Core->SetTiming(step);
    Core->Simulate(SubStepCount);
    Lock->Unlock();
    if (isAlone)
        GNpPhysicsSDK->SimulationLock.Unlock();
    SimulationDone.Set();
}

// 8295a4d8
bool NpSceneImpl::checkResults(u32 status, bool block)
{
    if (!(status & ALL_RESULTS_READY))
        return false;
    if (!block)
        return SimulationDone.IsSet();
    SimulationDone.Wait();
    return true;
}

// 82962e58
bool NpSceneImpl::fetchResults(u32 status, bool block, u32* errorState)
{
    if (!Simulating)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x7f1, nullptr, "Scene::fetchResults: simulate() was not called or aborted");
        return false;
    }
    if (!checkResults(status, block))
        return false;

    for (const JointBreakEvent* event = Core->JointBreaks; event; event = event->next)
        if (event->joint)
            HandleJointBreak(*event);
    Core->DeliverEvents();
    Core->FetchResults(errorState);
    ReportActivityChanges();
    if (Desc.flags & NX_SF_ENABLE_ACTIVETRANSFORMS)
        Core->CollectActiveTransforms();
    Simulating = false;
    SimulationDone.Reset();
    if (GNxRemoteDebugger->isConnected())
    {
        WriteFrameToDebugger();
        UpdatePickedActor();
        WriteContacts();
        GNxRemoteDebugger->frameBreak();
    }
    if (!Desc.customScheduler)
        Scheduler.Finish();
    return true;
}

// 8295a560: the console also sets a flag that makes the calls of the game from here fail.
void NpSceneImpl::HandleJointBreak(const JointBreakEvent& event)
{
    NpJoint* api = event.joint->GetApiJoint();
    if (!Desc.userNotify || !Desc.userNotify->onJointBreak(event.force, *dynamic_cast<NxJoint*>(api)))
    {
        if (event.joint)
            event.joint->Break();
        return;
    }
    resetJointIterator();
    if (!event.joint)
        return;
    Core->RemoveJoint(event.joint);
    delete api;
    JointCounter.Decrease(*this, "Number of joints");
}

// 82960850: the game gets each actor once.
void NpSceneImpl::ReportActivityChanges()
{
    const bool isConnected = GNxRemoteDebugger->isConnected();
    if (Desc.userNotify || isConnected)
    {
        const auto report = [&](CoreArray<NxActor*>& changed, bool sleeps)
        {
            std::vector<NxActor*> actors(changed.begin(), changed.begin() + changed.Size());
            std::sort(actors.begin(), actors.end());
            actors.erase(std::unique(actors.begin(), actors.end()), actors.end());
            if (actors.empty())
                return;
            const u32 count = static_cast<u32>(actors.size());
            if (Desc.userNotify)
            {
                if (sleeps)
                    Desc.userNotify->onSleep(actors.data(), count);
                else
                    Desc.userNotify->onWake(actors.data(), count);
            }
            if (isConnected)
                for (NxActor* actor : actors)
                    GNxRemoteDebugger->writeParameter(sleeps, actor, false, "Sleeping", NX_DBG_EVENTMASK_DYNAMICS);
        };
        report(Core->SleepingActors, true);
        report(Core->WokenActors, false);
    }
    Core->ForgetActivityChanges();
}

void NpSceneImpl::WriteShapeBounds(NxActor& actor)
{
    NxShape* const* shapes = actor.getShapes();
    for (u32 i = 0; i < actor.getNbShapes(); ++i)
    {
        NxBounds3 bounds;
        shapes[i]->getWorldBounds(bounds);
        void* handle = shapes[i]->GetSimulationShape()->GetNpShape()->BoundsHandle();
        GNxRemoteDebugger->writeParameter((bounds.min + bounds.max) * 0.5f, handle, false, "Center", NX_DBG_EVENTMASK_BOUNDS);
        GNxRemoteDebugger->writeParameter((bounds.max - bounds.min) * 0.5f, handle, false, "Extent", NX_DBG_EVENTMASK_BOUNDS);
    }
}

void NpSceneImpl::WriteWheelContact(NxShape& shape)
{
    const auto* wheel = dynamic_cast<const NxWheelShape*>(&shape);
    if (!wheel)
        return;
    NpShape* handle = shape.GetSimulationShape()->GetNpShape();
    NxWheelContactData contact;
    const bool touches = wheel->getContact(contact) != nullptr;
    GNxRemoteDebugger->writeParameter(touches, handle, false, "Contact", NX_DBG_EVENTMASK_OBJECTS);
    if (!touches)
        return;
    GNxRemoteDebugger->writeParameter(contact.contactPoint, handle, false, "Contact point", NX_DBG_EVENTMASK_OBJECTS);
    GNxRemoteDebugger->writeParameter(contact.contactNormal, handle, false, "Contact normal", NX_DBG_EVENTMASK_OBJECTS);
}

void NpSceneImpl::WriteFrameToDebugger()
{
    NxRemoteDebugger& debugger = *GNxRemoteDebugger;
    for (NxActor* actor : Actors)
    {
        if (actor->isSleeping())
            continue;
        debugger.writeParameter(actor->getGlobalPose(), actor, false, "Frame", NX_DBG_EVENTMASK_OBJECTS);
        WriteShapeBounds(*actor);
        debugger.writeParameter(actor->getLinearVelocity(), actor, false, "Velocity", NX_DBG_EVENTMASK_DYNAMICS);
        debugger.writeParameter(actor->getAngularVelocity(), actor, false, "Angular velocity", NX_DBG_EVENTMASK_DYNAMICS);
        debugger.writeParameter(actor->getCMassGlobalPosition(), actor, false, "World space center of mass", NX_DBG_EVENTMASK_DYNAMICS);
        for (u32 i = 0; i < actor->getNbShapes(); ++i)
            WriteWheelContact(*actor->getShapes()[i]);
    }
}

// the user of the debugger drags actors with the mouse: a joint holds the actor to an anchor that follows.
void NpSceneImpl::UpdatePickedActor()
{
    auto* picked = static_cast<NxActor*>(GNxRemoteDebugger->getPickedObject());
    if (picked && (picked->getScene() != this || picked == PickAnchor))
        picked = nullptr;
    const NxVec3 point = GNxRemoteDebugger->getPickPoint();
    if (picked != PickedActor)
    {
        PickedActor = picked;
        if (PickJoint)
            releaseJoint(*PickJoint);
        PickJoint = nullptr;
        if (PickAnchor)
            releaseActor(*PickAnchor);
        PickAnchor = nullptr;
        if (picked && picked->isDynamic())
            PickActor(picked, point);
    }
    if (PickAnchor)
        PickAnchor->moveGlobalPosition(point);
}

void NpSceneImpl::PickActor(NxActor* actor, const NxVec3& point)
{
    NxBodyDesc body;
    body.massSpaceInertia = {1.0f, 1.0f, 1.0f};
    body.mass = 1.0f;
    body.flags |= NX_BF_KINEMATIC;
    NxSphereShapeDesc shape;
    shape.radius = 0.1f;
    shape.shapeFlags |= NX_SF_DISABLE_COLLISION;
    NxActorDesc anchor;
    anchor.body = &body;
    anchor.shapes.PushBack(&shape);
    PickAnchor = createActor(anchor);
    if (!PickAnchor)
        return;
    PickAnchor->setName("Debugger pick anchor");

    NxDistanceJointDesc joint;
    joint.actor[0] = PickAnchor;
    joint.actor[1] = actor;
    for (int i = 0; i < 2; ++i)
    {
        const NxMat34 pose = joint.actor[i]->getGlobalPose();
        joint.localAnchor[i] = RotateBack(pose.M, point - pose.t);
    }
    joint.flags |= NX_DJF_MAX_DISTANCE_ENABLED | NX_DJF_SPRING_ENABLED;
    joint.spring.spring = actor->getMass() * 100.0f;
    joint.spring.damper = actor->getMass() * 2.0f;
    PickJoint = createJoint(joint);
    if (PickJoint)
        PickJoint->setName("Debugger pick joint");
}

// 8298cd18 with the loop around it
void NpSceneImpl::WriteContacts()
{
    const u32 previousCount = ContactCount;
    ContactCount = 0;
    if (GNxRemoteDebugger->isConnected() && GNxRemoteDebugger->getMask() & NX_DBG_EVENTMASK_CONTACTS)
        Core->Contacts->ReportPoints(*this);
    for (u32 i = ContactCount; i < previousCount; ++i)
    {
        GNxRemoteDebugger->removeObject(&ContactEntries[i], NX_DBG_EVENTMASK_CONTACTS);
        ContactEntries[i].Shapes[0] = nullptr;
    }
}

void NpSceneImpl::OnContactPoints(const ContactPointReport* points, u32 count)
{
    NxRemoteDebugger& debugger = *GNxRemoteDebugger;
    constexpr u32 mask = NX_DBG_EVENTMASK_CONTACTS;
    for (const ContactPointReport* point = points; point != points + count; ++point)
    {
        if (!point->Shapes[0] || !point->Shapes[1])
            continue;
        if (ContactCount == ContactEntries.size())
            ContactEntries.emplace_back();
        ContactEntry& entry = ContactEntries[ContactCount];
        const bool isNew = !entry.Shapes[0];
        if (isNew)
            debugger.createObject(&entry, NX_DBG_OBJECTTYPE_CONTACT, "Contact", mask);
        else
            for (int i = 0; i < 2; ++i)
                if (entry.Shapes[i] != point->Shapes[i])
                    debugger.removeChild(entry.Shapes[i], &entry, mask);
        for (int i = 0; i < 2; ++i)
            if (isNew || entry.Shapes[i] != point->Shapes[i])
                debugger.addChild(point->Shapes[i], &entry, mask);
        debugger.writeParameter(point->Point, &entry, isNew, "Point", mask);
        debugger.writeParameter(point->Normal, &entry, isNew, "Axis", mask);
        debugger.writeParameter(static_cast<const void*>(point->Shapes[0]), &entry, isNew, "Shape 1", mask);
        debugger.writeParameter(static_cast<const void*>(point->Shapes[1]), &entry, isNew, "Shape 2", mask);
        debugger.writeParameter(point->Separation, &entry, isNew, "Separation", mask);
        entry.Shapes[0] = point->Shapes[0];
        entry.Shapes[1] = point->Shapes[1];
        ++ContactCount;
    }
}

void NpSceneImpl::OnTriggers(const TriggerReport* triggers, u32 count)
{
    for (const TriggerReport* trigger = triggers; trigger != triggers + count; ++trigger)
    {
        if (trigger->Status & 1)
            GNxRemoteDebugger->addChild(trigger->Trigger->TriggerHandle(), trigger->Other, NX_DBG_EVENTMASK_TRIGGERS);
        else if (trigger->Status & 2)
            GNxRemoteDebugger->removeChild(trigger->Trigger->TriggerHandle(), trigger->Other, NX_DBG_EVENTMASK_TRIGGERS);
    }
}

// 8295bb80
void NpSceneImpl::Visualize()
{
    Drawing.Clear();
    if (GNxParameters->getParameter(NX_VISUALIZATION_SCALE) == 0.0f)
        return;
    for (NxActor* actor : Actors)
        static_cast<NpActorImpl*>(actor)->Core.Visualize(Drawing);
    const NxReal axisScale = GNxParameters->getParameter(NX_VISUALIZE_WORLD_AXES);
    if (axisScale != 0.0f)
    {
        static constexpr NxU32 colors[3] = {0xffff0000, 0xff00ff00, 0xff0000ff};
        Drawing.AddBasis({0.0f, 0.0f, 0.0f}, NxMat33(), {1.0f, 1.0f, 1.0f}, axisScale, colors);
    }
    for (const JointSim* joint = Core->Joints; joint; joint = joint->Next)
    {
        // the console leaves at the first hidden joint, without the rest and the cloths.
        if (!(joint->GetJointFlags() & NX_JF_VISUALIZATION))
            return;
        joint->GetApiJoint()->Visualize(Drawing);
    }
    // 8296e960
    for (NxCloth* cloth : Cloths)
        static_cast<NpCloth*>(cloth)->GetCore()->Visualize(Drawing);
}

// 82960740
const NxDebugRenderable* NpSceneImpl::getDebugRenderable()
{
    const NpWriteScope scope(Lock);
    if (!scope)
    {
        NxReportError(NXE_INVALID_OPERATION, SCENE_FILE, 0x5a2, nullptr, NX_WRITE_LOCK_MESSAGE, "NpScene::getDebugRenderable");
        return nullptr;
    }
    Visualize();
    NxDebugRenderable& core = Core->Drawing;
    Drawing.Append({core.Points.Size(), core.Lines.Size(), core.Triangles.Size(), core.Points.begin(), core.Lines.begin(),
                    core.Triangles.begin()});
    return &Drawing;
}

// 82959950: this build collects no profile.
const void* NpSceneImpl::readProfileData(bool)
{
    const NpWriteScope scope(Lock);
    if (!scope)
        NxReportError(NXE_INVALID_OPERATION, SCENE_FILE, 0x5b1, nullptr, NX_WRITE_LOCK_MESSAGE, "NpScene::readProfileData");
    return nullptr;
}

// 8295b140
u32 NpSceneImpl::pollForWork(u32 waitType)
{
    if (waitType > NP_WAIT_SIMULATION)
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0xb56, nullptr, "pollForWork() called with an invalid wait type");
    else if (Desc.customScheduler)
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0xb61, nullptr, "pollForWork() called with a custom scheduler set");
    else
        return Scheduler.PollForWork(waitType);
    return NP_NO_WORK;
}

// 8295b250
void NpSceneImpl::resetPollForWork()
{
    if (!Desc.customScheduler)
        Scheduler.Reset();
}

// 8295b1c8
u32 NpSceneImpl::pollForBackgroundWork(u32 waitType)
{
    if (waitType > NP_WAIT_SIMULATION)
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0xb6d, nullptr, "pollForBackgroundWork() called with an invalid wait type");
    else if (Desc.customScheduler)
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0xb7a, nullptr, "pollForBackgroundWork() called with a custom scheduler set");
    else
        return Scheduler.PollForBackgroundWork(waitType);
    return NP_NO_WORK;
}
