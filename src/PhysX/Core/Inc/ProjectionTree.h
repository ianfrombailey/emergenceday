// the order in which the joints of an island move their bodies back: a tree from the most fixed body to the leaves.
#pragma once

#include "CoreArray.h"

class Body;
class JointSim;
class NxDebugRenderable;

class ProjectionNode : public CoreObject
{
public:
    // the joint connects the body to the parent's body.
    ProjectionNode(ProjectionNode* parent, Body* body, JointSim* joint);
    ~ProjectionNode();

    void Project();
    void Visualize(NxDebugRenderable& renderable) const;
    // passes the step on to the children, no node does anything with it.
    void Advance(NxReal timeStep);

private:
    Body* NodeBody;                     // 14
    JointSim* ParentJoint;              // 18
    ProjectionNode* Parent;             // 08
    ProjectionNode* FirstChild = nullptr;   // 0c
    ProjectionNode* NextSibling = nullptr;  // 10
};

class ProjectionForest : public CoreObject
{
public:
    ~ProjectionForest();

    static ProjectionForest* Build(Body* islandRoot);

    void Project();
    void Visualize(NxDebugRenderable& renderable) const;

private:
    CoreArray<ProjectionNode*> Trees;   // 14
};
