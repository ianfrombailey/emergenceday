// the islands of bodies that joints connect: a union by rank whose members are also a list.
#include <utility>

#include "Body.h"
#include "JointSim.h"
#include "NxDebugRenderable.h"
#include "ProjectionTree.h"
#include "Scene.h"

namespace
{
constexpr int VISUALIZE_BODY_JOINT_GROUPS = 0x16;
constexpr NxReal ResetWakeCounter = 0.39999998f;
constexpr NxReal JointWakeCounter = 20.0f * 0.02f;
constexpr NxU32 RootColor = 0xffffff00;
constexpr NxU32 MemberColor = 0xffffffff;
}

// 829acee8
Body* Body::GetIslandRoot()
{
    if (IslandRoot != this)
        IslandRoot = IslandRoot->GetIslandRoot();
    return IslandRoot;
}

// 829acf28
void Body::MergeIslands(Body* other)
{
    Body* parent = other->GetIslandRoot();
    Body* child = GetIslandRoot();
    if (child == parent)
        return;
    if (child->IslandRank > parent->IslandRank)
        std::swap(parent, child);
    else
        ++parent->IslandRank;
    child->IslandRoot = parent->IslandRoot;
    parent->IslandTail->NextInIsland = child;
    parent->IslandTail = child->IslandTail;
    parent->State |= BODY_ISLAND_CHANGED;
    parent->IslandSize += child->IslandSize;
    child->State &= ~BODY_ISLAND_CHANGED;
}

// 829acfe8
void Body::UpdateProjection()
{
    Body* root = GetIslandRoot();
    if (!(root->State & BODY_ISLAND_CHANGED))
        return;
    // 829ab7a8
    root->State &= ~BODY_ISLAND_CHANGED;
    if (ProjectionForest* projection = ProjectionForest::Build(root))
        root->Projection = projection;
}

// 829adad8
void Body::MarkIslandChanged()
{
    Body* root = GetIslandRoot();
    if (root->Projection)
        root->State |= BODY_ISLAND_CHANGED;
}

// 829ae880
void Body::ResetIsland(bool wake)
{
    if (IslandRoot == this)
    {
        delete Projection;
        Projection = nullptr;
    }
    IslandRoot = this;
    IslandTail = this;
    IslandRank = 0;
    NextInIsland = nullptr;
    IslandSize = 1;
    Joints[0] = Joints[1] = nullptr;
    State &= ~BODY_ISLAND_CHANGED;
    if (wake)
        KeepAwake(ResetWakeCounter);
}

// 829aef10
void Body::AddJoint(JointSim* joint)
{
    const auto prepare = [](Body* body) {
        Body* root = body->GetIslandRoot();
        delete root->Projection;
        root->Projection = nullptr;
        return root;
    };
    Body* other = nullptr;
    if (joint->GetBody(0))
    {
        KeepAwake(JointWakeCounter);
        other = joint->GetBody(1);
    }
    Body* root = prepare(this);
    if (!other)
    {
        joint->NextOfBody[0] = Joints[0];
        Joints[0] = joint;
        root->State |= BODY_ISLAND_CHANGED;
        return;
    }
    other->KeepAwake(JointWakeCounter);
    prepare(other);
    const bool otherIsFirst = other->Id < Id;
    Body* first = otherIsFirst ? other : this;
    Body* second = otherIsFirst ? this : other;
    joint->NextOfBody[0] = first->Joints[0];
    first->Joints[0] = joint;
    joint->NextOfBody[1] = second->Joints[1];
    second->Joints[1] = joint;
    MergeIslands(other);
}

// 829b1e08
void Body::DissolveIsland(const JointSim* except, CoreArray<JointSim*>& joints)
{
    for (Body* body = GetIslandRoot(); body;)
    {
        for (JointSim* joint = body->Joints[0]; joint;)
        {
            if (joint != except)
                joints.PushBack(joint);
            JointSim* next = joint->NextOfBody[0];
            joint->NextOfBody[0] = joint->NextOfBody[1] = nullptr;
            joint = next;
        }
        Body* next = body->NextInIsland;
        body->ResetIsland(true);
        body = next;
    }
}

// 829adb28
bool Body::IsCollisionDisabledWith(const Body* other) const
{
    const auto find = [](const Body* owner, const Body* body) {
        const JointSim* joint = owner->Joints[0];
        while (joint && joint->GetBody(0) != body && joint->GetBody(1) != body)
            joint = joint->NextOfBody[0];
        return joint;
    };
    const JointSim* joint = find(this, other);
    if (!joint)
        joint = find(other, this);
    return joint && !(joint->Flags & JOINT_COLLISION_ENABLED);
}

// 829ad8d0
void Body::VisualizeIsland(NxDebugRenderable& renderable)
{
    if (!(Flags & BODY_VISUALIZATION) || GNxSdkParameters[VISUALIZE_BODY_JOINT_GROUPS] == 0.0f)
        return;
    if (Projection)
        Projection->Visualize(renderable);
    if (IslandRoot != this)
        renderable.AddLine(MassPose.p, IslandRoot->MassPose.p, RootColor);
    if (NextInIsland)
        renderable.AddLine(MassPose.p, NextInIsland->MassPose.p, MemberColor);
}
