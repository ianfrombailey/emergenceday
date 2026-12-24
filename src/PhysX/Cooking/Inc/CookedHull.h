// a convex hull while it is cooked: triangles, faces, edges and neighbours, in the order the file has them.
#pragma once

#include "NxMath.h"
#include "NxStream.h"

#include <vector>

struct HullTriangle
{
    u32 V[3];
};

struct CookedPolygon
{
    u16 CornerCount = 0;    // 00
    u16 Flags = 0;          // 02
    u32 FirstCorner = 0;    // 04 and 08
    NxVec3 Normal;          // 0c
    NxReal Distance = 0.0f; // 18
    NxReal Min = 0.0f;      // 1c: the extent of the hull along the normal
    NxReal Max = 0.0f;      // 20
};

struct HullEdgeFaces
{
    u16 Flags = 0;
    u16 Count = 0;
    u32 Offset = 0;
};

struct HullTriangleData
{
    u32 VertexCount = 0;
    const NxVec3* Vertices = nullptr;
    u32 TriangleCount = 0;
    const HullTriangle* Triangles = nullptr;
};

// faces that are known already, as a count and its corners one after another.
struct CookedPolygonData
{
    u32 Count = 0;
    const u32* Corners = nullptr;
    const u8* Flags = nullptr;
};

class CookedHull
{
public:
    // 8290f2b0: a hull around a cloud of points.
    bool FromPoints(const NxVec3* points, u32 count);
    // 8290f308: the hull is given, its faces are looked for when polygons is null.
    bool FromTriangles(const HullTriangleData& data, const CookedPolygonData* polygons = nullptr);
    // 8290efb8
    bool Save(NxStream& stream, bool plainNormals);

    // the vertices furthest along and against the directions of a cube's six sides.
    struct SupportMap
    {
        u32 Size = 0;
        std::vector<u8> Furthest;
        std::vector<u8> Nearest;
    };
    SupportMap MakeSupportMap(u32 size) const;                          // 829150c0
    static bool SaveSupportMap(const SupportMap& map, NxStream& stream); // 82914f10

    std::vector<NxVec3> Vertices;           // 0c, 10
    std::vector<HullTriangle> Triangles;    // 04, 08
    NxVec3 Center;                          // 18
    std::vector<CookedPolygon> Polygons;      // 24, 28
    std::vector<u8> Corners;                // 2c

private:
    struct Neighbours
    {
        std::vector<u16> Counts;
        std::vector<u8> Vertices;
    };

    bool Triangulate(const NxVec3* points, u32 count);
    bool LoadPolygons(const CookedPolygonData& polygons);
    bool FindPolygons();
    void ComputeExtents();
    void TrianglesFromPolygons();
    bool CheckConvexity() const;
    void ComputeVertexNormals();
    void ComputeEdges();
    bool ComputeNeighbours();
    bool SaveHull(NxStream& stream, bool plainNormals);
    bool SaveNeighbours(NxStream& stream) const;

    std::vector<NxVec3> Normals;            // 14
    std::vector<u16> PolygonEdges;          // 30
    std::vector<u8> EdgeVertices;           // 34, 38: two for each edge
    std::vector<NxVec3> EdgeNormals;        // 3c
    std::vector<HullEdgeFaces> EdgeFaces;   // 40
    std::vector<u8> EdgePolygons;           // 44
    Neighbours Around;                      // 6c
};
