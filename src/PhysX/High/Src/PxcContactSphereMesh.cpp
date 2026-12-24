#include "PxcContactMesh.h"
#include "PxcDistance.h"

#include <cmath>

namespace
{
// where the sphere is against the triangle, by its corners, edges and face.
PxcVec3 ClosestFeature(const PxcTriangle& t, const PxcVec3& point, const PxcVec3& normal, float height)
{
    const auto onEdge = [&point](const PxcVec3& from, const PxcVec3& to) {
        const PxcVec3 direction = NormalizeOrZero(PxcSub(to, from));
        return PxcAddScaled(from, direction, PxcDot(PxcSub(point, from), direction));
    };
    const PxcVec3 edge0 = PxcSub(t.B, t.A);
    const PxcVec3 edge1 = PxcSub(t.C, t.A);
    const PxcVec3 delta = PxcSub(point, t.A);
    const float a00 = PxcDot(edge0, edge0);
    const float a01 = PxcDot(edge0, edge1);
    const float a11 = PxcDot(edge1, edge1);
    const float d0 = PxcDot(delta, edge0);
    const float d1 = PxcDot(delta, edge1);
    const float v = d1 * a00 - d0 * a01;
    const float u = d0 * a11 - d1 * a01;
    if (v + u > a11 * a00 - a01 * a01)
        return u < 0.0f ? t.C : v < 0.0f ? t.B : onEdge(t.B, t.C);
    if (u < 0.0f)
        return v < 0.0f ? t.A : onEdge(t.A, t.C);
    return v < 0.0f ? onEdge(t.A, t.B) : PxcAddScaled(point, normal, -height);
}

struct SphereQuery
{
    float Radius;
    PxcVec3 Center;  // in the world
    PxcVec3 Local;   // in the space of the mesh
    const PxcTransform& Pose;
    PxcContactBuffer& Contacts;
};

// 82a9c610, 82a9b620: pushes along the normal of the face, also at its edges.
bool AddFaceContact(const SphereQuery& q, const PxcTriangle& t, u32 index)
{
    const PxcVec3 edge0 = PxcSub(t.B, t.A);
    const PxcVec3 edge1 = PxcSub(t.C, t.A);
    const PxcVec3 normal = NormalizeOrZero(PxcCross(edge0, edge1));
    const float height = PxcDot(PxcSub(q.Local, t.A), normal);
    if (height > q.Radius || height < 0.0f)
        return false;
    const PxcVec3 away = PxcSub(q.Local, ClosestFeature(t, q.Local, normal, height));
    const float awaySq = PxcDot(away, away);
    if (awaySq > q.Radius * q.Radius || awaySq == 0.0f)
        return false;
    const float separation = std::sqrt(PxcDistancePointTriangleSquared(q.Local, t.A, edge0, edge1, nullptr, nullptr)) - q.Radius;
    if (separation >= 0.0f)
        return false;
    const PxcVec3 direction = NormalizeOrZero(PxcRotate(q.Pose.q, normal));
    q.Contacts.Add(PxcAddScaled(q.Center, direction, -q.Radius), direction, separation, 0, index);
    return true;
}

// 82a9cb28, 82a9bb38: pushes away from the closest point. a mesh falls back to its face when the center is on it.
bool AddPointContact(const SphereQuery& q, const PxcTriangle& t, u32 index, bool faceNormal)
{
    const TrianglePlane plane(t.A, t.B, t.C);
    if (plane.At(q.Local) < 0.0f)
        return false;
    float u, v;
    const float distanceSq = PxcDistancePointTriangleSquared(q.Local, t.A, PxcSub(t.B, t.A), PxcSub(t.C, t.A), &u, &v);
    if (distanceSq >= q.Radius * q.Radius)
        return false;
    const PxcVec3 closest = PxcAddScaled(PxcAddScaled(PxcScale(t.A, 1.0f - u - v), t.B, u), t.C, v);
    const PxcVec3 point = ToWorld(q.Pose, closest);
    const PxcVec3 delta = PxcSub(q.Center, point);
    const float length = std::sqrt(PxcDot(delta, delta));
    const PxcVec3 normal = faceNormal && length < 0.0001f ? PxcRotate(q.Pose.q, plane.Normal) : NormalizeOrZero(delta);
    q.Contacts.Add(point, normal, length - q.Radius, 0, index);
    return true;
}

// 82a9bf28: a triangle that is alone and has the whole sphere above it. false when an edge is too close, then the usual test runs.
bool TestSingleTriangle(const SphereQuery& q, const PxcTriangle& local, u32 index, bool& touching)
{
    touching = false;
    const PxcVec3 v[3] = {ToWorld(q.Pose, local.A), ToWorld(q.Pose, local.B), ToWorld(q.Pose, local.C)};
    const PxcVec3 up = PxcCross(PxcSub(v[1], v[0]), PxcSub(v[2], v[0]));
    for (u32 i = 0; i < 3; ++i)
    {
        const TrianglePlane side(v[i], PxcAdd(v[i], up), v[(i + 1) % 3]);
        if (side.At(q.Center) < q.Radius)
            return false;
    }
    const TrianglePlane plane(v[0], v[1], v[2]);
    const float separation = plane.At(q.Center) - q.Radius;
    if (separation > 0.0f)
        return true;
    q.Contacts.Add(PxcAddScaled(q.Center, plane.Normal, -q.Radius), plane.Normal, separation, 0, index);
    touching = true;
    return true;
}

const IceContainer* FindTriangles(const SphereQuery& q, const Opcode::HybridModel* model, PxcContactCache& cache, u32 flags)
{
    const Opcode::Matrix4x4 world = ToMatrix(q.Pose);
    Opcode::Sphere sphere;
    sphere.Center = {q.Center.x, q.Center.y, q.Center.z};
    sphere.Radius = q.Radius;
    cache.Sphere.SetFlags(flags);
    if (!cache.Sphere.Collide(cache.SphereQuery, sphere, model, nullptr, &world) || !cache.Sphere.HasContact())
        return nullptr;
    return cache.Sphere.GetTouched();
}
}

