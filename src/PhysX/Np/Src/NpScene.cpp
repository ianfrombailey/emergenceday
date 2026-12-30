// making a scene, and what is in it.
#include "NpSceneImpl.h"

#include "Body.h"
#include "Joints.h"
#include "NpActorImpl.h"
#include "NpCloth.h"
#include "NpClothMesh.h"
#include "NpJoints.h"
#include "NpMaterial.h"
#include "NpSceneFile.h"
#include "NpSpringAndDamperEffector.h"
#include "NxContactReport.h"
#include "Scene.h"
#include "ShapeSim.h"
#include "SpringAndDamperEffector.h"

#include <algorithm>
#include <type_traits>

namespace
{
constexpr u32 GROUP_COUNT = 32;
constexpr u16 NO_ACTOR_GROUP = 0xffff;
constexpr u32 MAX_RESERVED_ACTORS = 10000;
constexpr u32 SCENE_DETAILS = NX_DBG_EVENTMASK_OBJECT_DETAILS;

class WorkerThread final : public NpThread
{
public:
    WorkerThread(NpDefaultScheduler& scheduler, bool background) : Scheduler(scheduler), IsBackground(background) {}

protected:
    // 82970dc8: the console also gives the thread its processor.
    void Run() override
    {
        for (;;)
        {
            const NpPollResult result = IsBackground ? Scheduler.PollForBackgroundWork(NP_WAIT_SHUTDOWN) : Scheduler.PollForWork(NP_WAIT_SHUTDOWN);
            if (ShouldStop() && result != NP_WORK_DONE)
                return;
        }
    }

private:
    NpDefaultScheduler& Scheduler;
    bool IsBackground;
};

// 82973890
class SceneThread final : public NpThread
{
public:
    SceneThread(NpEvent& start, NpSceneImpl& scene) : Start(start), Scene(scene) {}

protected:
    // 829738d0
    void Run() override
    {
        for (;;)
        {
            Start.Wait();
            Start.Reset();
            if (ShouldStop())
                return;
            Scene.RunSimulation();
        }
    }

private:
    NpEvent& Start;
    NpSceneImpl& Scene;
};

ShapeSim* GetRootShape(const NxActor& actor)
{
    Shape* const root = static_cast<const NpActorImpl&>(actor).Core.RootShape;
    return root ? root->GetSim() : nullptr;
}
ShapeSim* GetShapeSim(const NxShape& shape)
{
    Shape* const simulated = shape.GetSimulationShape();
    return simulated ? simulated->GetSim() : nullptr;
}

Body* GetSimulatedBody(const NxActor& actor)
{
    BodyCore* body = actor.GetBody();
    return body ? body->GetSimulationBody() : nullptr;
}
}

Shape* NpSceneImpl::CoreBridge::CreateShape(const ShapeCoreDesc& desc)
{
    ShapeSim* shape = Owner.Core->CreateShape(desc);
    return shape ? shape->GetShape() : nullptr;
}

BodyCore* NpSceneImpl::CoreBridge::CreateBody(const BodyCoreDesc& desc) { return Owner.Core->CreateBody(desc, nullptr); }
void NpSceneImpl::CoreBridge::UseMaterial(u16 material) { Owner.Core->GetMaterialRecord(material); }

NpSceneImpl::NpSceneImpl() : OwnLock(new NpSceneLock), OwnSecondLock(new NpSceneLock)
{
    Api = this;
    Lock = OwnLock.get();
    SecondLock = OwnSecondLock.get();
    CreateDebuggerObjects();
}

void NpSceneImpl::AttachCore(Scene* core)
{
    Core.reset(core);
    new NpMaterial(core->GetMaterialRecord(0), 0, this);
}

