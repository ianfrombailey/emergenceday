#include "ProjectionTree.h"

#include <utility>

#include "Body.h"
#include "JointSim.h"
#include "NxDebugRenderable.h"

namespace
{
enum Parameter
{
    VISUALIZATION_SCALE = 0x09,
    VISUALIZE_BODY_JOINT_GROUPS = 0x16,
};

constexpr NxU32 LinkColor = 0xa000;
constexpr NxU32 AxisColor = 0xff0000;

constexpr u32 FixedJointWeight = 100000;
constexpr u32 FixedProjectingWeight = 100;
constexpr u32 JointWeight = 1000;

struct Candidate
{
    Body* body = nullptr;
    JointSim* fixedJoint = nullptr;     // to the world or to a kinematic body
    u32 weight = 0;
};

Body* GetOtherBody(const JointSim& joint, const Body* body)
{
    return joint.GetBody(0) == body ? joint.GetBody(1) : joint.GetBody(0);
}

bool IsFixed(const Body* body) { return !body || (body->GetFlags() & BODY_KINEMATIC); }

// 829aae30
void AddJoint(Candidate& candidate, JointSim* joint)
{
    if (!IsFixed(GetOtherBody(*joint, candidate.body)))
    {
        candidate.weight += JointWeight;
        return;
    }
    candidate.weight += FixedJointWeight;
    if (joint->GetProjectionMode() != NX_JPM_NONE)
        candidate.weight += FixedProjectingWeight;
    candidate.fixedJoint = joint;
}

// 829aaff8: the highest weight first. candidates of equal weight keep the order that this version of the sort gives them.
void SortCandidates(Candidate* first, Candidate* last)
{
    while (true)
    {
        const u32 pivot = first[(last - first) / 4].weight;
        Candidate* left = first;
        Candidate* right = last;
        while (left <= right)
        {
            while (left->weight > pivot)
                ++left;
            while (right->weight < pivot)
                --right;
            if (left > right)
                break;
            if (left != right)
                std::swap(*left, *right);
            ++left;
            --right;
        }
        if (first < right)
            SortCandidates(first, right);
        first = left;
        if (left >= last)
            return;
    }
}

// 829aaef8: the bodies that are not in a tree yet become children.
ProjectionNode* BuildTree(ProjectionNode* parent, Body* body, JointSim* joint)
{
    body->State |= BODY_IN_PROJECTION_TREE;
    // 82a305c8
    ProjectionNode* node = new ProjectionNode(parent, body, joint);
    for (int list = 0; list < 2; ++list)
    {
        for (JointSim* next = body->Joints[list]; next; next = next->NextOfBody[list])
        {
            if (next == joint)
                continue;
            Body* other = GetOtherBody(*next, body);
            if (!IsFixed(other) && !(other->State & BODY_IN_PROJECTION_TREE))
                BuildTree(node, other, next);
        }
    }
    return node;
}
}

// 82a63858, 82a30660
ProjectionNode::ProjectionNode(ProjectionNode* parent, Body* body, JointSim* joint)
    : NodeBody(body), ParentJoint(joint), Parent(parent)
{
    if (!parent)
        return;
    NextSibling = parent->FirstChild;
    parent->FirstChild = this;
}

// 82a639f0, 82a30750, 82a306c8
ProjectionNode::~ProjectionNode()
{
    for (ProjectionNode* child = FirstChild; child;)
    {
        ProjectionNode* next = child->NextSibling;
        delete child;
        child = next;
    }
}

// 82a63898
void ProjectionNode::Advance(NxReal timeStep)
{
    for (ProjectionNode* child = FirstChild; child; child = child->NextSibling)
        child->Advance(timeStep);
}

// 82a638f8
void ProjectionNode::Project()
{
    if (ParentJoint && !(IsFixed(ParentJoint->GetBody(0)) && IsFixed(ParentJoint->GetBody(1))) &&
        ParentJoint->GetProjectionMode() != NX_JPM_NONE)
        ParentJoint->ProjectBody(NodeBody);
    for (ProjectionNode* child = FirstChild; child; child = child->NextSibling)
        child->Project();
}

// 82a307b8
void ProjectionNode::Visualize(NxDebugRenderable& renderable) const
{
    if (!NodeBody)
        return;
    const Pose& pose = NodeBody->MassPose;
    if (Parent && Parent->NodeBody)
    {
        renderable.AddLine(pose.p, Parent->NodeBody->MassPose.p, LinkColor);
    }
    else
    {
        const NxReal length = GNxSdkParameters[VISUALIZE_BODY_JOINT_GROUPS] * GNxSdkParameters[VISUALIZATION_SCALE];
        NxMat33 rotation;
        rotation.FromQuat(pose.q);
        for (int i = 0; i < 3; ++i)
            renderable.AddLine(pose.p, pose.p + rotation.GetColumn(i) * length, AxisColor);
    }
    for (const ProjectionNode* child = FirstChild; child; child = child->NextSibling)
        child->Visualize(renderable);
}

// 829ab3f8
ProjectionForest* ProjectionForest::Build(Body* islandRoot)
{
    NxArray<Candidate> candidates;
    for (Body* body = islandRoot; body; body = body->NextInIsland)
    {
        body->State &= ~BODY_IN_PROJECTION_TREE;
        Candidate candidate;
        candidate.body = body;
        for (int list = 0; list < 2; ++list)
            for (JointSim* joint = body->Joints[list]; joint; joint = joint->NextOfBody[list])
                AddJoint(candidate, joint);
        candidates.PushBack(candidate);
    }
    if (candidates.Size() == 0)
        return nullptr;
    SortCandidates(candidates.begin(), candidates.end() - 1);
    ProjectionForest* forest = nullptr;
    for (const Candidate& candidate : candidates)
    {
        if (candidate.body->State & BODY_IN_PROJECTION_TREE)
            continue;
        ProjectionNode* tree = BuildTree(nullptr, candidate.body, candidate.fixedJoint);
        if (!forest)
            forest = new ProjectionForest;
        forest->Trees.PushBack(tree);
    }
    return forest;
}

// 829ab250
ProjectionForest::~ProjectionForest()
{
    for (ProjectionNode* tree : Trees)
        delete tree;
}

// 829ab1d8
void ProjectionForest::Project()
{
    for (ProjectionNode* tree : Trees)
        tree->Project();
}

// 829ab160
void ProjectionForest::Visualize(NxDebugRenderable& renderable) const
{
    for (u32 i = 0; i < Trees.Size(); ++i)
        Trees[i]->Visualize(renderable);
}
