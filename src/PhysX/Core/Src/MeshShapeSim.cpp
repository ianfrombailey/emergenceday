#include "MeshShapeSim.h"

#include "MeshRay.h"
#include "NxDebugRenderable.h"
#include "ModelOverlap.h"
#include "RaycastHit.h"
#include "Scene.h"

namespace
{
constexpr u32 MESH_DOUBLE_SIDED = 0x2, MESH_SMOOTH_SPHERE_COLLISIONS = 0x1;
constexpr u32 EDGE_OPEN = 0x10;
constexpr u32 SHAPE_COLOR = 0xffff0000, HEIGHT_FIELD_COLOR = 0xffff00ff, VERTEX_NORMAL_COLOR = 0x002266aa, FACE_NORMAL_COLOR = 0x00aa6622;

NxVec3 GetNormal(const NxVec3 (&corners)[3])
{
    const NxVec3 a = corners[0] - corners[1], b = corners[0] - corners[2];
    NxVec3 normal{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    const NxReal lengthSquared = normal.Dot(normal);
    if (lengthSquared != 0.0f)
        normal *= 1.0f / std::sqrt(lengthSquared);
    return normal;
}
}

// 829dde18
MeshShapeSim::MeshShapeSim(const TriangleMeshCoreDesc& desc, Scene* scene, u32 id)
    : SingleShapeSim(desc, scene, id), MeshFlags(desc.meshFlags), PagingMode(desc.pagingMode)
{
    Type = NX_SHAPE_MESH;
    SetMesh(static_cast<SimTriangleMesh*>(desc.mesh));
    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_MESH;
    shape.triangleMesh = &Mesh->GetInternal();
    shape.smoothSphereCollisions = desc.meshFlags & MESH_SMOOTH_SPHERE_COLLISIONS;
    CreateLowLevel(shape);
    if (desc.meshFlags & MESH_SMOOTH_SPHERE_COLLISIONS)
        Mesh->GetNormals();
}

// 829de938, 829de4a0
void MeshShapeSim::DeleteThis()
{
    for (u32 i = 0; i < Pages.Size(); ++i)
    {
        UnmapPage(i);
        if (Pages[i].Actor)
            Pages[i].Actor->Destroy();
    }
    SingleShapeSim::DeleteThis();
}

// 829dc9d8: only a shape without a body in a hardware scene has pages.
void MeshShapeSim::SetMesh(SimTriangleMesh* mesh)
{
    for (u32 i = 0; i < Pages.Size(); ++i)
    {
        if (Pages[i].Instance)
            PxdShapeRelease(Pages[i].Instance);
        Pages[i].Actor->Destroy();
    }
    Mesh = mesh;
    u32 count = mesh->GetPageCount();
    if (count == 0 && mesh->HeightFieldAxis == SimTriangleMesh::NO_AXIS && OwnerScene->IsHardware)
        NxReportError(NXE_DB_WARNING, "\\Projects\\EpicPhysX\\Epic\\2.5.1_57844\\novodex\\SDKs\\Core\\Common\\src\\TriangleMeshShape.cpp", 0x45e, nullptr,
                      "TriangleMeshShape created in hardware scene (NxShape address 0x%x), but no pages on mesh (not cooked properly?). "
                      "Collisions disabled for this shape!\n", ApiShape);
    if (!OwnerScene->IsHardware || OwnerBody)
        count = 0;
    Pages.Truncate(0);
    for (u32 i = 0; i < count; ++i)
        Pages.PushBack({});

    // a compound gives its group to the pages when one of its shapes is a trigger.
    u32 group = OwnerScene->StaticGroup;
    if (OwnerBody)
        group = Compound ? Compound->BroadPhaseGroup : BroadPhaseGroup;
    else if (!Compound)
        group = Flags & NX_TRIGGER_ENABLE ? BroadPhaseGroup : group;
    else
    {
        group = u32(-1);
        for (u32 i = 0; i < Compound->GetChildCount(); ++i)
            if (Compound->GetChild(i)->Flags & NX_TRIGGER_ENABLE)
            {
                group = Compound->BroadPhaseGroup;
                break;
            }
    }
    for (u32 i = 0; i < Pages.Size(); ++i)
        Pages[i] = {0, new MeshPage(OwnerScene, this, i, group), 0, true};
    OwnerScene->ReserveShapes(std::max(mesh->VertexCount, mesh->TriangleCount));
}

// 829d6848
void MeshShapeSim::GetWorldSphere(NxSphere& sphere) const { sphere = {GetWorldPose().Multiply(Mesh->Sphere.center), Mesh->Sphere.radius}; }

// 829d6430
void MeshShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxMat34& pose = GetWorldPose();
    const NxVec3 center = pose.Multiply((Mesh->Bounds.max + Mesh->Bounds.min) * 0.5f);
    const NxVec3 extents = RotatedExtents(pose.M, (Mesh->Bounds.max - Mesh->Bounds.min) * 0.5f);
    // a flat mesh keeps a box with some depth.
    const NxVec3 margin(1.1920929e-5f, 1.1920929e-5f, 1.1920929e-5f);
    bounds = {(center - extents) - margin, (center + extents) + margin};
}