NpSceneImpl::~NpSceneImpl()
{
    StopWorkerThreads();
    if (Core)
    {
        for (JointSim* list : {Core->Joints, Core->BrokenJoints})
        {
            while (list)
            {
                JointSim* joint = list;
                list = joint->Next;
                delete joint->GetApiJoint();
            }
        }
    }
    for (NxActor* actor : Actors)
        delete actor;
    if (Core)
    {
        for (Effector* effector = Core->Effectors; effector;)
        {
            Effector* next = effector->Next;
            delete static_cast<NpSpringAndDamperEffector*>(effector->GetApiObject());
            effector = next;
        }
        NxMaterial* materials[32];
        u32 cursor = 0;
        while (const u32 count = Core->GetMaterialArray(materials, 32, cursor))
        {
            for (u32 i = 0; i < count; ++i)
            {
                auto* material = static_cast<NpMaterial*>(materials[i]);
                Core->ReleaseMaterial(material->GetCore());
                delete material;
                --MaterialCount;
            }
        }
    }
    Core.reset();
    StopSimulationThread();
    GNxRemoteDebugger->removeObject(static_cast<NpScene*>(this), NX_DBG_EVENTMASK_OBJECTS);
    GNxRemoteDebugger->removeObject(&ActorCounter, SCENE_DETAILS);
}

void NpSceneImpl::CreatePlane(const NxVec3& normal, NxReal d)
{
    NxPlaneShapeDesc shape;
    shape.normal = normal;
    shape.d = d;
    NxActorDesc actor;
    actor.shapes.PushBack(&shape);
    createActor(actor);
}

void NpSceneImpl::LoadFromDesc(const NxSceneDesc& desc)
{
    Desc = desc;
    HasLimits = desc.limits != nullptr;
    if (HasLimits)
    {
        Actors.Reserve(std::min(desc.limits->maxNbActors, MAX_RESERVED_ACTORS));
        Limits = *desc.limits;
    }
    userData = desc.userData;
    if (desc.groundPlane)
        CreatePlane(NxVec3(0.0f, 1.0f, 0.0f), 0.0f);
    if (desc.boundsPlanes && desc.maxBounds)
    {
        // 82958648: the planes look into the box.
        const NxVec3& min = desc.maxBounds->min;
        const NxVec3& max = desc.maxBounds->max;
        CreatePlane(NxVec3(-1.0f, 0.0f, 0.0f), -max.x);
        CreatePlane(NxVec3(1.0f, 0.0f, 0.0f), min.x);
        CreatePlane(NxVec3(0.0f, -1.0f, 0.0f), -max.y);
        CreatePlane(NxVec3(0.0f, 1.0f, 0.0f), min.y);
        CreatePlane(NxVec3(0.0f, 0.0f, -1.0f), -max.z);
        CreatePlane(NxVec3(0.0f, 0.0f, 1.0f), min.z);
    }
    TimeLeft = 0.0f;
    if (desc.flags & NX_SF_SIMULATE_SEPARATE_THREAD)
        StartSimulationThread();
    else
        StopSimulationThread();
    CreateWorkerThreads(desc.internalThreadCount, desc.backgroundThreadCount);
    GNxRemoteDebugger->writeParameter(desc.gravity, static_cast<NpScene*>(this), false, "Gravity", SCENE_DETAILS);
}

void NpSceneImpl::StartSimulationThread()
{
    if (SimulationThread)
        return;
    SimulationThread.reset(new SceneThread(SimulationStart, *this));
    SimulationThread->Start();
}

void NpSceneImpl::StopSimulationThread()
{
    if (!SimulationThread)
        return;
    SimulationThread->RequestStop();
    SimulationStart.Set();
    SimulationThread->Wait();
    SimulationThread.reset();
}

void NpSceneImpl::CreateWorkerThreads(u32 count, u32 backgroundCount)
{
    const auto create = [&](u32 number, NxArray<NpThread*>& threads, bool background)
    {
        for (u32 i = 0; i < number; ++i)
        {
            auto* thread = new WorkerThread(Scheduler, background);
            threads.PushBack(thread);
            thread->Start();
        }
    };
    create(count, WorkerThreads, false);
    create(backgroundCount, BackgroundThreads, true);
}

// 8295bf28
void NpSceneImpl::shutdownWorkerThreads()
{
    if (Desc.customScheduler)
        return;
    for (NpThread* thread : WorkerThreads)
        thread->RequestStop();
    for (NpThread* thread : BackgroundThreads)
        thread->RequestStop();
    Scheduler.Shutdown();
}

