// the cooked data of a cloth: points, triangles, an edge for each pair of triangles and the patches of the hardware.
#pragma once

#include "NxCooking.h"
#include "VolumeIntegrals.h"

#include <memory>
#include <vector>

enum NxClothTarget : u32
{
    NX_CLOTH_MESH_SOFTWARE = 0,
    NX_CLOTH_MESH_PPU = 1,
};

// NX_MF_ values go on with this one for cloth.
constexpr u32 NX_CLOTH_MESH_TEARABLE = 0x100;

class NxClothMesh;

struct NxClothMeshDesc : NxSimpleTriangleMesh
{
    u32 vertexMassStrideBytes = 0;                      // 1c
    u32 vertexFlagStrideBytes = 0;                      // 20
    const void* vertexMasses = nullptr;                 // 24
    const void* vertexFlags = nullptr;                  // 28
    u32 target = NX_CLOTH_MESH_SOFTWARE;                // 2c
};

bool IsValid(const NxClothMeshDesc& desc);

struct ClothEdge
{
    static constexpr u32 NONE = 0xffffffff;

    u32 V0 = 0, V1 = 0;                                 // 00
    u32 Opposite0 = 0, Opposite1 = NONE;                // 08: the third vertices of the two triangles
    u32 Twin0 = NONE, Twin1 = NONE;                     // 10: the same edge of the second triangle, once a cloth is torn along it
    NxReal Length = 0.0f;                               // 18
    NxReal BendLength = 0.0f;                           // 1c: between the third vertices
    NxReal Angle = 0.0f;                                // 20: between the two triangles
};

struct ClothPatchConstraint
{
    u16 Words[4];                                       // 00
    u32 Edge;                                           // 08: not in the file
    NxReal Values[3];                                   // 0c
    u32 Pad[2];                                         // 18
};

struct ClothPatch
{
    static constexpr u32 IN_FIRST_GROUP = 1;
    static constexpr u32 VERTICES_IN_ORDER = 2;

    u32 Flags = 0;                                      // 00
    std::vector<u32> Vertices;                          // 04
    std::vector<ClothPatchConstraint> Constraints;      // 18
};

class ClothMeshBuilder
{
public:
    bool LoadFromDesc(const NxClothMeshDesc& desc);
    bool Save(NxStream& stream, bool mismatch) const;
    bool SaveToDesc(NxClothMeshDesc& desc) const;                   // vtable 00
    bool Load(const NxStream& stream);                              // 04
    void SetApiMesh(NxClothMesh* mesh) { ApiMesh = mesh; }          // 08, 828fba18
    NxClothMesh* GetApiMesh() const { return ApiMesh; }             // 0c, 828fba20

    const std::vector<NxVec3>& GetPoints() const { return Points; }
    const std::vector<u32>& GetTriangles() const { return Triangles; }
    const std::vector<NxReal>& GetMasses() const { return Masses; }
    const std::vector<u32>& GetVertexFlags() const { return VertexFlags; }
    const std::vector<u32>& GetTriangleMap() const { return TriangleMap; }
    const std::vector<ClothEdge>& GetEdges() const { return Edges; }
    const std::vector<std::unique_ptr<ClothPatch>>& GetPatches() const { return Patches; }
    const std::vector<u32>& GetGroupStarts() const { return GroupStarts; }

private:
    void Clear();
    void FindEqualTriangles();
    void BuildEdges(u32 target);
    void BuildPatches();
    void ApplyVertexMap();
    void ReversePatchGroups();
    u32 GetTriangleCount() const { return static_cast<u32>(Triangles.size() / 3); }

    std::vector<NxVec3> Points;                         // 04
    std::vector<u32> Triangles;                         // 18
    std::vector<NxReal> Masses;                         // 2c
    std::vector<u32> VertexFlags;                       // 40
    std::vector<ClothEdge> Edges;                       // 54
    std::vector<u32> TriangleMap;                       // 68: the first triangle with the same vertices
    std::vector<u32> VertexMap;                         // 7c
    std::vector<u32> GroupStarts;                       // 90: the first patch of each group
    std::vector<std::unique_ptr<ClothPatch>> Patches;   // a4
    NxClothMesh* ApiMesh = nullptr;                     // b8
    u32 Target = 0;                                     // bc
    u32 Flags = 0;                                      // c0
};
