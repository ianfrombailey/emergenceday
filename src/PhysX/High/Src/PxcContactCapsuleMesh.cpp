#include "PxcContactMesh.h"
#include "PxcDistance.h"

namespace
{
struct CapsuleQuery
{
    float Radius;
    PxcVec3 Start;  // in the world
    PxcVec3 End;
    PxcVec3 LocalStart;  // in the space of the mesh
    PxcVec3 LocalEnd;

    CapsuleQuery(const PxcGeometry& capsule, const PxcTransform& pose, const PxcTransform& meshPose) : Radius(capsule.Extents.x)
    {
        const PxcVec3 half = PxcScale(PxcAxisX(pose.q), capsule.Extents.y);
        Start = PxcAdd(half, pose.p);
        End = PxcSub(pose.p, half);
        LocalStart = ToLocal(meshPose, Start);
        LocalEnd = ToLocal(meshPose, End);
    }
    PxcVec3 LocalCenter() const { return PxcScale(PxcAdd(LocalStart, LocalEnd), 0.5f); }
};

const IceContainer* FindTriangles(const PxcVec3& start, const PxcVec3& end, float radius, const PxcTransform& pose, const Opcode::HybridModel* model, PxcContactCache& cache, u32 flags)
{
    const Opcode::Matrix4x4 world = ToMatrix(pose);
    Opcode::Capsule capsule;
    capsule.P0 = {start.x, start.y, start.z};
    capsule.P1 = {end.x, end.y, end.z};
    capsule.Radius = radius;
    cache.Capsule.SetFlags(flags);
    if (!cache.Capsule.Collide(cache.CapsuleQuery, capsule, model, nullptr, &world) || !cache.Capsule.HasContact())
        return nullptr;
    return cache.Capsule.GetTouched();
}

// the capsule in the space of the mesh, and where its contacts go.
struct CapsuleTest
{
    float Radius;
    PxcVec3 Start;
    PxcVec3 End;
    PxcMat34 ToWorld;
    PxcContactBuffer& Contacts;

