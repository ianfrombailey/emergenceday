// a cooked triangle mesh as the simulation sees it.
#pragma once

#include "SimTriangleMesh.h"
#include "TriangleMesh.h"

class LoadedTriangleMesh final : public SimTriangleMesh
{
public:
    bool Load(const NxStream& stream) override;
    bool SaveToDesc(NxTriangleMeshDesc& desc) const override { return Mesh.saveToDesc(desc); }
    bool LoadPMap(const NxPMap& pmap) override { return Mesh.loadPMap(pmap); }
    bool HasPMap() const override { return Mesh.hasPMap(); }
    PenetrationMap* GetPenetrationMap() const override { return Mesh.GetPenetrationMap(); }
    u32 GetPMapSize() const override { return Mesh.getPMapSize(); }
    bool GetPMapData(NxPMap& pmap) const override { return Mesh.getPMapData(pmap); }
    u32 GetPMapDensity() const override { return Mesh.getPMapDensity(); }
    u16 GetTriangleMaterial(u32 triangle) const override { return Mesh.getTriangleMaterial(triangle); }
    u32 GetSubmeshCount() const override { return 1; }
    u32 GetCount(u32 submesh, NxInternalArray array) const override { return Mesh.getCount(submesh, array); }
    NxInternalFormat GetFormat(u32 submesh, NxInternalArray array) const override { return Mesh.getFormat(submesh, array); }
    // normals are made at the first request.
    const void* GetBase(u32 submesh, NxInternalArray array) const override { return Mesh.getBase(submesh, array); }
    u32 GetStride(u32 submesh, NxInternalArray array) const override { return Mesh.getStride(submesh, array); }
    NxInertiaTensor GetMassInformation() const override;
    // no mesh of this version is split into pages.
    u32 GetPageCount() const override { return 0; }
    NxBounds3 GetPageBBox(u32 page) const override { return Mesh.GetBounds(); }
    NxTriangleMesh* GetNxMesh() const override { return ApiMesh; }                  // 828fb330
    void SetNxMesh(NxTriangleMesh* mesh) { ApiMesh = mesh; }                        // 828fb338
    u32 GetPageData(u32 page, const void*& data) const override { return 0; }
    const Opcode::Adjacencies* GetAdjacency() override;
    const Opcode::EdgeList* GetEdges() override;
    const NxVec3* GetNormals() override;

    // what the contact tests get.
    const InternalTriangleMesh& GetInternal() const { return Mesh.Mesh; }

private:
    mutable TriangleMesh Mesh;
    NxTriangleMesh* ApiMesh = nullptr; // 100
};
