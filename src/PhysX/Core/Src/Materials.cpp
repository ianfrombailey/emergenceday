#include "Materials.h"

#include "PxdConstraint.h"
#include "ShapeSim.h"

#include <algorithm>
#include <cmath>

void NxNormalToTangents(const NxVec3& normal, NxVec3& tangent1, NxVec3& tangent2);

namespace
{
constexpr int DYNAMIC_FRICTION_SCALING = 5;
constexpr int STATIC_FRICTION_SCALING = 6;
constexpr NxReal MIN_DIRECTION_LENGTH = 0.01f;

NxReal Combine(NxCombineMode mode, NxReal a, NxReal b)
{
    switch (mode)
    {
    case NX_CM_AVERAGE: return (a + b) * 0.5f;
    case NX_CM_MIN: return a - b >= 0.0f ? b : a;
    case NX_CM_MULTIPLY: return a * b;
    default: return a - b >= 0.0f ? a : b;
    }
}

NxVec3 CrossProduct(const NxVec3& a, const NxVec3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

// 82a41738: the friction of the anisotropic material on the other one, and its direction in the world.
void CombineDirections(ShapeSim& shape, const NxMaterialDesc& anisotropic, const NxMaterialDesc& other, CombinedFriction& out)
{
    NxReal otherStatic = other.staticFriction;
    NxReal otherDynamic = other.dynamicFriction;
    if (other.flags & NX_MF_ANISOTROPIC)
    {
        otherStatic = (other.staticFrictionV + other.staticFriction) * 0.5f;
        otherDynamic = (other.dynamicFrictionV + other.dynamicFriction) * 0.5f;
    }
    out.Direction = shape.GetWorldPose().M.Multiply(anisotropic.dirOfAnisotropy);

    const NxCombineMode mode = std::max(anisotropic.frictionCombineMode, other.frictionCombineMode);
    const NxReal dynamicScale = GNxSdkParameters[DYNAMIC_FRICTION_SCALING];
    const NxReal staticScale = GNxSdkParameters[STATIC_FRICTION_SCALING];
    out.Dynamic[0] = std::max(Combine(mode, anisotropic.dynamicFriction, otherDynamic) * dynamicScale, 0.0f);
    out.Dynamic[1] = std::max(std::min(Combine(mode, anisotropic.dynamicFrictionV, otherDynamic) * dynamicScale, 1.0f), 0.0f);
    out.Static[0] = std::max(Combine(mode, anisotropic.staticFriction, otherStatic) * staticScale, out.Dynamic[0]);
    out.Static[1] = std::max(Combine(mode, anisotropic.staticFrictionV, otherStatic) * staticScale, out.Dynamic[1]);
}
}

// 82a41390
NxReal CombineRestitution(const NxMaterialDesc& a, const NxMaterialDesc& b)
{
    return Combine(std::max(a.restitutionCombineMode, b.restitutionCombineMode), a.restitution, b.restitution);
}

// 82a41618
void CombineFriction(const NxMaterialDesc& a, const NxMaterialDesc& b, CombinedFriction& out)
{
    out.Flags = a.flags | b.flags;
    const NxCombineMode mode = std::max(a.frictionCombineMode, b.frictionCombineMode);
    const NxReal dynamicFriction =
        std::max(Combine(mode, a.dynamicFriction, b.dynamicFriction) * GNxSdkParameters[DYNAMIC_FRICTION_SCALING], 0.0f);
    out.Dynamic[0] = out.Dynamic[1] = dynamicFriction;
    out.Static[0] = out.Static[1] =
        std::max(Combine(mode, a.staticFriction, b.staticFriction) * GNxSdkParameters[STATIC_FRICTION_SCALING], dynamicFriction);
}

// 82a41ba8
void CombineAnisotropicFriction(ShapeSim* const shapes[2], const NxMaterialDesc& a, const NxMaterialDesc& b, const NxVec3& normal, CombinedFriction& out,
                                NxVec3& tangent0, NxVec3& tangent1)
{
    out.Flags = (a.flags | b.flags) & (NX_MF_DISABLE_FRICTION | NX_MF_DISABLE_STRONG_FRICTION);
    // any flag counts as anisotropic here. with two of them the larger difference wins.
    const bool useFirst = b.flags == 0 ||
        (a.flags != 0 && std::fabs(a.dynamicFriction - a.dynamicFrictionV) > std::fabs(b.dynamicFriction - b.dynamicFrictionV));
    if (useFirst)
        CombineDirections(*shapes[0], a, b, out);
    else
        CombineDirections(*shapes[1], b, a, out);

    tangent0 = CrossProduct(out.Direction, normal);
    const NxReal length = std::sqrt(tangent0.Dot(tangent0));
    if (length > MIN_DIRECTION_LENGTH)
    {
        tangent0 = tangent0 * (1.0f / length);
        tangent1 = CrossProduct(normal, tangent0);
        out.Flags |= NX_MF_ANISOTROPIC;
        return;
    }
    // the direction points out of the surface.
    NxNormalToTangents(normal, tangent0, tangent1);
    out.Dynamic[0] = out.Dynamic[1] = (out.Dynamic[0] + out.Dynamic[1]) * 0.5f;
    out.Static[0] = out.Static[1] = (out.Static[0] + out.Static[1]) * 0.5f;
}

// 82a41d70
void CombineFriction(ShapeSim* const shapes[2], const NxMaterialDesc& a, const NxMaterialDesc& b, const NxVec3& normal, CombinedFriction& out,
                     NxVec3& tangent0, NxVec3& tangent1)
{
    if ((a.flags | b.flags) & NX_MF_ANISOTROPIC)
    {
        CombineAnisotropicFriction(shapes, a, b, normal, out, tangent0, tangent1);
        return;
    }
    CombineFriction(a, b, out);
    out.Flags &= NX_MF_DISABLE_FRICTION | NX_MF_DISABLE_STRONG_FRICTION;
    NxNormalToTangents(normal, tangent0, tangent1);
}
