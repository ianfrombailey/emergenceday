// vertices, triangles and what is derived from them: the part of a triangle mesh that the collision code reads.
#pragma once

#include "NxFoundation.h"
#include "OpcodeModel.h"
#include "OpcodeTopology.h"

class CustomArray;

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
