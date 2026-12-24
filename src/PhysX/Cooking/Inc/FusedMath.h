// products with the rounding of the console's fused multiply-add, for cooked data that has to match to the last bit.
#pragma once

#include "NxMath.h"

inline NxVec3 FusedCross(const NxVec3& a, const NxVec3& b)
{
    return {std::fma(a.y, b.z, -(b.y * a.z)), std::fma(a.z, b.x, -(b.z * a.x)), std::fma(a.x, b.y, -(b.x * a.y))};
}

// the last product is the one that is rounded first.
inline NxReal FusedDot(NxReal a0, NxReal b0, NxReal a1, NxReal b1, NxReal a2, NxReal b2)
{
    return std::fma(a0, b0, std::fma(a1, b1, a2 * b2));
}
