// a convex shape against a mesh that is a height field.
#include "ContactFunctions.h"
#include "ConvexShapeSim.h"
#include "MeshRay.h"
#include "MeshTriangle.h"
#include "NxBoxUtil.h"
#include "OpcodeVolume.h"

#include <vector>

namespace
{
const char ConvexMeshFile[] = NX_SOURCE_FILE("Core\\Common\\src\\ContactConvexHeightfield.cpp");

// 82913cd8: moves the corners away from the middle.
void Enlarge(NxVec3 (&corners)[3], bool byLength, NxReal amount)
{
    const NxVec3 middle = (corners[2] + (corners[1] + corners[0])) * 0.333333343f;
    for (NxVec3& corner : corners)
    {
        NxVec3 outward = corner - middle;
        if (byLength)
            outward = UnitOrZero(outward);
        corner += outward * amount;
    }
}

// 82913dd8: the triangles of the polygon are a little larger, so that nothing gets between them.
bool RayHitsPolygon(const PxcPolygon& polygon, const NxVec3* vertices, const u8* corners, const NxRay& ray, NxReal& t)
{
    for (u32 i = 2; i < polygon.VertexCount; ++i)
    {
        NxVec3 triangle[3] = {vertices[corners[0]], vertices[corners[i - 1]], vertices[corners[i]]};
        Enlarge(triangle, false, 0.02f);
        NxReal u, v;
        if (NxRayTriIntersect(ray.orig, ray.dir, triangle[0], triangle[1], triangle[2], t, u, v, false))
            return true;
    }
    return false;
}

// 82a61e90: for a point in the hull, the first surface on the line. false when the point is outside.
bool RayLeavesHull(const NxVec3& point, const NxVec3& direction, const ConvexHullData& hull, const NxMat34& pose, NxReal& nearest)
{
    NxRay ray;
    ray.orig = pose.MultiplyByInverse(point);
    ray.dir = pose.M.MultiplyByTranspose(direction);
    nearest = NX_MAX_REAL;
    for (u32 i = 0; i < hull.PolygonCount; ++i)
    {
        const PxcPolygon& polygon = hull.Polygons[i];
        if (polygon.Normal.x * ray.orig.x + polygon.Normal.y * ray.orig.y + polygon.Normal.z * ray.orig.z + polygon.Distance > 0.0f)
            return false;
        NxReal t;
        if (RayHitsPolygon(polygon, hull.Vertices, polygon.Vertices, ray, t) && t < nearest)
            nearest = t;
    }
    return nearest != NX_MAX_REAL;
}

// 82a62108: corners of the hull in the triangles, corners of the triangles in the hull, then edges against edges.
void CollideTriangles(ContactContext& context, const IceContainer& touched, ConvexShapeSim& convex, MeshShapeSim& meshShape, ContactPair& pair)
{
    static const u32 edgeBits[3] = {0x8, 0x10, 0x20};

    SimTriangleMesh& mesh = *meshShape.Mesh;
    const ConvexHullData& hull = *convex.Mesh->Hull;
    const NxMat34 &hullPose = convex.GetWorldPose(), &pose = meshShape.GetWorldPose();
    std::vector<NxVec3> corners(hull.VertexCount), cornerNormals(hull.VertexCount);
    for (u32 i = 0; i < hull.VertexCount; ++i)
    {
        corners[i] = hullPose.Multiply(hull.Vertices[i]);
        cornerNormals[i] = hullPose.M.Multiply(hull.Normals[i]);
    }
    std::vector<bool> isUsed(hull.VertexCount);

    const NxVec3 up = GetWayOut(mesh);
    const NxVec3* normals = mesh.GetNormals();
    context.Visited.Begin(mesh.VertexCount);
    for (u32 i = 0; i < touched.GetNbEntries(); ++i)
    {
        const u32 index = touched.GetEntries()[i];
        const MeshTriangle triangle = GetWorldTriangle(mesh, pose, index);
        const NxPlane plane = triangle.GetPlane();
        for (u32 corner = 0; corner < hull.VertexCount; ++corner)
        {
            if (isUsed[corner] || plane.normal.Dot(cornerNormals[corner]) >= 0.0f)
                continue;
            const NxReal separation = plane.normal.Dot(corners[corner]) + plane.d;
            if (separation >= 0.0f || !triangle.IsUnderPoint(corners[corner], mesh.HeightFieldAxis))
                continue;
            AddTriangleContact(pair, convex, meshShape, mesh, index, corners[corner], plane.normal, separation);
            isUsed[corner] = true;
        }

        for (int corner = 0; corner < 3; ++corner)
        {
            const u32 vertex = mesh.Triangles[index * 3 + corner];
            const NxVec3& point = triangle.Corners[corner];
            NxReal separation;
            if (context.Visited.Contains(vertex) || !RayLeavesHull(point, up, hull, hullPose, separation))
                continue;
            AddTriangleContact(pair, convex, meshShape, mesh, index, point - up * std::fabs(separation), pose.M.Multiply(normals[vertex]), separation);
            context.Visited.Add(vertex);
        }

        for (u32 hullEdge = 0; hullEdge < hull.EdgeCount; ++hullEdge)
        {
            const NxSegment line{corners[hull.EdgeVertices[hullEdge][0]], corners[hull.EdgeVertices[hullEdge][1]]};
            for (int edge = 0; edge < 3; ++edge)
                if (mesh.EdgeFlags[index] & edgeBits[edge])
                    CollideEdgeWithMeshEdge(pair, convex, meshShape, index, line, {triangle.Corners[edge], triangle.Corners[(edge + 1) % 3]}, up);
        }
    }
}
}

// 82a62d88, with the test of 82a1d7a8: the low level makes the contacts of the other meshes.
void CollideConvexWithMesh(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    if (static_cast<MeshShapeSim&>(b).Mesh->HeightFieldAxis == SimTriangleMesh::NO_AXIS)
        return;
    ConvexShapeSim& convex = static_cast<ConvexShapeSim&>(a);
    MeshShapeSim& meshShape = static_cast<MeshShapeSim&>(b);
    const NxBounds3& bounds = convex.GetBounds();
    const Opcode::OrientedBox volume{(bounds.min + bounds.max) * 0.5f, (bounds.max - bounds.min) * 0.5f, {{1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f, 1.0f}}};
    Opcode::BoxCache cache;
    cache.Touched = &context.Touched;
    Opcode::BoxCollider collider;
    collider.SetFlags(Opcode::VolumeCollider::NO_PRIMITIVE_TESTS);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(meshShape.GetWorldPose());
    if (!collider.Collide(cache, volume, meshShape.Mesh->Model, nullptr, &toWorld))
        NxReportError(NXE_INTERNAL_ERROR, ConvexMeshFile, 0x1fc, nullptr, "Opcode is not OK.");
    else if (collider.HasContact())
        CollideTriangles(context, *collider.GetTouched(), convex, meshShape, pair);
}
