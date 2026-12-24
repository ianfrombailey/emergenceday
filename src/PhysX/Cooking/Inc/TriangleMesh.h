// the triangle mesh shared by the sdk and the cooking library, and the format it is cooked to.
#pragma once

#include "NxMeshDescs.h"
#include "InternalTriangleMesh.h"
#include "NxMeshes.h"
#include "NxStream.h"

class PenetrationMap;

struct NxPMap
{
    u32 dataSize;
    void* data;
};

// at density 1. a negative mass means the mesh is not closed.
struct NxMeshMassInfo
{
    NxReal mass = -1.0f;
    NxMat33 inertia;
    NxVec3 center;
};

class TriangleMesh
{
public:
    static constexpr u32 NO_AXIS = 0xff;
    static constexpr u32 AXIS_ABOVE = 8;

    TriangleMesh();
    virtual ~TriangleMesh();
    TriangleMesh(const TriangleMesh&) = delete;
    TriangleMesh& operator=(const TriangleMesh&) = delete;

    bool load(const NxStream& stream);
    bool saveToDesc(NxTriangleMeshDesc& desc) const;
    bool loadPMap(const NxPMap& pmap);
    bool hasPMap() const { return PMap != nullptr; } // 828fcf68
    PenetrationMap* GetPenetrationMap() const { return PMap; }
    u32 getPMapSize() const;
    bool getPMapData(NxPMap& pmap) const;
    u32 getPMapDensity() const;
    u16 getTriangleMaterial(u32 triangle) const { return Mesh.Materials ? Mesh.Materials[triangle] : 0xffff; } // 828fb340
    u32 getCount(u32 submesh, NxInternalArray array) const;
    NxInternalFormat getFormat(u32 submesh, NxInternalArray array) const;
    const void* getBase(u32 submesh, NxInternalArray array);
    u32 getStride(u32 submesh, NxInternalArray array) const;
    // made at the first request while cooking, false when the mesh has no finite volume.
    bool ComputeMassInfo();
    // 828fd390
    NxMeshMassInfo getMassInfo() const { return MassInfo; }
    void GetTriangleBounds(NxBounds3& bounds, u32 triangle) const { bounds = TriangleBounds[triangle]; } // 828fd268

    const NxBounds3& GetBounds() const { return Bounds; }
    NxSphere GetSphere() const { return {SphereCenter, SphereRadius}; }
    NxReal GetGeomEpsilon() const { return GeomEpsilon; }
    u32 GetHeightFieldAxis() const { return HeightFieldAxis; }
    u32 GetHeightFieldSide() const { return HeightFieldSide; }

    InternalTriangleMesh Mesh;

protected:
    void CheckHeightField();
    void ReleaseData();
    void ReleasePMap();

    NxBounds3 Bounds;
    NxVec3 SphereCenter;
    NxReal SphereRadius = 0.0f;
    NxReal GeomEpsilon = 0.0f;
    u32 HeightFieldSide = NO_AXIS; // the axis, with AXIS_ABOVE when the extent is above the mesh
    u32 HeightFieldAxis = NO_AXIS;
    NxReal HeightFieldExtent = 0.0f;
    PenetrationMap* PMap = nullptr;
    NxBounds3* TriangleBounds = nullptr;
    u32* TriangleRanges = nullptr;
    void* RangeData = nullptr;
    NxMeshMassInfo MassInfo;
};

// samples the inside of a closed mesh. the data belongs to the caller until ReleasePMap.
bool CreatePMap(NxPMap& pmap, const TriangleMesh& mesh, u32 density, NxUserOutputStream* errors);     // 828ff9b0
bool ReleasePMap(NxPMap& pmap);                                                                       // 828ffa98

// serial flags of a cooked mesh.
enum MeshSerialFlag
{
    MSF_MATERIALS = 1,
    MSF_FACE_REMAP = 2,
    MSF_UNKNOWN_4 = 4,
    MSF_8BIT_INDICES = 8,
    MSF_16BIT_INDICES = 16,
};
