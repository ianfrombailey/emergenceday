// edges and neighbours of a triangle mesh.
#pragma once

#include "IceCore.h"
#include "NxFoundation.h"

namespace Opcode
{
struct Edge
{
    u32 Ref0;
    u32 Ref1;
};

// links to the edges 01, 12 and 20. marked bits belong to active edges.
struct EdgeTriangle
{
    static constexpr u32 ACTIVE_EDGE = 0x80000000;
    static constexpr u32 ACTIVE_VERTEX = 0x40000000;
    static constexpr u32 EDGE_MASK = 0x0fffffff;

    u32 Link[3];
};

struct EdgeDesc
{
    static constexpr u16 ACTIVE = 1;

    u16 Flags;
    u16 Count;
    u32 Offset; // of its first face in the faces by edge
};

struct EdgeListCreate
{
    u32 NbFaces = 0;
    const u32* DFaces = nullptr;
    const u16* WFaces = nullptr;
    bool FacesToEdges = false;
    bool EdgesToFaces = false;
    const NxVec3* Vertices = nullptr; // asks for active edges, which need both lists
    NxReal Epsilon = 0.1f;
};

class EdgeList : public NxAllocated
{
public:
    EdgeList() = default;
    EdgeList(const EdgeList&) = delete;
    EdgeList& operator=(const EdgeList&) = delete;
    ~EdgeList();

    bool Init(const EdgeListCreate& create);

    u32 GetNbEdges() const { return NbEdges; }
    const Edge* GetEdges() const { return Edges; }
    u32 GetNbFaces() const { return NbFaces; }
    const EdgeTriangle* GetEdgeTriangles() const { return EdgeFaces; }
    const EdgeDesc* GetEdgeToTriangles() const { return EdgeToTriangles; }
    const u32* GetFacesByEdges() const { return FacesByEdges; }

private:
    bool CreateFacesToEdges(u32 faceCount, const u32* dFaces, const u16* wFaces);
    bool CreateEdgesToFaces(u32 faceCount, const u32* dFaces, const u16* wFaces);
    // an edge is active on a border, and where two faces meet in a convex angle above epsilon.
    bool ComputeActiveEdges(u32 faceCount, const u32* dFaces, const u16* wFaces, const NxVec3* vertices, NxReal epsilon);

    u32 NbEdges = 0;
    Edge* Edges = nullptr;
    u32 NbFaces = 0;
    EdgeTriangle* EdgeFaces = nullptr;
    EdgeDesc* EdgeToTriangles = nullptr;
    u32* FacesByEdges = nullptr;
};

// links to the neighbours over the edges 01, 02 and 12, all bits set on a border.
struct AdjTriangle
{
    static constexpr u32 NO_NEIGHBOUR = 0xffffffff;
    static constexpr u32 ACTIVE_EDGE = 0x20000000;
    static constexpr u32 TRIANGLE_MASK = 0x1fffffff; // the top two bits are the neighbour's edge

    u32 Link[3];
};

struct AdjacenciesCreate
{
    u32 NbFaces = 0;
    const u32* DFaces = nullptr;
    const u16* WFaces = nullptr;
    const NxVec3* Vertices = nullptr; // asks for the marks of active edges
    NxReal Epsilon = 0.1f;
};

class Adjacencies
{
public:
    Adjacencies() = default;
    Adjacencies(const Adjacencies&) = delete;
    Adjacencies& operator=(const Adjacencies&) = delete;
    ~Adjacencies();

    // false for a mesh with more than two faces at an edge.
    bool Init(const AdjacenciesCreate& create);

    u32 NbFaces = 0;
    AdjTriangle* Faces = nullptr;
};
}
