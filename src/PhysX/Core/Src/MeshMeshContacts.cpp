// two meshes with penetration maps.
#include "ContactFunctions.h"
#include "MeshRay.h"
#include "MeshTriangle.h"
#include "NxBoxUtil.h"
#include "OpcodeVolume.h"
#include "PenetrationMap.h"

namespace
{
bool HoldsPoint(const NxBounds3& bounds, const NxVec3& p)
{
    return p.x >= bounds.min.x && p.x <= bounds.max.x && p.y >= bounds.min.y && p.y <= bounds.max.y && p.z >= bounds.min.z && p.z <= bounds.max.z;
}

// 82a56a30: the vertices of one mesh in the penetration map of the other.
void CollideVertices(MeshShapeSim& mapShape, MeshShapeSim& vertexShape, ContactPair& pair, ContactContext& context)
{
    SimTriangleMesh &mapMesh = *mapShape.Mesh, &mesh = *vertexShape.Mesh;
    PenetrationMap* map = mapMesh.GetPenetrationMap();
    if (!map)
        return;
    const NxMat34 &mapPose = mapShape.GetWorldPose(), &pose = vertexShape.GetWorldPose();
    const NxMat33 toMap = mapPose.M.Transposed() * pose.M;
    const NxVec3 offset = mapPose.MultiplyByInverse(pose.t);
    const NxVec3* normals = mesh.GetNormals();

    // the map covers the bounds of its mesh.
    const NxBounds3& bounds = mapMesh.Bounds;
    const NxBox box{mapPose.Multiply((bounds.max + bounds.min) * 0.5f), (bounds.max - bounds.min) * 0.5f, mapPose.M};
    NxPlane planes[6];
    NxComputeBoxPlanes(box, planes);
    Opcode::VolumeCache cache;
    cache.Touched = &context.Touched;
    Opcode::PlanesCollider collider;
    collider.SetFlags(0);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    collider.Collide(cache, reinterpret_cast<const Opcode::Plane*>(planes), 6, mesh.Model, &toWorld);

    const u32 density = map->GetDensity();
    const NxReal cells = NxReal(density - 1);
    const NxVec3 size = bounds.max - bounds.min;
    const NxVec3 cellsPerUnit{cells / size.x, cells / size.y, cells / size.z};
    context.Visited.Begin(mesh.VertexCount);
    const IceContainer& touched = context.Touched;
    for (u32 i = 0; i < touched.GetNbEntries() * 3; ++i)
    {
        const u32 vertex = mesh.Triangles[touched.GetEntries()[i / 3] * 3 + i % 3];
        if (!context.Visited.Add(vertex))
            continue;
        const NxVec3 inMap = toMap.Multiply(mesh.Vertices[vertex]) + offset;
        if (!HoldsPoint(bounds, inMap))
            continue;
        const u32 x = u32((inMap.x - bounds.min.x) * cellsPerUnit.x), y = u32((inMap.y - bounds.min.y) * cellsPerUnit.y),
                  z = u32((inMap.z - bounds.min.z) * cellsPerUnit.z);
        if (map->GetVoxels()[(z * density + y) * density + x] & PenetrationMap::EMPTY_CELL)
            continue;
        NxVec3 wayOut;
        if (!map->GetPenetration(x, y, z, inMap, wayOut, &normals[vertex], &toMap) || (wayOut.x == 0.0f && wayOut.y == 0.0f && wayOut.z == 0.0f))
            continue;
        wayOut = mapPose.M.Multiply(wayOut);
        pair.AddContact(&mapShape, &vertexShape, pose.Multiply(mesh.Vertices[vertex]), UnitOrZero(-wayOut), 0xffff, 0xffff,
                        -std::sqrt(wayOut.Dot(wayOut)));
    }
}
}

// 82a077c0, 82a57788
void CollideMeshes(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    static const char MeshMeshFile[] = NX_SOURCE_FILE("Core\\Common\\src\\ContactMeshMesh.cpp");
    if (a.HasPenetrationMap() && b.HasPenetrationMap())
    {
        MeshShapeSim &meshA = static_cast<MeshShapeSim&>(a), &meshB = static_cast<MeshShapeSim&>(b);
        CollideVertices(meshA, meshB, pair, context);
        CollideVertices(meshB, meshA, pair, context);
        return;
    }
    static bool wasReported = false;
    if (wasReported)
        return;
    wasReported = true;
    NxReportError(NXE_DB_WARNING, MeshMeshFile, 0x59, nullptr,
                  "Trying to collide two pmap-less, nonconvex, nonheightfield meshes: this is no longer supported!");
}
