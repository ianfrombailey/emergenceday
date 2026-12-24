// the skeletons of the two shapes in one continuous collision test, in the world. numbers are console offsets.
#pragma once

#include "NxFoundation.h"
#include "NxMath.h"

#include <cmath>

struct SkeletonFace
{
    static constexpr u32 REVERSED = 0x80000000;         // the face runs from the second vertex of the edge to the first

    NxVec3 Normal;                                      // 00
    NxReal D;                                           // 0c
    u32 Edges[3];                                       // 10
};

// a line through two points: its direction and the moment around the origin, in the order of the console.
struct SkeletonLine
{
    // through a point along a direction.
    static SkeletonLine Along(const NxVec3& p, const NxVec3& d)
    {
        return {d.x, d.y, d.y * p.x - d.x * p.y, d.z, d.z * p.x - d.x * p.z, d.z * p.y - d.y * p.z};
    }
    static SkeletonLine Between(const NxVec3& p, const NxVec3& q)
    {
        return {q.x - p.x, q.y - p.y, p.x * q.y - p.y * q.x, q.z - p.z, q.z * p.x - p.z * q.x, q.z * p.y - p.z * q.y};
    }
    // zero when the lines meet, the sign tells on which side the other one passes.
    NxReal GetSide(const SkeletonLine& o) const
    {
        return DirectionX * o.MomentX + DirectionZ * o.MomentZ + o.DirectionX * MomentX + o.DirectionZ * MomentZ
            - DirectionY * o.MomentY - o.DirectionY * MomentY;
    }

    NxReal DirectionX, DirectionY;                      // 00
    NxReal MomentZ;                                     // 08
    NxReal DirectionZ;                                  // 0c
    NxReal MomentY;                                     // 10: with the sign turned
    NxReal MomentX;                                     // 14
};

// of the shape that stands still.
struct PlacedEdge
{
    u32 Vertices[2];                                    // 00
    SkeletonLine Line;                                  // 08
    NxVec3 Normal;                                      // 20: in the frame of the shape
    u32 IsUsed;                                         // 2c
};

struct PlacedVertex
{
    NxVec3 Position;                                    // 00
    u32 IsUsed;                                         // 0c
};

// of the shape that moves.
struct MovingEdge
{
    SkeletonLine Line;                                  // 00
    // the moments of the line a little outside of the shape.
    NxReal OuterMomentZ, OuterMomentY, OuterMomentX;    // 18
    u32 Vertices[2];                                    // 24
};

struct MovingVertex
{
    SkeletonLine Path;                                  // 00
    NxVec3 Position;                                    // 18
};

// the shapes write behind each other into the one buffer, Reserve makes the room before.
template<class Edge, class Vertex>
class SkeletonVolume
{
public:
    static constexpr int VOLUME_MEMORY = 0xf7;

    SkeletonVolume() = default;
    SkeletonVolume(const SkeletonVolume&) = delete;
    SkeletonVolume& operator=(const SkeletonVolume&) = delete;
    ~SkeletonVolume()
    {
        if (Memory)
            GNxAllocator->free(Memory);
    }

    // the volume is empty after it.
    void Reserve(u32 faceCount, u32 edgeCount, u32 vertexCount)
    {
        const size_t edgeOffset = faceCount * sizeof(SkeletonFace);
        const size_t vertexOffset = edgeOffset + edgeCount * sizeof(Edge);
        const size_t size = vertexOffset + vertexCount * sizeof(Vertex);
        if (MemorySize < size)
        {
            if (Memory)
                GNxAllocator->free(Memory);
            Memory = static_cast<u8*>(GNxAllocator->malloc(size, VOLUME_MEMORY));
            MemorySize = size;
        }
        Faces = FacesEnd = reinterpret_cast<SkeletonFace*>(Memory);
        Edges = EdgesEnd = reinterpret_cast<Edge*>(Memory + edgeOffset);
        Vertices = VerticesEnd = reinterpret_cast<Vertex*>(Memory + vertexOffset);
    }

    u32 GetFaceCount() const { return u32(FacesEnd - Faces); }
    u32 GetEdgeCount() const { return u32(EdgesEnd - Edges); }
    u32 GetVertexCount() const { return u32(VerticesEnd - Vertices); }
    // the vertex where the face starts to run along the edge.
    u32 GetStart(u32 edge) const { return Edges[edge & ~SkeletonFace::REVERSED].Vertices[edge >> 31]; }

    u8* Memory = nullptr;                               // 00
    size_t MemorySize = 0;                              // 04: the console keeps the end
    SkeletonFace* Faces = nullptr;                      // 08
    SkeletonFace* FacesEnd = nullptr;                   // 0c: the console has a second copy at 28
    Edge* Edges = nullptr;                              // 10
    Edge* EdgesEnd = nullptr;                           // 14
    Vertex* Vertices = nullptr;                         // 18
    Vertex* VerticesEnd = nullptr;                      // 1c
};

using PlacedSkeletonVolume = SkeletonVolume<PlacedEdge, PlacedVertex>;
using MovingSkeletonVolume = SkeletonVolume<MovingEdge, MovingVertex>;

// from three corners, D is on the side of the first one.
void SetPlane(SkeletonFace& face, const NxVec3& a, const NxVec3& b, const NxVec3& c);
// the line passes inside of the three edges of the face.
template<class Volume>
bool PassesThroughFace(const Volume& volume, const SkeletonFace& face, const SkeletonLine& path)
{
    for (const u32 edge : face.Edges)
    {
        const bool isReversed = (edge & SkeletonFace::REVERSED) != 0;
        if (std::signbit(path.GetSide(volume.Edges[edge & ~SkeletonFace::REVERSED].Line)) == isReversed)
            return false;
    }
    return true;
}

class NxDebugRenderable;
void VisualizeSkeletonVolume(const PlacedSkeletonVolume& volume, NxDebugRenderable& renderable);
