// the scenes of the physics sdk that belong to a world, the thread that runs them, and what they report.
#include "PortStages.h"
#include "PortCensus.h"
#include "UnPhysicsScene.h"
#include "PortThread.h"

#include "NxContactReport.h"
#include "FoundationSDK.h"
#include "NxCooking.h"
#include "NxJoints.h"
#include "NxDebugRenderable.h"
#include "NxQuickLoad.h"
#include "NxShapes.h"
#include "PortCondition.h"
#include "RemoteDebugger.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnInit.h"
#include "UnLineBatch.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnThreadPool.h"
#include "UnWorld.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>

extern bool (*GNpSettleStep)(); // NpSceneLock.h

NxPhysicsSDK* GNovodexSDK;
INT GNumPhysXConvexMeshes;
INT GNumPhysXTriMeshes;
TArray<NxActor*> GPendingKillActors;
TArray<NxConvexMesh*> GPendingKillConvexMeshes;
TArray<NxTriangleMesh*> GPendingKillTriMeshes;
TArray<NpCCDSkeleton*> GPendingKillCCDSkeletons;
TArray<NxClothMesh*> GPendingKillClothMeshes;

static TMap<INT, FPhysScenes> GPhysScenes; // 82bc1684
static INT GNextPhysSceneIndex = 1;        // 82bb7160
static FLOAT GPhysTimeStep;                // 82bfa4fc
static FLOAT GPhysMaxDeltaTime;            // 82bfa500
static INT GPhysMaxSubSteps;               // 82bfa504
UBOOL GShowPhysicsStats;                   // 82bfa508

constexpr FLOAT MIN_PHYS_TIME_STEP = 0.0025f;

// the conversions are inline in every user
NxMat34 U2NTransform(const FMatrix& m)
{
    NxMat34 pose;
    for (int axis = 0; axis < 3; ++axis)
        pose.M.SetColumn(axis, U2NVector(MatrixRow(m, axis)));
    pose.t = U2NPosition(MatrixRow(m, 3));
    return pose;
}

FMatrix N2UTransform(const NxMat34& pose)
{
    FMatrix m = MatrixIdentity;
    for (int axis = 0; axis < 3; ++axis)
        MatrixRow(m, axis) = N2UVector(pose.M.GetColumn(axis));
    MatrixRow(m, 3) = N2UPosition(pose.t);
    return m;
}

// 82579560
FPhysScenes* FindPhysScenes(INT sceneIndex) { return GPhysScenes.Find(sceneIndex); }

#if defined(__vita__)
// the scene whose step runs across the frames, and the thread that began it: only that one takes the results
static std::atomic<FRBPhysScene*> GStepAcross{nullptr};
static std::thread::id GStepThread;
#endif

NxScene* FindNxScene(INT sceneIndex, INT scene)
{
#if defined(__vita__)
    if (GStepAcross.load(std::memory_order_relaxed))
        SettleRBPhys();
#endif
    const FPhysScenes* const scenes = FindPhysScenes(sceneIndex);
    return scenes ? scenes->Scenes[scene] : nullptr;
}

NxScene* FRBPhysScene::GetNxScene(INT scene) const { return FindNxScene(SceneIndex, scene); }

// 825795d8
UBOOL HasHardwareScene() { return GWorld && GWorld->RBPhysScene && GWorld->RBPhysScene->GetNxScene(PHYS_SCENE_Hardware); }

// 82579638
UBOOL IsHardwareScene(const NxScene& scene)
{
    NxSceneDesc desc;
    scene.saveToDesc(desc);
    return desc.simType == NX_SIMULATION_HW;
}

// 8257a268
UBOOL MapMeshPages(NxActor* actor)
{
    if (!actor)
        return 0;
    NxShape* const* const shapes = actor->getShapes();
    for (u32 i = 0; i < actor->getNbShapes(); i++) {
        if (shapes[i]->getType() != NX_SHAPE_MESH)
            continue;
        NxTriangleMeshShape* const mesh = static_cast<NxTriangleMeshShape*>(shapes[i]);
        const u32 pageCount = mesh->getTriangleMesh().getPageCount();
        for (u32 page = 0; page < pageCount; page++)
            if (!mesh->isPageInstanceMapped(page) && !mesh->mapPageInstance(page))
                return 0;
    }
    return 1;
}

// the memory of the sdk, 8210e114
class FNxAllocator final : public NxUserAllocator {
public:
    void* mallocDEBUG(size_t size, const char*, int) override { return malloc(size); }
    void* mallocDEBUG(size_t size, const char*, int, const char*, int) override { return malloc(size); }
    void* malloc(size_t size, int) override { return malloc(size); }
    void* malloc(size_t size) override; // 82481c70
    void* realloc(void* memory, size_t size) override;
    void free(void* memory) override;
};

void* FNxAllocator::malloc(size_t size)
{
    CENSUS_OWNER("physics sdk");
    return appMalloc(static_cast<DWORD>(size));
}
// 82481cc0
void* FNxAllocator::realloc(void* memory, size_t size) { return appRealloc(memory, static_cast<DWORD>(size)); }
// 82481d30
void FNxAllocator::free(void* memory) { appFree(memory); }

