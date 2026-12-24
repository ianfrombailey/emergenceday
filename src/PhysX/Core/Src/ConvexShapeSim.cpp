#include "ConvexShapeSim.h"

#include "NxDebugRenderable.h"
#include "MeshRay.h"
#include "ModelOverlap.h"
#include "RaycastHit.h"
#include "Scene.h"

namespace
{
constexpr u32 EDGE_COLOR = 0x00ff8040, FACE_NORMAL_COLOR = 0x004080ff, VERTEX_NORMAL_COLOR = 0xffffffff;

NxVec3 ToNxVec3(const PxcVec3& v) { return {v.x, v.y, v.z}; }
}

// 8293b2a8
bool ConvexHullData::Contains(const NxVec3& point) const
{
    if (Polygons)
    {
        for (u32 i = 0; i < PolygonCount; ++i)
            if (ToNxVec3(Polygons[i].Normal).Dot(point) + Polygons[i].Distance > 0.0f)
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

// 82938a80
NxInternalFormat SimConvexMesh::GetFormat(u32 submesh, NxInternalArray array) const
{
    if (submesh != 0)
        return NX_FORMAT_NODATA;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: return NX_FORMAT_INT;
    case NX_ARRAY_VERTICES: case NX_ARRAY_NORMALS: return NX_FORMAT_FLOAT;
    case NX_ARRAY_HULL_VERTICES: return Hull ? NX_FORMAT_FLOAT : NX_FORMAT_NODATA;
    case NX_ARRAY_HULL_POLYGONS: return Hull ? NX_FORMAT_BYTE : NX_FORMAT_NODATA;
    default: return NX_FORMAT_NODATA;
    }
}

// 82938b00
const void* SimConvexMesh::GetBase(u32 submesh, NxInternalArray array) const
{
    if (submesh != 0 || !Hull)
        return nullptr;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: return Hull->Triangles;
    case NX_ARRAY_VERTICES: case NX_ARRAY_HULL_VERTICES: return Hull->Vertices;
    case NX_ARRAY_NORMALS: return Hull->Normals;
    case NX_ARRAY_HULL_POLYGONS: return Hull->PolygonCorners;
    default: return nullptr;
    }
}

// 82938b98
u32 SimConvexMesh::GetStride(u32 submesh, NxInternalArray array) const
{
    if (submesh != 0)
        return 0;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: case NX_ARRAY_VERTICES: case NX_ARRAY_NORMALS: return sizeof(NxVec3);
    case NX_ARRAY_HULL_VERTICES: return Hull ? sizeof(NxVec3) : 0;
    default: return 0;
    }
}

