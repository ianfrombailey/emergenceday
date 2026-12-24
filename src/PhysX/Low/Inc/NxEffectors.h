// springs between two bodies that are not joints.
#pragma once

#include "NxMath.h"

class NxActor;
class NxScene;

struct NxSpringAndDamperEffectorDesc
{
    NxActor* body1 = nullptr;                   // 00
    NxActor* body2 = nullptr;                   // 04
    NxVec3 pos1 = NxVec3(0.0f, 0.0f, 0.0f);     // 08
    NxVec3 pos2 = NxVec3(0.0f, 0.0f, 0.0f);     // 14
    NxReal springDistCompressSaturate = 0.0f;   // 20
    NxReal springDistRelaxed = 0.0f;            // 24
    NxReal springDistStretchSaturate = 0.0f;    // 28
    NxReal springMaxCompressForce = 0.0f;       // 2c
    NxReal springMaxStretchForce = 0.0f;        // 30
    NxReal damperVelCompressSaturate = 0.0f;    // 34
    NxReal damperVelStretchSaturate = 0.0f;     // 38
    NxReal damperMaxCompressForce = 0.0f;       // 3c
    NxReal damperMaxStretchForce = 0.0f;        // 40
};

class NxSpringAndDamperEffector
{
public:
    virtual ~NxSpringAndDamperEffector() = default;
    // null for the world. the positions are in the world
    virtual void setBodies(NxActor* body1, const NxVec3& global1, NxActor* body2, const NxVec3& global2) = 0;   // 10
    virtual void setLinearSpring(NxReal distCompressSaturate, NxReal distRelaxed, NxReal distStretchSaturate,
                                 NxReal maxCompressForce, NxReal maxStretchForce) = 0;                          // 14
    virtual void getLinearSpring(NxReal& distCompressSaturate, NxReal& distRelaxed, NxReal& distStretchSaturate,
                                 NxReal& maxCompressForce, NxReal& maxStretchForce) = 0;                        // 18
    virtual void setLinearDamper(NxReal velCompressSaturate, NxReal velStretchSaturate, NxReal maxCompressForce,
                                 NxReal maxStretchForce) = 0;                                                   // 1c
    virtual void getLinearDamper(NxReal& velCompressSaturate, NxReal& velStretchSaturate, NxReal& maxCompressForce,
                                 NxReal& maxStretchForce) = 0;                                                  // 20
};