// the messages of the sdk, 8210e134. nobody reads them on the console
class FNxOutputStream final : public NxUserOutputStream {
public:
    void reportError(NxErrorCode code, const char* message, const char* file, int line) override;
    NxAssertResponse reportAssertViolation(const char*, const char*, int) override { return NX_AR_CONTINUE; }
    void print(const char*) override {}
};

// 82481d80: a mesh that is inside out is known by the editor, anything else would be written to the log
void FNxOutputStream::reportError([[maybe_unused]] NxErrorCode code, const char* message, const char*, int)
{
    if (strstr(message, "Mesh has a negative volume!"))
        return;
#if defined(__vita__)
    // a call that is refused because a step runs does nothing at all: a mesh is not made, a body does not move
    static std::atomic<unsigned> told;
    if (code == NXE_INVALID_OPERATION && told++ < 20)
        std::fprintf(stderr, "PHYSICS CALL REFUSED: %s\n", message);
#endif
}

// contacts of pairs that asked for them, 8210e0fc
class FNxContactReport final : public NxUserContactReport {
public:
    void onContactNotify(NxContactPair& pair, u32 events) override;
};
static FNxContactReport GNxContactReport; // 82bbea38

static void SetCollisionInfo(FRigidBodyCollisionInfo& info, const NxActor* actor)
{
    const URB_BodyInstance* const body = static_cast<URB_BodyInstance*>(actor->userData);
    if (body && body->OwnerComponent) {
        info.Component = body->OwnerComponent;
        info.Actor = info.Component->Owner;
        info.BodyIndex = body->BodyIndex;
    } else {
        info = FRigidBodyCollisionInfo();
    }
}

static UPhysicalMaterial* GetShapeMaterial(NxScene* scene, const NxShape* shape)
{
    const NxMaterial* const material = scene->getMaterialFromIndex(shape->getMaterial());
    return material ? static_cast<UPhysicalMaterial*>(material->userData) : nullptr;
}

// 82579710: runs while the simulation is on, so the actors hear of it later
void FNxContactReport::onContactNotify(NxContactPair& pair, u32)
{
    NxActor* const actor0 = pair.actors[0];
    NxActor* const actor1 = pair.actors[1];
    NxScene* const scene = actor0->getScene();
    if (scene != actor1->getScene())
        return;

    TArray<FCollisionNotifyInfo>& pending = static_cast<FRBPhysScene*>(scene->userData)->PendingCollisions;
    FCollisionNotifyInfo& notify = pending(pending.AddItem(FCollisionNotifyInfo()));
    notify.bCallEvent0 = actor0->getGroup() == ACTORGROUP_NotifyCollision;
    SetCollisionInfo(notify.Info0, actor0);
    notify.bCallEvent1 = actor1->getGroup() == ACTORGROUP_NotifyCollision;
    SetCollisionInfo(notify.Info1, actor1);

    NxContactStreamIterator contacts(pair.stream);
    while (contacts.goNextPair()) {
        const NxShape* const shape0 = contacts.getShape(0);
        const NxShape* const shape1 = contacts.getShape(1);
        // a wheel stands on the ground all the time
        const bool bIsWheel = shape0->getType() == NX_SHAPE_WHEEL || shape1->getType() == NX_SHAPE_WHEEL;
        UPhysicalMaterial* const material0 = GetShapeMaterial(scene, shape0);
        UPhysicalMaterial* const material1 = GetShapeMaterial(scene, shape1);
        while (contacts.goNextPatch())
            while (contacts.goNextPoint()) {
                if (bIsWheel)
                    continue;
                const NxVec3& point = contacts.getPoint();
                FRigidBodyContactInfo info;
                info.ContactPosition = N2UPosition(point);
                info.ContactNormal = N2UVector(contacts.getPatchNormal());
                info.ContactVelocity[0] = N2UPosition(actor0->getPointVelocity(point));
                info.ContactVelocity[1] = N2UPosition(actor1->getPointVelocity(point));
                info.PhysMaterial[0] = material0;
                info.PhysMaterial[1] = material1;
                notify.Contacts.AddItem(info);
            }
    }
}

// joints that break, 8210e104
class FNxNotify final : public NxUserNotify {
public:
    bool onJointBreak(NxReal breakingForce, NxJoint& joint) override;
    void onWake(NxActor**, u32) override {}
    void onSleep(NxActor**, u32) override {}
};
static FNxNotify GNxNotify; // 82bbea3c

// 82480708: the owner has the kismet events and the script event. the joint stays, the instance takes it away
bool FNxNotify::onJointBreak(NxReal, NxJoint& joint)
{
    URB_ConstraintInstance* const instance = static_cast<URB_ConstraintInstance*>(joint.userData);
    if (!instance || !instance->Owner)
        return false;
    for (INT i = 0; i < instance->Owner->GeneratedEvents.Num(); i++)
        if (USeqEvent_ConstraintBroken* const event = Cast<USeqEvent_ConstraintBroken>(instance->Owner->GeneratedEvents(i)))
            event->CheckActivate(instance->Owner, instance->Owner);
    instance->FireBrokenEvent();
    return false;
}