void NpSceneImpl::StopWorkerThreads()
{
    shutdownWorkerThreads();
    for (NxArray<NpThread*>* threads : {&WorkerThreads, &BackgroundThreads})
    {
        for (NpThread* thread : *threads)
        {
            thread->Wait();
            delete thread;
        }
        threads->Truncate(0);
    }
}

// 829588c0
bool NpSceneImpl::saveToDesc(NxSceneDesc& desc) const
{
    desc = Desc;
    if (HasLimits)
        desc.limits = const_cast<NxSceneLimits*>(&Limits);
    return true;
}

// 8295ac10
bool NpSceneImpl::isHardware() const { return Core->IsHardware; }
// 8295ac28
u32 NpSceneImpl::getSimType() const { return Core->IsHardware ? NX_SIMULATION_HW : NX_SIMULATION_SW; }

// 829589d8
void NpSceneImpl::setGravity(const NxVec3& gravity)
{
    Locked("NpScene::setGravity", 0x223, [&] {
        Core->SetGravity(gravity);
        Desc.gravity = gravity;
        GNxRemoteDebugger->writeParameter(gravity, static_cast<NpScene*>(this), false, "Gravity", SCENE_DETAILS);
    });
}

// 82958af8
void NpSceneImpl::getGravity(NxVec3& gravity) const { gravity = Desc.gravity; }

// 8295c160
NxActor* NpSceneImpl::createActor(const NxActorDesc& desc)
{
    NxActor* result = nullptr;
    Locked("NpScene::createActor", 0x238, [&] {
        if (!desc.isValid())
        {
            const int line = desc.type == NX_ADT_SHAPELESS ? 0x249 : desc.type == NX_ADT_ALLOCATOR ? 0x24d : 0x243;
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, line, nullptr, "Supplied NxActorDesc is not valid. createActor returns NULL.");
            return;
        }
        if (desc.compartment)
        {
            // no hardware scenes in this version.
            if (reinterpret_cast<uintptr_t>(desc.compartment) >= 2)
                NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x255, nullptr, "managedHwSceneIndex <= 1 must hold for this release.");
            return;
        }
        auto* actor = new NpActorImpl(&Bridge);
        if (!actor->LoadFromDesc(desc))
        {
            delete actor;
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x267, nullptr, "Actor Initialisation failed: returned NULL.");
            return;
        }
        Actors.PushBack(actor);
        if (GNxRemoteDebugger->isConnected())
            WriteShapeBounds(*actor);
        actor->Lock = Lock;
        ActorCounter.Increase(*this, "Number of actors", "Max actors");
        if (desc.body)
            DynamicActorCounter.Increase(*this, "Number of dynamic actors", "Max dynamic actors");
        result = actor;
    });
    return result;
}

// 8295d8d8
void NpSceneImpl::releaseActor(NxActor& actor)
{
    Locked("NpScene::releaseActor", 0x297, [&] {
        for (u32 i = 0; i < Actors.Size(); ++i)
        {
            if (Actors[i] != &actor)
                continue;
            Actors[i] = Actors[Actors.Size() - 1];
            Actors.Truncate(Actors.Size() - 1);
            if (actor.GetBody())
                DynamicActorCounter.Decrease(*this, "Number of dynamic actors");
            ActorCounter.Decrease(*this, "Number of actors");
            delete &actor;
            return;
        }
        NxReportError(NXE_INVALID_OPERATION, SCENE_FILE, 0x2be, nullptr, "Scene::releaseActor: double deletion detected!");
    });
}

template<class T, class = void>
struct HasDetails : std::false_type {};
template<class T>
struct HasDetails<T, std::void_t<decltype(std::declval<T&>().WriteDetails(true))>> : std::true_type {};

