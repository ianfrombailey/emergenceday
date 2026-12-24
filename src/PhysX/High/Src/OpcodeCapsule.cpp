#include "OpcodeWalk.h"

#include "PxcDistance.h"

#include <cmath>

namespace Opcode
{
// 82a58e50
static f32 DistanceSegmentEdgeSquared(const Segment& segment, const NxVec3& from, const NxVec3& edge)
{
    const NxVec3 direction = segment.P1 - segment.P0;
    return PxcDistanceSegmentSegmentSquared({segment.P0.x, segment.P0.y, segment.P0.z}, {direction.x, direction.y, direction.z}, {from.x, from.y, from.z},
                                            {edge.x, edge.y, edge.z}, nullptr, nullptr);
}

// 82a6db90
static f32 DistancePointSegmentSquared(const Segment& segment, const NxVec3& point)
{
    const NxVec3 direction = segment.P1 - segment.P0;
    NxVec3 delta = point - segment.P0;
    const f32 along = direction.Dot(delta);
    if (along > 0.0f)
    {
        const f32 lengthSq = direction.Dot(direction);
        delta = delta - (along < lengthSq ? direction * (along / lengthSq) : direction);
    }
    return delta.Dot(delta);
}

// 82a59260: the line is cut with the triangle's plane, the place of the cut tells which edges and ends can be the closest.
f32 DistanceSegmentTriangleSquared(const Segment& segment, const NxVec3& a, const NxVec3& b, const NxVec3& c)
{
    const NxVec3 edge0 = b - a;
    const NxVec3 edge1 = c - a;
    const NxVec3 direction = segment.P1 - segment.P0;
    const NxVec3 delta = a - segment.P0;
    const f32 a00 = direction.Dot(direction);
    const f32 a01 = -direction.Dot(edge0);
    const f32 a02 = -direction.Dot(edge1);
    const f32 a11 = edge0.Dot(edge0);
    const f32 a12 = edge0.Dot(edge1);
    const f32 a22 = edge1.Dot(edge1);
    const f32 b0 = -delta.Dot(direction);
    const f32 b1 = delta.Dot(edge0);
    const f32 b2 = delta.Dot(edge1);
    const f32 cof00 = a22 * a11 - a12 * a12;
    const f32 cof01 = a12 * a02 - a22 * a01;
    const f32 cof02 = a12 * a01 - a11 * a02;
    const f32 det = cof00 * a00 + (cof02 * a02 + cof01 * a01);

    const auto alongEdge0 = [&] { return DistanceSegmentEdgeSquared(segment, a, edge0); };
    const auto alongEdge1 = [&] { return DistanceSegmentEdgeSquared(segment, a, edge1); };
    const auto alongFarEdge = [&] { return DistanceSegmentEdgeSquared(segment, b, edge1 - edge0); };
    if (std::fabs(det) < 0.01f)
        return std::fmin(std::fmin(std::fmin(alongEdge0(), alongEdge1()), alongFarEdge()),
                         std::fmin(DistancePointTriangleSquared(segment.P0, a, b, c), DistancePointTriangleSquared(segment.P1, a, b, c)));

    const f32 inverse = 1.0f / det;
    const f32 rhs0 = -(inverse * b0);
    const f32 rhs1 = -(inverse * b1);
    const f32 rhs2 = -(inverse * b2);
    const f32 cof12 = a02 * a01 - a12 * a00;
    const f32 at = rhs0 * cof00 + (rhs2 * cof02 + rhs1 * cof01);
    const f32 u = rhs0 * cof01 + ((a22 * a00 - a02 * a02) * rhs1 + rhs2 * cof12);
    const f32 v = rhs0 * cof02 + ((a11 * a00 - a01 * a01) * rhs2 + rhs1 * cof12);

    f32 distanceSq;
    if (u + v > 1.0f)
        distanceSq = u < 0.0f ? std::fmin(alongEdge1(), alongFarEdge()) : v < 0.0f ? std::fmin(alongEdge0(), alongFarEdge()) : alongFarEdge();
    else if (u < 0.0f)
        distanceSq = v < 0.0f ? std::fmin(alongEdge1(), alongEdge0()) : alongEdge1();
    else if (v < 0.0f)
        distanceSq = alongEdge0();
    else if (at < 0.0f || at > 1.0f)
        return DistancePointTriangleSquared(at < 0.0f ? segment.P0 : segment.P1, a, b, c);
    else
        return std::fabs((b1 * 2.0f + (at * a01 + (v * a12 + u * a11))) * u + ((b0 * 2.0f + (at * a00 + (v * a02 + u * a01))) * at + (b2 * 2.0f + (at * a02 + (v * a22 + u * a12))) * v) +
                         delta.Dot(delta));
    if (at < 0.0f)
        distanceSq = std::fmin(distanceSq, DistancePointTriangleSquared(segment.P0, a, b, c));
    else if (at > 1.0f)
        distanceSq = std::fmin(distanceSq, DistancePointTriangleSquared(segment.P1, a, b, c));
    return distanceSq;
}

// 82a6dca0: two directions square to a unit vector.
static void MakeBasis(const NxVec3& direction, NxVec3& right, NxVec3& up)
{
    const f32 x = std::fabs(direction.x);
    const f32 y = std::fabs(direction.y);
    const f32 z = std::fabs(direction.z);
    if (z > std::fmax(x, y))
        right = {direction.z, 0.0f, -direction.x};
    else if (y > x)
        right = {0.0f, -direction.z, direction.y};
    else
        right = {-direction.y, direction.x, 0.0f};
    up = direction.Cross(right);
    const f32 lengthSq = right.Dot(right);
    if (lengthSq != 0.0f)
        right = right * (1.0f / std::sqrt(lengthSq));
}

// 82a6de50
static OrientedBox BoundsOf(const Segment& line, f32 radius)
{
    OrientedBox box;
    box.Center = (line.P0 + line.P1) * 0.5f;
    const NxVec3 length = line.P0 - line.P1;
    box.Extents = {std::sqrt(length.Dot(length)) * 0.5f + radius, radius, radius};
    NxVec3 direction = line.P1 - line.P0;
    const f32 lengthSq = direction.Dot(direction);
    if (lengthSq != 0.0f)
        direction = direction * (1.0f / std::sqrt(lengthSq));
    box.Axes[0] = direction;
    MakeBasis(direction, box.Axes[1], box.Axes[2]);
    return box;
}

// 82a5a3f0
bool CapsuleCollider::Init(CapsuleCache& cache, const Capsule& capsule, const Matrix4x4* capsuleToWorld, const Matrix4x4* modelToWorld)
{
    VolumeTests = 0;
    PrimitiveTests = 0;
    Flags &= ~u32(CONTACT | TEMPORAL_HIT);
    Radius = capsule.Radius;
    RadiusSq = capsule.Radius * capsule.Radius;
    Line = capsule;
    for (NxVec3* const point : {&Line.P0, &Line.P1})
    {
        if (capsuleToWorld)
            *point = TransformPoint(*point, *capsuleToWorld);
        if (modelToWorld)
            *point = TransformPointInverse(*point, *modelToWorld);
    }
    Touched = cache.Touched;

    bool handled;
    if (TestFirst(*this, cache, handled))
        return true;
    if (!handled && (Flags & TEMPORAL_COHERENCE))
    {
        // the last result is still good while the capsule is inside the larger one it was made with.
        const f32 slack = std::sqrt(cache.FatRadiusSq) - capsule.Radius;
        const auto inside = [&](const NxVec3& point) { return slack >= 0.0f && DistancePointSegmentSquared(cache.Previous, point) <= slack * slack; };
        if (cache.Model == CurrentModel && inside(Line.P0) && inside(Line.P1))
        {
            if (Touched->GetNbEntries())
                Flags |= CONTACT | TEMPORAL_HIT;
            return true;
        }
        cache.Model = CurrentModel;
        RadiusSq *= cache.FatCoefficient;
        cache.Previous = Line;
        cache.FatRadiusSq = RadiusSq;
    }
    if (!handled)
        Touched->Reset();

    HalfLength = (Line.P1 - Line.P0) * 0.5f;
    HalfLengthAbs = {std::fabs(HalfLength.x), std::fabs(HalfLength.y), std::fabs(HalfLength.z)};
    Center = (Line.P1 + Line.P0) * 0.5f;
    Bounds = BoundsOf(Line, Radius);
    return false;
}

// 82a5ab60, 82a5af00: the line against the node made larger by the radius. a capsule never holds a whole node.
NodeState CapsuleCollider::TestNode(const NodeBox& box, u32&) const
{
    const NxVec3 extents = box.Extents + NxVec3(Radius, Radius, Radius);
    const NxVec3 delta = Center - box.Center;
    if (std::fabs(delta.x) > extents.x + HalfLengthAbs.x || std::fabs(delta.y) > extents.y + HalfLengthAbs.y || std::fabs(delta.z) > extents.z + HalfLengthAbs.z)
        return NodeState::Outside;
    const NxVec3 cross = HalfLength.Cross(delta);
    if (std::fabs(cross.x) > extents.y * HalfLengthAbs.z + extents.z * HalfLengthAbs.y || std::fabs(cross.y) > extents.x * HalfLengthAbs.z + extents.z * HalfLengthAbs.x ||
        std::fabs(cross.z) > extents.x * HalfLengthAbs.y + extents.y * HalfLengthAbs.x)
        return NodeState::Outside;
    return NodeState::Partial;
}

bool CapsuleCollider::TouchesTriangle(const NxVec3& a, const NxVec3& b, const NxVec3& c, bool inLeaf) const
{
    if (inLeaf && (Flags & TEST_BOUNDS))
        return TriangleTouchesBox({0.0f, 0.0f, 0.0f}, Bounds.Extents, Bounds.ToLocal(a), Bounds.ToLocal(b), Bounds.ToLocal(c));
    return DistanceSegmentTriangleSquared(Line, a, b, c) < RadiusSq;
}

// 82a5b430
bool CapsuleCollider::Collide(CapsuleCache& cache, const Capsule& capsule, const HybridModel* model, const Matrix4x4* capsuleToWorld, const Matrix4x4* modelToWorld)
{
    return CollideModel<CapsuleCollider>(*this, cache, model, [](const CapsuleCollider&) { return 0u; }, [&] { return Init(cache, capsule, capsuleToWorld, modelToWorld); });
}

// 82a5c708, the walk is 82a5b148
bool CapsuleCollider::Collide(CapsuleCache& cache, const Capsule& capsule, const AABBTreeNode* tree)
{
    if (!tree)
        return false;
    if (!Init(cache, capsule, nullptr, nullptr))
        WalkSource(*this, *tree, 0);
    return true;
}
}