// 8210e164: simulates while the game thread goes on with the actors. the console has a thread of the engine and two of its events
class FPhysicsThread {
public:
    FPhysicsThread() { std::thread(&FPhysicsThread::Run, this).detach(); }
    // 824822e8 and the end of 82482dc0
    void Start(NxScene* scene, FLOAT deltaSeconds);
    void Wait();

private:
    void Run();

    std::mutex Mutex;
    port::Condition Changed;
    NxScene* Scene = nullptr;  // 0x04
    FLOAT DeltaSeconds = 0.f;  // 0x08
    bool bHasWork = false;     // 0x0c
};
static FPhysicsThread* GPhysicsThread; // 82bfa510

void FPhysicsThread::Start(NxScene* scene, FLOAT deltaSeconds)
{
    Wait();
    const std::lock_guard<std::mutex> lock(Mutex);
    Scene = scene;
    DeltaSeconds = deltaSeconds;
    bHasWork = true;
    Changed.notify_all();
}

void FPhysicsThread::Wait()
{
    std::unique_lock<std::mutex> lock(Mutex);
    Changed.wait(lock, [this] { return !bHasWork; });
}

// 82482390
void FPhysicsThread::Run()
{
#if defined(__vita__)
    port::SetThread("physics", port::PhysicsPriority);
#endif
    std::unique_lock<std::mutex> lock(Mutex);
    for (;;) {
        Changed.wait(lock, [this] { return bHasWork; });
        lock.unlock();
        Scene->simulate(DeltaSeconds);
        lock.lock();
        bHasWork = false;
        Changed.notify_all();
    }
}

// 8210e154
class FNxTaskWork final : public FQueuedWork {
public:
    FNxTaskWork() = default;
    FNxTaskWork(NxUserTask* task, std::atomic<INT>* counter, bool bOwnsItself) : Task(task), Counter(counter), bDeleteWhenDone(bOwnsItself) {}
    void DoWork() override { Task->execute(); } // 825b0bb0
    void Abandon() override { Dispose(); }      // 826ba760
    void Dispose() override;

    NxUserTask* Task = nullptr;            // 0x04
    std::atomic<INT>* Counter = nullptr;   // 0x08
    bool bDeleteWhenDone = false;          // 0x0c
};

// 82481dd8
void FNxTaskWork::Dispose()
{
    std::atomic<INT>* const counter = Counter;
    Task = nullptr;
    Counter = nullptr;
    if (counter)
        --*counter;
    if (bDeleteWhenDone)
        delete this;
}

// runs the tasks of the sdk on two threads, 8210e144
class FNxScheduler final : public NxUserScheduler {
public:
    FNxScheduler();  // 82481e30
    ~FNxScheduler(); // 82481f28
    void addTask(NxUserTask* task) override;
    void addBackgroundTask(NxUserTask* task) override;
    void waitTasksComplete() override;
    void FlushBackgroundTasks();

private:
    static constexpr INT NUM_WORKS = 128;

    std::mutex Mutex;                       // 0x04
    TArray<FNxTaskWork*> BackgroundTasks;   // 0x08, wait for the end of the step
    std::atomic<INT> NumTasks{ 0 };         // 0x14
    FNxTaskWork Works[NUM_WORKS];           // 0x18
    INT CurrentWork = 0;                    // 0x818
    FQueuedThreadPoolThreads Threads;       // 0x81c
};
static std::unique_ptr<FNxScheduler> GNxScheduler; // 82c0eb38

FNxScheduler::FNxScheduler() { Threads.Create(2); }

FNxScheduler::~FNxScheduler() { Threads.Destroy(); }

// 82481ff8
void FNxScheduler::addTask(NxUserTask* task)
{
    ++NumTasks;
    CurrentWork = (CurrentWork + 1) % NUM_WORKS;
    Works[CurrentWork].Task = task;
    Works[CurrentWork].Counter = &NumTasks;
    Threads.AddQueuedWork(&Works[CurrentWork]);
}

// 82482058
void FNxScheduler::addBackgroundTask(NxUserTask* task)
{
    if (NumTasks < 1) {
        Threads.AddQueuedWork(new FNxTaskWork(task, nullptr, true));
        return;
    }
    const std::lock_guard<std::mutex> lock(Mutex);
    BackgroundTasks.AddItem(new FNxTaskWork(task, nullptr, true));
}

// 82482168
void FNxScheduler::waitTasksComplete()
{
    // (the vita's c++ library has an empty yield)
    while (NumTasks > 0)
        appSleep(0);
}

// 824821b0
void FNxScheduler::FlushBackgroundTasks()
{
    const std::lock_guard<std::mutex> lock(Mutex);
    for (INT i = 0; i < BackgroundTasks.Num(); i++)
        Threads.AddQueuedWork(BackgroundTasks(i));
    BackgroundTasks.Empty();
}