    void Add(const PxcVec3& point, const PxcVec3& normal, float separation, u32 index) const { Contacts.Add(ToWorld.Transform(point), ToWorld.Rotate(normal), separation, 0, index); }
};

// 82a96fb0: how far the capsule and the triangle overlap along an axis. false when they do not.
bool OverlapOnAxis(const CapsuleTest& q, const PxcTriangle& t, const PxcVec3& axis, float& depth)
{
    const float start = PxcDot(q.Start, axis);
    const float end = PxcDot(q.End, axis);
    const float capsuleMin = std::fmin(start, end) - q.Radius;
    const float capsuleMax = std::fmax(start, end) + q.Radius;
    const float a = PxcDot(t.A, axis);
    const float b = PxcDot(t.B, axis);
    const float c = PxcDot(t.C, axis);
    const float triangleMin = std::fmin(std::fmin(a, b), c);
    const float triangleMax = std::fmax(std::fmax(a, b), c);
    if (capsuleMax < triangleMin || triangleMax < capsuleMin)
        return false;
    depth = std::fmin(triangleMax - capsuleMin, capsuleMax - triangleMin);
    return true;
}

// 82a970d8: the axis with the smallest overlap, away from the triangle.
bool FindPushAxis(const CapsuleTest& q, const PxcTriangle& t, PxcVec3& normal)
{
    normal = NormalizeOrZero(PxcCross(PxcSub(t.A, t.B), PxcSub(t.A, t.C)));
    float best;
    if (!OverlapOnAxis(q, t, normal, best))
        return false;
    const PxcVec3 direction = NormalizeOrZero(PxcSub(q.End, q.Start));
    const PxcVec3 v[3] = {t.A, t.B, t.C};
    for (u32 i = 0; i < 3; ++i)
    {
        PxcVec3 axis = PxcCross(direction, PxcSub(v[i], v[(i + 1) % 3]));
        if (std::fabs(axis.x) <= 1e-6 && std::fabs(axis.y) <= 1e-6 && std::fabs(axis.z) <= 1e-6)
            continue;
        axis = NormalizeOrZero(axis);
        float depth;
        if (!OverlapOnAxis(q, t, axis, depth))
            return false;
        if (depth < best)
        {
            best = depth;
            normal = axis;
        }
    }
    const PxcVec3 capsuleCenter = PxcScale(PxcAdd(q.Start, q.End), 0.5f);
    const PxcVec3 triangleCenter = PxcScale(PxcAdd(PxcAdd(t.A, t.B), t.C), 0.333333343f);
    if (PxcDot(PxcSub(capsuleCenter, triangleCenter), normal) < 0.0f)
        normal = PxcScale(normal, -1.0f);
    return true;
}

// 82a97700, 82a97470: contacts where the edges meet the segment. one that is inside moves out along the normal, the other way it moves in.
u32 AddEdgeContacts(const CapsuleTest& q, const PxcTriangle& t, const PxcVec3& normal, u32 index, bool inside)
{
    const PxcVec3 v[3] = {t.A, t.B, t.C};
    const PxcVec3 direction = inside ? PxcScale(normal, -1.0f) : normal;
    // port: a segment that lies almost in the plane of the sweep gives a distance that is only rounding. the two cannot overlap by
    // more than this along the normal
    float most = 0.0f;
    if (inside)
    {
        const float top = std::fmax(std::fmax(PxcDot(t.A, normal), PxcDot(t.B, normal)), PxcDot(t.C, normal));
        const float bottom = std::fmin(std::fmin(PxcDot(t.A, normal), PxcDot(t.B, normal)), PxcDot(t.C, normal));
        most = top + (top - bottom) * 0.01f - std::fmin(PxcDot(q.Start, normal), PxcDot(q.End, normal)) + 0.01f;
    }
    u32 count = 0;
    for (u32 i = 0; i < 3; ++i)
    {
        const PxcVec3& a = v[i];
        const PxcVec3& b = v[(i + 1) % 3];
        // a little longer than the edge, so the corners are not missed
        const PxcVec3 edge = PxcSub(b, a);
        const PxcVec3 more = PxcScale(edge, 0.01f / std::sqrt(PxcDot(edge, edge)));
        float distance;
        PxcVec3 point;
        if (!PxcSweepEdgeSegment(PxcSub(a, more), PxcAdd(b, more), direction, q.Start, q.End, distance, point) || (inside ? distance > most : distance >= q.Radius))
            continue;
        q.Add(point, normal, inside ? -(distance + q.Radius) : distance - q.Radius, index);
        ++count;
    }
    return count;
}

// 82a96da0: contacts where the ends of the segment are above the face.
u32 AddEndContacts(const CapsuleTest& q, const PxcTriangle& t, const PxcVec3& normal, u32 index)
{
    u32 count = 0;
    for (const PxcVec3* const end : {&q.Start, &q.End})
    {
        float distance, u, v;
        if (!PxcRayTriangle(*end, PxcScale(normal, -1.0f), t.A, t.B, t.C, distance, u, v, true) || distance >= q.Radius)
            continue;
        q.Add(PxcAddScaled(*end, normal, -distance), normal, distance - q.Radius, index);
        ++count;
    }
    return count;
}

// 82a97970
u32 AddTriangleContacts(const CapsuleTest& q, const PxcTriangle& t, u32 index)
{
    const PxcVec3 direction = PxcSub(q.End, q.Start);
    float s, u, v;
    const float distanceSq = PxcDistanceSegmentTriangleSquared(q.Start, direction, t.A, PxcSub(t.B, t.A), PxcSub(t.C, t.A), &s, &u, &v);
    if (distanceSq >= q.Radius * q.Radius)
        return 0;
    PxcVec3 normal;
    // the closest points give no direction once the segment is in the triangle
    const bool inside = distanceSq <= 0.001f;
    if (inside)
    {
        if (!FindPushAxis(q, t, normal))
            return 0;
    }
    else
    {
        const PxcVec3 onTriangle = PxcAddScaled(PxcAddScaled(PxcScale(t.A, 1.0f - u - v), t.B, u), t.C, v);
        const PxcVec3 away = PxcSub(PxcAddScaled(q.Start, direction, s), onTriangle);
        const float length = std::sqrt(PxcDot(away, away));
        if (length == 0.0f)
            return 0;
        normal = PxcScale(away, 1.0f / length);
    }
    const u32 count = AddEdgeContacts(q, t, normal, index, inside);
    return count + AddEndContacts(q, t, normal, index);
}

// a triangle that is alone and has the whole capsule above it. false when an edge is too close, then the usual test runs.
bool TestSingleTriangle(const CapsuleQuery& q, float reach, const PxcTransform& pose, const PxcTriangle& local, u32 index, PxcContactBuffer& contacts, bool& touching)
{
    const PxcVec3 v[3] = {ToWorld(pose, local.A), ToWorld(pose, local.B), ToWorld(pose, local.C)};
    const PxcVec3 up = PxcCross(PxcSub(v[1], v[0]), PxcSub(v[2], v[0]));
    const PxcVec3 center = PxcAddScaled(q.End, PxcSub(q.Start, q.End), 0.5f);
    for (u32 i = 0; i < 3; ++i)
    {
        if (TrianglePlane(v[i], PxcAdd(v[i], up), v[(i + 1) % 3]).At(center) < reach)
            return false;
    }
    const TrianglePlane plane(v[0], v[1], v[2]);
    touching = false;
    const float heights[2] = {std::fabs(DistanceToPlane(plane.Normal, plane.Distance, q.Start)), std::fabs(DistanceToPlane(plane.Normal, plane.Distance, q.End))};
    for (u32 i = 0; i < 2; ++i)
    {
        if (heights[i] >= q.Radius)
            continue;
        contacts.Add(PxcAddScaled(i ? q.End : q.Start, plane.Normal, -heights[i]), plane.Normal, heights[i] - q.Radius, 0, index);
        touching = true;
    }
    return true;
}
}

