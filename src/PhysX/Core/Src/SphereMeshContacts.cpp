// a sphere against a mesh, and what all contacts with triangles share.
#include "ContactFunctions.h"
#include "MeshRay.h"
#include "MeshTriangle.h"
#include "OpcodeVolume.h"

namespace
{
constexpr u32 NX_MF_SMOOTH_SPHERE_COLLISIONS = 0x1;

// 82a189b8: the only touched triangle, when nothing of the sphere gets over an edge.
bool CollideInsideTriangle(SphereShapeSim& sphere, MeshShapeSim& meshShape, u32 index, ContactPair& pair)
{
    const SimTriangleMesh& mesh = *meshShape.Mesh;
    const MeshTriangle triangle = GetWorldTriangle(mesh, meshShape.GetWorldPose(), index);
    const NxVec3& center = sphere.GetWorldPose().t;
    if (!triangle.HoldsSphere(center, sphere.Radius))
        return false;
    const NxPlane plane = triangle.GetPlane();
    const NxReal separation = plane.normal.Dot(center) + plane.d - sphere.Radius;
    if (separation <= 0.0f)
        AddTriangleContact(pair, sphere, meshShape, mesh, index, center - plane.normal * sphere.Radius, plane.normal, separation);
    return true;
}

// the point of the triangle that is nearest to the point.
NxVec3 GetClosestPoint(const MeshTriangle& triangle, const NxVec3& point, const NxVec3& normal, NxReal height)
{
    const NxVec3& a = triangle.Corners[0];
    const NxVec3& b = triangle.Corners[1];
    const NxVec3& c = triangle.Corners[2];
    const NxVec3 edge0 = b - a, edge1 = c - a, offset = point - a;
    const NxReal a00 = edge0.Dot(edge0), a11 = edge1.Dot(edge1), a01 = edge0.Dot(edge1);
    const NxReal b0 = offset.Dot(edge0), b1 = offset.Dot(edge1);
    const NxReal v = b1 * a00 - b0 * a01, u = b0 * a11 - b1 * a01;
    const auto onLine = [&](const NxVec3& start, const NxVec3& along) {
        const NxVec3 direction = UnitOrZero(along);
        return start + direction * (point - start).Dot(direction);
    };
    if (u + v > a11 * a00 - a01 * a01)
        return u < 0.0f ? c : v < 0.0f ? b : onLine(b, c - b);
    if (u >= 0.0f)
        return v >= 0.0f ? point - normal * height : onLine(a, edge0);
    return v >= 0.0f ? onLine(a, edge1) : a;
}

// 82a18070: the normal goes over from one triangle to the next.
void CollideSmoothTriangle(const NxVec3& center, const NxVec3& localCenter, SphereShapeSim& sphere, MeshShapeSim& meshShape, u32 index, ContactPair& pair)
{
    SimTriangleMesh& mesh = *meshShape.Mesh;
    const NxMat34& pose = meshShape.GetWorldPose();
    const MeshTriangle triangle = GetLocalTriangle(mesh, index);
    const NxVec3 up = UnitOrZero(triangle.GetDirection());
    const NxReal height = up.Dot(localCenter - triangle.Corners[0]);
    if (height > sphere.Radius || height < 0.0f)
        return;
    const NxVec3 offset = localCenter - GetClosestPoint(triangle, localCenter, up, height);
    const NxReal distanceSquared = offset.Dot(offset);
    if (distanceSquared > sphere.Radius * sphere.Radius || distanceSquared == 0.0f)
        return;

    NxVec3 normal, point;
    NxReal separation;
    if (meshShape.GetMeshFlags() & NX_MF_SMOOTH_SPHERE_COLLISIONS)
    {
        const NxVec3* normals = mesh.GetNormals();
        NxReal u, v;
        separation = std::sqrt(DistancePointTriangle(localCenter, triangle, u, v)) - sphere.Radius;
        if (separation >= 0.0f)
            return;
        const u32* corners = mesh.Triangles + index * 3;
        normal = UnitOrZero(pose.M.Multiply(normals[corners[0]] * (1.0f - u - v) + normals[corners[1]] * u + normals[corners[2]] * v));
        point = center - normal * sphere.Radius;
    }
    else
    {
        separation = std::sqrt(distanceSquared) - sphere.Radius;
        if (separation >= 0.0f)
            return;
        normal = pose.M.Multiply(offset);
        point = center - normal;
        normal = UnitOrZero(normal);
    }
    AddTriangleContact(pair, sphere, meshShape, mesh, index, point, normal, separation);
}

// 82a186c8
void CollideTriangle(const NxVec3& center, const NxVec3& localCenter, SphereShapeSim& sphere, MeshShapeSim& meshShape, u32 index, ContactPair& pair)
{
    constexpr NxReal ON_SURFACE = 0.0001f;
    const SimTriangleMesh& mesh = *meshShape.Mesh;
    const NxMat34& pose = meshShape.GetWorldPose();
    const MeshTriangle triangle = GetLocalTriangle(mesh, index);
    const NxPlane plane = triangle.GetPlane();
    if (plane.normal.Dot(localCenter) + plane.d < 0.0f)
        return;
    NxReal u, v;
    const NxReal distanceSquared = DistancePointTriangle(localCenter, triangle, u, v);
    if (distanceSquared >= sphere.Radius * sphere.Radius)
        return;
    const NxVec3 point = pose.Multiply(triangle.Corners[0] * (1.0f - u - v) + triangle.Corners[1] * u + triangle.Corners[2] * v);
    const NxVec3 offset = center - point;
    const NxReal length = std::sqrt(offset.Dot(offset));
    const NxVec3 normal = length >= ON_SURFACE ? offset * (1.0f / length) : pose.M.Multiply(UnitOrZero(triangle.GetDirection()));
    AddTriangleContact(pair, sphere, meshShape, mesh, index, point, normal, std::sqrt(distanceSquared) - sphere.Radius);
}
}

