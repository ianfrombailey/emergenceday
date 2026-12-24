// joins equal points and makes lists for drawing or cooking: parts of one material and smoothing group, normals, neighbours.
#pragma once

#include "NxMath.h"

#include <vector>

constexpr u32 MESH_NO_VALUE = 0xffffffff;

struct MeshBuilderFlags
{
    bool RemoveZeroFaces = true;                        // 118
    bool UseW = false;                                  // 119: the coordinates of a texture have three numbers
    bool ComputeVertexNormals = false;                  // 11a
    bool ComputeFaceNormals = false;                    // 11b
    bool WriteVertexFaces = false;                      // 11c
    bool IndexedVertices = true;                        // 11d: numbers of points, not the points themselves
    bool IndexedUVs = false;                            // 11e
    bool IndexedColors = false;                         // 11f
    bool IndexParts = false;                            // 120: the numbers start again in each part
    bool KeepVertices = false;                          // 121: equal points are not joined
    bool AngleWeights = false;                          // 122: in the normals of the vertices
};

struct MeshBuilderCreate
{
    u32 VertexCount = 0;                                // 00
    u32 FaceCount = 0;                                  // 04
    u32 UVCount = 0;                                    // 08
    u32 ColorCount = 0;                                 // 0c
    const NxVec3* Vertices = nullptr;                   // 10
    const NxVec3* UVs = nullptr;                        // 14
    const NxVec3* Colors = nullptr;                     // 18
    MeshBuilderFlags Flags;                             // 1c
};

struct MeshBuilderFace
{
    u32 Index = 0;                                      // 00: in the mesh it comes from
    u32 Material = MESH_NO_VALUE;                       // 04
    u32 SmoothingGroups = 1;                            // 08
    const u32* Vertices = nullptr;                      // 0c
    const u32* UVs = nullptr;                           // 10
    const u32* Colors = nullptr;                        // 14
    bool Flip = false;                                  // 18
};

// the faces with one material and one set of smoothing groups.
struct MeshPart
{
    u32 Material;
    u32 SmoothingGroups;
    u32 FaceCount;
    u32 VertexCount;
    u32 StripCount;                                     // for the caller
};

struct MeshMaterial
{
    u32 Material;
    u32 FaceCount;
    u32 VertexCount;
    u32 PartCount;
};

struct MeshBuilderResult
{
    std::vector<u32> Corners;                           // three for each face, in the order of the parts
    std::vector<u32> FacesPerPart;
    std::vector<NxVec3> FaceNormals;                    // in the order the faces were added
    std::vector<MeshPart> Parts;
    std::vector<MeshMaterial> Materials;
    std::vector<u32> FaceRemap;                         // the old number of each face, empty when none has moved
    u32 VertexCount = 0;                                // of the parts together
    std::vector<u32> VertexRefs, UVRefs, ColorRefs;     // for the indexed kinds
    std::vector<NxVec3> Vertices;
    std::vector<NxReal> UVs;                            // two or three numbers each
    std::vector<NxVec3> Colors;
    std::vector<NxVec3> VertexNormals;
    std::vector<u32> VertexFaces;                       // for each vertex a count and its faces
};

class MeshBuilder2
{
public:
    bool Init(const MeshBuilderCreate& create);         // 82931698
    // false when there are more faces than announced. a face without area is left out without a word.
    bool AddFace(const MeshBuilderFace& face);          // 82930100
    bool Build(MeshBuilderResult& result);              // 82932cc8

private:
    struct Face
    {
        u32 V[3];                                       // 00: the vertex numbers of the result
        u32 Corners[3];                                 // 0c
        u32 Material;                                   // 18
        u32 SmoothingGroups;                            // 1c
        NxVec3 Normal;                                  // 20
        u32 Index;                                      // 2c
    };
    struct Corner
    {
        u32 V[3];                                       // point, texture coordinate, colour
    };
    struct PartVertex
    {
        Corner Refs;
        u32 SmoothingGroups;
    };

    bool WeldVertices();                                // 82932130
    void WeldList(std::vector<NxVec3>& points, u32 kind);   // 82931868
    void SplitUnsmoothedFaces();                        // 82930730
    void WeldCorners();                                 // 82930a00
    bool ComputeNormals();                              // 82930b68
    void WritePoints(MeshBuilderResult& result) const;  // 82931028
    void BuildParts(MeshBuilderResult& result);         // 82932a28
    void BuildPart(MeshBuilderResult& result, const std::vector<u32>& faces, u32 material, u32 groups);   // 829321e8
    std::vector<PartVertex> NumberVertices(MeshBuilderResult& result, const std::vector<u32>& faces);     // 82931f80
    NxVec3 ComputeVertexNormal(MeshBuilderResult& result, const PartVertex& vertex) const;
    static void MakeMaterials(MeshBuilderResult& result);

    MeshBuilderFlags Flags;
    u32 MaxFaces = 0;                                   // d0
    u32 NextVertex = 0;                                 // e8
    std::vector<NxVec3> Points[3];                      // ec, f0, f4: points, texture coordinates, colours
    std::vector<Face> Faces;                            // f8
    std::vector<Corner> Corners;                        // fc
    std::vector<u32> FaceOrder;                         // 100
    std::vector<u32> Valences, Offsets, VertexFaces;    // 108, 10c, 110: the faces around each point
};
