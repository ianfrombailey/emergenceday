// a capsule against a mesh.
#include "ContactFunctions.h"
#include "MeshRay.h"
#include "MeshTriangle.h"
#include "OpcodeVolume.h"
#include "RaycastHit.h"

namespace
{
constexpr u32 NX_MF_SMOOTH_SPHERE_COLLISIONS = 0x1;
constexpr u32 NX_SWEPT_SHAPE = 0x1;

PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }

// one triangle of the mesh and the axis of the capsule, both in the frame of the mesh.
class CapsuleTriangle
{
public:
    CapsuleTriangle(CapsuleShapeSim& capsule, MeshShapeSim& meshShape, u32 index, const NxSegment& segment, ContactPair& pair)
        : Capsule(capsule), MeshShape(meshShape), Index(index), Segment(segment), Triangle(GetLocalTriangle(*meshShape.Mesh, index)), Pair(pair) {}

    void Collide() const;

private:
    void AddContact(const NxVec3& point, const NxVec3& normal, NxReal separation) const
    {
        const NxMat34& pose = MeshShape.GetWorldPose();
        AddTriangleContact(Pair, Capsule, MeshShape, *MeshShape.Mesh, Index, pose.Multiply(point), pose.M.Multiply(normal), separation);
    }
    // the edge, a little longer, on its way along the direction until it meets the axis of the capsule.
    bool SweepEdge(int edge, const NxVec3& direction, NxReal& t, NxVec3& point) const;
    void CollideEdges(const NxVec3& normal) const;
    void CollideCrossedEdges(const NxVec3& normal) const;
    void CollideEnds(const NxVec3& normal) const;
    bool OverlapsAlong(const NxVec3& axis, NxReal& depth) const;
    bool FindSmallestOverlap(NxVec3& normal) const;

    CapsuleShapeSim& Capsule;
    MeshShapeSim& MeshShape;
    u32 Index;
    const NxSegment& Segment;
    MeshTriangle Triangle;
    ContactPair& Pair;
};

// 82a5c778 is the sweep.
bool CapsuleTriangle::SweepEdge(int edge, const NxVec3& direction, NxReal& t, NxVec3& point) const
{
    constexpr NxReal EDGE_TOLERANCE = 0.01f;
    const NxVec3& a = Triangle.Corners[edge];
    const NxVec3& b = Triangle.Corners[(edge + 1) % 3];
    const NxVec3 longer = UnitOrZero(b - a) * EDGE_TOLERANCE;
    PxcVec3 meeting;
    if (!PxcSweepEdgeSegment(ToPxc(a - longer), ToPxc(b + longer), ToPxc(direction), ToPxc(Segment.p0), ToPxc(Segment.p1), t, meeting))
        return false;
    point = {meeting.x, meeting.y, meeting.z};
    return true;
}

// 82a0d588
void CapsuleTriangle::CollideEdges(const NxVec3& normal) const
{
    for (int edge = 0; edge < 3; ++edge)
    {
        NxReal t;
        NxVec3 point;
        if (SweepEdge(edge, normal, t, point) && t < Capsule.Radius)
            AddContact(point, normal, t - Capsule.Radius);
    }
}

// 82a0cf08: the axis is behind the edge.
void CapsuleTriangle::CollideCrossedEdges(const NxVec3& normal) const
{
    // port: an edge that lies almost along the normal gives a depth that is only rounding. the two cannot overlap by more than this
    const NxVec3* const corners = Triangle.Corners;
    const NxReal top = std::fmax(normal.Dot(corners[0]), std::fmax(normal.Dot(corners[1]), normal.Dot(corners[2])));
    const NxReal most = top - std::fmin(normal.Dot(Segment.p0), normal.Dot(Segment.p1)) + 0.02f;
    for (int edge = 0; edge < 3; ++edge)
    {
        NxReal t;
        NxVec3 point;
        if (SweepEdge(edge, -normal, t, point) && t <= most)
            AddContact(point, normal, -(t + Capsule.Radius));
    }
}

// 82a0c8d8: the ends of the axis over the triangle.
void CapsuleTriangle::CollideEnds(const NxVec3& normal) const
{
    for (const NxVec3& end : {Segment.p0, Segment.p1})
    {
        NxReal t, u, v;
        if (NxRayTriIntersect(end, -normal, Triangle.Corners[0], Triangle.Corners[1], Triangle.Corners[2], t, u, v, true) && t < Capsule.Radius)
            AddContact(end - normal * t, normal, t - Capsule.Radius);
    }
}

