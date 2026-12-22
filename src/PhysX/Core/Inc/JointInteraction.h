// connects the actors of a joint, so they share an island.
#pragma once

#include "InteractionScene.h"

class JointSim;

class JointInteraction final : public Interaction
{
public:
    explicit JointInteraction(JointSim* joint);
    ~JointInteraction() override;

    bool IsActive() const override;
    bool ConnectsIslands() const override;

    JointSim* Joint;                                    // 1c
};