#if defined(__vita__)
// before objects are collected: a step that runs across the frames reads the bodies' owners and its results may run scripts, so it
// ends here. a contact is told to scripts in the next tick that is not paused: one that names a thing that may go now is dropped
static void SettleBeforeCollection()
{
    SettleRBPhys(3);
    if (!GWorld || !GWorld->RBPhysScene)
        return;
    const auto mayGo = [](const FRigidBodyCollisionInfo& info) {
        return info.Component && (!info.Component->bAttached || info.Component->IsPendingKill() || (info.Actor && info.Actor->bDeleteMe));
    };
    TArray<FCollisionNotifyInfo>& pending = GWorld->RBPhysScene->PendingCollisions;
    for (INT i = pending.Num() - 1; i >= 0; i--)
        if (mayGo(pending(i).Info0) || mayGo(pending(i).Info1))
            pending.Remove(i);
}
#endif

// 82482458
void InitGameRBPhys()
{
#if defined(__vita__)
    GPreGarbageCollectionCallbacks[3] = SettleBeforeCollection;
#endif
    GConfig->GetFloat(TEXT("Engine.Physics"), TEXT("NxTimeStep"), GPhysTimeStep, GEngineIni);
    GConfig->GetFloat(TEXT("Engine.Physics"), TEXT("NxMaxDeltaTime"), GPhysMaxDeltaTime, GEngineIni);
    GConfig->GetInt(TEXT("Engine.Physics"), TEXT("NxMaxSubSteps"), GPhysMaxSubSteps, GEngineIni);

    static FNxAllocator Allocator;
    static FNxOutputStream Output;
    NxUserAllocator* const quickLoadAllocator = NxCreateQuickLoadAllocator(Allocator);
    GNovodexSDK = NxCreatePhysicsSDK(NX_PHYSICS_SDK_VERSION, quickLoadAllocator, &Output, NxPhysicsSDKDesc());
    NxInitQuickLoad(GNovodexSDK);
    if (ParseParam(GCmdLine, TEXT("NXDEBUG")))
        GNovodexSDK->getFoundationSDK().getRemoteDebugger()->connect("localhost", 5425, 0xffffffff);
    GNovodexSDK->setParameter(NX_SKIN_WIDTH, PhysSkinWidth);

    NxInitCooking(quickLoadAllocator, &Output);
    NxCookingParams params = NxGetCookingParams();
    params.skinWidth = PhysSkinWidth;
    NxSetCookingParams(params);

    GPhysicsThread = new FPhysicsThread;
}

// part of FEngineLoop::Exit
void DestroyGameRBPhys()
{
    SettleRBPhys(3);
    NxCloseCooking();
    if (GNovodexSDK) {
        GNovodexSDK->release();
        GNovodexSDK = nullptr;
    }
}

// which groups do not touch each other, the actors that report and the shapes that are only for some
static void SetCollisionTable(NxScene* scene)
{
    scene->setActorGroupPairFlags(0, ACTORGROUP_NotifyCollision, NX_NOTIFY_ON_TOUCH);
    scene->setActorGroupPairFlags(ACTORGROUP_NotifyCollision, ACTORGROUP_NotifyCollision, NX_NOTIFY_ON_TOUCH);

    scene->setGroupCollisionFlag(RBGROUP_IgnoreVehicles, RBGROUP_Vehicle, false);
    scene->setGroupCollisionFlag(RBGROUP_IgnorePawns, RBGROUP_Pawn, false);

    scene->setGroupCollisionFlag(RBGROUP_Water, RBGROUP_Default, false);
    scene->setGroupCollisionFlag(RBGROUP_Water, RBGROUP_Pawn, false);
    scene->setGroupCollisionFlag(RBGROUP_Water, RBGROUP_IgnorePawns, false);
    scene->setGroupCollisionFlag(RBGROUP_Water, RBGROUP_Vehicle, false);
    scene->setGroupCollisionFlag(RBGROUP_Water, RBGROUP_IgnoreVehicles, false);
    scene->setGroupCollisionFlag(RBGROUP_Water, RBGROUP_HoverWheel, true);

    for (const u16 group : { RBGROUP_Default, RBGROUP_Vehicle, RBGROUP_IgnoreVehicles })
        scene->setGroupCollisionFlag(RBGROUP_OnlyPawns, group, false);
    scene->setGroupCollisionFlag(RBGROUP_OnlyPawns, RBGROUP_Pawn, true);
    for (const u16 group : { RBGROUP_IgnorePawns, RBGROUP_Water, RBGROUP_HoverWheel, RBGROUP_Nothing })
        scene->setGroupCollisionFlag(RBGROUP_OnlyPawns, group, false);
    scene->setGroupCollisionFlag(RBGROUP_OnlyPawns, RBGROUP_OnlyPawns, true);

    for (u16 group = 0; group <= RBGROUP_OnlyPawns; group++)
        scene->setGroupCollisionFlag(RBGROUP_Nothing, group, false);
}

