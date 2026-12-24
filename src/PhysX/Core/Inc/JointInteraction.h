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
    // the low level joint goes away while both bodies sleep.
    void OnDeactivate() override;                       // 829b6100

    JointSim* Joint;                                    // 1c
};
