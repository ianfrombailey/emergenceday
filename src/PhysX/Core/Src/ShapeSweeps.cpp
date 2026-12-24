// the sweeps against single shapes. times are parts of the motion and can lie behind its end.
#include "ShapeSweeps.h"

#include "ShapeQueries.h"
#include "ConvexHullData.h"
#include "ConvexShapeSim.h"
#include "MeshRay.h"
#include "MeshShapeSim.h"
#include "OpcodeVolume.h"
#include "SimpleShapes.h"
#include "TriangleSweeps.h"
#include "PxcDistance.h"

#include <algorithm>
#include <memory>

namespace
{
using ShapeSweep = bool (*)(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit);

NxVec3 Normalized(NxVec3 vector)
{
    vector.Normalize();
    return vector;
}

NxCapsule Moved(const NxCapsule& capsule, const NxVec3& offset)
{
    NxCapsule moved = capsule;
    moved.p0 += offset;
    moved.p1 += offset;
    return moved;
}

NxVec3 ToWorld(const NxBox& box, const NxVec3& local) { return box.center + box.rot.Multiply(local); }

NxVec3 ClosestPoint(const NxCapsule& capsule, const NxVec3& point)
{
    const NxVec3 along = capsule.p1 - capsule.p0;
    const NxReal at = along.Dot(point - capsule.p0);
    if (at <= 0.0f)
        return capsule.p0;
    return capsule.p0 + along * std::min(at / along.Dot(along), 1.0f);
}

// 82a46f20: against the front of the parallelogram with the corner v0 and the edges to v1 and v2.
bool RayQuadIntersect(const NxVec3& origin, const NxVec3& direction, const NxVec3& v0, const NxVec3& v1, const NxVec3& v2, NxReal& t)
{
    constexpr NxReal EPSILON = 1e-6f;
    const NxVec3 edge1 = v1 - v0;
    const NxVec3 edge2 = v2 - v0;
    const NxVec3 p = direction.Cross(edge2);
    const NxReal determinant = edge1.Dot(p);
    if (determinant < EPSILON)
        return false;
    const NxVec3 offset = origin - v0;
    const NxReal u = offset.Dot(p);
    if (std::signbit(u) || u > determinant)
        return false;
    const NxVec3 q = offset.Cross(edge1);
    const NxReal v = direction.Dot(q);
    if (std::signbit(v) || v > determinant)
        return false;
    t = edge2.Dot(q) * (1.0f / determinant);
    return true;
}

// 82a49ff8: the nearest points of two segments, each a start and the way to its end.
void ClosestPoints(const NxVec3& a, const NxVec3& alongA, const NxVec3& b, const NxVec3& alongB, NxVec3& onA, NxVec3& onB)
{
    const auto clamp = [](NxReal value) { return std::clamp(value, 0.0f, 1.0f); };
    const NxVec3 offset = b - a;
    const NxReal lengthA = alongA.Dot(alongA);
    const NxReal lengthB = alongB.Dot(alongB);
    const NxReal both = alongA.Dot(alongB);
    const NxReal offsetA = alongA.Dot(offset);
    const NxReal offsetB = alongB.Dot(offset);
    NxReal s = clamp((offsetA * lengthB - offsetB * both) / (lengthB * lengthA - both * both));
    NxReal t = (s * both - offsetB) / lengthB;
    if (t < 0.0f)
    {
        t = 0.0f;
        s = clamp(offsetA / lengthA);
    }
    else if (t > 1.0f)
    {
        t = 1.0f;
        s = clamp((offsetA + both) / lengthA);
    }
    onA = a + alongA * s;
    onB = b + alongB * t;
}

// the first crossing of the line, false when it lies behind the start.
bool FirstCrossing(const NxVec3& origin, const NxVec3& direction, const NxCapsule& capsule, NxReal& t)
{
    NxReal distances[2];
    const u32 count = NxRayCapsuleIntersect(origin, direction, capsule, distances);
    if (!count)
        return false;
    t = count == 1 ? distances[0] : std::min(distances[0], distances[1]);
    return t >= 0.0f;
}

// 82a4bd18: zero when the spheres touch at the start. the hit has to lie on the way.
bool SweepSphereSphereTime(const NxSphere& resting, const NxSphere& moving, const NxVec3& motion, NxReal& t)
{
    const NxVec3 offset = moving.center - resting.center;
    const NxReal radius = resting.radius + moving.radius;
    const NxReal a = motion.Dot(motion);
    const NxReal b = offset.Dot(motion) * 2.0f;
    const NxReal c = offset.Dot(offset) - radius * radius;
    if (c <= 0.0f)
    {
        t = 0.0f;
        return true;
    }
    const NxReal discriminant = b * b - c * a * 4.0f;
    if (discriminant < 0.0f)
        return false;
    const NxReal root = std::sqrt(discriminant);
    const NxReal scale = 1.0f / (a * 2.0f);
    const NxReal last = (root - b) * scale;
    t = (-b - root) * scale;
    return last >= 0.0f && t <= 1.0f;
}

// 82a4bec0: the normal goes from the resting sphere to the other.
bool SweepSphereSphere(const NxSphere& resting, const NxSphere& moving, const NxVec3& motion, NxReal& t, NxVec3& normal)
{
    if (!SweepSphereSphereTime(resting, moving, motion, t))
        return false;
    normal = Normalized(moving.center + motion * t - resting.center);
    return true;
}

// 82a479c8: how a sphere touches the box. the normal goes out of the box.
bool SphereTouchesBox(const NxSphere& sphere, const NxBox& box, NxVec3& normal)
{
    const NxReal radius = sphere.radius;
    const NxVec3 local = box.rot.MultiplyByTranspose(sphere.center - box.center);
    NxVec3 side{1.0f, 1.0f, 1.0f};
    NxVec3 outside;
    int axesOutside = 0;
    for (int axis = 0; axis < 3; ++axis)
    {
        NxReal at = (&local.x)[axis];
        if (!(at >= 0.0f))
        {
            at = -at;
            (&side.x)[axis] = -1.0f;
        }
        (&outside.x)[axis] = at - (&box.extents.x)[axis];
        axesOutside += (&outside.x)[axis] >= 0.0f;
    }
    if (outside.x > radius || outside.y > radius || outside.z > radius)
        return false;
    // next to a face, or inside: then it is always the z face.
    if (axesOutside == 0 || (axesOutside == 1 && outside.z >= 0.0f))
        normal = box.rot.GetColumn(2) * side.z;
    else if (axesOutside == 1)
        normal = outside.y >= 0.0f ? box.rot.GetColumn(1) * side.y : box.rot.GetColumn(0) * side.x;
    else
    {
        for (int axis = 0; axis < 3; ++axis)
            if (!((&outside.x)[axis] >= 0.0f))
                (&outside.x)[axis] = 0.0f;
        const NxReal distanceSquared = outside.Dot(outside);
        if (distanceSquared > radius * radius)
            return false;
        const NxReal scale = 1.0f / std::sqrt(distanceSquared);
        normal = box.rot.Multiply({scale * outside.x * side.x, scale * outside.y * side.y, scale * outside.z * side.z});
    }
    return true;
}

const PxcVec3& Pxc(const NxVec3& vector) { return reinterpret_cast<const PxcVec3&>(vector); }

// 82a4ef48: the sphere moves. no hit when they touch at the start. the normal goes the way of the sphere.
bool SweepSphereAgainstBox(const NxBox& box, const NxSphere& sphere, const NxVec3& motion, NxReal& t, NxVec3& normal)
{
    if (SphereTouchesBox(sphere, box, normal))
    {
        t = 0.0f;
        return false;
    }
    NxVec3 corners[8];
    NxComputeBoxPoints(box, corners);
    const NxU32* edges = NxGetBoxEdges();
    NxReal best = NX_MAX_REAL;
    for (int edge = 0; edge < 12; ++edge)
    {
        NxCapsule around;
        around.p0 = corners[edges[edge * 2]];
        around.p1 = corners[edges[edge * 2 + 1]];
        around.radius = sphere.radius;
        NxReal crossing;
        if (!FirstCrossing(sphere.center, motion, around, crossing) || crossing >= best)
            continue;
        const NxVec3 center = sphere.center + motion * crossing;
        NxReal along;
        NxComputeSquareDistance(SegmentOf(around), center, &along);
        normal = Normalized(around.p0 + (around.p1 - around.p0) * along - center);
        best = crossing;
    }

    // the faces, each moved out by the radius.
    const NxVec3 direction = box.rot.MultiplyByTranspose(motion);
    const NxVec3 origin = box.rot.MultiplyByTranspose(sphere.center - box.center);
    for (int axis = 0; axis < 3; ++axis)
    {
        NxVec3 extents = box.extents;
        (&extents.x)[axis] += sphere.radius;
        NxReal enter;
        NxReal leave;
        const s32 side = PxcRayBounds(Pxc(-extents), Pxc(extents), Pxc(origin), Pxc(direction), enter, leave);
        if (side == -1 || enter < 0.0f || enter >= best)
            continue;
        normal = box.rot.GetColumn(side % 3);
        if (side >= 3)
            normal = -normal;
        best = enter;
    }
    t = best;
    return best != NX_MAX_REAL;
}
// one percent of a unit at both ends.
void Lengthen(NxVec3& start, NxVec3& end)
{
    NxVec3 more = end - start;
    more *= 0.01f / std::sqrt(more.Dot(more));
    start = start - more;
    end += more;
}

// the side of the box that the ray enters through, as PxcRayBounds numbers them.
bool RayAgainstBox(const NxVec3& point, const NxVec3& direction, const NxBox& box, s32& side, NxReal& t)
{
    const NxVec3 localPoint = box.rot.MultiplyByTranspose(point - box.center);
    const NxVec3 localDirection = box.rot.MultiplyByTranspose(direction);
    NxReal leave;
    side = PxcRayBounds(Pxc(-box.extents), Pxc(box.extents), Pxc(localPoint), Pxc(localDirection), t, leave);
    return side != -1 && t >= 0.0f;
}

// 82a4c340: the first box moves. no hit when they touch at the start. corners against boxes both ways, then edges against edges.
bool SweepBoxAgainstBox(const NxBox& moving, const NxBox& resting, const NxVec3& motion, NxSweepQueryHit& hit)
{
    if (NxBoxBoxOverlap(moving.extents, moving.center, moving.rot, resting.extents, resting.center, resting.rot, true))
    {
        hit.t = 0.0f;
        hit.normal = {0.0f, 0.0f, 0.0f};
        hit.point = {0.0f, 0.0f, 0.0f};
        return false;
    }
    NxVec3 movingCorners[8];
    NxVec3 restingCorners[8];
    NxComputeBoxPoints(moving, movingCorners);
    NxComputeBoxPoints(resting, restingCorners);
    NxReal best = NX_MAX_REAL;
    bool found = false;
    NxReal t;
    s32 side;
    for (const NxVec3& corner : restingCorners)
    {
        if (!RayAgainstBox(corner, -motion, moving, side, t) || t >= best)
            continue;
        const NxVec3 axis = moving.rot.GetColumn(side % 3);
        hit.normal = side < 3 ? axis : -axis;
        hit.point = corner;
        best = t;
        found = true;
    }
    for (const NxVec3& corner : movingCorners)
    {
        if (!RayAgainstBox(corner, motion, resting, side, t) || t >= best)
            continue;
        const NxVec3 axis = resting.rot.GetColumn(side % 3);
        hit.normal = side < 3 ? -axis : axis;
        hit.point = corner + motion * t;
        best = t;
        found = true;
    }

    const NxU32* edges = NxGetBoxEdges();
    const NxVec3* edgeNormals = NxGetBoxLocalEdgeNormals();
    for (int i = 0; i < 12; ++i)
    {
        const NxVec3 movingNormal = moving.rot.Multiply(edgeNormals[i]);
        if (!(motion.Dot(movingNormal) >= 0.0f))
            continue;
        NxVec3 a0 = movingCorners[edges[i * 2]];
        NxVec3 a1 = movingCorners[edges[i * 2 + 1]];
        Lengthen(a0, a1);
        for (int j = 0; j < 12; ++j)
        {
            const NxVec3 restingNormal = resting.rot.Multiply(edgeNormals[j]);
            if (motion.Dot(restingNormal) >= 0.0f || movingNormal.Dot(restingNormal) >= 0.0f)
                continue;
            NxVec3 b0 = restingCorners[edges[j * 2]];
            NxVec3 b1 = restingCorners[edges[j * 2 + 1]];
            Lengthen(b0, b1);
            PxcVec3 point;
            if (!PxcSweepEdgeSegment(Pxc(a0), Pxc(a1), Pxc(motion), Pxc(b0), Pxc(b1), t, point) || t >= best)
                continue;
            hit.point = NxVec3{point.x, point.y, point.z} + motion * t;
            hit.normal = Normalized((a0 - a1).Cross(b0 - b1));
            if (motion.Dot(hit.normal) > 0.0f)
                hit.normal = -hit.normal;
            best = t;
            found = true;
        }
    }
    if (found)
        hit.t = best;
    return found;
}
// 82a4f728 82a4b8b0: the capsule moves. its middle goes against the box drawn out along the capsule.
bool SweepCapsuleAgainstBox(const NxCapsule& capsule, const NxBox& box, const NxVec3& motion, NxReal& t, NxVec3& normal)
{
    NxVec3 corners[8];
    NxComputeBoxPoints(box, corners);
    const NxU32* indices = NxGetBoxTriangles();
    SweptTriangle sides[12];
    for (int side = 0; side < 12; ++side)
        for (int corner = 0; corner < 3; ++corner)
            sides[side].Corners[corner] = corners[indices[side * 3 + corner]];
    SweptTriangle extruded[12 * EXTRUDED_TRIANGLES];
    u32 sources[12 * EXTRUDED_TRIANGLES];
    const u32 count = ExtrudeTriangles(sides, 12, (capsule.p1 - capsule.p0) * 0.5f, motion, extruded, sources);

    const NxReal distance = std::sqrt(motion.Dot(motion));
    TriangleSweepHit hit;
    if (!SweepSphereTriangles(extruded, count, {(capsule.p0 + capsule.p1) * 0.5f, capsule.radius}, motion * (1.0f / distance), distance, hit))
    {
        t = NX_MAX_REAL;
        return false;
    }
    normal = hit.Normal;
    t = hit.t;
    return t != NX_MAX_REAL;
}

// 82a50068
bool SweepBoxAgainstSphere(const NxBox& box, const NxSphere& sphere, const NxVec3& motion, NxSweepQueryHit& hit)
{
    if (!SweepSphereAgainstBox(box, sphere, -motion, hit.t, hit.normal))
        return false;
    NxVec3 local;
    NxPointBoxDistanceSquared(sphere.center - motion * hit.t, box, &local);
    hit.point = ToWorld(box, local) + motion * hit.t;
    return true;
}

// 82a502b8
bool SweepBoxAgainstCapsule(const NxBox& box, const NxCapsule& capsule, const NxVec3& motion, NxSweepQueryHit& hit)
{
    NxVec3 normal;
    if (!SweepCapsuleAgainstBox(capsule, box, -motion, hit.t, normal))
        return false;
    hit.normal = -normal;
    NxBox moved = box;
    moved.center += motion * hit.t;
    NxVec3 local;
    NxSegmentBoxDistanceSquared(SegmentOf(capsule), moved, nullptr, &local);
    hit.point = ToWorld(moved, local);
    return true;
}

// 82a50518
bool SweepCapsuleAgainstBox(const NxCapsule& capsule, const NxBox& box, const NxVec3& motion, NxSweepQueryHit& hit)
{
    if (!SweepCapsuleAgainstBox(capsule, box, motion, hit.t, hit.normal))
        return false;
    NxVec3 local;
    NxSegmentBoxDistanceSquared(SegmentOf(Moved(capsule, motion * hit.t)), box, nullptr, &local);
    hit.point = ToWorld(box, local);
    return true;
}

// 82a4bfe8
bool SweepCapsuleAgainstSphere(const NxCapsule& capsule, const NxSphere& sphere, const NxVec3& motion, NxSweepQueryHit& hit)
{
    if (capsule.p0.x == capsule.p1.x && capsule.p0.y == capsule.p1.y && capsule.p0.z == capsule.p1.z)
    {
        if (!SweepSphereSphere(sphere, {capsule.p0, capsule.radius}, motion, hit.t, hit.normal))
            return false;
        hit.point = sphere.center + hit.normal * sphere.radius;
        return true;
    }
    NxCapsule wide = capsule;
    wide.radius += sphere.radius;
    NxReal t;
    if (!FirstCrossing(sphere.center, -motion, wide, t))
        return false;
    hit.t = t;
    const NxCapsule moved = Moved(capsule, motion * t);
    const NxVec3 nearest = ClosestPoint(moved, sphere.center);
    hit.normal = Normalized(nearest - sphere.center);
    hit.point = nearest - hit.normal * capsule.radius;
    return true;
}

// 82a4f998: the middle of the resting capsule against the area that both axes span, made thick by the two radii.
bool SweepCapsuleAgainstCapsule(const NxCapsule& capsule, const NxCapsule& resting, const NxVec3& motion, NxSweepQueryHit& hit)
{
    const NxVec3 half = (resting.p1 - resting.p0) * 0.5f;
    const NxVec3 center = (resting.p1 + resting.p0) * 0.5f;
    const NxReal radius = resting.radius + capsule.radius;
    const NxVec3 a = capsule.p0 - half;
    const NxVec3 b = capsule.p1 - half;
    const NxVec3 c = capsule.p0 + half;
    const NxVec3 d = capsule.p1 + half;
    const NxReal length = std::sqrt(motion.Dot(motion));
    const NxVec3 direction = -motion * (1.0f / length);

    NxVec3 offset = (c - d).Cross(c - b);
    offset = offset * (radius / std::sqrt(offset.Dot(offset)));
    NxReal t;
    const bool isFront = offset.Dot(-motion) >= 0.0f;
    const bool hitsArea = isFront ? RayQuadIntersect(center, direction, b - offset, d - offset, a - offset, t)
                                  : RayQuadIntersect(center, direction, b + offset, a + offset, d + offset, t);
    if (!hitsArea || t < 0.0f || t >= NX_MAX_REAL)
    {
        t = NX_MAX_REAL;
        const NxVec3 edges[4][2] = {{a, b}, {b, d}, {d, c}, {a, c}};
        for (const auto& edge : edges)
        {
            NxCapsule around;
            around.p0 = edge[0];
            around.p1 = edge[1];
            around.radius = radius;
            NxReal crossing;
            if (FirstCrossing(center, direction, around, crossing) && crossing < t)
                t = crossing;
        }
        if (t == NX_MAX_REAL)
            return false;
    }

    hit.t = t / length;
    const NxCapsule moved = Moved(capsule, motion * hit.t);
    NxVec3 onMoving;
    NxVec3 onResting;
    ClosestPoints(moved.p0, moved.p1 - moved.p0, resting.p0, resting.p1 - resting.p0, onMoving, onResting);
    hit.normal = Normalized(onMoving - onResting);
    hit.point = (onMoving * resting.radius + onResting * capsule.radius) * (1.0f / radius);
    return true;
}

NxSphere SphereOf(const ShapeSim& shape) { return {shape.GetWorldPose().t, static_cast<const SphereShapeSim&>(shape).Radius}; }
NxBox BoxOf(const ShapeSim& shape)
{
    const NxMat34& pose = shape.GetWorldPose();
    return {pose.t, static_cast<const BoxShapeSim&>(shape).Hull.Extents, pose.M};
}
NxCapsule CapsuleOf(const ShapeSim& shape)
{
    const auto& capsule = static_cast<const CapsuleShapeSim&>(shape);
    const NxMat34& pose = shape.GetWorldPose();
    const NxVec3 half = NxVec3{pose.M.m[0][1], pose.M.m[1][1], pose.M.m[2][1]} * capsule.HalfHeight;
    NxCapsule world;
    world.p0 = pose.t - half;
    world.p1 = pose.t + half;
    world.radius = capsule.Radius;
    return world;
}

// the triangles of a mesh or a convex near the way of the box. the console keeps the collider in the thread context.
bool CollectTriangles(const ShapeSim& shape, const Opcode::HybridModel* model, const NxBox& box, const NxVec3& motion, IceContainer& touched)
{
    const NxReal distance = std::sqrt(motion.Dot(motion));
    const NxBox swept = NxSweptBox(box, motion * (1.0f / distance), distance);
    Opcode::OrientedBox volume{swept.center, swept.extents, {swept.rot.GetColumn(0), swept.rot.GetColumn(1), swept.rot.GetColumn(2)}};
    Opcode::BoxCache cache;
    cache.Touched = &touched;
    Opcode::BoxCollider collider;
    collider.SetFlags(0);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(shape.GetWorldPose());
    return collider.Collide(cache, volume, model, nullptr, &toWorld) && touched.GetNbEntries();
}

SweptTriangle GetWorldTriangle(const MeshShapeSim& shape, u32 index)
{
    NxTriangle triangle;
    shape.GetTriangle(triangle, nullptr, nullptr, index, true, true);
    return {{triangle.verts[0], triangle.verts[1], triangle.verts[2]}};
}
SweptTriangle GetWorldTriangle(const ConvexShapeSim& shape, u32 index)
{
    const ConvexHullData& hull = *shape.Mesh->Hull;
    SweptTriangle world;
    for (int i = 0; i < 3; ++i)
        world.Corners[i] = shape.GetWorldPose().Multiply(hull.Vertices[hull.Triangles[index * 3 + i]]);
    return world;
}

// each triangle in the frame of the box.
template<class Shape>
bool SweepBoxAgainstTriangles(const Shape& shape, const NxBox& box, const NxVec3& motion, NxSweepQueryHit& hit)
{
    IceContainer touched;
    if (!shape.Mesh->Model || !CollectTriangles(shape, shape.Mesh->Model, box, motion, touched))
        return false;
    NxVec3 corners[8];
    NxComputeBoxPoints({{0.0f, 0.0f, 0.0f}, box.extents, {}}, corners);
    const NxVec3 localMotion = box.rot.MultiplyByTranspose(motion);
    hit.t = NX_MAX_REAL;
    bool found = false;
    for (u32 i = 0; i < touched.GetNbEntries(); ++i)
    {
        const u32 index = touched.GetEntries()[i];
        SweptTriangle triangle = GetWorldTriangle(shape, index);
        for (NxVec3& corner : triangle.Corners)
            corner = box.rot.MultiplyByTranspose(corner - box.center);
        TriangleSweepHit one;
        if (!SweepBoxTriangle(triangle, box.extents, corners, localMotion, one) || one.t >= hit.t)
            continue;
        hit.t = one.t;
        hit.point = one.Point;
        hit.normal = one.Normal;
        hit.internalFaceID = index;
        found = true;
    }
    if (!found)
        return false;
    hit.normal = box.rot.Multiply(hit.normal);
    hit.point = ToWorld(box, hit.point);
    return true;
}

template<class Shape>
bool SweepCapsuleAgainstTriangles(const Shape& shape, const NxCapsule& capsule, const NxVec3& motion, NxSweepQueryHit& hit)
{
    NxBox around;
    NxComputeBoxAroundCapsule(capsule, around);
    IceContainer touched;
    if (!shape.Mesh->Model || !CollectTriangles(shape, shape.Mesh->Model, around, motion, touched))
        return false;
    const u32 count = touched.GetNbEntries();
    const auto triangles = std::make_unique<SweptTriangle[]>(count);
    for (u32 i = 0; i < count; ++i)
        triangles[i] = GetWorldTriangle(shape, touched.GetEntries()[i]);
    TriangleSweepHit first;
    if (!SweepCapsuleTriangles(triangles.get(), count, capsule, motion, first))
        return false;
    hit.t = first.t;
    hit.point = first.Point;
    hit.normal = first.Normal;
    hit.internalFaceID = touched.GetEntries()[first.Triangle];
    return true;
}

// 82a52130
bool BoxSphere(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepBoxAgainstSphere(*volume.Box, SphereOf(shape), motion, hit);
}
// 82a4d6d8 82a4d0c8
bool BoxBox(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepBoxAgainstBox(*volume.Box, BoxOf(shape), motion, hit);
}
// 82a50a50
bool BoxCapsule(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepBoxAgainstCapsule(*volume.Box, CapsuleOf(shape), motion, hit);
}
// 82a51090
bool BoxConvex(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepBoxAgainstTriangles(static_cast<const ConvexShapeSim&>(shape), *volume.Box, motion, hit);
}
// 82a523d8
bool BoxMesh(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    const auto& mesh = static_cast<const MeshShapeSim&>(shape);
    if (!SweepBoxAgainstTriangles(mesh, *volume.Box, motion, hit))
        return false;
    hit.faceID = mesh.GetApiTriangle(hit.internalFaceID);
    return true;
}
// 82a4e698
bool CapsuleSphere(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepCapsuleAgainstSphere(*volume.Capsule, SphereOf(shape), motion, hit);
}
// 82a507b0
bool CapsuleBox(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepCapsuleAgainstBox(*volume.Capsule, BoxOf(shape), motion, hit);
}
// 82a50d20
bool CapsuleCapsule(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepCapsuleAgainstCapsule(*volume.Capsule, CapsuleOf(shape), motion, hit);
}
// 82a4d980
bool CapsuleConvex(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SweepCapsuleAgainstTriangles(static_cast<const ConvexShapeSim&>(shape), *volume.Capsule, motion, hit);
}
// 82a4e9b0
bool CapsuleMesh(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    const auto& mesh = static_cast<const MeshShapeSim&>(shape);
    if (!SweepCapsuleAgainstTriangles(mesh, *volume.Capsule, motion, hit))
        return false;
    hit.faceID = mesh.GetApiTriangle(hit.internalFaceID);
    return true;
}
// 828f8798
bool NoSweep(const ShapeSim&, const SweptVolume&, const NxVec3&, NxSweepQueryHit&) { return false; }

// 8207baf8: by the type of the shape. the console has nothing at all for the last two.
constexpr ShapeSweep SWEEPS[2][10] = {
    {NoSweep, BoxSphere, BoxBox, BoxCapsule, NoSweep, BoxConvex, BoxMesh, NoSweep, NoSweep, NoSweep},
    {NoSweep, CapsuleSphere, CapsuleBox, CapsuleCapsule, NoSweep, CapsuleConvex, CapsuleMesh, NoSweep, NoSweep, NoSweep},
};
}

bool SweepAgainstShape(const ShapeSim& shape, const SweptVolume& volume, const NxVec3& motion, NxSweepQueryHit& hit)
{
    return SWEEPS[volume.Capsule ? 1 : 0][shape.Type](shape, volume, motion, hit);
}
