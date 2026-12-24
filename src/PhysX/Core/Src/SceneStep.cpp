#include "Body.h"
#include "ContactCore.h"
#include "ContactPair.h"
#include "JointInteraction.h"
#include "JointSim.h"
#include "MeshShapeSim.h"
#include "NxFoundation.h"
#include "ProjectionTree.h"
#include "PxdAtom.h"
#include "PxdStep.h"
#include "Scene.h"
#include "SpringAndDamperEffector.h"
#include "WheelShapeSim.h"

#include <vector>

namespace
{
constexpr const char* FILE_NAME = "\\Projects\\EpicPhysX\\Epic\\2.5.1_57844\\novodex\\SDKs\\Core\\Common\\src\\Scene.cpp";
constexpr const char* BROAD_PHASE_MESSAGE = "BroadPhase update task did not succeed. Error code: %i.";
constexpr const char* CONTACT_MESSAGE = "Manager update task did not succeed. Error code: %i.";
constexpr const char* DYNAMICS_MESSAGE = "Dynamics update task did not succeed. Error code: %i.";
constexpr NxReal SEPARATION_WAKE_COUNTER = 20.0f * 0.02f;
constexpr int CONTINUOUS_CD = 8;
constexpr int VISUALIZE_CONTACT_POINT = 33;
constexpr int VISUALIZE_CONTACT_FORCE = 36;
constexpr int AWAKE_ACTORS = 1;

bool ShowsContacts()
{
    for (int i = VISUALIZE_CONTACT_POINT; i <= VISUALIZE_CONTACT_FORCE; ++i)
        if (GNxSdkParameters[i] != 0.0f)
            return true;
    return false;
}

bool IsInScene(const Body& body) { return body.SceneIndex != -1; }

void WakeIfDynamic(Body& body)
{
    if (IsInScene(body) && body.CanMove())
        body.KeepAwake(SEPARATION_WAKE_COUNTER);
}

ContactPair& GetPair(const InteractionScene& framework, int type, int index)
{
    return *static_cast<ContactPair*>(framework.Interactions[type][index]);
}

// the pairs that are active at the start.
void RefilterPairs(const InteractionScene& framework, int type)
{
    const int count = framework.ActiveInteractionCounts[type];
    for (int i = 0; i < count; ++i)
        GetPair(framework, type, i).Refilter();
}

// a pair where the software finds the contacts. the low level may have changed its parts in this step already.
bool TouchedBefore(const ContactPair& pair, u32 step)
{
    if (pair.Flags & PAIR_TOUCHED_BEFORE)
        return true;
    if (pair.Flags & PAIR_PARTS_TOUCH)
        return pair.TouchStamp != step || pair.SeparationStamp == step;
    return pair.SeparationStamp == step;
}
}

void Body::ReadStep()
{
    PreviousRotation = MassPose.q;
    PreviousMassPosition = MassPose.p;
    struct
    {
        PxdAtomPose pose;
        NxVec3 linear, angular;
    } state;
    static_assert(sizeof(state) == 13 * sizeof(NxReal));
    PxdAtomGetVector(LowLevelBody, PXD_ATOM_STATE, &state.pose.position.x);
    State = (State & ~BODY_SHAPE_QUEUED) | BODY_INERTIA_OUTDATED;
    MassPose = {state.pose.orientation, state.pose.position};
    LinearVelocity = state.linear;
    AngularVelocity = state.angular;
    OnMassPoseChanged();
}

void ContactPair::BeginPartTouch(ContactPart& part)
{
    if (part.Flags & PART_TOUCHES)
        return;
    part.Flags |= PART_TOUCHES;
    if (TouchingParts == 0)
    {
        TouchStamp = OwnerScene->StepStamp;
        if (Type == INTERACTION_TRIGGER)
        {
            Body* const bodies[2] = {Shapes[0]->OwnerBody, Shapes[1]->OwnerBody};
            for (int i = 0; i < 2; ++i)
            {
                if (!bodies[i])
                    continue;
                if (!bodies[1 - i])
                    ++bodies[i]->StaticTouchCount;
                ++bodies[i]->ContactCount;
            }
        }
    }
    ++TouchingParts;
    Flags |= PAIR_PARTS_TOUCH | PAIR_HAD_CONTACTS;
}

bool ContactPair::EndPartTouch(ContactPart& part)
{
    part.Flags &= ~PART_TOUCHES;
    if (--TouchingParts != 0)
        return false;
    OnTouchLost();
    return Type == INTERACTION_TRIGGER;
}

void Scene::WaitForTask(PxdHandle task, const char* message, int line)
{
    const int result = PxdTaskWait(task);
    if (result != PXD_TASK_SUCCEEDED)
    {
        NxReportError(NXE_INTERNAL_ERROR, FILE_NAME, line, nullptr, message, result);
        if (!TaskError)
            TaskError = result;
    }
    PxdTaskRelease(task);
}

