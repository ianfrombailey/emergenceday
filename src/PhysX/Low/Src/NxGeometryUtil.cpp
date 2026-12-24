#include "NxBoxUtil.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>

// 82911fb8
NxSphere NxMergeSpheres(const NxSphere& a, const NxSphere& b)
{
    const NxVec3 offset = b.center - a.center;
    const NxReal growth = b.radius - a.radius;
    const NxReal squared = offset.Dot(offset);
    if (!(growth * growth < squared))
        return growth >= 0.0f ? b : a;
    const NxReal distance = std::sqrt(squared);
    NxSphere result = a;
    if (distance > 1.19e-07f)
        result.center = a.center + offset * ((growth + distance) / (distance * 2.0f));
    result.radius = (a.radius + distance + b.radius) * 0.5f;
    return result;
}

// 829123b8
void NxComputeBounds(NxVec3& min, NxVec3& max, u32 count, const NxVec3* points)
{
    if (!count || !points)
        return;
    max = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    min = {FLT_MAX, FLT_MAX, FLT_MAX};
    for (u32 i = 0; i < count; ++i)
    {
        max = {std::max(max.x, points[i].x), std::max(max.y, points[i].y), std::max(max.z, points[i].z)};
        min = {std::min(min.x, points[i].x), std::min(min.y, points[i].y), std::min(min.z, points[i].z)};
    }
}

// 82912ed0: the method of Moller and Hughes.
void NxFindRotationMatrix(const NxVec3& from, const NxVec3& to, NxMat33& rotation)
{
    const NxReal e = from.Dot(to);
    if (!(std::fabs(e) > 0.999999))
    {
        const NxVec3 v = from.Cross(to);
        const NxReal h = 1.0f / (e + 1.0f);
        const NxReal hx = h * v.x, hz = h * v.z;
        const NxReal hxy = hx * v.y, hxz = v.z * hx, hyz = v.y * hz;
        rotation.m[0][0] = v.x * hx + e;
        rotation.m[0][1] = hxy - v.z;
        rotation.m[0][2] = v.y + hxz;
        rotation.m[1][0] = v.z + hxy;
        rotation.m[1][1] = v.y * v.y * h + e;
        rotation.m[1][2] = hyz - v.x;
        rotation.m[2][0] = hxz - v.y;
        rotation.m[2][1] = hyz + v.x;
        rotation.m[2][2] = v.z * hz + e;
        return;
    }
    // nearly parallel: two reflections over the axis that is furthest away.
    const NxReal ax = std::fabs(from.x), ay = std::fabs(from.y), az = std::fabs(from.z);
    NxVec3 axis;
    if (ax < ay)
        axis = ax < az ? NxVec3(1.0f, 0.0f, 0.0f) : NxVec3(0.0f, 0.0f, 1.0f);
    else
        axis = ay < az ? NxVec3(0.0f, 1.0f, 0.0f) : NxVec3(0.0f, 0.0f, 1.0f);
    const NxVec3 u = axis - from, v = axis - to;
    const NxReal us[3] = {u.x, u.y, u.z}, vs[3] = {v.x, v.y, v.z};
    const NxReal cu = 2.0f / u.Dot(u), cv = 2.0f / v.Dot(v);
    const NxReal cuv = u.Dot(v) * cv * cu;
    for (int row = 0; row < 3; ++row)
    {
        for (int column = 0; column < 3; ++column)
            rotation.m[row][column] = vs[row] * us[column] * cuv - (us[row] * us[column] * cu + vs[row] * vs[column] * cv);
        rotation.m[row][row] += 1.0f;
    }
}

// 82913178: the usual polynomial, but without the inversions at both ends.
u32 NxCrc32(const void* buffer, u32 size)
{
    static const auto Table = [] {
        std::array<u32, 256> table;
        for (u32 i = 0; i < 256; ++i)
        {
            u32 value = i;
            for (int bit = 0; bit < 8; ++bit)
                value = value & 1 ? value >> 1 ^ 0xedb88320 : value >> 1;
            table[i] = value;
        }
        return table;
    }();
    u32 crc = 0;
    for (const u8* byte = static_cast<const u8*>(buffer); size; --size)
        crc = Table[(crc ^ *byte++) & 0xff] ^ crc >> 8;
    return crc;
}

namespace
{
// the two projections of a triangle against the half width of the box.
bool IsInReach(NxReal a, NxReal b, NxReal radius) { return (b < a ? b : a) <= radius && -radius <= (b < a ? a : b); }
bool IsInReach(NxReal a, NxReal b, NxReal c, NxReal radius)
{
    return std::min(std::min(a, b), c) <= radius && -radius <= std::max(std::max(a, b), c);
}
}