// 82a9ce10
bool PxcContactSphereConvex(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params)
{
    const auto& mesh = *static_cast<const PxcConvexMesh*>(b.Mesh);
    const SphereQuery query = {a.Extents.x, poseA.p, ToLocal(poseB, poseA.p), poseB, contacts};
    const IceContainer* const touched = FindTriangles(query, mesh.Model, *params.Cache, 0);
    if (!touched)
        return false;
    bool any = false;
    for (u32 i = 0; i < touched->GetNbEntries(); ++i)
    {
        const u32 index = touched->GetEntries()[i];
        const PxcTriangle triangle = GetTriangle(mesh.Triangles, mesh.Vertices, index);
        any |= b.MeshFlag ? AddFaceContact(query, triangle, index) : AddPointContact(query, triangle, index, false);
    }
    return any;
}

// 82a9c2f0
bool PxcContactSphereMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts, const PxcContactParams& params)
{
    const auto& mesh = *static_cast<const InternalTriangleMesh*>(b.Mesh);
    const SphereQuery query = {a.Extents.x, poseA.p, ToLocal(poseB, poseA.p), poseB, contacts};
    const IceContainer* const touched = FindTriangles(query, mesh.CollisionModel, *params.Cache, Opcode::VolumeCollider::TEST_BOUNDS);
    if (!touched)
        return false;
    if (touched->GetNbEntries() == 1)
    {
        const u32 index = touched->GetEntries()[0];
        bool touching;
        if (TestSingleTriangle(query, GetTriangle(mesh.Triangles, mesh.Vertices, index), index, touching))
            return touching;
    }
    bool any = false;
    for (u32 i = 0; i < touched->GetNbEntries(); ++i)
    {
        const u32 index = touched->GetEntries()[i];
        const PxcTriangle triangle = GetTriangle(mesh.Triangles, mesh.Vertices, index);
        any |= b.MeshFlag ? AddFaceContact(query, triangle, index) : AddPointContact(query, triangle, index, true);
    }
    return any;
}