void Scene::BeginStep()
{
    Time = TimeStep + Time;
    StepStamp = (StepStamp + 1) & 0x7fffffff;
    const bool debugged = GNxRemoteDebugger->isConnected();
    SceneFlags = debugged ? SceneFlags | SCENE_KEEPS_CONTACT_POINTS : SceneFlags & ~SCENE_KEEPS_CONTACT_POINTS;

    // 8298c928
    for (Effector* effector = Effectors; effector; effector = effector->Next)
        effector->Update();

    for (u32 i = 0; i < ChangedBodies.Size(); ++i)
    {
        ChangedBodies[i]->UpdateKinematicVelocity(TimeStep, InverseTimeStep);
        ChangedBodies[i]->SendChanges();
    }
    ChangedBodies.Truncate(0);

    if (SceneFlags & SCENE_FILTERS_CHANGED)
    {
        RefilterPairs(Framework, INTERACTION_CONTACT);
        RefilterPairs(Framework, INTERACTION_TRIGGER);
        SceneFlags &= ~SCENE_FILTERS_CHANGED;
    }
    else
    {
        if (ShowsContacts() || GNxRemoteDebugger->isConnected())
            RefilterPairs(Framework, INTERACTION_TRIGGER);
        for (u32 i = 0; i < Refilter.Size(); ++i)
            static_cast<ContactPair*>(Refilter[i])->Refilter();
    }
    Refilter.Truncate(0);

    for (u32 i = 0; i < SleepingPages.Size(); ++i)
        SleepingPages[i]->ReleasePage(false);
    SleepingPages.Truncate(0);
    for (u32 i = 0; i < ShapesWithUnusedPages.Size(); ++i)
        ShapesWithUnusedPages[i]->ReleaseUnusedPages();
    ShapesWithUnusedPages.Truncate(0);
}

void Scene::AdvanceWheels()
{
    for (WheelShapeSim* wheel : Wheels)
        wheel->Advance(TimeStep, InverseTimeStep);
    ConnectJoints();
}

void Scene::WakeSeparatedBodies()
{
    StepStatistics[AWAKE_ACTORS].Current += Framework.ActiveActorCount;
    for (u32 i = 0; i < SeparatedBodies.Size(); i += 2)
    {
        Body& a = *SeparatedBodies[i];
        Body& b = *SeparatedBodies[i + 1];
        // two sleeping bodies stay asleep, and one island is still held together by something else.
        const bool sameState = a.Active == b.Active && (!a.Active || a.IslandIndex == b.IslandIndex);
        if (IsInScene(a) && IsInScene(b) && sameState)
            continue;
        WakeIfDynamic(a);
        WakeIfDynamic(b);
    }
    SeparatedBodies.Truncate(0);
}

void Scene::PrepareSolver()
{
    Framework.DeleteReleasedActors();
    const CoreArray<Interaction*>& joints = Framework.Interactions[INTERACTION_JOINT];
    const int jointCount = Framework.ActiveInteractionCounts[INTERACTION_JOINT];
    for (int i = 0; i < jointCount; ++i)
        static_cast<JointInteraction*>(joints[i])->Joint->PreSolve(TimeStep);

    for (u32 island = 0; island < Framework.IslandCount; ++island)
    {
        const CoreArray<u32>& starts = Framework.IslandStarts;
        const u32 end = island == starts.Size() - 1 ? Framework.IslandActors.Size() : starts[island + 1];
        const bool touchesStatic = Framework.IslandHasCounter[island];
        for (u32 i = starts[island]; i < end; ++i)
        {
            PxActor* actor = Framework.IslandActors[i];
            if (actor->Type == PX_ACTOR_BODY)
                static_cast<Body*>(actor)->SendForces(TimeStep, InverseTimeStep, GravityChanged, touchesStatic);
        }
    }
    GravityChanged = false;

    for (WheelShapeSim* wheel : TouchingWheels)
        wheel->UpdateConstraints();
    TouchingWheels.Truncate(0);
}

void Scene::UpdateContactPoints()
{
    const int count = Framework.ActiveInteractionCounts[INTERACTION_CONTACT];
    for (int i = 0; i < count; ++i)
    {
        ContactPair& pair = GetPair(Framework, INTERACTION_CONTACT, i);
        if ((pair.Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH)) && pair.PendingParts)
        {
            pair.MatchPoints();
            pair.UpdatePoints();
        }
        pair.AdjustLowLevelPoints();
    }
}

void Scene::ReadBodies()
{
    CoreArray<Body*> bodies;
    for (u32 i = 0; i < Framework.ActiveActorCount; ++i)
    {
        if (Framework.Actors[i]->Type != PX_ACTOR_BODY)
            continue;
        Body* body = static_cast<Body*>(Framework.Actors[i]);
        body->ReadStep();
        body->ApplyFrozenAxes(TimeStep, InverseTimeStep);
        if ((body->State & BODY_HAS_CCD_SHAPES) || body->Projection)
            bodies.PushBack(body);
    }
    for (u32 i = bodies.Size(); i-- > 0;)
    {
        if (bodies[i]->Projection)
            bodies[i]->Projection->Project();
        bodies[i]->UpdateFastMotion(TimeStep, InverseTimeStep);
    }
}

