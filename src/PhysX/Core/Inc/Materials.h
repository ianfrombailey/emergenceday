// what the materials of two shapes make together. numbers are console offsets.
#pragma once

#include "NxMaterial.h"

class ShapeSim;

// one friction for each of the two directions along the surface.
struct CombinedFriction
{
    NxReal Static[2] = {};                              // 00
    NxReal Dynamic[2] = {};                             // 08
    NxVec3 Direction;                                   // 10: of the anisotropy, in the world
    u32 Flags = 0;                                      // 1c: a NxMaterialFlag
};

NxReal CombineRestitution(const NxMaterialDesc& a, const NxMaterialDesc& b);
// both materials have the same friction in every direction.
void CombineFriction(const NxMaterialDesc& a, const NxMaterialDesc& b, CombinedFriction& out);
// the tangents are the directions that the two frictions belong to.
void CombineFriction(ShapeSim* const shapes[2], const NxMaterialDesc& a, const NxMaterialDesc& b, const NxVec3& normal, CombinedFriction& out,
                     NxVec3& tangent0, NxVec3& tangent1);
void CombineAnisotropicFriction(ShapeSim* const shapes[2], const NxMaterialDesc& a, const NxMaterialDesc& b, const NxVec3& normal, CombinedFriction& out,
                                NxVec3& tangent0, NxVec3& tangent1);