// the two halves of a joint. the console has this for each type inside of 8295da70.
template<class NpJointType, class CoreJointType, class Desc>
static NpJointType* MakeJoint(NpSceneImpl* api, Scene& core, const NxJointDesc& base)
{
    const Desc& desc = static_cast<const Desc&>(base);
    auto* joint = new NpJointType(desc.userData, api);
    JointCoreDesc coreDesc = NpJoint::MakeCoreDesc(desc);
    coreDesc.apiJoint = joint;
    CoreJointType* sim;
    if constexpr (std::is_constructible_v<CoreJointType, const JointCoreDesc&>)
        sim = new CoreJointType(coreDesc);
    else
        sim = new CoreJointType(coreDesc, ToCoreDesc(desc));
    core.AddJoint(sim);
    joint->SetCore(sim);
    if constexpr (HasDetails<NpJointType>::value)
        joint->WriteDetails(true);
    return joint;
}

// 8295da70
NxJoint* NpSceneImpl::createJoint(const NxJointDesc& desc)
{
    NxJoint* result = nullptr;
    Locked("NpScene::createJoint", 0x2d9, [&] {
        if (!desc.isValid())
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x2da, nullptr, "NpScene::createJoint: desc.isValid() fails!");
            return;
        }
        if (desc.actor[0] && desc.actor[1] && desc.actor[0]->getScene() != desc.actor[1]->getScene())
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x2e1, nullptr,
                          "NpScene::createJoint: hardware and software actors may not be jointed together!");
            return;
        }
        if (!(desc.actor[0] && desc.actor[0]->GetBody()) && !(desc.actor[1] && desc.actor[1]->GetBody()))
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x2e5, nullptr,
                          "NpScene::createJoint: at least one of the two actors must be dynamic!");
            return;
        }

        const auto add = [&](auto* joint)
        {
            joint->MirrorDesc(desc);
            joint->Lock = Lock;
            result = joint;
        };
        switch (desc.type)
        {
        case NX_JOINT_PRISMATIC: add(MakeJoint<NpPrismaticJoint, PrismaticJoint, NxPrismaticJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_REVOLUTE: add(MakeJoint<NpRevoluteJoint, RevoluteJoint, NxRevoluteJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_CYLINDRICAL: add(MakeJoint<NpCylindricalJoint, CylindricalJoint, NxCylindricalJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_SPHERICAL: add(MakeJoint<NpSphericalJoint, SphericalJoint, NxSphericalJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_POINT_ON_LINE: add(MakeJoint<NpPointOnLineJoint, PointOnLineJoint, NxPointOnLineJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_POINT_IN_PLANE: add(MakeJoint<NpPointInPlaneJoint, PointInPlaneJoint, NxPointInPlaneJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_DISTANCE: add(MakeJoint<NpDistanceJoint, DistanceJoint, NxDistanceJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_PULLEY: add(MakeJoint<NpPulleyJoint, PulleyJoint, NxPulleyJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_FIXED: add(MakeJoint<NpFixedJoint, FixedJoint, NxFixedJointDesc>(this, *Core, desc)); break;
        case NX_JOINT_D6: add(MakeJoint<NpD6Joint, D6Joint, NxD6JointDesc>(this, *Core, desc)); break;
        default: return;
        }
        resetJointIterator();
        JointCounter.Increase(*this, "Number of joints", "Max joints");
    });
    return result;
}

// 82958b20
void NpSceneImpl::releaseJoint(NxJoint& joint)
{
    Locked("NpScene::releaseJoint", 0x44e, [&] {
        auto* api = dynamic_cast<NpJoint*>(&joint);
        Core->RemoveJoint(static_cast<JointSim*>(api->Core));
        delete api;
        JointCounter.Decrease(*this, "Number of joints");
        resetJointIterator();
    });
}

// 82958c50
NxSpringAndDamperEffector* NpSceneImpl::createSpringAndDamperEffector(const NxSpringAndDamperEffectorDesc& desc)
{
    NxSpringAndDamperEffector* result = nullptr;
    Locked("NpScene::createSpringAndDamperEffector", 0x45e, [&] {
        SpringAndDamperEffector* core = Core->CreateEffector();
        if (!core)
            return;
        auto* effector = new NpSpringAndDamperEffector(core);
        core->SetApiObject(effector);
        resetEffectorIterator();
        core->SetLinearSpring(desc.springDistCompressSaturate, desc.springDistRelaxed, desc.springDistStretchSaturate,
                              desc.springMaxCompressForce, desc.springMaxStretchForce);
        core->SetLinearDamper(desc.damperVelCompressSaturate, desc.damperVelStretchSaturate, desc.damperMaxCompressForce,
                              desc.damperMaxStretchForce);
        effector->Lock = Lock;
        effector->SecondLock = SecondLock;
        effector->setBodies(desc.body1, desc.pos1, desc.body2, desc.pos2);
        result = effector;
    });
    return result;
}

// 82958ea8
void NpSceneImpl::releaseEffector(NxSpringAndDamperEffector& effector)
{
    Locked("NpScene::releaseEffector", 0x484, [&] {
        Core->RemoveEffector(static_cast<NpSpringAndDamperEffector&>(effector).GetCore());
        delete &effector;
        resetEffectorIterator();
    });
}

// 82960c50
NxMaterial* NpSceneImpl::createMaterial(const NxMaterialDesc& desc)
{
    NxMaterial* result = nullptr;
    Locked("NpScene::createMaterial", 0x94e, [&] {
        if (!desc.isValid())
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x94f, nullptr, "Scene::createMaterial: The material is not valid!");
            return;
        }
        u16 index;
        MaterialRecord* record = Core->CreateMaterial(desc, index);
        if (!record)
            return;
        result = new NpMaterial(record, index, this);
        ++MaterialCount;
        WriteMaterialCount();
    });
    return result;
}

// 8295a898: the default material stays.
void NpSceneImpl::releaseMaterial(NxMaterial& material)
{
    Locked("NpScene::releaseMaterial", 0x968, [&] {
        auto& api = static_cast<NpMaterial&>(material);
        if (api.getMaterialIndex() == 0)
            return;
        Core->ReleaseMaterial(api.GetCore());
        delete &api;
        --MaterialCount;
        WriteMaterialCount();
    });
}

// 82958fc0
void NpSceneImpl::setActorPairFlags(NxActor& actorA, NxActor& actorB, u32 flags)
{
    Locked("NpScene::setActorPairFlags", 0x48e, [&] {
        if (&actorA == &actorB)
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x491, nullptr,
                          "Scene::setActorPairFlags: The two actor references must not reference the same actor.");
            return;
        }
        ShapeSim* a = GetRootShape(actorA);
        ShapeSim* b = GetRootShape(actorB);
        if (!a || !b)
            return;
        if (a->OwnerScene != b->OwnerScene)
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4a0, nullptr, "Scene::setActorPairFlags: Actors must be in same (managed) scene.");
        else if (a->OwnerScene == Core.get())
            Core->SetShapePairFlags(a, b, flags);
    });
}

