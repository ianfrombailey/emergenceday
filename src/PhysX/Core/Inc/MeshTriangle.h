// the triangles of a mesh shape for the contact functions of the software.
#pragma once

#include "ContactPair.h"
#include "MeshShapeSim.h"
#include "PxcDistance.h"

#include <cmath>

struct MeshTriangle
{
    NxVec3 Corners[3];

    NxVec3 GetDirection() const { return (Corners[1] - Corners[0]).Cross(Corners[2] - Corners[0]); }
    // 829944a0
    NxPlane GetPlane() const;
    // whether the point lies over the triangle along one axis of the world. 1000201 has the other two axes for each.
    bool IsUnderPoint(const NxVec3& point, u32 axis) const;
    // the sphere is inside of the sides that stand on the edges.
    bool HoldsSphere(const NxVec3& center, NxReal radius) const;
};

inline NxVec3 UnitOrZero(NxVec3 v)
{
    const NxReal length = std::sqrt(v.Dot(v));
    if (length != 0.0f)
        v *= 1.0f / length;
    return v;
}

inline MeshTriangle GetLocalTriangle(const SimTriangleMesh& mesh, u32 triangle)
{
    const u32* corners = mesh.Triangles + triangle * 3;
    return {{mesh.Vertices[corners[0]], mesh.Vertices[corners[1]], mesh.Vertices[corners[2]]}};
}
// 82a127b8
inline MeshTriangle GetWorldTriangle(const SimTriangleMesh& mesh, const NxMat34& pose, u32 triangle)
{
    const MeshTriangle local = GetLocalTriangle(mesh, triangle);
    return {{pose.Multiply(local.Corners[0]), pose.Multiply(local.Corners[1]), pose.Multiply(local.Corners[2])}};
}
inline u16 GetMaterial(const SimTriangleMesh& mesh, u32 triangle) { return mesh.Materials ? mesh.Materials[triangle] : 0xffff; }
inline u32 GetFeature(const SimTriangleMesh& mesh, u32 triangle) { return mesh.FaceRemap ? mesh.FaceRemap[triangle] : triangle; }
// a contact with a triangle. the other shape gives no feature.
inline void AddTriangleContact(ContactPair& pair, ShapeSim& shape, ShapeSim& meshShape, const SimTriangleMesh& mesh, u32 triangle, const NxVec3& point,
                               const NxVec3& normal, NxReal separation)
{
    pair.AddContact(&shape, &meshShape, point, normal, shape.Material, GetMaterial(mesh, triangle), separation, u32(-1), GetFeature(mesh, triangle));
}

// squared, with the closest point as a + u * (b - a) + v * (c - a).
inline NxReal DistancePointTriangle(const NxVec3& point, const MeshTriangle& triangle, NxReal& u, NxReal& v)
{
    const auto pxc = [](const NxVec3& p) { return PxcVec3{p.x, p.y, p.z}; };
    return PxcDistancePointTriangleSquared(pxc(point), pxc(triangle.Corners[0]), pxc(triangle.Corners[1] - triangle.Corners[0]),
                                           pxc(triangle.Corners[2] - triangle.Corners[0]), &u, &v);
}

// the way out of the solid of a mesh that is a height field.
inline NxVec3 GetWayOut(const SimTriangleMesh& mesh)
{
    NxVec3 up(0.0f, 0.0f, 0.0f);
    (&up.x)[mesh.HeightFieldSide & 3] = mesh.HeightFieldSide & SimTriangleMesh::AXIS_ABOVE ? -1.0f : 1.0f;
    return up;
}

// a contact where an edge of a solid is below an edge of the triangle.
void CollideEdgeWithMeshEdge(ContactPair& pair, ShapeSim& shape, MeshShapeSim& meshShape, u32 triangle, const NxSegment& edge, const NxSegment& meshEdge,
                             const NxVec3& up);
