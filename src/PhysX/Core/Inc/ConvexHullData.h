// the hull of a convex mesh and its loader. numbers are console offsets.
#pragma once

#include "NxFoundation.h"
#include "NxMath.h"
#include "PxcPolyhedron.h"

#include <cstring>

class NxStream;

struct ConvexHullData
{
    // false when the point is outside of a face.
    bool Contains(const NxVec3& point) const;
    // 8293b260: of the triangles and the vertices, the console does not count the rest.
    u32 GetUsedBytes() const
    {
        return (Triangles ? TriangleCount * 3 * sizeof(u32) : 0) + (Vertices ? VertexCount * sizeof(NxVec3) : 0);
    }

    u32 TriangleCount = 0;                              // 04
    const u32* Triangles = nullptr;                     // 08
    u32 VertexCount = 0;                                // 0c
    const NxVec3* Vertices = nullptr;                   // 10
    const NxVec3* Normals = nullptr;                    // 14: one for each vertex
    NxVec3 Center;                                      // 18
    u32 PolygonCount = 0;                               // 24
    const PxcPolygon* Polygons = nullptr;               // 28
    const u8* PolygonCorners = nullptr;                 // 2c: the corner numbers of all faces
    const u16* PolygonEdges = nullptr;                  // 30: the edge numbers of all faces
    u32 EdgeCount = 0;                                  // 34
    const u8 (*EdgeVertices)[2] = nullptr;              // 38
    const NxVec3* EdgeNormals = nullptr;                // 3c
};

// one block of the user allocator, set to zero.
template<class T>
class HullBuffer
{
public:
    HullBuffer() = default;
    HullBuffer(const HullBuffer&) = delete;
    HullBuffer& operator=(const HullBuffer&) = delete;
    ~HullBuffer() { Free(); }

    T* Allocate(u32 count)
    {
        Free();
        Data = static_cast<T*>(GNxAllocator->malloc(count * sizeof(T), 0));
        std::memset(static_cast<void*>(Data), 0, count * sizeof(T));
        return Data;
    }

private:
    void Free()
    {
        if (Data)
            GNxAllocator->free(Data);
        Data = nullptr;
    }

    T* Data = nullptr;
};

// 8205a2cc, with the plain hull 8205a408 as its base on the console.
class LoadedConvexHull final : public ConvexHullData
{
public:
    // the faces of an edge, as a part of EdgePolygons.
    struct EdgeFaces
    {
        u16 Count = 0;
        u16 TotalCount = 0;
        u32 Offset = 0;
    };

    bool Load(const NxStream& stream);
    u32 GetUsedBytes() const { return ConvexHullData::GetUsedBytes() + GetNeighbourBytes(); }  // 8293a210

    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0); }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }

    const EdgeFaces* Edges = nullptr;                   // 40
    const u8* EdgePolygons = nullptr;                   // 44
    PxcHullNeighbours Neighbours;                       // 6c

private:
    bool LoadHull(const NxStream& stream);
    bool LoadNeighbours(const NxStream& stream);
    // 8293bed0
    u32 GetNeighbourBytes() const
    {
        return (Neighbours.Ranges ? NeighbourVertexCount * sizeof(PxcHullNeighbours::Range) : 0) + (Neighbours.Vertices ? NeighbourCount : 0);
    }

    u32 NeighbourVertexCount = 0, NeighbourCount = 0;   // 00 and 04 of the neighbours
    HullBuffer<NxVec3> VertexData, NormalData, EdgeNormalData;
    HullBuffer<u32> TriangleData;
    HullBuffer<PxcPolygon> PolygonData;
    HullBuffer<u8> CornerData, EdgePolygonData, NeighbourData;
    HullBuffer<u16> PolygonEdgeData;
    HullBuffer<u8[2]> EdgeVertexData;
    HullBuffer<EdgeFaces> EdgeFaceData;
    HullBuffer<PxcHullNeighbours::Range> NeighbourRanges;
};

// 8205a36c: the furthest vertices by direction, for hulls with many vertices.
class ConvexSupportMap final
{
public:
    bool Load(const NxStream& stream);

    static void* operator new(size_t size) { return GNxAllocator->malloc(size, 0); }
    static void operator delete(void* memory) { GNxAllocator->free(memory); }

    PxcHullCubeMap Map;                                 // 0c

private:
    HullBuffer<u8> Furthest, Nearest;
};