// 82482718: there is no hardware on the console, so only the first of the two scenes is made
FRBPhysScene* CreateRBPhysScene(const FVector& gravity)
{
    NxSceneDesc desc;
    desc.gravity = U2NPosition(gravity);
    desc.userNotify = &GNxNotify;
    desc.userContactReport = &GNxContactReport;
    desc.maxTimestep = GPhysTimeStep;
    desc.maxIter = GPhysMaxSubSteps;
    desc.flags = 0;

    FRBPhysScene* const result = new FRBPhysScene;
    FPhysScenes scenes;
    if (NxScene* const scene = GNovodexSDK->createScene(desc)) {
        scenes.Scenes[PHYS_SCENE_Software] = scene;
        scene->userData = result;
        SetCollisionTable(scene);
    }
    GPhysScenes.Set(GNextPhysSceneIndex, scenes);
    result->SceneIndex = GNextPhysSceneIndex++;
    return result;
}

// 82482c58
void DestroyRBPhysScene(FRBPhysScene* scene)
{
    for (INT i = 0; i < PHYS_SCENE_Count; i++)
        if (NxScene* const nxScene = scene->GetNxScene(i)) {
            // (bodies that wait for the next frame go with their scene)
            for (INT j = GPendingKillActors.Num() - 1; j >= 0; j--)
                if (GPendingKillActors(j)->getScene() == nxScene)
                    GPendingKillActors.Remove(j);
            GNovodexSDK->releaseScene(*nxScene);
        }
    GPhysScenes.Set(scene->SceneIndex, FPhysScenes());
    delete scene;
}

// 82482dc0: equal steps, as many as it takes to stay under the longest one
void StartRBPhysScene(FRBPhysScene* scene, FLOAT deltaSeconds, FLOAT maxTimeStep)
{
    // the round function of the library goes up
    const INT steps = std::max(1, std::min(appTrunc(static_cast<FLOAT>(std::ceil(static_cast<DOUBLE>(deltaSeconds / maxTimeStep)))), GPhysMaxSubSteps));
#if defined(__vita__)
    // the most steps cover 60 ms: in a longer frame each step grows, up to 33 ms, or bodies would fall slower than the game runs.
    // EDAY_SHORT_STEPS=1: the step keeps its limit
    static const bool isShort = std::getenv("EDAY_SHORT_STEPS") != nullptr;
    if (!isShort && maxTimeStep > 0.f)
        maxTimeStep = std::max(maxTimeStep, std::min(deltaSeconds / static_cast<FLOAT>(steps), 1.f / 30.f));
#endif
    const FLOAT timeStep = std::min(std::max(deltaSeconds / static_cast<FLOAT>(steps), MIN_PHYS_TIME_STEP), maxTimeStep);
    scene->NumSubSteps = steps;
    scene->PendingCollisions.Empty();
    NxScene* const nxScene = scene->GetNxScene(PHYS_SCENE_Software);
    nxScene->setTiming(timeStep, steps, NX_TIMESTEP_FIXED);
    GPhysicsThread->Start(nxScene, deltaSeconds);
}

// 82482f10
void WaitRBPhysScene(FRBPhysScene* scene)
{
    CENSUS_SCOPE("game/physics", "physics thread waited for");
    STAGE_SCOPE("tick: physics thread waited for");
    GPhysicsThread->Wait();
    bool bIsDone[PHYS_SCENE_Count] = {};
    while (!bIsDone[PHYS_SCENE_Software] || !bIsDone[PHYS_SCENE_Hardware])
        for (INT i = 0; i < PHYS_SCENE_Count; i++) {
            NxScene* const nxScene = scene->GetNxScene(i);
            if (!bIsDone[i])
                bIsDone[i] = !nxScene || nxScene->fetchResults(NX_RIGID_BODY_FINISHED, false);
        }
    if (!GNxScheduler)
        GNxScheduler = std::make_unique<FNxScheduler>();
    GNxScheduler->FlushBackgroundTasks();
}

UBOOL StepsRBPhysAcrossFrames()
{
#if defined(__vita__)
    static const bool inTick = std::getenv("EDAY_PHYSICS_IN_TICK") != nullptr;
    return !inTick;
#else
    return 0;
#endif
}

#if defined(__vita__)
namespace {
struct FAcrossCounts {
    DWORD Steps, AtStart, Early, Ticks;
    QWORD WaitedMicros;
};
FAcrossCounts GAcross;
bool SettleForNovodex()
{
    if (!GStepAcross.load(std::memory_order_relaxed) || std::this_thread::get_id() != GStepThread)
        return false;
    SettleRBPhys(2);
    return true;
}
}
#endif

void StartWorldRBPhysFrameAcross([[maybe_unused]] UWorld* world, [[maybe_unused]] FLOAT deltaSeconds)
{
#if defined(__vita__)
    if (!world->RBPhysScene)
        return;
    SettleRBPhys();
    GNpSettleStep = SettleForNovodex;
    StartWorldRBPhysFrame(world, deltaSeconds);
    GStepThread = std::this_thread::get_id();
    GStepAcross.store(world->RBPhysScene, std::memory_order_release);
    GAcross.Steps++;
#endif
}