// 82959170
u32 NpSceneImpl::getActorPairFlags(NxActor& actorA, NxActor& actorB) const
{
    if (&actorA == &actorB)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4ad, nullptr,
                      "Scene::getActorPairFlags: The two actor references must not reference the same actor.");
        return 0;
    }
    const ShapeSim* a = GetRootShape(actorA);
    const ShapeSim* b = GetRootShape(actorB);
    if (!a || !b)
        return 0;
    if (a->OwnerScene != b->OwnerScene)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4bb, nullptr, "Scene::getActorPairFlags: Actors must be in same (managed) scene.");
        return 0;
    }
    return a->OwnerScene == Core.get() ? Core->GetShapePairFlags(a, b) : 0;
}

// 82959268
void NpSceneImpl::setShapePairFlags(NxShape& shapeA, NxShape& shapeB, u32 flags)
{
    Locked("NpScene::setShapePairFlags", 0x4c5, [&] {
        if (flags & ~u32(NX_IGNORE_PAIR))
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4c7, nullptr,
                          "Scene::setShapePairFlags: The only permitted flag here is NX_IGNORE_PAIR. Please activate NX_NOTIFY messages at the "
                          "actor pair level (setActorPairFlags()).");
            return;
        }
        if (&shapeA == &shapeB)
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4c8, nullptr,
                          "Scene::setShapePairFlags: The two shape references must not reference the same shape.");
            return;
        }
        ShapeSim* a = GetShapeSim(shapeA);
        ShapeSim* b = GetShapeSim(shapeB);
        if (a->OwnerScene != b->OwnerScene)
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4d0, nullptr, "Scene::setShapePairFlags: Actors must be in same (managed) scene.");
        else if (a->OwnerScene == Core.get())
            Core->SetShapePairFlags(a, b, flags);
    });
}

