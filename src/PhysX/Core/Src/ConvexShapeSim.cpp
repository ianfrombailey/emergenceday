#include "ConvexShapeSim.h"

#include "Scene.h"

namespace
{
// true when a triangle of the model touches the volume.
bool ModelTouchesSphere(const NxSphere&, const Opcode::HybridModel*, const NxMat34&) { NOT_DECOMPILED(0x82a17ae8); return false; }
bool ModelTouchesBox(const NxBox&, const Opcode::HybridModel*, const NxMat34&) { NOT_DECOMPILED(0x82a125e0); return false; }
bool ModelTouchesCapsule(const NxCapsule&, const Opcode::HybridModel*, const NxMat34&) { NOT_DECOMPILED(0x82a0be10); return false; }
}

// 8293b2a8
bool ConvexHullData::Contains(const NxVec3& point) const
{
    if (Polygons)
    {
        for (u32 i = 0; i < PolygonCount; ++i)
            if (Polygons[i].plane.normal.Dot(point) + Polygons[i].plane.d > 0.0f)
                return false;
        return true;
    }
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        const u32* corners = Triangles + i * 3;
        const NxVec3& p0 = Vertices[corners[0]];
        const NxVec3 a = Vertices[corners[1]] - p0, b = Vertices[corners[2]] - p0;
        NxVec3 normal{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
        const NxReal lengthSquared = normal.Dot(normal);
        if (lengthSquared != 0.0f)
            normal *= 1.0f / std::sqrt(lengthSquared);
        if (normal.Dot(point) - normal.Dot(p0) > 0.0f)
            return false;
    }
    return true;
}

// 82938940
bool SimConvexMesh::SaveToDesc(NxConvexMeshDesc& desc) const
{
    desc = {Hull->VertexCount, Hull->TriangleCount, sizeof(NxVec3), 3 * sizeof(u32), Hull->Vertices, Hull->Triangles, 0};
    return true;
}

// 829389f8
u32 SimConvexMesh::GetCount(u32 submesh, NxInternalArray array) const
{
    if (submesh != 0 || !Hull)
        return 0;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: return Hull->TriangleCount;
    case NX_ARRAY_VERTICES: case NX_ARRAY_NORMALS: case NX_ARRAY_HULL_VERTICES: return Hull->VertexCount;
    case NX_ARRAY_HULL_POLYGONS: return Hull->PolygonCount;
    default: return 0;
    }
}

NxInternalFormat SimConvexMesh::GetFormat(u32, NxInternalArray) const { NOT_DECOMPILED(0x82938a80); return NX_FORMAT_NODATA; }
const void* SimConvexMesh::GetBase(u32, NxInternalArray) const { NOT_DECOMPILED(0x82938b00); return nullptr; }
u32 SimConvexMesh::GetStride(u32, NxInternalArray) const { NOT_DECOMPILED(0x82938b98); return 0; }
bool SimConvexMesh::Load(const NxStream&) { NOT_DECOMPILED(0x82938e98); return false; }

// 829e44a0 is not complete here: the low level also gets the mesh and a flag of the descriptor.
ConvexShapeSim::ConvexShapeSim(const ConvexCoreDesc& desc, Scene* scene, u32 id)
    : SingleShapeSim(desc, scene, id), MeshFlags(desc.meshFlags)
{
    NOT_DECOMPILED(0x829e44a0);
}

// 829e4418
void ConvexShapeSim::SetMesh(SimConvexMesh* mesh)
{
    Mesh = mesh;
    OwnerScene->ReserveShapes(std::max(mesh->Hull->TriangleCount, mesh->Hull->VertexCount));
}

// 829e4e18
void ConvexShapeSim::GetWorldSphere(NxSphere& sphere) const { sphere = {GetWorldPose().Multiply(Mesh->Sphere.center), Mesh->Sphere.radius}; }

// 829e4a50
void ConvexShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxMat34& pose = GetWorldPose();
    const NxVec3 center = pose.Multiply((Mesh->Bounds.max + Mesh->Bounds.min) * 0.5f);
    const NxVec3 extents = RotatedExtents(pose.M, (Mesh->Bounds.max - Mesh->Bounds.min) * 0.5f);
    bounds = {center - extents, center + extents};
}

bool ConvexShapeSim::Raycast(const NxRay&, NxReal, u32, NxRaycastHit&, bool) const { NOT_DECOMPILED(0x829e58b8); return false; }

// 829e62a8: a volume with its center inside touches no triangle.
bool ConvexShapeSim::CheckOverlapSphere(const NxSphere& sphere) const
{
    const NxMat34& pose = GetWorldPose();
    return Mesh->Hull->Contains(pose.MultiplyByInverse(sphere.center)) || ModelTouchesSphere(sphere, Mesh->Model, pose);
}

// 829e67d8
bool ConvexShapeSim::CheckOverlapOBB(const NxBox& box) const
{
    const NxMat34& pose = GetWorldPose();
    return Mesh->Hull->Contains(pose.MultiplyByInverse(box.center)) || ModelTouchesBox(box, Mesh->Model, pose);
}

// 829e6d08
bool ConvexShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const { return CheckOverlapOBB(BoundsToBox(bounds)); }

// 829e72c0
bool ConvexShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const
{
    const NxMat34& pose = GetWorldPose();
    return Mesh->Hull->Contains(pose.MultiplyByInverse((capsule.p0 + capsule.p1) * 0.5f)) || ModelTouchesCapsule(capsule, Mesh->Model, pose);
}
