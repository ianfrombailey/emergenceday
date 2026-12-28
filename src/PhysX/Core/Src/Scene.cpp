// the lists of joints and bodies in the simulation scene.
#include "Scene.h"
#include "ContactPair.h"

#include "Body.h"
#include "JointSim.h"

namespace
{
const char SceneFile[] = NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\Scene.cpp");

// takes the joint out of a list, false when it is not there.
bool Unlink(JointSim*& first, const JointSim* joint)
{
    for (JointSim** link = &first; *link; link = &(*link)->Next)
    {
        if (*link != joint)
            continue;
        *link = joint->Next;
        return true;
    }
    return false;
}

template<class T>
bool RemoveAll(CoreArray<T>& list, T value)
{
    bool removed = false;
    for (u32 i = 0; i < list.Size();)
    {
        if (list[i] != value)
        {
            ++i;
            continue;
        }
        list.ReplaceWithLast(i);
        removed = true;
    }
    return removed;
}
}

// 82991b80
void Scene::AddJoint(JointSim* joint)
{
    if (joint->Flags & JOINT_IN_SCENE)
    {
        NxReportError(NXE_INVALID_OPERATION, SceneFile, 0x439, nullptr, "Scene::addJoint: joint is already in a scene.");
        return;
    }
    joint->Flags |= JOINT_IN_SCENE;
    joint->Next = Joints;
    Joints = joint;
    JointsToConnect.PushBack(joint);
    joint->SetScene(this);
    ++JointCount;
}

// 8298e730
void Scene::RemoveJoint(JointSim* joint)
{
    // the game may release joints when it hears of a broken one: what is still to be told of them goes with them
    for (JointBreakEvent* event = JointBreaks; event; event = event->next)
        if (event->joint == joint)
            event->joint = nullptr;
    if (!(joint->Flags & JOINT_IN_SCENE))
    {
        if (!Unlink(BrokenJoints, joint))
            NxReportError(NXE_DB_WARNING, SceneFile, 0x467, nullptr, "Scene::removeJoint: joint is not in the scene.");
        return;
    }
    --JointCount;
    Body* body = joint->GetBody(0) ? joint->GetBody(0) : joint->GetBody(1);
    if (body)
        body->DissolveIsland(joint, JointsToConnect);
    // the console skips the element that takes the place of a removed one. a joint is in the list only once.
    RemoveAll(JointsToConnect, joint);
    if (!Unlink(Joints, joint))
    {
        NxReportError(NXE_INVALID_OPERATION, SceneFile, 0x4a3, nullptr, "Scene::removeJoint: joint is not in the scene.");
        return;
    }
    joint->Next = nullptr;
    joint->SetScene(nullptr);
}

// 8298c870
void Scene::AddBrokenJoint(JointSim* joint)
{
    joint->Next = BrokenJoints;
    BrokenJoints = joint;
}

// 8298e928
void Scene::ConnectJoints()
{
    const auto getBody = [](const JointSim* joint) { return joint->GetBody(0) ? joint->GetBody(0) : joint->GetBody(1); };
    for (JointSim* joint : JointsToConnect)
        if (Body* body = getBody(joint))
            body->AddJoint(joint);
    for (JointSim* joint : JointsToConnect)
        getBody(joint)->UpdateProjection();
    JointsToConnect.Truncate(0);
}

// 8298f588
void Scene::RemoveBody(Body* body)
{
    body->DissolveIsland(nullptr, JointsToConnect);
    body->ResetIsland(true);
    // a joint that breaks leaves the list, another one is in its place then.
    for (u32 i = 0; i < JointsToConnect.Size();)
    {
        JointSim* joint = JointsToConnect[i];
        joint->OnBodyRemoved(body);
        if (i < JointsToConnect.Size() && JointsToConnect[i] == joint)
            ++i;
    }
    RemoveAll(SleepingActors, body->ApiActor);
    RemoveAll(WokenActors, body->ApiActor);
    RemoveChangedBody(body);
}

// 8298f398
bool Scene::RemoveChangedBody(Body* body) { return RemoveAll(ChangedBodies, body); }

// 82990688
void Scene::AddSleepingBody(Body* body)
{
    if (body->ApiActor)
        SleepingActors.PushBack(body->ApiActor);
}

// 829907a0
void Scene::AddWokenBody(Body* body)
{
    if (body->ApiActor)
        WokenActors.PushBack(body->ApiActor);
}

// 8298f300
void Scene::ForgetPair(ContactPair* pair)
{
    for (u32 i = 0; i < Refilter.Size();)
        if (Refilter[i] == pair)
            Refilter.ReplaceWithLast(i);
        else
            ++i;
}