// 829dbbe8
void MeshShapeSim::OnBodyMoved()
{
    ShapeSim::OnBodyMoved();
    for (const MeshPageSlot& slot : Pages)
        slot.Actor->UpdateEntity();
}

// 829dbd28
void MeshShapeSim::OnMassFrameChanged()
{
    ShapeSim::OnMassFrameChanged();
    if (CollisionShape)
        SetPagePoses(GetInstancePose());
}

// 829da410
void MeshShapeSim::SetPagePoses(const PxdAtomPose& pose)
{
    for (const MeshPageSlot& slot : Pages)
        if (slot.Instance)
            PxdShapeSetPose(slot.Instance, pose);
}

// 829d90f8
void MeshShapeSim::LeaveScene()
{
    for (u32 i = 0; i < Pages.Size(); ++i)
    {
        Pages[i].Actor->Destroy();
        Pages[i].Actor = nullptr;
    }
    ShapeSim::LeaveScene();
}

// 829d7550
bool MeshShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const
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
    collider.Culling = !(MeshFlags & MESH_DOUBLE_SIDED);
    collider.Faces = &faces;
    collider.GeomEpsilon = Mesh->GeomEpsilon;

    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    if (!collider.Collide({ray.orig, ray.dir}, *Mesh->Model, &toWorld) || faces.GetNbFaces() == 0)
        return false;
    const Opcode::CollisionFace face = faces.GetFace(0);
    hit.distance = face.Distance;
    if (!(face.Distance <= maxDistance))
        return false;

    const u32* corners = Mesh->Triangles + face.Triangle * 3;
    const NxVec3 &p0 = Mesh->Vertices[corners[0]], &p1 = Mesh->Vertices[corners[1]], &p2 = Mesh->Vertices[corners[2]];
    const NxReal u = face.U, v = face.V, w = 1.0f - u - v;
    hit.worldImpact = pose.Multiply(p0 * w + (p2 * v + p1 * u));
    hit.shape = ApiShape;
    hit.faceID = GetApiTriangle(face.Triangle);
    hit.internalFaceID = face.Triangle;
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
        const NxVec3* normals = Mesh->GetNormals();
        hit.worldNormal = pose.M.Multiply(normals[corners[1]] * u + (normals[corners[0]] * w + normals[corners[2]] * v));
        NormalizeUnlessZero(hit.worldNormal);
        hit.flags |= NX_RAYCAST_NORMAL;
    }
    if (hintFlags & NX_RAYCAST_MATERIAL)
    {
        hit.materialIndex = GetTriangleMaterial(face.Triangle);
        hit.flags |= NX_RAYCAST_MATERIAL;
    }
    return true;
}

// 829d85c8
bool MeshShapeSim::CheckOverlapSphere(const NxSphere& sphere) const { return ModelTouchesSphere(sphere, Mesh->Model, GetWorldPose()); }

// 829d8870
bool MeshShapeSim::CheckOverlapOBB(const NxBox& box) const { return ModelTouchesBox(box, Mesh->Model, GetWorldPose()); }

// 829d8b18
bool MeshShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const { return ModelTouchesBox(BoundsToBox(bounds), Mesh->Model, GetWorldPose()); }

// 829d8e58
bool MeshShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const { return ModelTouchesCapsule(capsule, Mesh->Model, GetWorldPose()); }

// 829dbb18, 829d7f98: the list is valid until the next question of the thread.
bool MeshShapeSim::OverlapAABBTriangles(const NxBounds3& world, u32 flags, NxU32& count, const NxU32*& triangles) const
{
    constexpr u32 WORLD_BOUNDS = 1, FIRST_ONLY = 2;
    if (!Mesh->Model)
        return false;
    Opcode::NodeBox box{(world.max + world.min) * 0.5f, (world.max - world.min) * 0.5f};
    if (flags & WORLD_BOUNDS)
    {
        const NxMat34& pose = GetWorldPose();
        box = {pose.MultiplyByInverse(box.Center), RotatedExtents(pose.M.Transposed(), box.Extents)};
    }
    const ScopedContactContext context(*OwnerScene->Contacts);
    Opcode::BoundsCache cache;
    cache.Touched = &context->Touched;
    Opcode::BoundsCollider collider;
    collider.SetFlags(flags & FIRST_ONLY ? Opcode::VolumeCollider::FIRST_CONTACT : 0);
    collider.Collide(cache, box, Mesh->Model);
    count = context->Touched.GetNbEntries();
    triangles = context->Touched.GetEntries();
    return count != 0;
}

