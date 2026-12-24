#include "BoundingSphere.h"

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <vector>

namespace
{
constexpr NxReal RADIUS_EPSILON = 0.0001f;

NxReal Squared(const NxVec3& v) { return v.x * v.x + (v.z * v.z + v.y * v.y); }

// 82911300: starts with the two points furthest apart on an axis and grows over every point outside.
NxSphere FastSphere(const NxVec3* points, u32 count)
{
    NxVec3 low[3], high[3];
    NxReal lowest[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, highest[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    for (u32 i = 0; i < count; ++i)
        for (u32 axis = 0; axis < 3; ++axis)
        {
            const NxReal value = (&points[i].x)[axis];
            if (value < lowest[axis])
                lowest[axis] = value, low[axis] = points[i];
            if (value > highest[axis])
                highest[axis] = value, high[axis] = points[i];
        }
    u32 best = 0;
    NxReal span = 0.0f;
    for (u32 axis = 0; axis < 3; ++axis)
    {
        const NxReal squared = Squared(high[axis] - low[axis]);
        if (!axis || squared > span)
            span = squared, best = axis;
    }

    NxSphere sphere;
    NxVec3& center = sphere.center;
    center = (high[best] + low[best]) * 0.5f;
    NxReal squaredRadius = Squared(high[best] - center);
    sphere.radius = std::sqrt(squaredRadius);
    for (u32 i = 0; i < count; ++i)
    {
        const NxVec3& p = points[i];
        const NxReal squared = Squared(p - center);
        if (squared <= squaredRadius)
            continue;
        const NxReal distance = std::sqrt(squared), scale = 1.0f / distance;
        const NxReal radius = (distance + sphere.radius) * 0.5f, step = distance - radius;
        center.x = (radius * center.x + p.x * step) * scale;
        center.y = (p.y * step + radius * center.y) * scale;
        center.z = (radius * center.z + p.z * step) * scale;
        sphere.radius = radius;
        squaredRadius = radius * radius;
    }
    return sphere;
}

// 82911840
NxSphere SphereOf(const NxVec3& o, const NxVec3& a)
{
    const NxVec3 half = (a - o) * 0.5f;
    return {o + half, std::sqrt(half.y * half.y + (half.z * half.z + half.x * half.x)) + RADIUS_EPSILON};
}

NxSphere SphereAt(const NxVec3& o, const NxVec3& offset)
{
    return {o + offset, std::sqrt(offset.x * offset.x + (offset.z * offset.z + offset.y * offset.y)) + RADIUS_EPSILON};
}

// rounds every product before the sum, as the original does here.
NxReal Sum(NxReal a, NxReal b) { return a + b; }

// 829118c0
NxSphere SphereOf(const NxVec3& o, const NxVec3& p1, const NxVec3& p2)
{
    const NxVec3 a = p1 - o, b = p2 - o;
    const NxReal zx = a.z * b.x, xz = b.z * a.x, xy = b.y * a.x, yz = b.y * a.z;
    const NxReal yx = b.x * a.y, zy = b.z * a.y;
    const NxReal ny = zx - xz, nz = xy - yx, nx = zy - yz;
    const NxReal aa = a.y * a.y + (a.z * a.z + a.x * a.x), bb = b.x * b.x + (b.z * b.z + b.y * b.y);
    const NxReal scale = 1.0f / ((nx * nx + (nz * nz + ny * ny)) * 2.0f);
    NxVec3 offset;
    offset.y = Sum((nz * a.x - nx * a.z) * bb, (b.z * nx - nz * b.x) * aa) * scale;
    offset.z = Sum((nx * a.y - ny * a.x) * bb, (ny * b.x - b.y * nx) * aa) * scale;
    offset.x = Sum((ny * a.z - nz * a.y) * bb, (nz * b.y - ny * b.z) * aa) * scale;
    return SphereAt(o, offset);
}

// 82911a40
NxSphere SphereOf(const NxVec3& o, const NxVec3& p1, const NxVec3& p2, const NxVec3& p3)
{
    const NxVec3 a = p1 - o, b = p2 - o, c = p3 - o;
    const NxReal azbx = a.z * b.x, cxay = c.x * a.y, czby = c.z * b.y, cybz = c.y * b.z, byaz = b.y * a.z, bxay = b.x * a.y;
    const NxReal aa = a.y * a.y + (a.z * a.z + a.x * a.x);
    const NxReal bb = b.x * b.x + (b.z * b.z + b.y * b.y);
    const NxReal cc = c.x * c.x + (c.z * c.z + c.y * c.y);
    NxReal determinant = cxay * b.z + (czby * a.x + azbx * c.y);
    determinant = determinant - byaz * c.x;
    determinant = determinant - bxay * c.z;
    determinant = determinant - cybz * a.x;
    const NxReal scale = 1.0f / (determinant * 2.0f);
    NxVec3 offset;
    offset.y = Sum(Sum((azbx - b.z * a.x) * cc, (c.z * a.x - a.z * c.x) * bb), (b.z * c.x - c.z * b.x) * aa) * scale;
    offset.z = Sum(Sum((b.y * a.x - bxay) * cc, (cxay - c.y * a.x) * bb), (c.y * b.x - b.y * c.x) * aa) * scale;
    offset.x = Sum(Sum((b.z * a.y - byaz) * cc, (c.y * a.z - c.z * a.y) * bb), (czby - cybz) * aa) * scale;
    return SphereAt(o, offset);
}

// 82911be8: the last border points in front of points are on the sphere. points that were outside move to the front.
NxSphere SearchSphere(const NxVec3** points, u32 count, u32 border)
{
    NxSphere sphere{{}, -0.001f};
    switch (border)
    {
    case 1: sphere = {*points[-1], RADIUS_EPSILON}; break;
    case 2: sphere = SphereOf(*points[-1], *points[-2]); break;
    case 3: sphere = SphereOf(*points[-1], *points[-2], *points[-3]); break;
    case 4: return SphereOf(*points[-1], *points[-2], *points[-3], *points[-4]);
    }
    for (u32 i = 0; i < count; ++i)
    {
        const NxVec3 to = *points[i] - sphere.center;
        const NxReal outside = to.x * to.x + (to.z * to.z + to.y * to.y) - sphere.radius * sphere.radius;
        if (outside <= 0.0f)
            continue;
        std::rotate(points, points + i, points + i + 1);
        sphere = SearchSphere(points + 1, i, border + 1);
    }
    return sphere;
}
}

bool ComputeBoundingSphere(const NxVec3* points, u32 count, NxSphere& sphere)
{
    if (!points || !count)
        return false;
    sphere = FastSphere(points, count);
    std::vector<const NxVec3*> order(count);
    for (u32 i = 0; i < count; ++i)
        order[i] = points + i;
    const NxSphere exact = SearchSphere(order.data(), count, 0);
    if (std::isfinite(exact.center.x) && std::isfinite(exact.center.y) && std::isfinite(exact.center.z) && std::isfinite(exact.radius) &&
        exact.radius <= sphere.radius && exact.radius >= 0.0f)
        sphere = exact;
    return true;
}

bool ComputeFastBoundingSphere(const NxVec3* points, u32 count, NxSphere& sphere)
{
    if (!points || !count)
        return false;
    sphere = FastSphere(points, count);
    return true;
}