void SettleRBPhys([[maybe_unused]] INT where)
{
#if defined(__vita__)
    if (!GStepAcross.load(std::memory_order_relaxed) || std::this_thread::get_id() != GStepThread)
        return;
    // (taken off first: the results' reports call back into the scene)
    FRBPhysScene* const scene = GStepAcross.exchange(nullptr);
    if (!scene)
        return;
    const QWORD before = port::stages::Now();
    WaitRBPhysScene(scene);
    GAcross.WaitedMicros += port::stages::Now() - before;
    (where ? GAcross.Early : GAcross.AtStart)++;
    if (where == 0 && ++GAcross.Ticks >= 600) {
        std::fprintf(stderr, "physics across frames in 600 ticks: %u steps, %u taken at the tick's start, %u earlier by a call that needed the bodies; waited %.2f ms a step\n",
                     static_cast<unsigned>(GAcross.Steps), static_cast<unsigned>(GAcross.AtStart), static_cast<unsigned>(GAcross.Early),
                     GAcross.Steps ? static_cast<double>(GAcross.WaitedMicros) / 1000.0 / GAcross.Steps : 0.0);
        GAcross = {};
    }
#endif
}

// 82483040: tells the actors about the contacts of the frame
void DispatchRBCollisions(FRBPhysScene* scene)
{
    for (INT i = 0; i < scene->PendingCollisions.Num(); i++) {
        const FCollisionNotifyInfo& notify = scene->PendingCollisions(i);
        AActor* const actor0 = notify.Info0.Actor;
        AActor* const actor1 = notify.Info1.Actor;
        if (!notify.Contacts.Num())
            continue;
        if (notify.bCallEvent0 && actor0 && !actor0->bDeleteMe && (!actor1 || !actor1->bDeleteMe))
            actor0->OnRigidBodyCollision(notify.Info0, notify.Info1, notify.Contacts);
        if (notify.bCallEvent1 && actor1 && (!actor0 || !actor0->bDeleteMe) && !actor1->bDeleteMe)
            actor1->OnRigidBodyCollision(notify.Info0, notify.Info1, notify.Contacts);
    }
    scene->PendingCollisions.Empty();
}

// 82483168
u16 FRBPhysScene::FindPhysMaterialIndex(UPhysicalMaterial* material)
{
    const FName name = material->GetFName();
    NxScene* const softwareScene = GetNxScene(PHYS_SCENE_Software);
    const DWORD* const known = MaterialMap.Find(name);
    // (one of this name that came with another level takes the number over: contacts name the object it holds)
    if (known && (!softwareScene || softwareScene->getMaterialFromIndex(static_cast<u16>(*known))->userData == material))
        return static_cast<u16>(*known);
    if (!softwareScene)
        return 0;
    DWORD index;
    if (known) {
        index = *known;
    } else if (UnusedMaterials.Num() > 0) {
        index = UnusedMaterials(UnusedMaterials.Num() - 1);
        UnusedMaterials.Remove(UnusedMaterials.Num() - 1);
    } else {
        const NxMaterialDesc desc;
        index = softwareScene->createMaterial(desc)->getMaterialIndex();
        if (NxScene* const hardwareScene = GetNxScene(PHYS_SCENE_Hardware))
            hardwareScene->createMaterial(desc);
    }
    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        NxScene* const scene = GetNxScene(i);
        if (!scene)
            continue;
        NxMaterial* const nxMaterial = scene->getMaterialFromIndex(static_cast<u16>(index));
        nxMaterial->setRestitution(material->Restitution);
        nxMaterial->setStaticFriction(material->Friction);
        nxMaterial->setDynamicFriction(material->Friction);
        nxMaterial->setFrictionCombineMode(NX_CM_MULTIPLY);
        nxMaterial->setRestitutionCombineMode(NX_CM_MAX);
        nxMaterial->userData = material;
    }
    MaterialMap.Set(name, index);
    return static_cast<u16>(index);
}

void FRBPhysScene::ForgetPhysMaterial(const UPhysicalMaterial* material)
{
    const DWORD* const index = MaterialMap.Find(material->GetFName());
    for (INT i = 0; index && i < PHYS_SCENE_Count; i++)
        if (NxScene* const scene = GetNxScene(i))
            if (NxMaterial* const nxMaterial = scene->getMaterialFromIndex(static_cast<u16>(*index)); nxMaterial && nxMaterial->userData == material)
                nxMaterial->userData = nullptr;
    // (contacts of a step taken while objects are let go of wait for the next tick and name it too)
    for (INT i = 0; i < PendingCollisions.Num(); i++)
        for (INT j = 0; j < PendingCollisions(i).Contacts.Num(); j++)
            for (UPhysicalMaterial*& of : PendingCollisions(i).Contacts(j).PhysMaterial)
                if (of == material)
                    of = nullptr;
}

extern UBOOL GExitPurge; // UnObjGC.cpp
// the scene outlives the levels, and the collector does not know what its materials point at
void UPhysicalMaterial::FinishDestroy()
{
    if (GWorld && GWorld->RBPhysScene && !GExitPurge && !HasAnyFlags(RF_ClassDefaultObject))
        GWorld->RBPhysScene->ForgetPhysMaterial(this);
    Super::FinishDestroy();
}

