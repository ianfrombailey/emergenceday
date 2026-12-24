// public interfaces of the cooked meshes, functions in the order of the console vtables.
#pragma once

#include "NxInertia.h"

class NxStream;
struct NxConvexMeshDesc;
struct NxHeightFieldDesc;
struct NxPMap;
struct NxTriangleMeshDesc;

enum NxInternalFormat : u32
{
    NX_FORMAT_NODATA = 0,
    NX_FORMAT_FLOAT = 1,
    NX_FORMAT_BYTE = 2,
    NX_FORMAT_SHORT = 3,
    NX_FORMAT_INT = 4,
};

enum NxInternalArray : u32
{
    NX_ARRAY_TRIANGLES = 0,
    NX_ARRAY_VERTICES = 1,
    NX_ARRAY_NORMALS = 2,
    NX_ARRAY_HULL_VERTICES = 3,
    NX_ARRAY_HULL_POLYGONS = 4,
};

class NxConvexMesh
{
public:
    virtual bool saveToDesc(NxConvexMeshDesc& desc) const = 0;                          // 00
    virtual u32 getSubmeshCount() const = 0;                                            // 04
    virtual u32 getCount(u32 submesh, NxInternalArray array) const = 0;                 // 08
    virtual NxInternalFormat getFormat(u32 submesh, NxInternalArray array) const = 0;   // 0c
    virtual const void* getBase(u32 submesh, NxInternalArray array) const = 0;          // 10
    virtual u32 getStride(u32 submesh, NxInternalArray array) const = 0;                // 14
    virtual bool load(const NxStream& stream) = 0;                                      // 18
    u32 getReferenceCount() const { return UseCount; }                                  // 1c

    u32 UseCount = 0;   // 04: shapes made from the mesh, and the frames a user still waits before it goes

protected:
    ~NxConvexMesh() = default;
};

class NxTriangleMesh
{
public:
    virtual bool saveToDesc(NxTriangleMeshDesc& desc) const = 0;                        // 00
    virtual u32 getSubmeshCount() const = 0;                                            // 04
    virtual u32 getCount(u32 submesh, NxInternalArray array) const = 0;                 // 08
    virtual NxInternalFormat getFormat(u32 submesh, NxInternalArray array) const = 0;   // 0c
    virtual const void* getBase(u32 submesh, NxInternalArray array) const = 0;          // 10
    virtual u32 getStride(u32 submesh, NxInternalArray array) const = 0;                // 14
    virtual u32 getPageCount() const = 0;                                               // 18
    virtual NxBounds3 getPageBBox(u32 page) const = 0;                                  // 1c
    virtual bool loadPMap(const NxPMap& pmap) = 0;                                      // 20
    virtual bool hasPMap() const = 0;                                                   // 24
    virtual u32 getPMapSize() const = 0;                                                // 28
    virtual bool getPMapData(NxPMap& pmap) const = 0;                                   // 2c
    virtual u32 getPMapDensity() const = 0;                                             // 30
    virtual bool load(const NxStream& stream) = 0;                                      // 34
    virtual u16 getTriangleMaterial(u32 triangle) const = 0;                            // 38
    u32 getReferenceCount() const { return UseCount; }                                  // 3c

    u32 UseCount = 0;   // 04: shapes made from the mesh, and the frames a user still waits before it goes

protected:
    ~NxTriangleMesh() = default;
};

class NxHeightField
{
public:
    virtual bool saveToDesc(NxHeightFieldDesc& desc) const = 0;         // 00
    virtual bool loadFromDesc(const NxHeightFieldDesc& desc) = 0;       // 04
    virtual u32 saveCells(void* buffer, u32 size) const = 0;            // 08
    virtual u32 getNbRows() const = 0;                                  // 0c
    virtual u32 getNbColumns() const = 0;                               // 10
    virtual u32 getFormat() const = 0;                                  // 14
    virtual u32 getSampleStride() const = 0;                            // 18
    virtual NxReal getVerticalExtent() const = 0;                       // 1c
    virtual NxReal getThickness() const = 0;                            // 20
    virtual NxReal getConvexEdgeThreshold() const = 0;                  // 24
    virtual u32 getFlags() const = 0;                                   // 28
    virtual const void* getCells() const = 0;                           // 2c

protected:
    ~NxHeightField() = default;
};
