// what a ray finds, as the api gives it to the game.
#pragma once

#include "NxMath.h"

class NxShape;

struct NxRaycastHit
{
    NxShape* shape = nullptr;                           // 00
    NxVec3 worldImpact;                                 // 04
    NxVec3 worldNormal;                                 // 10
    u32 faceID = 0;                                     // 1c
    u32 internalFaceID = 0;                             // 20
    NxReal distance = 0.0f;                             // 24
    NxReal u = 0.0f;                                    // 28
    NxReal v = 0.0f;                                    // 2c
    u16 materialIndex = 0;                              // 30
    u32 flags = 0;                                      // 34
};