// 82a0c410
bool CapsuleTriangle::OverlapsAlong(const NxVec3& axis, NxReal& depth) const
{
    const NxReal end0 = axis.Dot(Segment.p0), end1 = axis.Dot(Segment.p1);
    const NxReal min = std::fmin(end0, end1) - Capsule.Radius, max = std::fmax(end0, end1) + Capsule.Radius;
    const NxReal corners[3] = {axis.Dot(Triangle.Corners[0]), axis.Dot(Triangle.Corners[1]), axis.Dot(Triangle.Corners[2])};
    const NxReal triangleMin = std::fmin(corners[0], std::fmin(corners[1], corners[2]));
    const NxReal triangleMax = std::fmax(corners[0], std::fmax(corners[1], corners[2]));
    if (max < triangleMin || triangleMax < min)
        return false;
    depth = std::fmin(max - triangleMin, triangleMax - min);
    return true;
}

// 82a0c538: the direction in which the capsule is out first. false when there is one without an overlap.
bool CapsuleTriangle::FindSmallestOverlap(NxVec3& normal) const
{
    constexpr NxReal PARALLEL = 1e-6f;
    const NxVec3* corners = Triangle.Corners;
    NxReal best;
    normal = UnitOrZero(Triangle.GetDirection());
    if (!OverlapsAlong(normal, best))
        return false;
    const NxVec3 along = UnitOrZero(Segment.p1 - Segment.p0);
    for (int edge = 0; edge < 3; ++edge)
    {
        NxVec3 axis = along.Cross(corners[edge] - corners[(edge + 1) % 3]);
        if (std::fabs(axis.x) <= PARALLEL && std::fabs(axis.y) <= PARALLEL && std::fabs(axis.z) <= PARALLEL)
            continue;
        axis = UnitOrZero(axis);
        NxReal depth;
        if (!OverlapsAlong(axis, depth))
            return false;
        if (depth < best)
        {
            best = depth;
            normal = axis;
        }
    }
    const NxVec3 middle = (Segment.p1 + Segment.p0) * 0.5f;
    if (!((middle - (corners[0] + corners[1] + corners[2]) * 0.333333343f).Dot(normal) >= 0.0f))
        normal = -normal;
    return true;
}

// 82a0dc00
void CapsuleTriangle::Collide() const
{
    constexpr NxReal CROSSES = 0.001f;
    const NxVec3* corners = Triangle.Corners;
    const NxVec3 along = Segment.p1 - Segment.p0;
    NxReal s, u, v;
    const NxReal distanceSquared = PxcDistanceSegmentTriangleSquared(ToPxc(Segment.p0), ToPxc(along), ToPxc(corners[0]), ToPxc(corners[1] - corners[0]),
                                                                     ToPxc(corners[2] - corners[0]), &s, &u, &v);
    if (distanceSquared >= Capsule.Radius * Capsule.Radius)
        return;
    NxVec3 normal;
    if (distanceSquared > CROSSES)
    {
        normal = Segment.p0 + along * s - (corners[0] * (1.0f - u - v) + corners[1] * u + corners[2] * v);
        const NxReal length = std::sqrt(normal.Dot(normal));
        if (length == 0.0f)
            return;
        normal *= 1.0f / length;
        CollideEdges(normal);
    }
    else
    {
        if (!FindSmallestOverlap(normal))
            return;
        CollideCrossedEdges(normal);
    }
    CollideEnds(normal);
}

// 82a0de88: the only touched triangle, when nothing of the capsule gets over an edge.
bool CollideInsideTriangle(CapsuleShapeSim& capsuleShape, const NxCapsule& capsule, MeshShapeSim& meshShape, u32 index, ContactPair& pair)
{
    const SimTriangleMesh& mesh = *meshShape.Mesh;
    const MeshTriangle triangle = GetWorldTriangle(mesh, meshShape.GetWorldPose(), index);
    NxSphere around;
    capsuleShape.GetWorldSphere(around);
    if (!triangle.HoldsSphere(around.center, around.radius))
        return false;
    const NxPlane plane = triangle.GetPlane();
    for (const NxVec3& end : {capsule.p0, capsule.p1})
    {
        const NxReal height = plane.normal.Dot(end) + plane.d;
        if (height < capsule.radius)
            AddTriangleContact(pair, capsuleShape, meshShape, mesh, index, end - plane.normal * height, plane.normal, height - capsule.radius);
    }
    return true;
}