// 829132c8: the bounds, the plane of the triangle, then each edge with each axis.
bool NxTriBoxIntersect(const NxVec3& v0, const NxVec3& v1, const NxVec3& v2, const NxVec3& center, const NxVec3& extents)
{
    const NxVec3 a = v0 - center, b = v1 - center, c = v2 - center;
    if (!IsInReach(a.x, b.x, c.x, extents.x) || !IsInReach(a.y, b.y, c.y, extents.y) || !IsInReach(a.z, b.z, c.z, extents.z))
        return false;

    const NxVec3 ab = b - a, bc = c - b;
    const NxVec3 normal = ab.Cross(bc);
    const NxReal d = -normal.Dot(a);
    const NxVec3 corner(normal.x > 0.0f ? extents.x : -extents.x, normal.y > 0.0f ? extents.y : -extents.y,
                        normal.z > 0.0f ? extents.z : -extents.z);
    if (!(d - normal.Dot(corner) <= 0.0f && normal.Dot(corner) + d >= 0.0f))
        return false;

    const auto isApartX = [&](const NxVec3& edge, const NxVec3& p, const NxVec3& q) {
        return !IsInReach(edge.z * p.y - edge.y * p.z, edge.z * q.y - edge.y * q.z,
                          extents.y * std::fabs(edge.z) + extents.z * std::fabs(edge.y));
    };
    const auto isApartY = [&](const NxVec3& edge, const NxVec3& p, const NxVec3& q) {
        return !IsInReach(edge.x * p.z - edge.z * p.x, edge.x * q.z - edge.z * q.x,
                          extents.x * std::fabs(edge.z) + extents.z * std::fabs(edge.x));
    };
    const auto isApartZ = [&](const NxVec3& edge, const NxVec3& p, const NxVec3& q) {
        return !IsInReach(edge.y * p.x - edge.x * p.y, edge.y * q.x - edge.x * q.y,
                          extents.y * std::fabs(edge.x) + extents.x * std::fabs(edge.y));
    };
    const NxVec3 ca = v0 - v2;
    return !(isApartX(ab, a, c) || isApartY(ab, a, c) || isApartZ(ab, b, c) || isApartX(bc, a, c) || isApartY(bc, a, c) ||
             isApartZ(bc, a, b) || isApartX(ca, a, b) || isApartY(ca, a, b) || isApartZ(ca, b, c));
}

// 82957440
u32 NxSeparatingAxis(const NxVec3& extents0, const NxVec3& center0, const NxMat33& rotation0, const NxVec3& extents1,
                     const NxVec3& center1, const NxMat33& rotation1, bool fullTest)
{
    const NxVec3 offset = rotation0.MultiplyByTranspose(center1 - center0);
    const NxReal t[3] = {offset.x, offset.y, offset.z};
    const NxReal a[3] = {extents0.x, extents0.y, extents0.z}, b[3] = {extents1.x, extents1.y, extents1.z};
    NxReal r[3][3], size[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
        {
            r[i][j] = rotation0.GetColumn(i).Dot(rotation1.GetColumn(j));
            size[i][j] = std::fabs(r[i][j]);
        }

    NxReal gaps[15];
    for (int i = 0; i < 3; ++i)
    {
        gaps[i] = std::fabs(t[i]) - a[i] - (size[i][0] * b[0] + size[i][1] * b[1] + size[i][2] * b[2]);
        gaps[3 + i] = std::fabs(t[0] * r[0][i] + t[1] * r[1][i] + t[2] * r[2][i]) -
                      (size[0][i] * a[0] + size[1][i] * a[1] + size[2][i] * a[2]) - b[i];
    }
    // the console leaves the gaps of the edges unset without the full test, and still looks at them.
    std::fill(gaps + 6, gaps + 15, -FLT_MAX);
    if (fullTest)
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
            {
                const int i1 = (i + 1) % 3, i2 = (i + 2) % 3, j1 = (j + 1) % 3, j2 = (j + 2) % 3;
                gaps[6 + i * 3 + j] = std::fabs(t[i2] * r[i1][j] - t[i1] * r[i2][j]) - (size[i2][j] * a[i1] + size[i1][j] * a[i2]) -
                                      (size[i][j2] * b[j1] + size[i][j1] * b[j2]);
            }

    NxReal widest = -FLT_MAX;
    u32 axis = 0;
    for (u32 i = 0; i < 15; ++i)
        if (gaps[i] > widest)
        {
            widest = gaps[i];
            axis = i + 1;
        }
    return widest < 0.0f ? 0 : axis;
}

// 82913bd0
void NxSegmentPlaneIntersect(const NxVec3& v1, const NxVec3& v2, const NxPlane& plane, NxReal& distance, NxVec3& point)
{
    NxVec3 direction = v2 - v1;
    const NxReal length = std::sqrt(direction.Dot(direction));
    if (length != 0.0f)
        direction = direction * (1.0f / length);
    const NxReal slope = direction.Dot(plane.normal);
    if (slope > -1e-07 && slope < 1e-07)
    {
        point = v1;
        return;
    }
    distance = -((plane.normal.Dot(v1) + plane.d) / slope);
    point = v1 + direction * distance;
}

// 82957c28
bool NxSweptSpheresIntersect(const NxSphere& sphere0, const NxVec3& velocity0, const NxSphere& sphere1, const NxVec3& velocity1)
{
    // the velocities are taken from the two ends of each path, with the rounding of that.
    const NxVec3 offset = sphere1.center - sphere0.center;
    const NxVec3 velocity = (sphere1.center + velocity1 - sphere1.center) - (sphere0.center + velocity0 - sphere0.center);
    const NxReal reach = (sphere0.radius + sphere1.radius) * (sphere0.radius + sphere1.radius);
    const NxReal a = velocity.Dot(velocity);
    const NxReal b = velocity.Dot(offset) * 2.0f;
    const NxReal squared = offset.Dot(offset);
    if (squared <= reach)
        return true;
    const NxReal discriminant = b * b - (squared - reach) * a * 4.0f;
    if (!(discriminant >= 0.0f))
        return false;
    const NxReal root = std::sqrt(discriminant), scale = 1.0f / (a * 2.0f);
    NxReal last = (root - b) * scale, first = (-b - root) * scale;
    if (first >= last)
        std::swap(first, last);
    return last >= 0.0f && first <= 1.0f;
}