// 82a985c0
bool PxcContactCapsuleConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params)
{
    const auto& mesh = *static_cast<const PxcConvexMesh*>(b.Mesh);
    const CapsuleQuery q(a, poseA, poseB);
    const IceContainer* const touched = FindTriangles(q.End, q.Start, q.Radius, poseB, mesh.Model, *params.Cache, Opcode::VolumeCollider::NO_PRIMITIVE_TESTS);
    if (!touched)
        return false;
    const PxcVec3 center = q.LocalCenter();
    const PxcVec3 local = PxcSub(q.LocalStart, q.LocalEnd);
    bool any = false;
    for (u32 i = 0; i < touched->GetNbEntries(); ++i)
    {
        const PxcTriangle t = GetTriangle(mesh.Triangles, mesh.Vertices, touched->GetEntries()[i]);
        if (TrianglePlane(t.A, t.B, t.C).At(center) < 0.0f)
            continue;
        float s, u, v;
        const float distanceSq = PxcDistanceSegmentTriangleSquared(q.LocalEnd, local, t.A, PxcSub(t.B, t.A), PxcSub(t.C, t.A), &s, &u, &v);
        if (distanceSq >= q.Radius * q.Radius)
            continue;
        const PxcVec3 onTriangle = PxcAddScaled(PxcAddScaled(PxcScale(t.A, 1.0f - u - v), t.B, u), t.C, v);
        const PxcVec3 away = PxcSub(onTriangle, PxcAddScaled(q.LocalEnd, local, s));
        const float length = std::sqrt(PxcDot(away, away));
        if (length == 0.0f)
            continue;
        const PxcVec3 direction = PxcRotate(poseB.q, PxcScale(away, 1.0f / length));
        const PxcVec3 onCapsule = PxcAddScaled(PxcAddScaled(q.End, PxcSub(q.Start, q.End), s), direction, q.Radius);
        contacts.Add(onCapsule, PxcScale(direction, -1.0f), std::sqrt(distanceSq) - q.Radius, 0, 0);
        any = true;
    }
    return any;
}

// 82a97c20
bool PxcContactCapsuleMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params)
{
    const auto& mesh = *static_cast<const InternalTriangleMesh*>(b.Mesh);
    const CapsuleQuery q(a, poseA, poseB);
    const IceContainer* const touched = FindTriangles(q.Start, q.End, q.Radius, poseB, mesh.CollisionModel, *params.Cache, Opcode::VolumeCollider::TEST_BOUNDS);
    if (!touched)
        return false;
    if (touched->GetNbEntries() == 1)
    {
        const u32 index = touched->GetEntries()[0];
        bool touching;
        if (TestSingleTriangle(q, a.Extents.y + q.Radius, poseB, GetTriangle(mesh.Triangles, mesh.Vertices, index), index, contacts, touching))
            return touching;
    }
    const CapsuleTest test = {q.Radius, q.LocalStart, q.LocalEnd, PxcMat34::From(poseB), contacts};
    const PxcVec3 center = q.LocalCenter();
    u32 count = 0;
    for (u32 i = 0; i < touched->GetNbEntries(); ++i)
    {
        const u32 index = touched->GetEntries()[i];
        const PxcTriangle t = GetTriangle(mesh.Triangles, mesh.Vertices, index);
        if (PxcDot(PxcCross(PxcSub(t.B, t.A), PxcSub(t.C, t.A)), PxcSub(center, t.A)) >= 0.0f)
            count += AddTriangleContacts(test, t, index);
    }
    return count != 0;
}