// 82959430
u32 NpSceneImpl::getShapePairFlags(NxShape& shapeA, NxShape& shapeB) const
{
    if (&shapeA == &shapeB)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4db, nullptr,
                      "Scene::getShapePairFlags: The two shape references must not reference the same shape.");
        return 0;
    }
    const ShapeSim* a = GetShapeSim(shapeA);
    const ShapeSim* b = GetShapeSim(shapeB);
    if (a->OwnerScene != b->OwnerScene)
    {
        NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x4e3, nullptr, "Scene::getShapePairFlags: Actors must be in same (managed) scene.");
        return 0;
    }
    return a->OwnerScene == Core.get() ? Core->GetShapePairFlags(a, b) : 0;
}

// 82959510
u32 NpSceneImpl::getNbPairs() const { return Core->GetShapePairFlagCount(); }

// 82959528
u32 NpSceneImpl::getPairFlagArray(NxPairFlag* pairs, u32 count) const
{
    NxArray<ShapePairFlag> found;
    found.Reserve(count);
    const u32 written = Core->GetShapePairFlagArray(found.begin(), count);
    for (u32 i = 0; i < written; ++i)
    {
        const ShapePairFlag& pair = found.begin()[i];
        pairs[i].flags = pair.Flags;
        for (int k = 0; k < 2; ++k)
        {
            if (pair.Flags & NxPairFlag::IS_ACTOR_PAIR)
                pairs[i].objects[k] = pair.Shapes[k]->ApiActor;
            else
                pairs[i].objects[k] = pair.Shapes[k]->ApiShape;
        }
    }
    return written;
}

// 8295aa70
void NpSceneImpl::setGroupCollisionFlag(u16 group1, u16 group2, bool enable)
{
    Locked("NpScene::setGroupCollisionFlag", 0x99e, [&] {
        if (group1 < GROUP_COUNT && group2 < GROUP_COUNT)
            Core->SetGroupCollisionFlag(group1, group2, enable);
        else
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x99f, nullptr,
                          "Scene::setGroupCollisionFlag: invalid params! Group must be <= 31!");
    });
}

// 8295ab90
bool NpSceneImpl::getGroupCollisionFlag(u16 group1, u16 group2) const
{
    if (group1 < GROUP_COUNT && group2 < GROUP_COUNT)
        return Core->GetGroupCollisionFlag(group1, group2);
    NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x9a7, nullptr, "Scene::getGroupCollisionFlag: invalid params! Group must be <= 31!");
    return false;
}

// 8295ac70
void NpSceneImpl::setActorGroupPairFlags(u16 group1, u16 group2, u32 flags)
{
    Locked("NpScene::setActorGroupPairFlags", 0x9d3, [&] {
        if (group1 != NO_ACTOR_GROUP && group2 != NO_ACTOR_GROUP)
            Core->SetActorGroupPairFlags(group1, group2, flags);
        else
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x9d4, nullptr,
                          "Scene::setGroupCollisionFlag: invalid params! Group must be < 0xffff!");
    });
}

// 8295ad90
u32 NpSceneImpl::getActorGroupPairFlags(u16 group1, u16 group2) const
{
    if (group1 != NO_ACTOR_GROUP && group2 != NO_ACTOR_GROUP)
        return Core->GetActorGroupPairFlags(group1, group2);
    NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0x9dc, nullptr, "Scene::getGroupCollisionFlag: invalid params! Group must be < 0xffff!");
    return 0;
}

