// the numbers that hold for the whole sdk.
#pragma once

#include "NxMath.h"

enum NxParameter : u32
{
    NX_PENALTY_FORCE = 0,
    NX_SKIN_WIDTH = 1,
    NX_DEFAULT_SLEEP_LIN_VEL_SQUARED = 2,
    NX_DEFAULT_SLEEP_ANG_VEL_SQUARED = 3,
    NX_BOUNCE_THRESHOLD = 4,
    NX_DYN_FRICT_SCALING = 5,
    NX_STA_FRICT_SCALING = 6,
    NX_MAX_ANGULAR_VELOCITY = 7,
    NX_VISUALIZATION_SCALE = 9,
    NX_VISUALIZE_WORLD_AXES = 10,
    NX_VISUALIZE_BODY_AXES = 11,
    NX_VISUALIZE_BODY_MASS_AXES = 12,
    NX_VISUALIZE_BODY_LIN_VELOCITY = 13,
    NX_VISUALIZE_BODY_ANG_VELOCITY = 14,
    NX_VISUALIZE_BODY_SLEEP = 26,
    NX_VISUALIZE_JOINT_LOCAL_AXES = 27,
    NX_VISUALIZE_JOINT_WORLD_AXES = 28,
    NX_VISUALIZE_JOINT_LIMITS = 29,
    NX_VISUALIZE_JOINT_ERROR = 30,
    NX_VISUALIZE_CONTACT_POINT = 33,
    NX_VISUALIZE_CONTACT_NORMAL = 34,
    NX_VISUALIZE_CONTACT_ERROR = 35,
    NX_VISUALIZE_CONTACT_FORCE = 36,
    NX_VISUALIZE_ACTOR_AXES = 37,
    NX_VISUALIZE_COLLISION_AABBS = 38,
    NX_VISUALIZE_COLLISION_SHAPES = 39,
    NX_VISUALIZE_COLLISION_AXES = 40,
    NX_VISUALIZE_COLLISION_SPHERES = 45,
    NX_VISUALIZE_COLLISION_CCD = 50,
    NX_VISUALIZE_COLLISION_SKELETONS = 51,
    NX_PARAMS_NUM_VALUES = 75,
    // an old name for the skin: minus half the width.
    NX_MIN_SEPARATION_FOR_PENALTY = 76,
};

// 82bd291c: the parameter store of the sdk object.
class NxParameterSource
{
public:
    virtual int getVersionNumber() const { return 100; }                            // 82951c70
    virtual int getInterfaceType() const { return 0; }
    virtual NxReal getParameter(NxParameter parameter) const = 0;   // 0c

protected:
    ~NxParameterSource() = default;
};
extern NxParameterSource* GNxParameters;
