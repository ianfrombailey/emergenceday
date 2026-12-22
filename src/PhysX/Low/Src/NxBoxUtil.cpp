#include "NxBoxUtil.h"

#include <cstring>

namespace
{
constexpr NxReal kCorner = 0.57735026f;
constexpr NxReal kEdge = 0.70710677f;

const NxVec3 GCornerNormals[8] = {
    {-kCorner, -kCorner, -kCorner}, {kCorner, -kCorner, -kCorner}, {kCorner, kCorner, -kCorner}, {-kCorner, kCorner, -kCorner},
    {-kCorner, -kCorner, kCorner},  {kCorner, -kCorner, kCorner},  {kCorner, kCorner, kCorner},  {-kCorner, kCorner, kCorner}};
const NxU32 GEdges[24] = {0, 1, 1, 2, 2, 3, 3, 0, 7, 6, 6, 5, 5, 4, 4, 7, 1, 5, 6, 2, 3, 7, 4, 0};
const s32 GEdgeAxes[12] = {1, 2, -1, -2, 1, -2, -1, 2, 3, -3, 3, -3};
const NxU32 GTriangles[36] = {0, 2, 1, 0, 3, 2, 1, 6, 5, 1, 2, 6, 5, 7, 4, 5, 6, 7,
                              4, 3, 0, 4, 7, 3, 3, 6, 2, 3, 7, 6, 5, 0, 1, 5, 4, 0};
const NxVec3 GEdgeNormals[12] = {{0, -kEdge, -kEdge}, {kEdge, 0, -kEdge}, {0, kEdge, -kEdge}, {-kEdge, 0, -kEdge},
                                 {0, kEdge, kEdge},   {kEdge, 0, kEdge},  {0, -kEdge, kEdge}, {-kEdge, 0, kEdge},
                                 {kEdge, -kEdge, 0},  {kEdge, kEdge, 0},  {-kEdge, kEdge, 0}, {-kEdge, -kEdge, 0}};
const NxU32 GQuads[24] = {1, 2, 6, 5, 2, 3, 7, 6, 4, 5, 6, 7, 0, 4, 7, 3, 0, 1, 5, 4, 0, 3, 2, 1};
const NxU32 GVertexQuads[8][3] = {{3, 4, 5}, {0, 4, 5}, {0, 1, 5}, {1, 3, 5}, {2, 3, 4}, {0, 2, 4}, {0, 1, 2}, {1, 2, 3}};

u32 BitsOf(NxReal value)
{
    u32 bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

// 829684a8: the position is turned by the rotation and not by its transpose, as on the console.
NxMat34 InvertPose(const NxMat34& pose)
{
    return {pose.M.Transposed(), -pose.M.Multiply(pose.t)};
}

// 82968868: two axes that stand on a unit direction.
void ComputeBasis(const NxVec3& dir, NxVec3& right, NxVec3& up)
{
    right = dir.y > 0.9999f ? NxVec3(1.0f, 0.0f, 0.0f) : NxVec3(0.0f, 1.0f, 0.0f).Cross(dir);
    right.Normalize();
    up = dir.Cross(right);
}

NxReal Get(const NxVec3& v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }
NxReal& At(NxVec3& v, int axis) { return axis == 0 ? v.x : axis == 1 ? v.y : v.z; }

// the crossing with the slab planes that face the origin. axis is the plane that is reached last.
struct SlabHit
{
    bool inside = true;
    bool hit = false;
    int axis = 0;
    NxReal t = -1.0f;
};

SlabHit IntersectSlabs(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord)
{
    SlabHit result;
    NxReal times[3] = {-1.0f, -1.0f, -1.0f};
    for (int i = 0; i < 3; ++i)
    {
        const NxReal start = Get(origin, i);
        NxReal plane;
        if (start < Get(min, i))
            plane = Get(min, i);
        else if (start > Get(max, i))
            plane = Get(max, i);
        else
            continue;
        result.inside = false;
        At(coord, i) = plane;
        if (BitsOf(Get(dir, i)))
            times[i] = (plane - start) / Get(dir, i);
    }
    if (result.inside)
        return result;

    if (times[1] > times[0])
        result.axis = 1;
    if (times[2] > times[result.axis])
        result.axis = 2;
    result.t = times[result.axis];
    if (std::signbit(result.t))
        return result;

    constexpr NxReal kTolerance = 0.00001f;
    for (int i = 0; i < 3; ++i)
    {
        if (i == result.axis)
            continue;
        const NxReal at = Get(origin, i) + result.t * Get(dir, i);
        At(coord, i) = at;
        if (at < Get(min, i) - kTolerance || at > Get(max, i) + kTolerance)
            return result;
    }
    result.hit = true;
    return result;
}

u32 OutCode(const NxVec3& p, const NxVec3& min, const NxVec3& max)
{
    static const u32 kAbove[3] = {0x01, 0x04, 0x20};
    static const u32 kBelow[3] = {0x02, 0x08, 0x10};
    u32 code = 0;
    for (int i = 0; i < 3; ++i)
    {
        if (Get(p, i) > Get(max, i))
            code |= kAbove[i];
        else if (Get(p, i) < Get(min, i))
            code |= kBelow[i];
    }
    return code;
}

// the three cross product axes of a line against a box. reach is the line's extent along each box axis.
bool CrossAxesOverlap(const NxVec3& cross, const NxVec3& extents, const NxReal* reach, const NxMat33& rot)
{
    return !(std::fabs(rot.GetColumn(0).Dot(cross)) > extents.y * reach[2] + extents.z * reach[1]) &&
           !(std::fabs(rot.GetColumn(1).Dot(cross)) > extents.x * reach[2] + extents.z * reach[0]) &&
           !(std::fabs(rot.GetColumn(2).Dot(cross)) > extents.x * reach[1] + extents.y * reach[0]);
}
}

// 829677f8
bool NxBoxContainsPoint(const NxBox& box, const NxVec3& point)
{
    const NxVec3 local = box.rot.MultiplyByTranspose(point - box.center);
    return std::fabs(local.x) < box.extents.x && std::fabs(local.y) < box.extents.y && std::fabs(local.z) < box.extents.z;
}

// 829678b8: the centre is turned by the transpose while the box takes the rotation itself, as on the console.
void NxCreateBox(NxBox& box, const NxBounds3& bounds, const NxMat34& pose)
{
    box.center = pose.M.MultiplyByTranspose((bounds.min + bounds.max) * 0.5f) + pose.t;
    box.extents = (bounds.max - bounds.min) * 0.5f;
    box.rot = pose.M;
}

// 82967a08
bool NxComputeBoxPlanes(const NxBox& box, NxPlane* planes)
{
    if (!planes)
        return false;
    for (int axis = 0; axis < 3; ++axis)
    {
        const NxVec3 normal = box.rot.GetColumn(axis);
        const NxVec3 offset = normal * Get(box.extents, axis);
        planes[axis * 2] = NxPlane(box.center + offset, normal);
        planes[axis * 2 + 1] = NxPlane(box.center - offset, -normal);
    }
    return true;
}

// 82967c10
bool NxComputeBoxPoints(const NxBox& box, NxVec3* points)
{
    if (!points)
        return false;
    const NxVec3 x = box.rot.GetColumn(0) * box.extents.x;
    const NxVec3 y = box.rot.GetColumn(1) * box.extents.y;
    const NxVec3 z = box.rot.GetColumn(2) * box.extents.z;
    const NxVec3 left = box.center - x;
    const NxVec3 right = box.center + x;
    points[0] = left - (y + z);
    points[1] = right - (y + z);
    points[2] = right + (y - z);
    points[3] = left + (y - z);
    points[4] = left - (y - z);
    points[5] = right - (y - z);
    points[6] = right + (y + z);
    points[7] = left + (y + z);
    return true;
}

// 82967e98
bool NxComputeBoxVertexNormals(const NxBox& box, NxVec3* normals)
{
    if (!normals)
        return false;
    for (int i = 0; i < 8; ++i)
        normals[i] = box.rot.Multiply(GCornerNormals[i]);
    return true;
}

// 829681b8
const NxU32* NxGetBoxEdges() { return GEdges; }

// 829681c8
const s32* NxGetBoxEdgesAxes() { return GEdgeAxes; }

// 829681d8
const NxU32* NxGetBoxTriangles() { return GTriangles; }

// 829681e8
const NxVec3* NxGetBoxLocalEdgeNormals() { return GEdgeNormals; }

// 829681f8: turned by the transpose, unlike the corner normals.
void NxComputeBoxWorldEdgeNormal(const NxBox& box, u32 edge, NxVec3& normal)
{
    normal = box.rot.MultiplyByTranspose(GEdgeNormals[edge]);
}

// 82968278: along the longest side, the radius is the mean of the other two.
void NxComputeCapsuleAroundBox(const NxBox& box, NxCapsule& capsule)
{
    int axis = 0;
    if (box.extents.y > box.extents.x)
        axis = 1;
    if (box.extents.z > Get(box.extents, axis))
        axis = 2;
    capsule.radius = (Get(box.extents, (axis + 1) % 3) + Get(box.extents, (axis + 2) % 3)) * 0.5f;
    const NxVec3 offset = box.rot.GetColumn(axis) * (Get(box.extents, axis) - capsule.radius);
    capsule.p0 = box.center + offset;
    capsule.p1 = box.center - offset;
}

// 829685a8
bool NxIsBoxAInsideBoxB(const NxBox& a, const NxBox& b)
{
    const NxMat34 toB = InvertPose({b.rot, b.center});
    const NxVec3 center = toB.Multiply(a.center);
    const NxMat33 rot = toB.M * a.rot;
    for (int axis = 0; axis < 3; ++axis)
    {
        const NxVec3 column = rot.GetColumn(axis);
        const NxReal reach =
            std::fabs(a.extents.x * column.x) + std::fabs(a.extents.y * column.y) + std::fabs(a.extents.z * column.z);
        const NxReal excess = reach - Get(b.extents, axis);
        if (excess > Get(center, axis) || -excess < Get(center, axis))
            return false;
    }
    return true;
}

// 82968838
const NxU32* NxGetBoxQuads() { return GQuads; }

// 82968848
const NxU32* NxBoxVertexToQuad(u32 vertex) { return GVertexQuads[vertex]; }

// 82968950
void NxComputeBoxAroundCapsule(const NxCapsule& capsule, NxBox& box)
{
    box.center = (capsule.p0 + capsule.p1) * 0.5f;
    NxVec3 dir = capsule.p1 - capsule.p0;
    const NxReal length = std::sqrt(dir.Dot(dir));
    box.extents = {length * 0.5f + capsule.radius, capsule.radius, capsule.radius};
    box.rot = NxMat33();
    if (length == 0.0f)
        return;
    dir.Normalize();
    NxVec3 right, up;
    ComputeBasis(dir, right, up);
    box.rot.SetColumn(0, dir);
    box.rot.SetColumn(1, right);
    box.rot.SetColumn(2, up);
}

// 82968b18: works on the bits, toward zero.
s32 NxIntChop(NxReal value)
{
    const u32 bits = BitsOf(value);
    const s32 exponent = static_cast<s32>(bits >> 23 & 0xff) - 127;
    if (exponent < 0)
        return 0;
    const u32 mantissa = 0x80000000u | bits << 8;
    const u32 shift = static_cast<u32>(31 - exponent) & 63;
    const u32 whole = shift > 31 ? 0 : mantissa >> shift;
    return static_cast<s32>(bits >> 31 ? 0u - whole : whole);
}

// 82968b50
s32 NxIntFloor(NxReal value)
{
    const s32 whole = NxIntChop(value);
    return static_cast<NxReal>(whole) > value ? whole - 1 : whole;
}

// 82968bc8
s32 NxIntCeil(NxReal value) { return -NxIntFloor(-value); }

// 82968c48
NxReal NxComputeDistanceSquared(const NxRay& ray, const NxVec3& point, NxReal* t)
{
    NxVec3 diff = point - ray.orig;
    NxReal at = ray.dir.Dot(diff);
    if (at > 0.0f)
        diff = diff - ray.dir * at;
    else
        at = 0.0f;
    if (t)
        *t = at;
    return diff.Dot(diff);
}

// 82968ce0
NxReal NxComputeSquareDistance(const NxSegment& segment, const NxVec3& point, NxReal* t)
{
    NxVec3 diff = point - segment.p0;
    const NxVec3 dir = segment.p1 - segment.p0;
    const NxReal along = dir.Dot(diff);
    NxReal at = 0.0f;
    if (along > 0.0f)
    {
        const NxReal lengthSquared = dir.Dot(dir);
        at = along < lengthSquared ? along / lengthSquared : 1.0f;
        diff = diff - dir * at;
    }
    if (t)
        *t = at;
    return diff.Dot(diff);
}

// 82968d90
bool NxSegmentBoxIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& min, const NxVec3& max, NxVec3& intercept)
{
    const u32 code0 = OutCode(p0, min, max);
    if (!code0)
    {
        intercept = p0;
        return true;
    }
    const u32 code1 = OutCode(p1, min, max);
    if (!code1)
    {
        intercept = p1;
        return true;
    }
    if (code0 & code1)
        return false;

    static const u32 kAxisBits[3] = {0x03, 0x0c, 0x30};
    static const u32 kAbove[3] = {0x01, 0x04, 0x20};
    for (int axis = 0; axis < 3; ++axis)
    {
        if (!(code0 & kAxisBits[axis]))
            continue;
        At(intercept, axis) = Get(code0 & kAbove[axis] ? max : min, axis);
        const NxReal scale = 1.0f / (Get(p1, axis) - Get(p0, axis));
        const NxReal along = Get(intercept, axis) - Get(p0, axis);
        bool inside = true;
        for (int i = 0; i < 3; ++i)
        {
            if (i == axis)
                continue;
            const NxReal at = Get(p0, i) + (Get(p1, i) - Get(p0, i)) * scale * along;
            At(intercept, i) = at;
            inside = inside && !(at > Get(max, i)) && !(at < Get(min, i));
        }
        if (inside)
            return true;
    }
    return false;
}

