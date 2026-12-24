// the small mesh inside a shape that the continuous collision tests against others. numbers are console offsets.
#pragma once

#include "NpCCDSkeleton.h"
#include "NxDebugRenderable.h"

#include "SkeletonVolume.h"

struct NxSimpleTriangleMesh;

struct SkeletonEdge
{
    static constexpr u32 VERTEX_MASK = 0xffffff;

    NxVec3 Normal;                                      // 00: away from the faces
    u32 Vertices[2];                                    // 0c
};

class SimCCDSkeleton final : public CCDSkeleton
{
public:
    SimCCDSkeleton() = default;
    SimCCDSkeleton(const SimCCDSkeleton&) = delete;
    SimCCDSkeleton& operator=(const SimCCDSkeleton&) = delete;
    ~SimCCDSkeleton() { Clear(); }

    NpCCDSkeleton* GetNpSkeleton() const override { return ApiSkeleton; }           // 08
    void DeleteThis() { delete this; }                  // 00
    // both give the number of bytes, 0 when the buffer is too small. the bytes have the order of the machine.
    u32 Save(void* buffer, u32 size) const;             // 0c
    u32 Load(const void* buffer, u32 size);             // 10
    u32 GetSaveSize() const { return MemorySize + HEADER_SIZE; }                    // 14: 829943b0

    bool Create(const NxSimpleTriangleMesh& mesh);
    void Visualize(NxDebugRenderable& renderable, const NxMat34& pose) const;

    u32 GetFaceCount() const { return u32(FacesEnd - Faces); }
    u32 GetEdgeCount() const { return u32(EdgesEnd - Edges); }
    u32 GetVertexCount() const { return u32(VerticesEnd - Vertices); }
    // adds the skeleton in the world.
    void AddTo(PlacedSkeletonVolume& volume, const NxMat34& pose) const;
    // adds the faces that look along the direction, given in the frame of the shape, and all vertices.
    void AddTo(MovingSkeletonVolume& volume, const NxMat34& pose, const NxVec3& localDirection, const NxVec3& direction);

    NpCCDSkeleton* ApiSkeleton = nullptr;

private:
    static constexpr u32 HEADER_SIZE = 8;

    void Clear();
    void Allocate(u32 size, u32 edgeOffset, u32 vertexOffset);
    // the vertex where the face starts to run along the edge.
    u32 GetStart(u32 edge) const { return Edges[edge & ~SkeletonFace::REVERSED].Vertices[edge >> 31] & SkeletonEdge::VERTEX_MASK; }

    u8* Memory = nullptr;                               // 04: the faces, then the edges and the vertices
    u32 MemorySize = 0;                                 // 08: the console keeps the end
    SkeletonFace* Faces = nullptr;                      // 0c
    SkeletonFace* FacesEnd = nullptr;                   // 10
    SkeletonEdge* Edges = nullptr;                      // 14
    SkeletonEdge* EdgesEnd = nullptr;                   // 18
    NxVec3* Vertices = nullptr;                         // 1c
    NxVec3* VerticesEnd = nullptr;                      // 20
    // the numbers of the vertices and edges in a moving volume, plus one.
    u32* VolumeNumbers = nullptr;                       // 24
    u32 VolumeNumbersSize = 0;                          // 28
};