NxPlane MeshTriangle::GetPlane() const
{
    return NxPlane(Corners[0], UnitOrZero(GetDirection()));
}

bool MeshTriangle::IsUnderPoint(const NxVec3& point, u32 axis) const
{
    const u32 others = 0x1000201 >> (axis * 8);
    const u32 u = others & 0xff, v = others >> 8 & 0xff;
    const auto part = [](const NxVec3& p, u32 i) { return (&p.x)[i]; };
    const NxReal edge0[2] = {part(Corners[1], u) - part(Corners[0], u), part(Corners[1], v) - part(Corners[0], v)};
    const NxReal edge1[2] = {part(Corners[2], u) - part(Corners[0], u), part(Corners[2], v) - part(Corners[0], v)};
    const NxReal offset[2] = {part(point, u) - part(Corners[0], u), part(point, v) - part(Corners[0], v)};
    const auto dot = [](const NxReal* a, const NxReal* b) { return a[0] * b[0] + a[1] * b[1]; };
    const NxReal a00 = dot(edge0, edge0), a01 = dot(edge0, edge1), a11 = dot(edge1, edge1);
    const NxReal b0 = dot(offset, edge0), b1 = dot(offset, edge1);
    const NxReal s = b1 * a00 - b0 * a01, t = b0 * a11 - b1 * a01;
    return !std::signbit(s) && !std::signbit(t) && std::signbit(s + t - (a11 * a00 - a01 * a01));
}

bool MeshTriangle::HoldsSphere(const NxVec3& center, NxReal radius) const
{
    const NxVec3 up = GetDirection();
    for (int i = 0; i < 3; ++i)
    {
        const NxPlane side = MeshTriangle{{Corners[i], Corners[i] + up, Corners[(i + 1) % 3]}}.GetPlane();
        if (side.normal.Dot(center) + side.d < radius)
            return false;
    }
    return true;
}

// 82a19508
void CollideSphereWithMesh(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    SphereShapeSim& sphere = static_cast<SphereShapeSim&>(a);
    MeshShapeSim& meshShape = static_cast<MeshShapeSim&>(b);
    const SimTriangleMesh& mesh = *meshShape.Mesh;
    const NxMat34& pose = meshShape.GetWorldPose();
    const NxVec3& center = sphere.GetWorldPose().t;
    const bool isHeightField = mesh.HeightFieldAxis != SimTriangleMesh::NO_AXIS;

    Opcode::SphereCache cache;
    cache.Touched = &context.Touched;
    Opcode::SphereCollider collider;
    collider.SetFlags(isHeightField ? Opcode::VolumeCollider::NO_PRIMITIVE_TESTS : 0);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    if (!collider.Collide(cache, Opcode::Sphere{center, sphere.Radius}, mesh.Model, nullptr, &toWorld) || !collider.HasContact())
        return;
    const u32 count = collider.GetTouched()->GetNbEntries();
    const u32* triangles = collider.GetTouched()->GetEntries();
    if (count == 1 && CollideInsideTriangle(sphere, meshShape, triangles[0], pair))
        return;

    // a center below the surface goes back up through the triangle over it.
    for (u32 i = 0; isHeightField && i < count; ++i)
    {
        const MeshTriangle triangle = GetWorldTriangle(mesh, pose, triangles[i]);
        const NxPlane plane = triangle.GetPlane();
        const NxReal height = plane.normal.Dot(center) + plane.d;
        if (height >= 0.0f || !triangle.IsUnderPoint(center, mesh.HeightFieldAxis))
            continue;
        AddTriangleContact(pair, sphere, meshShape, mesh, triangles[i], center, plane.normal, height - sphere.Radius);
        return;
    }

    const NxVec3 localCenter = pose.MultiplyByInverse(center);
    const bool isSmooth = meshShape.GetMeshFlags() & NX_MF_SMOOTH_SPHERE_COLLISIONS;
    for (u32 i = 0; i < count; ++i)
        (isSmooth ? CollideSmoothTriangle : CollideTriangle)(center, localCenter, sphere, meshShape, triangles[i], pair);
}