// 829690e0: separating axis test.
bool NxSegmentOBBIntersect(const NxVec3& p0, const NxVec3& p1, const NxVec3& center, const NxVec3& extents, const NxMat33& rot)
{
    const NxVec3 half = (p1 - p0) * 0.5f;
    const NxVec3 middle = (p0 + p1) * 0.5f - center;
    NxReal reach[3];
    for (int i = 0; i < 3; ++i)
    {
        const NxVec3 axis = rot.GetColumn(i);
        reach[i] = std::fabs(axis.Dot(half));
        if (std::fabs(axis.Dot(middle)) > Get(extents, i) + reach[i])
            return false;
    }
    return CrossAxesOverlap(half.Cross(middle), extents, reach, rot);
}

// 829692b8
bool NxRayOBBIntersect(const NxRay& ray, const NxVec3& center, const NxVec3& extents, const NxMat33& rot)
{
    const NxVec3 diff = ray.orig - center;
    NxReal reach[3];
    for (int i = 0; i < 3; ++i)
    {
        const NxVec3 axis = rot.GetColumn(i);
        const NxReal along = axis.Dot(ray.dir);
        const NxReal start = axis.Dot(diff);
        reach[i] = std::fabs(along);
        if (std::fabs(start) > Get(extents, i) && !(start * along < 0.0f))
            return false;
    }
    return CrossAxesOverlap(ray.dir.Cross(diff), extents, reach, rot);
}

