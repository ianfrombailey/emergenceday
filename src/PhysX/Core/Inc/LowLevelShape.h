// the shape of the low level, only what the simulation shapes call.
#pragma once

#include "Pose.h"

class ShapeSim;

class LowLevelShape
{
public:
    void SetPose(const Pose& pose);                     // 82a41288
    void Release();                                     // 82a40f18
};

Pose GetPlanePose(const ShapeSim& plane);               // 829ef0a8