// 829e44a0: the console takes the flag of the low level from a word of the descriptor that nothing sets. it is off here.
ConvexShapeSim::ConvexShapeSim(const ConvexCoreDesc& desc, Scene* scene, u32 id)
    : SingleShapeSim(desc, scene, id), MeshFlags(desc.meshFlags)
{
    Type = NX_SHAPE_CONVEX;
    SetMesh(static_cast<SimConvexMesh*>(desc.mesh));
    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_CONVEX;
    shape.convexMesh = &Mesh->ContactMesh;
    CreateLowLevel(shape);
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

// 829e58b8
bool ConvexShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const
{
    const NxMat34& pose = GetWorldPose();
    u32 storage[4];
    IceContainer words;
    words.InitSharedBuffers(4, storage);
    Opcode::CollisionFaces faces(words);

    const ScopedContactContext context(*OwnerScene->Contacts);
    Opcode::HybridRayCollider& collider = *context->RayCollider;
    collider.Flags = firstHit ? collider.Flags | Opcode::RayCollider::FIRST_CONTACT : collider.Flags & ~u32(Opcode::RayCollider::FIRST_CONTACT);
    collider.Flags &= ~u32(Opcode::RayCollider::TEMPORAL_COHERENCE);
    collider.MaxDist = maxDistance;
    collider.ClosestHit = !firstHit;
    collider.Culling = true;
    collider.Faces = &faces;
    collider.GeomEpsilon = Mesh->GeomEpsilon;

    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    if (!collider.Collide({ray.orig, ray.dir}, *Mesh->Model, &toWorld) || faces.GetNbFaces() == 0)
        return false;
    const Opcode::CollisionFace face = faces.GetFace(0);
    hit.distance = face.Distance;
    if (!(face.Distance <= maxDistance))
        return false;

    const ConvexHullData& hull = *Mesh->Hull;
    const u32* corners = hull.Triangles + face.Triangle * 3;
    const NxVec3 &p0 = hull.Vertices[corners[0]], &p1 = hull.Vertices[corners[1]], &p2 = hull.Vertices[corners[2]];
    const NxReal u = face.U, v = face.V, w = 1.0f - u - v;
    hit.worldImpact = pose.Multiply(p0 * w + (p2 * v + p1 * u));
    hit.shape = ApiShape;
    hit.faceID = hit.internalFaceID = face.Triangle;
    hit.u = u;
    hit.v = v;
    hit.flags = NX_RAYCAST_SHAPE | NX_RAYCAST_IMPACT | NX_RAYCAST_FACE_INDEX | NX_RAYCAST_DISTANCE | NX_RAYCAST_UV;
    if (hintFlags & NX_RAYCAST_FACE_NORMAL)
    {
        const NxVec3 a = p1 - p0, b = p2 - p0;
        hit.worldNormal = pose.M.Multiply({a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x});
        NormalizeUnlessZero(hit.worldNormal);
        hit.flags |= NX_RAYCAST_FACE_NORMAL;
    }
    else if (hintFlags & NX_RAYCAST_NORMAL)
    {
        const NxVec3* normals = hull.Normals;
        hit.worldNormal = pose.M.Multiply(normals[corners[1]] * u + (normals[corners[0]] * w + normals[corners[2]] * v));
        NormalizeUnlessZero(hit.worldNormal);
        hit.flags |= NX_RAYCAST_NORMAL;
    }
    SetHitMaterial(hit, hintFlags);
    return true;
}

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

// 829e50e0
void ConvexShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (!(Flags & NX_SF_VISUALIZATION))
        return;
    const NxMat34& pose = GetWorldPose();
    VisualizeSkeleton(renderable);
    const NxReal scale = GNxSdkParameters[SDK_VISUALIZATION_SCALE];
    const NxReal vertexNormals = GNxSdkParameters[NX_VISUALIZE_COLLISION_VERTEX_NORMALS] * scale;
    const NxReal faceNormals = GNxSdkParameters[NX_VISUALIZE_COLLISION_FACE_NORMALS] * scale;
    if (!Mesh->Hull)
        return;
    const ConvexHullData& hull = *Mesh->Hull;
    for (u32 i = 0; i < hull.PolygonCount; ++i)
    {
        const PxcPolygon& polygon = hull.Polygons[i];
        const u32 count = polygon.VertexCount;
        NxVec3 sum;
        for (u32 corner = 0; corner < count; ++corner)
        {
            const NxVec3& p0 = hull.Vertices[polygon.Vertices[corner]];
            const NxVec3& p1 = hull.Vertices[polygon.Vertices[(corner + 1) % count]];
            if (GNxSdkParameters[VISUALIZE_COLLISION_SHAPES] != 0.0f)
                renderable.AddLine(pose.Multiply(p0), pose.Multiply(p1), EDGE_COLOR);
            sum += p0;
        }
        if (faceNormals != 0.0f)
        {
            const NxVec3 center = pose.Multiply(sum * (1.0f / static_cast<NxReal>(count)));
            renderable.AddLine(center, center + pose.M.Multiply(ToNxVec3(polygon.Normal)) * faceNormals, FACE_NORMAL_COLOR);
        }
    }
    if (vertexNormals == 0.0f || !hull.Normals)
        return;
    for (u32 i = 0; i < hull.VertexCount; ++i)
    {
        const NxVec3 start = pose.Multiply(hull.Vertices[i]);
        renderable.AddLine(start, start + pose.M.Multiply(hull.Normals[i]) * vertexNormals, VERTEX_NORMAL_COLOR);
    }
}
