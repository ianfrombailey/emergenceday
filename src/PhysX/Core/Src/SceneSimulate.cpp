// what the api asks of the scene: the steps of one simulate call and the drawing after them.
#include "Body.h"
#include "ClothManager.h"
#include "ContactCore.h"
#include "FoundationSDK.h"
#include "JointSim.h"
#include "NxScene.h"
#include "NxDebugRenderable.h"
#include "PxdStep.h"
#include "Scene.h"
#include "ShapeSim.h"

namespace
{
enum VisualizeParameter
{
    BOUNCE_THRESHOLD = 4,
    VISUALIZE_COLLISION_AABBS = 38,
    VISUALIZE_COLLISION_AXES = 40,
    VISUALIZE_COLLISION_COMPOUNDS = 41,
    VISUALIZE_COLLISION_SPHERES = 45,
    VISUALIZE_COLLISION_CCD = 69,
};

// each of these is drawn by the shapes themselves.
constexpr int SHAPE_PARAMETERS[] = {
    VISUALIZE_COLLISION_SHAPES, VISUALIZE_COLLISION_AXES, VISUALIZE_COLLISION_SPHERES, NX_VISUALIZE_COLLISION_VERTEX_NORMALS,
    NX_VISUALIZE_COLLISION_FACE_NORMALS, NX_VISUALIZE_COLLISION_EDGES, VISUALIZE_COLLISION_CCD, VISUALIZE_COLLISION_SKELETONS,
};

constexpr NxU32 BOUNDS_COLOR = 0xffffff00;
constexpr NxU32 COMPOUND_COLOR = 0xffff00ff;

// null for the actors that are no shape.
ShapeSim* GetActorShape(PxActor* actor)
{
    if (actor->Type == PX_ACTOR_SHAPE)
        return static_cast<ShapeActor*>(actor)->OwnShape;
    if (actor->Type == PX_ACTOR_BODY)
        return static_cast<ShapeSim*>(static_cast<Body*>(actor)->RootShape);
    return nullptr;
}
}

// 8298d9f0
void Scene::VisualizeBounds(NxDebugRenderable& renderable, NxU32 color, bool compoundsOnly)
{
    for (PxActor* actor : Framework.Actors)
    {
        ShapeSim* shape = GetActorShape(actor);
        if (!shape || !shape->HasFlags(NX_SF_VISUALIZATION) || (compoundsOnly && shape->Type != NX_SHAPE_COMPOUND))
            continue;
        renderable.AddBounds(shape->GetBounds(), color, false);
    }
}

// 8298db38
void Scene::VisualizeShapes(NxDebugRenderable& renderable)
{
    for (PxActor* actor : Framework.Actors)
        if (ShapeSim* shape = GetActorShape(actor))
            shape->Visualize(renderable);
}

// 8298f048
void Scene::Visualize()
{
    const NxReal* parameters = GNxSdkParameters;
    if (parameters[SDK_VISUALIZATION_SCALE] == 0.0f)
        return;
    for (PxActor* actor : Framework.Actors)
        if (actor->Type == PX_ACTOR_BODY)
            static_cast<Body*>(actor)->VisualizeIsland(Drawing);
    for (JointSim* joint = Joints; joint; joint = joint->Next)
        joint->Visualize(Drawing);
    Contacts->Visualize(Drawing);

    if (parameters[VISUALIZE_COLLISION_AABBS] != 0.0f)
        VisualizeBounds(Drawing, BOUNDS_COLOR, false);
    if (parameters[VISUALIZE_COLLISION_COMPOUNDS] != 0.0f)
        VisualizeBounds(Drawing, COMPOUND_COLOR, true);
    for (int parameter : SHAPE_PARAMETERS)
    {
        if (parameters[parameter] == 0.0f)
            continue;
        VisualizeShapes(Drawing);
        break;
    }
    if (Cloths)
        Cloths->Visualize(Drawing);
}

// 82993860
void Scene::Simulate(u32 stepCount)
{
    StepCount = stepCount;
    InverseStepCount = stepCount ? 1.0f / static_cast<NxReal>(stepCount) : 0.0f;
    Drawing.Clear();
    while (JointBreakEvent* event = JointBreaks)
    {
        JointBreaks = event->next;
        delete event;
    }
    SceneFlags &= ~SCENE_SHAPES_CHANGED;

    if (SeenParameterChanges != GNxSdkParameterChanges)
    {
        PxdContextSetFloat(LowLevel, PXD_CONTEXT_BOUNCE_THRESHOLD, GNxSdkParameters[BOUNCE_THRESHOLD]);
        SeenParameterChanges = GNxSdkParameterChanges;
    }
    for (StepsLeft = 0; StepsLeft < StepCount; ++StepsLeft)
    {
        Step();
        if (Cloths)
            Cloths->Step(TimeStep);
    }
    TotalStepCount += StepCount;
    Visualize();
}

// 8298c9e8
void Scene::DeliverContactEvents()
{
    if (!ContactReport)
        return;
    for (const u32* word = ContactEvents.begin(); word < ContactEvents.end();)
    {
        NxContactPair pair;
        u32 events = 0;
        word = ReadContactEvent(word, pair, events);
        ContactReport->onContactNotify(pair, events);
    }
    ContactEvents.Truncate(0);
}

// 8298f1e0
void Scene::DeliverEvents()
{
    if (TriggerReport)
        for (const TriggerEvent& event : TriggerEvents)
            TriggerReport->onTrigger(*event.Trigger->ApiShape, *event.Other->ApiShape, event.Status);
    if (GNxFoundation->getRemoteDebugger()->isConnected())
        Contacts->QueueTriggerReports(TriggerEvents);
    TriggerEvents.Truncate(0);
    DeliverContactEvents();
}

// 8298e560
u32 Scene::GetIslandActors(Body* body, NxActor** actors, u32 capacity, u32& cursor)
{
    if (!Framework.IsInIsland(body))
        Framework.BuildIsland(body);
    if (!Framework.IsInIsland(body))
    {
        // it is alone.
        if (!capacity || cursor)
            return 0;
        actors[0] = body->ApiActor;
        ++cursor;
        return 1;
    }
    const u32 start = Framework.IslandStarts[body->IslandIndex];
    const u32 size = static_cast<u32>(Framework.GetIslandSize(body->IslandIndex));
    u32 count = 0;
    for (; count < capacity && cursor < size; ++cursor)
    {
        PxActor* actor = Framework.IslandActors[start + cursor];
        if (actor->SceneIndex != -1)
            actors[count++] = static_cast<Body*>(actor)->ApiActor;
    }
    return count;
}