// 829695b0
bool NxRayAABBIntersect(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord)
{
    const SlabHit result = IntersectSlabs(min, max, origin, dir, coord);
    if (result.inside)
        coord = origin;
    return result.inside || result.hit;
}

// 829697e8
u32 NxRayAABBIntersect2(const NxVec3& min, const NxVec3& max, const NxVec3& origin, const NxVec3& dir, NxVec3& coord,
                        NxReal& t)
{
    const SlabHit result = IntersectSlabs(min, max, origin, dir, coord);
    if (!result.hit)
        return 0;
    t = result.t;
    return static_cast<u32>(result.axis) + 1;
}

// 829579a0: u and v are written before a miss is known, and not yet divided when back faces are culled.
bool NxRayTriIntersect(const NxVec3& orig, const NxVec3& dir, const NxVec3& v0, const NxVec3& v1, const NxVec3& v2,
                       NxReal& t, NxReal& u, NxReal& v, bool cull)
{
    constexpr NxReal kEpsilon = 0.000001f;
    const NxVec3 edge1 = v1 - v0;
    const NxVec3 edge2 = v2 - v0;
    const NxVec3 p = dir.Cross(edge2);
    const NxReal det = edge1.Dot(p);
    if (cull ? det < kEpsilon : det > -kEpsilon && det < kEpsilon)
        return false;

    const NxReal inverse = 1.0f / det;
    const NxReal scale = cull ? 1.0f : inverse;
    const NxReal limit = cull ? det : 1.0f;
    const NxVec3 start = orig - v0;
    u = start.Dot(p) * scale;
    if (std::signbit(u) || u > limit)
        return false;
    const NxVec3 q = start.Cross(edge1);
    v = dir.Dot(q) * scale;
    if (std::signbit(v) || u + v > limit)
        return false;
    t = edge2.Dot(q) * inverse;
    if (cull)
    {
        u *= inverse;
        v *= inverse;
    }
    return true;
}