// 8295ae18
void NpSceneImpl::setFilterOps(NxFilterOp op0, NxFilterOp op1, NxFilterOp op2)
{
    Locked("NpScene::setFilterOps", 0x9e7, [&] { Core->SetFilterOps(op0, op1, op2); });
}

// 8295aef0
void NpSceneImpl::setFilterBool(bool flag)
{
    Locked("NpScene::setFilterBool", 0x9ee, [&] { Core->SetFilterBool(flag); });
}

// 8295afb8
void NpSceneImpl::setFilterConstant0(const NxGroupsMask& mask)
{
    Locked("NpScene::setFilterConstant0", 0x9f5, [&] { Core->SetFilterConstant0(mask); });
}

// 8295b080
void NpSceneImpl::setFilterConstant1(const NxGroupsMask& mask)
{
    Locked("NpScene::setFilterConstant1", 0x9fc, [&] { Core->SetFilterConstant1(mask); });
}

// 829595e8 8298e518
const NxActiveTransform* NpSceneImpl::getActiveTransforms(u32& count) const
{
    count = static_cast<u32>(Core->ActiveTransforms.Size());
    return count ? &Core->ActiveTransforms[0] : nullptr;
}

// 82959600
u32 NpSceneImpl::getNbStaticShapes() const { return Core->StaticShapeCount; }
// 82959618
u32 NpSceneImpl::getNbDynamicShapes() const { return Core->DynamicShapeCount; }
// 82959630
u32 NpSceneImpl::getTotalNbShapes() const { return Core->ShapeCount; }
// 82959648
u32 NpSceneImpl::getNbJoints() const { return Core->JointCount; }

// 82959660
void NpSceneImpl::resetJointIterator() { NextJoint = Core->Joints; }

// 829596c0
NxJoint* NpSceneImpl::getNextJoint()
{
    const JointSim* joint = NextJoint;
    if (!joint)
        return nullptr;
    NextJoint = joint->Next;
    return dynamic_cast<NxJoint*>(joint->GetApiJoint());
}

// 82959760
u32 NpSceneImpl::getNbEffectors() const { return Core->EffectorCount; }
// 82959778
void NpSceneImpl::resetEffectorIterator() { NextEffector = Core->Effectors; }

// 829597b8
NxSpringAndDamperEffector* NpSceneImpl::getNextEffector()
{
    const Effector* effector = NextEffector;
    if (!effector)
        return nullptr;
    NextEffector = effector->Next;
    return static_cast<NpSpringAndDamperEffector*>(effector->GetApiObject());
}

// 8295b3c8
u32 NpSceneImpl::getBoundForIslandSize(NxActor& actor)
{
    Body* body = GetSimulatedBody(actor);
    return body ? Core->GetIslandSize(body) : 1;
}

// 8295b3f0: a static actor is alone in its island.
u32 NpSceneImpl::getIslandArrayFromActor(NxActor& actor, NxActor** buffer, u32 bufferSize, u32& userIterator)
{
    if (Body* body = GetSimulatedBody(actor))
        return Core->GetIslandActors(body, buffer, bufferSize, userIterator);
    if (bufferSize == 0 || userIterator != 0)
        return 0;
    userIterator = 1;
    buffer[0] = &actor;
    return 1;
}

// 8295a9d8
u32 NpSceneImpl::getMaterialArray(NxMaterial** buffer, u32 bufferSize, u32& userIterator)
{
    return Core->GetMaterialArray(buffer, bufferSize, userIterator);
}

// 8295a9f0
u16 NpSceneImpl::getHighestMaterialIndex() const { return Core->GetHighestMaterialIndex(); }

// 8295aa08
NxMaterial* NpSceneImpl::getMaterialFromIndex(u16 index)
{
    const MaterialRecord* record = Core->GetMaterialRecord(index);
    return record ? record->ApiMaterial : nullptr;
}

// 82959858
void NpSceneImpl::setTiming(NxReal maxTimestep, u32 maxIter, NxTimeStepMethod method)
{
    Locked("NpScene::setTiming", 0x58a, [&] {
        Desc.maxTimestep = maxTimestep;
        Desc.maxIter = maxIter;
        Desc.timeStepMethod = method;
    });
}