// 829d9188: the edge normals are halfway to the neighbour. the console reads past a mesh without adjacency, here it has no edges.
bool MeshShapeSim::GetTriangle(NxTriangle& world, NxTriangle* edge, u32* flags, u32 index, bool worldTranslation, bool worldRotation) const
{
    NxMat34 pose;
    pose.M.m[0][0] = pose.M.m[1][1] = pose.M.m[2][2] = 1.0f;
    pose.M.m[0][1] = pose.M.m[0][2] = pose.M.m[1][0] = pose.M.m[1][2] = pose.M.m[2][0] = pose.M.m[2][1] = 0.0f;
    pose.t = {0.0f, 0.0f, 0.0f};
    if (worldRotation)
        pose.M = GetWorldPose().M;
    if (worldTranslation)
        pose.t = GetWorldPose().t;
    const auto place = [&](u32 triangle, NxVec3 (&corners)[3]) {
        for (int i = 0; i < 3; ++i)
            corners[i] = pose.Multiply(Mesh->Vertices[Mesh->Triangles[triangle * 3 + i]]);
    };
    place(index, world.verts);
    if (!edge && !flags)
        return true;

    u32 found = 0;
    if (const Opcode::Adjacencies* adjacency = Mesh->GetAdjacency())
    {
        const NxVec3 normal = GetNormal(world.verts);
        const u32* links = adjacency->Faces[index].Link;
        constexpr int LINK_OF_EDGE[3] = {0, 2, 1};
        for (int i = 0; i < 3; ++i)
        {
            const u32 link = links[LINK_OF_EDGE[i]];
            if (!(link & Opcode::AdjTriangle::ACTIVE_EDGE))
                continue;
            found |= 1u << i;
            const u32 neighbour = link & Opcode::AdjTriangle::TRIANGLE_MASK;
            if (neighbour == Opcode::AdjTriangle::TRIANGLE_MASK)
            {
                found |= EDGE_OPEN << i;
                if (edge)
                    edge->verts[i] = normal;
            }
            else if (edge)
            {
                NxVec3 corners[3];
                place(neighbour, corners);
                edge->verts[i] = (normal + GetNormal(corners)) * 0.5f;
            }
        }
    }
    if (flags)
        *flags = found;
    return true;
}

// 829d6b10
void MeshShapeSim::Visualize(NxDebugRenderable& renderable)
{
    const NxMat34& pose = GetWorldPose();
    if (!(Flags & NX_SF_VISUALIZATION))
        return;
    VisualizeSkeleton(renderable);
    const auto place = [&](u32 triangle, NxVec3 (&corners)[3]) {
        for (int i = 0; i < 3; ++i)
            corners[i] = pose.Multiply(Mesh->Vertices[Mesh->Triangles[triangle * 3 + i]]);
    };
    if (GNxSdkParameters[VISUALIZE_COLLISION_SHAPES] != 0.0f)
    {
        const u32 color = Mesh->HeightFieldAxis == SimTriangleMesh::NO_AXIS ? SHAPE_COLOR : HEIGHT_FIELD_COLOR;
        for (u32 i = 0; i < Mesh->TriangleCount; ++i)
        {
            NxVec3 p[3];
            place(i, p);
            renderable.AddLine(p[0], p[1], color);
            renderable.AddLine(p[0], p[2], color);
            renderable.AddLine(p[1], p[2], color);
        }
    }
    const Opcode::EdgeList* edges = GNxSdkParameters[NX_VISUALIZE_COLLISION_EDGES] != 0.0f ? Mesh->GetEdges() : nullptr;
    if (edges)
    {
        for (u32 i = 0; i < Mesh->TriangleCount; ++i)
        {
            NxVec3 p[3];
            place(i, p);
            const u32* links = edges->GetEdgeTriangles()[i].Link;
            if (links[0] & Opcode::EdgeTriangle::ACTIVE_EDGE)
                renderable.AddLine(p[0], p[1], SHAPE_COLOR);
            if (links[2] & Opcode::EdgeTriangle::ACTIVE_EDGE)
                renderable.AddLine(p[0], p[2], SHAPE_COLOR);
            if (links[1] & Opcode::EdgeTriangle::ACTIVE_EDGE)
                renderable.AddLine(p[1], p[2], SHAPE_COLOR);
        }
    }
    const NxReal scale = GNxSdkParameters[SDK_VISUALIZATION_SCALE];
    const NxReal vertexNormals = GNxSdkParameters[NX_VISUALIZE_COLLISION_VERTEX_NORMALS] * scale;
    const NxReal faceNormals = GNxSdkParameters[NX_VISUALIZE_COLLISION_FACE_NORMALS] * scale;
    if (vertexNormals != 0.0f)
    {
        const NxVec3* normals = Mesh->GetNormals();
        for (u32 i = 0; i < Mesh->VertexCount; ++i)
        {
            const NxVec3 start = pose.Multiply(Mesh->Vertices[i]);
            renderable.AddLine(start, start + pose.M.Multiply(normals[i]) * vertexNormals, VERTEX_NORMAL_COLOR);
        }
    }
    if (faceNormals == 0.0f)
        return;
    for (u32 i = 0; i < Mesh->TriangleCount; ++i)
    {
        NxVec3 p[3];
        place(i, p);
        const NxVec3 a = p[1] - p[0], b = p[2] - p[0];
        NxVec3 normal{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
        NormalizeUnlessZero(normal);
        const NxVec3 center = (p[1] + p[0] + p[2]) * (1.0f / 3.0f);
        renderable.AddLine(center, center + normal * faceNormals, FACE_NORMAL_COLOR);
    }
}