// a mesh waits two frames after its last shape is gone. one that has shapes again is left alone
template <class T, class Release>
static void ReleaseUnusedMeshes(TArray<T*>& meshes, INT& count, Release release)
{
    for (INT i = 0; i < meshes.Num();) {
        T* const mesh = meshes(i);
        const INT references = static_cast<INT>(mesh->getReferenceCount());
        if (references == 1 || references == 2) {
            mesh->UseCount = references - 1;
            i++;
            continue;
        }
        if (references <= 0) {
            release(*mesh);
            count--;
        }
        meshes.Remove(i);
    }
}

// 82481800
void StartWorldRBPhysFrame(UWorld* world, FLOAT deltaSeconds)
{
    if (!world->RBPhysScene)
        return;
    for (INT i = 0; i < GPendingKillActors.Num(); i++)
        GPendingKillActors(i)->getScene()->releaseActor(*GPendingKillActors(i));
    GPendingKillActors.Empty();
    ReleaseUnusedMeshes(GPendingKillConvexMeshes, GNumPhysXConvexMeshes, NxReleaseConvexMeshQL);
    ReleaseUnusedMeshes(GPendingKillTriMeshes, GNumPhysXTriMeshes, [](NxTriangleMesh& mesh) { GNovodexSDK->releaseTriangleMesh(mesh); });
    for (INT i = 0; i < GPendingKillCCDSkeletons.Num(); i++)
        GNovodexSDK->releaseCCDSkeleton(*GPendingKillCCDSkeletons(i));
    GPendingKillCCDSkeletons.Empty();
    for (INT i = 0; i < GPendingKillClothMeshes.Num(); i++)
        GNovodexSDK->releaseClothMesh(*GPendingKillClothMeshes(i));
    GPendingKillClothMeshes.Empty();

    const NxVec3 gravity = U2NPosition(MakeVector(0.f, 0.f, GWorld->GetRBGravityZ()));
    for (INT i = 0; i < PHYS_SCENE_Count; i++)
        if (NxScene* const scene = world->RBPhysScene->GetNxScene(i))
            scene->setGravity(gravity);
    StartRBPhysScene(world->RBPhysScene, std::min(deltaSeconds, GPhysMaxDeltaTime), GPhysTimeStep);
}

static FColor UnpackColor(u32 color)
{
    FColor result;
    result.A = static_cast<BYTE>(color >> 24);
    result.R = static_cast<BYTE>(color >> 16);
    result.G = static_cast<BYTE>(color >> 8);
    result.B = static_cast<BYTE>(color);
    return result;
}

static void AddDebugLine(TArray<FBatchedLine>& lines, const NxVec3& start, const NxVec3& end, u32 color)
{
    FBatchedLine line;
    line.Start = N2UPosition(start);
    line.End = N2UPosition(end);
    line.Color = MakeLinearColor(UnpackColor(color));
    line.RemainingLifeTime = 0.f;
    line.DepthPriorityGroup = SDPG_World;
    lines.AddItem(line);
}

// 8247ff80: what NXVIS has switched on
void DrawRBPhysDebugLines(FRBPhysScene* scene, ULineBatchComponent* lineBatcher)
{
    for (INT i = 0; i < PHYS_SCENE_Count; i++) {
        NxScene* const nxScene = scene->GetNxScene(i);
        const NxDebugRenderable* const debug = nxScene && lineBatcher ? nxScene->getDebugRenderable() : nullptr;
        if (!debug)
            continue;
        FLineBatchDrawInterface pdi(lineBatcher);
        for (u32 point = 0; point < debug->Points.Size(); point++)
            DrawWireStar(&pdi, N2UPosition(debug->Points[point].p), 2.f, UnpackColor(debug->Points[point].color), SDPG_World);

        TArray<FBatchedLine> lines;
        for (u32 line = 0; line < debug->Lines.Size(); line++)
            AddDebugLine(lines, debug->Lines[line].p0, debug->Lines[line].p1, debug->Lines[line].color);
        for (u32 index = 0; index < debug->Triangles.Size(); index++) {
            const NxDebugTriangle& triangle = debug->Triangles[index];
            AddDebugLine(lines, triangle.p0, triangle.p1, triangle.color);
            AddDebugLine(lines, triangle.p1, triangle.p2, triangle.color);
            AddDebugLine(lines, triangle.p2, triangle.p0, triangle.color);
        }
        lineBatcher->DrawLines(lines);
    }
}

