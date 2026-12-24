#include "OpcodeWalk.h"

#include <cfloat>
#include <cmath>

namespace Opcode
{
NxVec3 TransformPoint(const NxVec3& point, const Matrix4x4& matrix)
{
    const auto& m = matrix.m;
    return {point.x * m[0][0] + point.y * m[1][0] + point.z * m[2][0] + m[3][0], point.x * m[0][1] + point.y * m[1][1] + point.z * m[2][1] + m[3][1],
            point.x * m[0][2] + point.y * m[1][2] + point.z * m[2][2] + m[3][2]};
}

// the matrix has no scale.
NxVec3 TransformPointInverse(const NxVec3& point, const Matrix4x4& matrix)
{
    const auto& m = matrix.m;
    return RotateInverse({point.x - m[3][0], point.y - m[3][1], point.z - m[3][2]}, matrix);
}

NxVec3 RotateInverse(const NxVec3& local, const Matrix4x4& matrix)
{
    const auto& m = matrix.m;
    return {local.x * m[0][0] + local.y * m[0][1] + local.z * m[0][2], local.x * m[1][0] + local.y * m[1][1] + local.z * m[1][2],
            local.x * m[2][0] + local.y * m[2][1] + local.z * m[2][2]};
}

// separating axes: the box's sides, the triangle's plane, then the nine crosses of their edges.
bool TriangleTouchesBox(const NxVec3& center, const NxVec3& extents, const NxVec3& a, const NxVec3& b, const NxVec3& c)
{
    const NxVec3 v[3] = {a - center, b - center, c - center};
    const auto apart = [](f32 p, f32 q, f32 r, f32 reach) { return std::fmin(p, std::fmin(q, r)) > reach || std::fmax(p, std::fmax(q, r)) < -reach; };
    if (apart(v[0].x, v[1].x, v[2].x, extents.x) || apart(v[0].y, v[1].y, v[2].y, extents.y) || apart(v[0].z, v[1].z, v[2].z, extents.z))
        return false;
    const NxVec3 normal = (v[1] - v[0]).Cross(v[2] - v[0]);
    const f32 distance = normal.Dot(v[0]);
    if (std::fabs(distance) > std::fabs(normal.x) * extents.x + std::fabs(normal.y) * extents.y + std::fabs(normal.z) * extents.z)
        return false;
    for (u32 i = 0; i < 3; ++i)
    {
        const NxVec3 edge = v[(i + 1) % 3] - v[i];
        for (const NxVec3& axis : {NxVec3(0.0f, -edge.z, edge.y), NxVec3(edge.z, 0.0f, -edge.x), NxVec3(-edge.y, edge.x, 0.0f)})
        {
            const f32 reach = std::fabs(axis.x) * extents.x + std::fabs(axis.y) * extents.y + std::fabs(axis.z) * extents.z;
            if (apart(axis.Dot(v[0]), axis.Dot(v[1]), axis.Dot(v[2]), reach))
                return false;
        }
    }
    return true;
}

// 82a5e360
bool SphereCollider::Init(SphereCache& cache, const Sphere& sphere, const Matrix4x4* sphereToWorld, const Matrix4x4* modelToWorld)
{
    VolumeTests = 0;
    PrimitiveTests = 0;
    Flags &= ~u32(CONTACT | TEMPORAL_HIT);
    RadiusSq = sphere.Radius * sphere.Radius;
    Radius = sphere.Radius;
    Center = sphere.Center;
    if (sphereToWorld)
        Center = TransformPoint(Center, *sphereToWorld);
    if (modelToWorld)
        Center = TransformPointInverse(Center, *modelToWorld);
    Touched = cache.Touched;

    bool handled;
    const bool done = TestFirst(*this, cache, handled);
    if (handled)
        return done;
    if (Flags & TEMPORAL_COHERENCE)
    {
        // the last result is still good while the sphere is inside the larger one it was made with.
        const f32 slack = std::sqrt(cache.FatRadiusSq) - sphere.Radius;
        const NxVec3 moved = cache.Center - Center;
        if (cache.Model == CurrentModel && moved.Dot(moved) < slack * slack)
        {
            if (Touched->GetNbEntries())
                Flags |= CONTACT | TEMPORAL_HIT;
            return true;
        }
        cache.Model = CurrentModel;
        Touched->Reset();
        RadiusSq *= cache.FatCoefficient;
        Radius = std::sqrt(RadiusSq);
        cache.Center = Center;
        cache.FatRadiusSq = RadiusSq;
        return false;
    }
    Touched->Reset();
    return false;
}

// 82a5e7e0, 82a5edf0 are the walks with this test in them.
NodeState SphereCollider::TestNode(const NodeBox& box, u32&) const
{
    const NxVec3 min = box.Center - box.Extents;
    const NxVec3 max = box.Center + box.Extents;
    const auto outside = [](f32 low, f32 high, f32 value) { return low > value ? (low - value) * (low - value) : value > high ? (value - high) * (value - high) : 0.0f; };
    if (!(outside(min.x, max.x, Center.x) + outside(min.y, max.y, Center.y) + outside(min.z, max.z, Center.z) <= RadiusSq))
        return NodeState::Outside;
    // inside when the farthest corner is.
    const auto farthest = [](f32 low, f32 high, f32 value) { return std::fmax((value - low) * (value - low), (value - high) * (value - high)); };
    const bool inside = !(farthest(min.x, max.x, Center.x) + farthest(min.y, max.y, Center.y) + farthest(min.z, max.z, Center.z) >= RadiusSq);
    return inside ? NodeState::Inside : NodeState::Partial;
}

// 82a58ad8
f32 DistancePointTriangleSquared(const NxVec3& point, const NxVec3& a, const NxVec3& b, const NxVec3& c)
{
    const NxVec3 delta = a - point;
    const f32 rest = delta.Dot(delta);
    const NxVec3 edge0 = b - a;
    const NxVec3 edge1 = c - a;
    const f32 a00 = edge0.Dot(edge0);
    const f32 a01 = edge0.Dot(edge1);
    const f32 a11 = edge1.Dot(edge1);
    const f32 b0 = edge0.Dot(delta);
    const f32 b1 = edge1.Dot(delta);
    const f32 s = b1 * a01 - b0 * a11;
    const f32 t = b0 * a01 - b1 * a00;
    const f32 det = std::fabs(a11 * a00 - a01 * a01);

    const auto onEdge = [](f32 lengthSq, f32 slope) { return slope >= 0.0f ? 0.0f : -slope >= lengthSq ? slope * 2.0f + lengthSq : -1.0f / lengthSq * slope * slope; };
    const auto at = [&](f32 u, f32 v) { return (b1 * 2.0f + (v * a11 + u * a01)) * v + (b0 * 2.0f + (v * a01 + u * a00)) * u; };
    const auto onFarEdge = [&](f32 numerator) {
        const f32 denominator = a00 - a01 * 2.0f + a11;
        if (numerator >= denominator)
            return b0 * 2.0f + a00;
        const f32 u = numerator / denominator;
        return at(u, 1.0f - u);
    };
    f32 distanceSq;
    if (!(s + t > det))
    {
        if (s < 0.0f)
            distanceSq = t < 0.0f && b0 < 0.0f ? onEdge(a00, b0) : onEdge(a11, b1);
        else if (t < 0.0f)
            distanceSq = onEdge(a00, b0);
        else if (det == 0.0f)
            distanceSq = FLT_MAX;
        else
            distanceSq = at(1.0f / det * s, 1.0f / det * t);
    }
    else if (s < 0.0f)
    {
        const f32 low = b0 + a01;
        const f32 high = b1 + a11;
        distanceSq = high > low ? onFarEdge(high - low) : high <= 0.0f ? b1 * 2.0f + a11 : onEdge(a11, b1);
    }
    else if (t < 0.0f)
    {
        const f32 low = b1 + a01;
        const f32 high = b0 + a00;
        if (high > low)
        {
            const f32 denominator = a00 - a01 * 2.0f + a11;
            const f32 v = (high - low) / denominator;
            distanceSq = high - low >= denominator ? b1 * 2.0f + a11 : at(1.0f - v, v);
        }
        else
            distanceSq = high <= 0.0f ? b0 * 2.0f + a00 : onEdge(a00, b0);
    }
    else
    {
        const f32 numerator = b1 + a11 - a01 - b0;
        distanceSq = numerator <= 0.0f ? b1 * 2.0f + a11 : onFarEdge(numerator);
    }
    return std::fabs(distanceSq == FLT_MAX ? distanceSq : distanceSq + rest);
}

// 82a5ded8: the corners first, then the distance of the center to the triangle.
bool SphereCollider::TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const
{
    if (inLeaf && (Flags & TEST_BOUNDS))
        return TriangleTouchesBox(Center, {Radius, Radius, Radius}, a, b, c);
    for (const NxVec3& corner : {c, b, a})
    {
        const NxVec3 delta = corner - Center;
        if (delta.Dot(delta) <= RadiusSq)
            return true;
    }
    return DistancePointTriangleSquared(Center, a, b, c) < RadiusSq;
}

// 82a5f740
bool SphereCollider::Collide(SphereCache& cache, const Sphere& sphere, const HybridModel* model, const Matrix4x4* sphereToWorld, const Matrix4x4* modelToWorld)
{
    return CollideModel<SphereCollider>(*this, cache, model, [](const SphereCollider&) { return 0u; }, [&] { return Init(cache, sphere, sphereToWorld, modelToWorld); });
}

// 82a608c0, the walk is 82a5f218
bool SphereCollider::Collide(SphereCache& cache, const Sphere& sphere, const AABBTreeNode* tree)
{
    if (!tree)
        return false;
    if (!Init(cache, sphere, nullptr, nullptr))
        WalkSource(*this, *tree, 0);
    return true;
}
}