void Scene::UpdateTouches()
{
    int beganCount = 0, endedCount = 0;
    PxdGetTouchCounts(LowLevel, beganCount, endedCount);
    std::vector<PxdTouch> began(beganCount), ended(endedCount);
    PxdGetTouches(LowLevel, began.data(), ended.data());
    for (const PxdTouch& touch : began)
    {
        ContactPart& part = *static_cast<ContactPart*>(touch.userData);
        part.Pair->BeginPartTouch(part);
    }
    const auto addSeparated = [this](Body* a, Body* b) {
        if (!a || !b)
            return;
        SeparatedBodies.PushBack(a);
        SeparatedBodies.PushBack(b);
    };
    for (const PxdTouch& touch : ended)
    {
        ContactPart& part = *static_cast<ContactPart*>(touch.userData);
        ContactPair& pair = *part.Pair;
        if (pair.EndPartTouch(part))
            addSeparated(pair.Shapes[0]->OwnerBody, pair.Shapes[1]->OwnerBody);
    }

    const int count = Framework.ActiveInteractionCounts[INTERACTION_CONTACT];
    for (int i = 0; i < count; ++i)
    {
        const ContactPair& pair = GetPair(Framework, INTERACTION_CONTACT, i);
        const bool touches = pair.Flags & (PAIR_TOUCHES | PAIR_PARTS_TOUCH);
        if (touches == TouchedBefore(pair, StepStamp))
            continue;
        const int change = touches ? 1 : -1;
        Body* const bodies[2] = {pair.Shapes[0]->OwnerBody, pair.Shapes[1]->OwnerBody};
        for (int k = 0; k < 2; ++k)
        {
            if (!bodies[k])
                continue;
            bodies[k]->ContactCount += change;
            if (bodies[1 - k])
                continue;
            if (!touches)
                bodies[k]->KeepAwake(SEPARATION_WAKE_COUNTER);
            bodies[k]->StaticTouchCount += change;
        }
        if (!touches)
            addSeparated(bodies[0], bodies[1]);
    }
}

void Scene::FinishSolver()
{
    ReadBodies();
    UpdateTouches();
    if (!ShowsContacts())
        return;
    const int count = Framework.ActiveInteractionCounts[INTERACTION_CONTACT];
    for (int i = 0; i < count; ++i)
    {
        ContactPair& pair = GetPair(Framework, INTERACTION_CONTACT, i);
        if (pair.NeedsStream())
            pair.FinishStream();
    }
}

void Scene::ReportEvents()
{
    if (ContactReport || GNxSdkParameters[VISUALIZE_CONTACT_POINT] != 0.0f)
        Contacts->ReportContacts(nullptr, ContactEvents);
    Contacts->UpdateTriggers(TriggerEvents);
}

void Scene::UpdateBroadPhase()
{
    Broad.RemoveOverlaps(ContactEvents);
    const PxdHandle atoms = LowLevel != LowLevelScene ? PxdBroadPhaseUpdate(LowLevel) : 0;
    const PxdHandle shapes = PxdBroadPhaseUpdate(LowLevelScene);
    // the wheels and joints are done while the tasks run.
    AdvanceWheels();
    WaitForTask(shapes, BROAD_PHASE_MESSAGE, 1376);
    if (atoms)
        WaitForTask(atoms, BROAD_PHASE_MESSAGE, 1387);
    Broad.AddOverlaps(this);
}

// 82991d00
void Scene::Step()
{
    for (SceneStatistic& statistic : StepStatistics)
        statistic.Current = 0;
    if (TimeStep == 0.0f)
        return;
    BeginStep();
    Contacts->RequestContacts();
    UpdateBroadPhase();
    Framework.BuildIslands(StepsLeft != 0);
    WakeSeparatedBodies();
    Contacts->GenerateContacts();
    PrepareSolver();
    WaitForTask(PxdContactsUpdate(LowLevel, TimeStep), CONTACT_MESSAGE, 1428);
    UpdateContactPoints();
    WaitForTask(PxdDynamicsUpdate(LowLevel, TimeStep), DYNAMICS_MESSAGE, 1446);
    FinishSolver();

    if (GNxSdkParameters[CONTINUOUS_CD] != 0.0f)
    {
        Contacts->RequestContinuousPass();
        Broad.RemoveOverlaps(ContactEvents);
        WaitForTask(PxdBroadPhaseUpdate(LowLevelScene), BROAD_PHASE_MESSAGE, 1473);
        Broad.AddOverlaps(this);
        Contacts->CollideContinuously();
    }
    for (JointSim* joint = Joints; joint; joint = joint->Next)
        joint->CheckBreaking();
    ReportEvents();
    for (SceneStatistic& statistic : StepStatistics)
        statistic.KeepMaximum();
}