// 82483438. nothing is dumped here: the console build has only the search for a free file name left
UBOOL ExecRBCommands(const TCHAR* cmd, FOutputDevice& ar)
{
    if (ParseCommand(&cmd, TEXT("NXSTATS"))) {
        GShowPhysicsStats = 1;
        return 0;
    }
    if (ParseCommand(&cmd, TEXT("NXDUMPMEM")))
        return 0;
    if (ParseCommand(&cmd, TEXT("NXDUMP"))) {
        static INT DumpIndex = INDEX_NONE; // 82bb7158
        if (DumpIndex == INDEX_NONE)
            for (DumpIndex = 0; DumpIndex < 0x10000; DumpIndex++)
                if (GFileManager->FileSize(*Printf(TEXT("%s%03i.psc"), TEXT("UE3_NxCoreDump_"), DumpIndex)) < 0)
                    break;
        DumpIndex++;
        return 1;
    }
    if (!ParseCommand(&cmd, TEXT("NXVIS")))
        return 0;

    static const struct {
        const TCHAR* Name;
        NxParameter Parameter;
        FLOAT Size;
    } Flags[] = {
        { TEXT("WORLDAXES"), NX_VISUALIZE_WORLD_AXES, 1.f },
        { TEXT("BODYAXES"), NX_VISUALIZE_BODY_AXES, 1.f },
        { TEXT("SLEEP"), NX_VISUALIZE_BODY_SLEEP, 1.f },
        { TEXT("MASSAXES"), NX_VISUALIZE_BODY_MASS_AXES, 1.f },
        { TEXT("CONTACTPOINT"), NX_VISUALIZE_CONTACT_POINT, 1.f },
        { TEXT("CONTACTS"), NX_VISUALIZE_CONTACT_NORMAL, 1.f },
        { TEXT("CONTACTERROR"), NX_VISUALIZE_CONTACT_ERROR, 100.f },
        { TEXT("CONTACTFORCE"), NX_VISUALIZE_CONTACT_FORCE, 1.f },
        { TEXT("JOINTLIMITS"), NX_VISUALIZE_JOINT_LIMITS, 1.f },
        { TEXT("JOINTLOCALAXES"), NX_VISUALIZE_JOINT_LOCAL_AXES, 1.f },
        { TEXT("JOINTWORLDAXES"), NX_VISUALIZE_JOINT_WORLD_AXES, 1.f },
        { TEXT("JOINTERROR"), NX_VISUALIZE_JOINT_ERROR, 1.f },
        { TEXT("CCD"), NX_VISUALIZE_COLLISION_SKELETONS, 1.f },
        { TEXT("CCDTESTS"), NX_VISUALIZE_COLLISION_CCD, 1.f },
        { TEXT("COLLISIONAABBS"), NX_VISUALIZE_COLLISION_AABBS, 1.f },
        { TEXT("COLLISION"), NX_VISUALIZE_COLLISION_SHAPES, 1.f },
        { TEXT("COLLISIONAXES"), NX_VISUALIZE_COLLISION_AXES, 1.f },
    };
    UBOOL bFound = 0;
    UBOOL bAnySet = 0;
    for (const auto& flag : Flags) {
        if (ParseCommand(&cmd, flag.Name)) {
            const bool bSet = GNovodexSDK->getParameter(flag.Parameter) == 0.f;
            GNovodexSDK->setParameter(flag.Parameter, bSet ? flag.Size : 0.f);
            ar.Logf(bSet ? TEXT("Flag set.") : TEXT("Flag un-set."));
            bFound = 1;
        }
        if (GNovodexSDK->getParameter(flag.Parameter) > 0.f)
            bAnySet = 1;
    }
    GNovodexSDK->setParameter(NX_VISUALIZATION_SCALE, bAnySet ? 1.f : 0.f);
    if (!bFound)
        ar.Logf(TEXT("Unknown Novodex visualization flag specified."));
    return 1;
}

// a read past the end gives zero and does not move
template <class T>
T FNxMemoryBuffer::Read() const
{
    T value = 0;
    if (ReadPos + static_cast<INT>(sizeof(T)) <= Data->Num()) {
        memcpy(&value, &(*Data)(ReadPos), sizeof(T));
        ReadPos += sizeof(T);
    }
    return value;
}

// 82579dd8
NxU8 FNxMemoryBuffer::readByte() const { return Read<NxU8>(); }
// 82579e10
u16 FNxMemoryBuffer::readWord() const { return Read<u16>(); }
// 82579e48
NxU32 FNxMemoryBuffer::readDword() const { return Read<NxU32>(); }
// 82579e80
f32 FNxMemoryBuffer::readFloat() const { return Read<f32>(); }
// 82579eb8
f64 FNxMemoryBuffer::readDouble() const { return Read<f64>(); }

// 82579ef0
void FNxMemoryBuffer::readBuffer(void* buffer, NxU32 size) const
{
    if (!size || ReadPos + static_cast<INT>(size) > Data->Num())
        return;
    memcpy(buffer, &(*Data)(ReadPos), size);
    ReadPos += size;
}

// 82579f50
NxStream& FNxMemoryBuffer::storeByte(NxU8 value) { return storeBuffer(&value, sizeof(value)); }
// 82579f98
NxStream& FNxMemoryBuffer::storeWord(u16 value) { return storeBuffer(&value, sizeof(value)); }
// 82579fe0
NxStream& FNxMemoryBuffer::storeDword(NxU32 value) { return storeBuffer(&value, sizeof(value)); }
// 8257a028
NxStream& FNxMemoryBuffer::storeFloat(f32 value) { return storeBuffer(&value, sizeof(value)); }
// 8257a070
NxStream& FNxMemoryBuffer::storeDouble(f64 value) { return storeBuffer(&value, sizeof(value)); }

// 8257a0b8
NxStream& FNxMemoryBuffer::storeBuffer(const void* buffer, NxU32 size)
{
    if (size)
        memcpy(&(*Data)(Data->AddZeroed(size)), buffer, size);
    return *this;
}
