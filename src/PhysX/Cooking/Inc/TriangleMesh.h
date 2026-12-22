// the triangle mesh shared by the sdk and the cooking library, and the format it is cooked to.
#pragma once

#include "NxFoundation.h"
#include "NxStream.h"
#include "OpcodeModel.h"
#include "OpcodeTopology.h"

class CustomArray;
class PenetrationMap;

enum NxInternalArray
{
    NX_ARRAY_TRIANGLES = 0,
    NX_ARRAY_VERTICES = 1,
    NX_ARRAY_NORMALS = 2,
};

enum NxInternalFormat
{
    NX_FORMAT_NODATA = 0,
    NX_FORMAT_FLOAT = 1,
    NX_FORMAT_INT = 4,
};

struct NxTriangleMeshDesc
{
    u32 numVertices = 0;
    u32 numTriangles = 0;
    u32 pointStrideBytes = 0;
    u32 triangleStrideBytes = 0;
    const void* points = nullptr;
    const void* triangles = nullptr;
    u32 flags = 0;
    u32 materialIndexStride = 0;
    const void* materialIndices = nullptr;
    u32 heightFieldVerticalAxis = 0xff;
    NxReal heightFieldVerticalExtent = 0.0f;
    NxReal convexEdgeThreshold = 0.0f;
};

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

// smooth normals: face normals weighted by the angle at the vertex. exactly one kind of index is given, or none for 0, 1, 2.
bool ComputeVertexNormals(u32 triangleCount, u32 vertexCount, const NxVec3* vertices, const u32* triangles, const u16* triangles16,
                          NxVec3* normals, bool flip);

class InternalTriangleMesh
{
public:
    InternalTriangleMesh() = default;
    InternalTriangleMesh(const InternalTriangleMesh&) = delete;
    InternalTriangleMesh& operator=(const InternalTriangleMesh&) = delete;
    ~InternalTriangleMesh() { Release(); }

    NxVec3* AllocateVertices(u32 count);
    Opcode::IndexedTriangle* AllocateTriangles(u32 count);
    u16* AllocateMaterials();
    u32* AllocateFaceRemap();
    bool ComputeNormals();
    // both do nothing visible when the mesh is not manifold.
    void ComputeAdjacency();
    void ComputeEdges();
    bool LoadModel(CustomArray& in);
    void Release();

    u32 NbVertices = 0;
    u32 NbTriangles = 0;
    NxVec3* Vertices = nullptr;
    Opcode::IndexedTriangle* Triangles = nullptr;
    NxVec3* Normals = nullptr;
    u32 NbConvexParts = 0;
    u32 NbFlatParts = 0;
    u16* ConvexParts = nullptr;
    void* FlatParts = nullptr; // bytes for less than 256 parts, else words
    u8* ExtraTrigData = nullptr;
    Opcode::HybridModel* CollisionModel = nullptr;
    NxBounds3 Bounds;
    u16* Materials = nullptr;
    u32* FaceRemap = nullptr;
    u32 Flags = 0;
    NxReal ConvexEdgeThreshold = 0.001f;
    Opcode::Adjacencies* Adjacency = nullptr;
    Opcode::EdgeList* Edges = nullptr;
    Opcode::MeshInterface MeshInterface;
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

// serial flags of a cooked mesh.
enum MeshSerialFlag
{
    MSF_MATERIALS = 1,
    MSF_FACE_REMAP = 2,
    MSF_UNKNOWN_4 = 4,
    MSF_8BIT_INDICES = 8,
    MSF_16BIT_INDICES = 16,
};
