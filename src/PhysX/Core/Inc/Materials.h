// what the materials of two shapes make together. numbers are console offsets.
#pragma once

#include "NxMath.h"

class ShapeSim;

enum NxMaterialFlag : u32
{
    NX_MF_ANISOTROPIC = 0x1,
    NX_MF_DISABLE_FRICTION = 0x10,
    NX_MF_DISABLE_STRONG_FRICTION = 0x20,
};

enum NxCombineMode : s32
{
    NX_CM_AVERAGE = 0,
    NX_CM_MIN = 1,
    NX_CM_MULTIPLY = 2,
    NX_CM_MAX = 3,
};

struct NxMaterial
{
    NxReal dynamicFriction = 0.0f;                      // 00
    NxReal staticFriction = 0.0f;                       // 04
    NxReal restitution = 0.0f;                          // 08
    NxReal dynamicFrictionV = 0.0f;                     // 0c
    NxReal staticFrictionV = 0.0f;                      // 10
    NxVec3 dirOfAnisotropy{1.0f, 0.0f, 0.0f};           // 14
    u32 flags = 0;                                      // 20
    NxCombineMode frictionCombineMode = NX_CM_AVERAGE;      // 24
    NxCombineMode restitutionCombineMode = NX_CM_AVERAGE;   // 28
};

// one friction for each of the two directions along the surface.
struct CombinedFriction
{
    NxReal Static[2] = {};                              // 00
    NxReal Dynamic[2] = {};                             // 08
    NxVec3 Direction;                                   // 10: of the anisotropy, in the world
    u32 Flags = 0;                                      // 1c: a NxMaterialFlag
};

NxReal CombineRestitution(const NxMaterial& a, const NxMaterial& b);
// both materials have the same friction in every direction.
void CombineFriction(const NxMaterial& a, const NxMaterial& b, CombinedFriction& out);
// the tangents are the directions that the two frictions belong to.
void CombineFriction(ShapeSim* const shapes[2], const NxMaterial& a, const NxMaterial& b, const NxVec3& normal, CombinedFriction& out,
                     NxVec3& tangent0, NxVec3& tangent1);
void CombineAnisotropicFriction(ShapeSim* const shapes[2], const NxMaterial& a, const NxMaterial& b, const NxVec3& normal, CombinedFriction& out,
                                NxVec3& tangent0, NxVec3& tangent1);