// a swept shape is only a ray along its axis.
void CollideAxis(CapsuleShapeSim& capsuleShape, const NxCapsule& capsule, MeshShapeSim& meshShape, ContactPair& pair)
{
    const NxVec3 along = capsule.p1 - capsule.p0;
    NxRay ray;
    ray.orig = capsule.p0;
    ray.dir = UnitOrZero(along);
    NxRaycastHit hit;
    const u32 normal = meshShape.GetMeshFlags() & NX_MF_SMOOTH_SPHERE_COLLISIONS ? NX_RAYCAST_NORMAL : NX_RAYCAST_FACE_NORMAL;
    if (meshShape.Raycast(ray, std::sqrt(along.Dot(along)), normal, hit, false))
        pair.AddContact(&capsuleShape, &meshShape, hit.worldImpact, hit.worldNormal, 0xffff, 0xffff, 0.0f);
}
}

// 82a0e6d0
void CollideCapsuleWithMesh(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    CapsuleShapeSim& capsuleShape = static_cast<CapsuleShapeSim&>(a);
    MeshShapeSim& meshShape = static_cast<MeshShapeSim&>(b);
    const SimTriangleMesh& mesh = *meshShape.Mesh;
    const NxMat34& pose = meshShape.GetWorldPose();
    const NxCapsule capsule = capsuleShape.GetCapsule();
    if (capsuleShape.CapsuleFlags & NX_SWEPT_SHAPE)
    {
        CollideAxis(capsuleShape, capsule, meshShape, pair);
        return;
    }

    const bool isHeightField = mesh.HeightFieldAxis != SimTriangleMesh::NO_AXIS;
    Opcode::Capsule volume;
    volume.P0 = capsule.p0;
    volume.P1 = capsule.p1;
    volume.Radius = capsule.radius;
    Opcode::CapsuleCache cache;
    cache.Touched = &context.Touched;
    Opcode::CapsuleCollider collider;
    collider.SetFlags(isHeightField && mesh.TriangleCount != 1 ? Opcode::VolumeCollider::NO_PRIMITIVE_TESTS : 0);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    if (!collider.Collide(cache, volume, mesh.Model, nullptr, &toWorld) || !collider.HasContact())
        return;
    const u32 count = collider.GetTouched()->GetNbEntries();
    const u32* triangles = collider.GetTouched()->GetEntries();
    if (count == 1 && CollideInsideTriangle(capsuleShape, capsule, meshShape, triangles[0], pair))
        return;

    // an end below the surface goes back up through the triangle over it.
    bool isAdded[2] = {};
    for (u32 i = 0; isHeightField && i < count && !(isAdded[0] && isAdded[1]); ++i)
    {
        const MeshTriangle triangle = GetWorldTriangle(mesh, pose, triangles[i]);
        const NxPlane plane = triangle.GetPlane();
        for (int k = 0; k < 2; ++k)
        {
            const NxVec3& end = k == 0 ? capsule.p0 : capsule.p1;
            const NxReal height = plane.normal.Dot(end) + plane.d;
            if (isAdded[k] || height >= 0.0f || !triangle.IsUnderPoint(end, mesh.HeightFieldAxis))
                continue;
            AddTriangleContact(pair, capsuleShape, meshShape, mesh, triangles[i], end, plane.normal, height);
            isAdded[k] = true;
        }
    }

    NxSegment local;
    local.p0 = pose.MultiplyByInverse(capsule.p0);
    local.p1 = pose.MultiplyByInverse(capsule.p1);
    const NxVec3 middle = (local.p1 + local.p0) * 0.5f;
    for (u32 i = 0; i < count; ++i)
    {
        const NxPlane plane = GetLocalTriangle(mesh, triangles[i]).GetPlane();
        if (plane.normal.Dot(middle) + plane.d >= 0.0f)
            CapsuleTriangle(capsuleShape, meshShape, triangles[i], local, pair).Collide();
    }
}
