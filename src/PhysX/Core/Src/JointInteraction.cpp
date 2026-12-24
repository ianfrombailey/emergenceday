#include "JointInteraction.h"

#include "Body.h"
#include "JointSim.h"
#include "Scene.h"

namespace
{
PxActor* ActorOf(const JointSim* joint, int index)
{
    if (Body* body = joint->GetBody(index))
        return body;
    return joint->GetScene()->StaticActor;
}
}

// 829b6788
JointInteraction::JointInteraction(JointSim* joint)
    : Interaction(ActorOf(joint, 0), ActorOf(joint, 1), INTERACTION_JOINT), Joint(joint)
{
    Register();
}

// 829b5fc8
JointInteraction::~JointInteraction()
{
    Unregister();
}

// 829b6040
bool JointInteraction::IsActive() const
{
    if (Joint->GetBody(0) && !Actors[0]->Active)
        return false;
    return !Joint->GetBody(1) || Actors[1]->Active;
}

// 829b6100
void JointInteraction::OnDeactivate() { Joint->InvalidateConstraints(); }

// 829b60d8
bool JointInteraction::ConnectsIslands() const
{
    return (Joint->Flags & JOINT_STATE_MASK) != NX_JS_BROKEN << JOINT_STATE_SHIFT;
}
