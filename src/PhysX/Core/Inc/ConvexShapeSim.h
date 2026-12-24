// the convex mesh as the simulation keeps it, and the shape made of it. numbers are console offsets.
#pragma once

#include "NxMeshDescs.h"
#include "ConvexHullData.h"
#include "NpMeshes.h"
#include "SimpleShapes.h"

namespace Opcode { class EdgeList; class HybridModel; class MeshInterface; }
class CustomArray;

// 8205a0f0
class SimConvexMesh;

// 8205a0c8: the hull of a mesh with its corners, faces and edges.
class SimConvexHull final : public ConvexHull
{
public:
    explicit SimConvexHull(const SimConvexMesh& mesh) : Mesh(mesh) {}

    const NxVec3& GetCenter() const override;                                       // 82938d48
    u32 GetCornerCount() const override;                                            // 82938d58
    const NxVec3* GetCorners() const override;                                      // 82938d68
    u32 GetPolygonCount() const override;                                           // 82938d88
    HullPolygon GetPolygon(u32 index) const override;                               // 82938d98
    u32 GetEdgeCount() const override;                                              // 82938db8
    u32 SelectPolygon(const NxVec3& direction, const NxMat33* toWorld) const override;
    u32 SelectPolygonOrEdge(const NxVec3& direction, const NxMat33* toWorld, u32* isEdge) const override;
    void Project(VisitedSet& visited, NxReal& minimum, NxReal& maximum, const NxVec3& direction, const NxMat34& toWorld) const override;
    void GetSphere(NxSphere& sphere) const override;                                // 82939618

private:
    const SimConvexMesh& Mesh;
};

class SimConvexMesh : public ConvexMesh, public NxAllocated
{
public:
    SimConvexMesh() = default;
    SimConvexMesh(const SimConvexMesh&) = delete;
    SimConvexMesh& operator=(const SimConvexMesh&) = delete;
    ~SimConvexMesh();

    bool SaveToDesc(NxConvexMeshDesc& desc) const override;
    u32 GetSubmeshCount() const override { return 1; }
    u32 GetCount(u32 submesh, NxInternalArray array) const override;
    NxInternalFormat GetFormat(u32 submesh, NxInternalArray array) const override;
    const void* GetBase(u32 submesh, NxInternalArray array) const override;
    u32 GetStride(u32 submesh, NxInternalArray array) const override;
    bool Load(const NxStream& stream) override;
    // of the triangles, made at the first request.
    const Opcode::EdgeList* GetEdges();
    NxInertiaTensor GetMassInformation() const override { return Mass.Mass < 0.0f ? NxInertiaTensor() : Mass; }

    const Opcode::HybridModel* Model = nullptr;         // 08
    PxcConvexMesh ContactMesh;                          // 04: what the contact code reads
    NxReal GeomEpsilon = 0.0f;                          // 74: for rays
    NxBounds3 Bounds;                                   // 4c
    NxSphere Sphere;                                    // 64
    ConvexHullData* Hull = nullptr;                     // 78
    NxInertiaTensor Mass{-1.0f, {}, {}};                // 80
    NxConvexMesh* ApiMesh = nullptr;                    // b4
    SimConvexHull PolygonHull{*this};                   // b8

private:
    void Release();
    void LoadModel(CustomArray& in);
    friend class SimConvexHull;

    // what Load made, the pointers above lead to it.
    LoadedConvexHull* LoadedHull = nullptr;             // 78
    ConvexSupportMap* SupportMap = nullptr;             // 7c
    Opcode::HybridModel* LoadedModel = nullptr;         // 08
    Opcode::EdgeList* Edges = nullptr;                  // 2c
    Opcode::MeshInterface* ModelMesh = nullptr;         // 30: the model reads its triangles through this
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
    void Visualize(NxDebugRenderable& renderable) override;

    SimConvexMesh* Mesh = nullptr;                      // 14c
    u32 MeshFlags;                                      // 150
};
