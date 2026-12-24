// the api meshes. they forward to the simulation mesh, calls that read or change all of it lock every scene of the sdk.
#pragma once

#include "NxMeshes.h"

// the simulation meshes, the numbers are console vtable offsets.
class ConvexMesh
{
public:
    virtual ~ConvexMesh() = default;                                                    // 00
    virtual bool SaveToDesc(NxConvexMeshDesc& desc) const = 0;                          // 04
    virtual u32 GetSubmeshCount() const = 0;                                            // 08
    virtual u32 GetCount(u32 submesh, NxInternalArray array) const = 0;                 // 0c
    virtual NxInternalFormat GetFormat(u32 submesh, NxInternalArray array) const = 0;   // 10
    virtual const void* GetBase(u32 submesh, NxInternalArray array) const = 0;          // 14
    virtual u32 GetStride(u32 submesh, NxInternalArray array) const = 0;                // 18
    virtual bool Load(const NxStream& stream) = 0;                                      // 1c
    // at unit density.
    virtual NxInertiaTensor GetMassInformation() const = 0;                             // 28
};

class CoreTriangleMesh
{
public:
    virtual ~CoreTriangleMesh() = default;                                                  // 00
    virtual bool Load(const NxStream& stream) = 0;                                      // 04
    virtual bool SaveToDesc(NxTriangleMeshDesc& desc) const = 0;                        // 08
    virtual bool LoadPMap(const NxPMap& pmap) = 0;                                      // 0c
    virtual bool HasPMap() const = 0;                                                   // 10
    virtual u32 GetPMapSize() const = 0;                                                // 14
    virtual bool GetPMapData(NxPMap& pmap) const = 0;                                   // 18
    virtual u32 GetPMapDensity() const = 0;                                             // 1c
    virtual u16 GetTriangleMaterial(u32 triangle) const = 0;                            // 20
    virtual u32 GetSubmeshCount() const = 0;                                            // 24
    virtual u32 GetCount(u32 submesh, NxInternalArray array) const = 0;                 // 28
    virtual NxInternalFormat GetFormat(u32 submesh, NxInternalArray array) const = 0;   // 2c
    virtual const void* GetBase(u32 submesh, NxInternalArray array) const = 0;          // 30
    virtual u32 GetStride(u32 submesh, NxInternalArray array) const = 0;                // 34
    virtual NxInertiaTensor GetMassInformation() const = 0;                             // 40
    virtual u32 GetPageCount() const = 0;                                               // 44
    virtual NxBounds3 GetPageBBox(u32 page) const = 0;                                  // 48
};

class HeightField
{
public:
    virtual ~HeightField() = default;                                   // 00
    virtual bool SaveToDesc(NxHeightFieldDesc& desc) const = 0;         // 04
    virtual bool LoadFromDesc(const NxHeightFieldDesc& desc) = 0;       // 08
    virtual u32 SaveCells(void* buffer, u32 size) const = 0;            // 0c
    virtual u32 GetNbRows() const = 0;                                  // 18
    virtual u32 GetNbColumns() const = 0;                               // 1c
    virtual u32 GetFormat() const = 0;                                  // 20
    virtual u32 GetSampleStride() const = 0;                            // 24
    virtual NxReal GetVerticalExtent() const = 0;                       // 28
    virtual NxReal GetThickness() const = 0;                            // 2c
    virtual NxReal GetConvexEdgeThreshold() const = 0;                  // 30
    virtual u32 GetFlags() const = 0;                                   // 34
    virtual const void* GetCells() const = 0;                           // 38
};

class NpConvexMesh final : public NxConvexMesh
{
public:
    explicit NpConvexMesh(ConvexMesh* core);
    ~NpConvexMesh();

    bool saveToDesc(NxConvexMeshDesc& desc) const override;
    // 82966898
    u32 getSubmeshCount() const override { return Core->GetSubmeshCount(); }
    // 82951bf0
    u32 getCount(u32 submesh, NxInternalArray array) const override { return Core->GetCount(submesh, array); }
    // 82965c30
    NxInternalFormat getFormat(u32 submesh, NxInternalArray array) const override { return Core->GetFormat(submesh, array); }
    // 82965c48
    const void* getBase(u32 submesh, NxInternalArray array) const override { return Core->GetBase(submesh, array); }
    // 82965c60
    u32 getStride(u32 submesh, NxInternalArray array) const override { return Core->GetStride(submesh, array); }
    bool load(const NxStream& stream) override;
    ConvexMesh* GetInternal() const;

    u32 UseCount = 0;   // 04: shapes made from the mesh
    ConvexMesh* Core;   // 08
};

class NpTriangleMesh final : public NxTriangleMesh
{
public:
    explicit NpTriangleMesh(CoreTriangleMesh* core);
    ~NpTriangleMesh();

    bool saveToDesc(NxTriangleMeshDesc& desc) const override;
    // 82965ca8
    u32 getSubmeshCount() const override { return Core->GetSubmeshCount(); }
    // 82965cc0
    u32 getCount(u32 submesh, NxInternalArray array) const override { return Core->GetCount(submesh, array); }
    // 82965cd8
    NxInternalFormat getFormat(u32 submesh, NxInternalArray array) const override { return Core->GetFormat(submesh, array); }
    // 82965cf0
    const void* getBase(u32 submesh, NxInternalArray array) const override { return Core->GetBase(submesh, array); }
    // 82965d08
    u32 getStride(u32 submesh, NxInternalArray array) const override { return Core->GetStride(submesh, array); }
    // 82965d20
    u32 getPageCount() const override { return Core->GetPageCount(); }
    // 82965d38
    NxBounds3 getPageBBox(u32 page) const override { return Core->GetPageBBox(page); }
    bool loadPMap(const NxPMap& pmap) override;
    bool hasPMap() const override { return Core->HasPMap(); }
    u32 getPMapSize() const override { return Core->GetPMapSize(); }
    bool getPMapData(NxPMap& pmap) const override { return Core->GetPMapData(pmap); }
    // 82965c78
    u32 getPMapDensity() const override { return Core->GetPMapDensity(); }
    bool load(const NxStream& stream) override;
    // 82965c90
    u16 getTriangleMaterial(u32 triangle) const override { return Core->GetTriangleMaterial(triangle); }

    u32 UseCount = 0;   // 04
    CoreTriangleMesh* Core; // 08
};

class NpHeightField final : public NxHeightField
{
public:
    explicit NpHeightField(HeightField* core);
    ~NpHeightField();

    bool saveToDesc(NxHeightFieldDesc& desc) const override;
    bool loadFromDesc(const NxHeightFieldDesc& desc) override;
    u32 saveCells(void* buffer, u32 size) const override;
    u32 getNbRows() const override { return Core->GetNbRows(); }
    u32 getNbColumns() const override { return Core->GetNbColumns(); }
    u32 getFormat() const override { return Core->GetFormat(); }
    u32 getSampleStride() const override { return Core->GetSampleStride(); }
    NxReal getVerticalExtent() const override { return Core->GetVerticalExtent(); }
    NxReal getThickness() const override { return Core->GetThickness(); }
    NxReal getConvexEdgeThreshold() const override { return Core->GetConvexEdgeThreshold(); }
    u32 getFlags() const override { return Core->GetFlags(); }
    // 82967228
    const void* getCells() const override { return Core->GetCells(); }

    u32 UseCount = 0;   // 04
    HeightField* Core;  // 08
};
