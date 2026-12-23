// what a ray finds, as the api gives it to the game.
#pragma once

#include "NxMath.h"

class NxShape;

// what a query wants, and what a hit has.
enum NxRaycastBit : u32
{
    NX_RAYCAST_SHAPE = 0x1,
    NX_RAYCAST_IMPACT = 0x2,
    NX_RAYCAST_NORMAL = 0x4,
    NX_RAYCAST_FACE_INDEX = 0x8,
    NX_RAYCAST_DISTANCE = 0x10,
    NX_RAYCAST_UV = 0x20,
    NX_RAYCAST_FACE_NORMAL = 0x40,
    NX_RAYCAST_MATERIAL = 0x80,
};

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
