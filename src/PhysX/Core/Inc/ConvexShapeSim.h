// the convex mesh as the simulation keeps it, and the shape made of it. numbers are console offsets.
#pragma once

#include "ConvexHull.h"
#include "NpMeshes.h"
#include "SimpleShapes.h"

namespace Opcode { class HybridModel; }

struct ConvexHullData
{
    // false when the point is outside of a face.
    bool Contains(const NxVec3& point) const;

    u32 TriangleCount = 0;                              // 04
    const u32* Triangles = nullptr;                     // 08
    u32 VertexCount = 0;                                // 0c
    const NxVec3* Vertices = nullptr;                   // 10
    const NxVec3* Normals = nullptr;                    // 14: one for each vertex
    u32 PolygonCount = 0;                               // 24
    const HullPolygon* Polygons = nullptr;              // 28
};

struct NxConvexMeshDesc
{
    u32 numVertices = 0;                                // 00
    u32 numTriangles = 0;                               // 04
    u32 pointStrideBytes = 0;                           // 08
    u32 triangleStrideBytes = 0;                        // 0c
    const void* points = nullptr;                       // 10
    const void* triangles = nullptr;                    // 14
    u32 flags = 0;                                      // 18
};

// 8205a0f0
class SimConvexMesh : public ConvexMesh
{
public:
    bool SaveToDesc(NxConvexMeshDesc& desc) const override;
    u32 GetSubmeshCount() const override { return 1; }
    u32 GetCount(u32 submesh, NxInternalArray array) const override;
    NxInternalFormat GetFormat(u32 submesh, NxInternalArray array) const override;
    const void* GetBase(u32 submesh, NxInternalArray array) const override;
    u32 GetStride(u32 submesh, NxInternalArray array) const override;
    bool Load(const NxStream& stream) override;
    NxInertiaTensor GetMassInformation() const override { return Mass.Mass < 0.0f ? NxInertiaTensor() : Mass; }

    const Opcode::HybridModel* Model = nullptr;         // 0c
    NxBounds3 Bounds;                                   // 4c
    NxSphere Sphere;                                    // 64
    ConvexHullData* Hull = nullptr;                     // 78
    NxInertiaTensor Mass{-1.0f, {}, {}};                // 80
    NxConvexMesh* ApiMesh = nullptr;                    // b4
};

// 820771e8
class ConvexShapeSim final : public SingleShapeSim<ConvexShapeSim, ConvexShape>
{
public:
    ConvexShapeSim(const ConvexCoreDesc& desc, Scene* scene, u32 id);

    void SetMesh(SimConvexMesh* mesh);
    ConvexMesh* GetMesh() const override { return Mesh; }
    NxConvexMesh* GetNxMesh() const override { return Mesh->ApiMesh; }          // 829e4408
    u32 GetMeshFlags() const override { return MeshFlags; }                     // 829e4390
    void GetWorldSphere(NxSphere& sphere) const override;
    NxSphere GetLocalSphere() const override { return Mesh->Sphere; }           // 829e43a0
    void GetLocalBounds(NxBounds3& bounds) override { bounds = Mesh->Bounds; }  // 829e43c8
    void ComputeWorldBounds(NxBounds3& bounds) override;
    bool Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool firstHit) const override;
    bool CheckOverlapSphere(const NxSphere& sphere) const override;
    bool CheckOverlapOBB(const NxBox& box) const override;
    bool CheckOverlapAABB(const NxBounds3& bounds) const override;
    bool CheckOverlapCapsule(const NxCapsule& capsule) const override;

    SimConvexMesh* Mesh = nullptr;                      // 14c
    u32 MeshFlags;                                      // 150
};