// 82959918
void NpSceneImpl::getTiming(NxReal& maxTimestep, u32& maxIter, NxTimeStepMethod& method, u32* numSubSteps) const
{
    maxTimestep = Desc.maxTimestep;
    maxIter = Desc.maxIter;
    method = Desc.timeStepMethod;
    if (numSubSteps)
        *numSubSteps = SubStepCount;
}

// 82959a18
void NpSceneImpl::getStats(NxSceneStats& stats) const
{
    const NpWriteScope scope(Lock);
    if (!scope)
    {
        NxReportError(NXE_INVALID_OPERATION, SCENE_FILE, 0x603, nullptr, NX_WRITE_LOCK_MESSAGE, "NpScene::getStats");
        return;
    }
    Core->GetStatistics(stats);
    stats.actors = ActorCounter.Value;
    stats.dynamicActors = DynamicActorCounter.Value;
    stats.joints = JointCounter.Value;
}

// 82959b08
void NpSceneImpl::getLimits(NxSceneLimits& limits) const { limits = Core->Limits; }

// 82959b28
void NpSceneImpl::setUserNotify(NxUserNotify* callback)
{
    Locked("NpScene::setUserNotify", 0x613, [&] { Desc.userNotify = callback; });
}

// 82959be0
void NpSceneImpl::setUserContactModify(NxUserContactModify* callback)
{
    Locked("NpScene::setUserContactModify", 0x61f, [&] { Desc.userContactModify = Core->ContactModify = callback; });
}

// 82959c90
void NpSceneImpl::setUserTriggerReport(NxUserTriggerReport* callback)
{
    Locked("NpScene::setUserTriggerReport", 0x62b, [&] { Desc.userTriggerReport = Core->TriggerReport = callback; });
}

// 82959d68
void NpSceneImpl::setUserContactReport(NxUserContactReport* callback)
{
    Locked("NpScene::setUserContactReport", 0x63c, [&] { Desc.userContactReport = Core->ContactReport = callback; });
}

// 82963d30
NxCloth* NpSceneImpl::createCloth(const NxClothDesc& desc)
{
    NxCloth* result = nullptr;
    Locked("NpScene::createCloth", 0xaf3, [&] {
        if (!desc.isValid())
        {
            NxReportError(NXE_INVALID_PARAMETER, SCENE_FILE, 0xaf4, nullptr, "Supplied NxClothDesc is not valid. createCloth returns NULL.");
            return;
        }
        // there is no cloth hardware here.
        if (desc.flags & NX_CLF_HARDWARE)
            return;
        ClothCore* core = Core->CreateCloth(desc);
        if (!core)
        {
            Core->ReleaseCloth(nullptr);
            return;
        }
        auto* cloth = new NpCloth(core, this);
        core->SetApiCloth(cloth);
        Cloths.PushBack(cloth);
        cloth->SecondLock = SecondLock;
        cloth->Lock = Lock;
        cloth->setName(desc.name);
        cloth->userData = desc.userData;
        ++static_cast<NpClothMesh*>(desc.clothMesh)->References;
        result = cloth;
    });
    return result;
}

// 82960f68
void NpSceneImpl::releaseCloth(NxCloth& cloth)
{
    Locked("NpScene::releaseCloth", 0xb25, [&] {
        auto* mesh = static_cast<NpClothMesh*>(cloth.getClothMesh());
        if (mesh->References)
            --mesh->References;
        if (!(cloth.getFlags() & NX_CLF_HARDWARE))
            Core->ReleaseCloth(static_cast<NpCloth&>(cloth).GetCore());
        for (u32 i = 0; i < Cloths.Size(); ++i)
        {
            if (Cloths[i] != &cloth)
                continue;
            Cloths[i] = Cloths[Cloths.Size() - 1];
            Cloths.Truncate(Cloths.Size() - 1);
            delete &cloth;
            return;
        }
    });
}

// 8295b268
void NpSceneImpl::lockQueries() { Core->ShapeLock.Lock(); }
// 8295b280
void NpSceneImpl::unlockQueries() { Core->ShapeLock.Unlock(); }
