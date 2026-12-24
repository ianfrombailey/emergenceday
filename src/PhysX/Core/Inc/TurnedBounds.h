// bounds around points that turn.
#pragma once

#include "NxMath.h"

#include <algorithm>
#include <cmath>

inline NxBounds3 GetEmptyBounds() { return {{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}}; }

inline NxMat33 GetTurn(const NxVec3& axis, NxReal angle)
{
    const NxVec3 half = axis * std::sin(angle * 0.5f);
    NxMat33 turn;
    turn.FromQuat({half.x, half.y, half.z, std::cos(angle * 0.5f)});
    return turn;
}

// grows by the arc of the point. an arc that passes its furthest point along an axis of the world reaches it.
inline void AddTurnedPoint(const NxVec3& point, const NxVec3& axis, const NxVec3& center, const NxMat33& turn, NxBounds3& bounds)
{
    constexpr NxReal MARGIN = 0.0001f;
    const NxVec3 foot = center + axis * axis.Dot(point - center);
    const NxVec3 start = point - foot, turned = turn.Multiply(start);
    const NxVec3 end = turned + foot;
    const NxVec3 startWay = start.Cross(axis), endWay = turned.Cross(axis);
    const NxReal radiusSquared = start.Dot(start);
    const auto add = [&](NxReal NxVec3::*part) {
        const NxReal a = point.*part, b = end.*part;
        NxReal low = std::min(a, b), high = std::max(a, b);
        if (std::signbit(startWay.*part) != std::signbit(endWay.*part))
        {
            const NxReal reach = std::sqrt(radiusSquared * std::fabs(1.0f - axis.*part * axis.*part));
            if ((a + b) * 0.5f > foot.*part)
                high = foot.*part + reach;
            else
                low = foot.*part - reach;
        }
        bounds.min.*part = std::min(bounds.min.*part, low - MARGIN);
        bounds.max.*part = std::max(bounds.max.*part, high + MARGIN);
    };
    add(&NxVec3::x);
    add(&NxVec3::y);
    add(&NxVec3::z);
}

inline void AddBounds(const NxBounds3& other, NxBounds3& bounds)
{
    bounds.min = {std::min(bounds.min.x, other.min.x), std::min(bounds.min.y, other.min.y), std::min(bounds.min.z, other.min.z)};
    bounds.max = {std::max(bounds.max.x, other.max.x), std::max(bounds.max.y, other.max.y), std::max(bounds.max.z, other.max.z)};
}

// around the whole circle of the point, for any angle.
inline NxBounds3 GetCircleBounds(const NxVec3& point, const NxVec3& axis, const NxVec3& center)
{
    constexpr NxReal MARGIN = 0.0001f;
    const NxVec3 foot = center + axis * axis.Dot(point - center);
    const NxReal reach = Length(point - foot) + MARGIN;
    return {{foot.x - reach, foot.y - reach, foot.z - reach}, {foot.x + reach, foot.y + reach, foot.z + reach}};
}
