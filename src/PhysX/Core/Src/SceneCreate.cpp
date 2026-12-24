// the beginning and the end of a scene, its materials, and what the api gets after a step.
#include "Body.h"
#include "ClothManager.h"
#include "ContactCore.h"
#include "NpActor.h"
#include "PxdBroadPhase.h"
#include "PxdStep.h"
#include "Scene.h"
#include "ShapeSim.h"
#include "SubTasks.h"
#include "WheelShapeSim.h"

namespace
{
constexpr u32 SCENE_COLLIDES = 0x1;
constexpr u32 SCENE_IS_HARDWARE = 0x20;
constexpr size_t MAX_MATERIALS = 0xffff;
constexpr u8 PRUNING_DYNAMIC_IN_BOX = 1;                // for a world with known bounds
constexpr u8 PRUNING_DYNAMIC = 2;
}

// 82990cb8
Scene::Scene(const SceneCoreDesc& desc)
{
    ApiScene = desc.ApiScene;
    Scheduler = desc.Scheduler;
    IsHardware = desc.IsHardware;
    SceneFlags = SCENE_COLLIDES | (desc.IsHardware ? SCENE_IS_HARDWARE : 0);
    SeenParameterChanges = GNxSdkParameterChanges - 1;
    StepStamp = 1;
    auto* defaultMaterial = new MaterialRecord;
    Materials.PushBack(defaultMaterial);

    const bool boxesOnly = desc.IsHardware && !(desc.Flags & SCENE_DESC_FULL_BROAD_PHASE);
    if (!CreateLowLevelScene(boxesOnly ? BROAD_PHASE_BOXES_ONLY : 0, desc.IsHardware))
        return;
    StaticActor = new ShapeActor(&Framework, false, PX_ACTOR_SHAPE);
    if (desc.Flags & SCENE_DESC_MULTITHREADED)
    {
        Tasks = new SubTasks(desc.Scheduler);
        PxdContextSetSubTaskCallback(LowLevel, SubTasks::Run, Tasks);
    }
    Contacts = new ContactCore(this);
    for (u32& mask : GroupMasks)
        mask = u32(-1);
    defaultMaterial->Material = desc.DefaultMaterial;
    Limits = desc.Limits;
    const NxBounds3& box = desc.WorldBox;
    const bool isBoxEmpty = box.max.x <= box.min.x && box.max.y <= box.min.y && box.max.z <= box.min.z;
    InitBroadPhase(isBoxEmpty ? nullptr : &box);
    SetGravity(desc.Gravity);
    if (desc.Flags & SCENE_DESC_DISABLE_COLLISIONS)
        SceneFlags &= ~SCENE_COLLIDES;
    TriggerReport = desc.TriggerReport;
    ContactReport = desc.ContactReport;
    Broad.Events = desc.VolumeEvents;
}

// 82992f00
Scene::~Scene()
{
    ++StepStamp;
    delete Cloths;
    while (JointBreakEvent* event = JointBreaks)
    {
        JointBreaks = event->next;
        delete event;
    }
    for (u32 i = 0; i < Materials.Size(); ++i)
        delete Materials[i];
    ShapePairFlags.Clear();
    delete Contacts;
    if (StaticActor)
        StaticActor->Destroy();
    delete Tasks;
    if (LowLevel)
        PxdContextRelease(LowLevel);
    if (LowLevelScene && LowLevelScene != LowLevel)
        PxdContextRelease(LowLevelScene);
    Framework.DeleteReleasedActors();
    ActorGroupPairFlags.Clear();
}

// 829badc8
bool Scene::CreateLowLevelScene(u32 flags, bool isHardware)
{
    BroadPhaseFlags = flags;
    for (int& count : Framework.ActiveInteractionCounts)
        count = 0;
    if (LowLevelScene && LowLevelScene != LowLevel)
        PxdContextRelease(LowLevelScene);
    if (LowLevel)
        PxdContextRelease(LowLevel);
    // with the boxes only the broad phase has a context of its own.
    LowLevel = LowLevelScene = PxdContextCreate(0);
    if (flags & BROAD_PHASE_BOXES_ONLY)
        LowLevelScene = PxdContextCreate(0);
    if (LowLevelScene)
        return true;
    PxdContextRelease(LowLevel);
    LowLevel = 0;
    return false;
}

// 8298d860
void Scene::InitBroadPhase(const NxBounds3* worldBox)
{
    Broad.Contacts = Contacts;
    DynamicPruningType = worldBox ? PRUNING_DYNAMIC_IN_BOX : PRUNING_DYNAMIC;
    if (worldBox)
        Pruning.WorldBox = *worldBox;
    Pruning.Reserve(Limits.maxNbStaticShapes, Limits.maxNbDynamicShapes, DynamicPruningType);
    StaticGroup = ShapeIds.Take();
    VolumeGroup = ShapeIds.Take();
}

// 82990428
MaterialRecord* Scene::CreateMaterial(const NxMaterialDesc& desc, u16& index)
{
    MaterialRecord* record;
    if (FirstFreeMaterial)
    {
        index = FirstFreeMaterial;
        record = Materials[index];
        FirstFreeMaterial = record->NextFree;
        record->NextFree = 0;
    }
    else
    {
        if (Materials.Size() >= MAX_MATERIALS)
            return nullptr;
        index = static_cast<u16>(Materials.Size());
        record = new MaterialRecord;
        record->Index = index;
        Materials.PushBack(record);
    }
    record->Material = desc;
    return record;
}

// 82992008
void Scene::FetchResults(u32* error)
{
    ShapeLock.Lock();
    if (error)
        *error = TaskError;
    for (u32 i = 0; i < Framework.ActiveActorCount; ++i)
        if (Framework.Actors[i]->Type == PX_ACTOR_BODY)
            static_cast<Body*>(Framework.Actors[i])->PublishState();
    for (NxActor* actor : SleepingActors)
    {
        Body* body = static_cast<Body*>(actor->GetBody());
        if (body->Active)
            continue;
        body->StopAsleep();
        body->PublishState();
    }
    if (Cloths)
        Cloths->FetchResults();
    for (BodyShape* moved : MovedShapes)
    {
        auto* shape = static_cast<ShapeSim*>(moved);
        ShapePrunable& prunable = shape->Prunable;
        if (prunable.Handle != NO_PRUNER_HANDLE && prunable.Type < PRUNING_TYPE_COUNT)
        {
            prunable.Flags &= ~PRUNABLE_BOUNDS_VALID;
            Pruning.Pruners[prunable.Type]->UpdateObject(prunable);
        }
        shape->State &= ~SHAPE_IN_MOVED_LIST;
        if (prunable.Handle != NO_PRUNER_HANDLE)
            prunable.RefreshBox();
    }
    MovedShapes.Truncate(0);
    Pruning.OnObjectsUpdated();
    for (WheelShapeSim* wheel : Wheels)
        wheel->PublishContact();
    ShapeLock.Unlock();
}

// 82992c40
void Scene::CollectActiveTransforms()
{
    ActiveTransforms.Truncate(0);
    for (u32 i = 0; i < Framework.ActiveActorCount; ++i)
    {
        PxActor* actor = Framework.Actors[i];
        if (actor->Type != PX_ACTOR_BODY)
            continue;
        if (NxActor* api = static_cast<Body*>(actor)->ApiActor)
            ActiveTransforms.PushBack(NxActiveTransform{api, api->userData, api->getGlobalPose()});
    }
}
