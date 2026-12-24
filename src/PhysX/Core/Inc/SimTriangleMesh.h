// what the simulation reads of a triangle mesh. numbers are console offsets and slots.
#pragma once

#include "NpMeshes.h"
#include "OpcodeTopology.h"

namespace Opcode { class HybridModel; }

class InternalTriangleMesh;
class PenetrationMap;

class SimTriangleMesh : public CoreTriangleMesh
{
public:
    static constexpr u32 NO_AXIS = 0xff;
    static constexpr u32 AXIS_ABOVE = 8;

    virtual const InternalTriangleMesh& GetInternal() const = 0;            // 04: what the contact tests get
    virtual NxTriangleMesh* GetNxMesh() const = 0;                          // 38
    // the triangles of a page as the low level wants them, returns how many there are.
    virtual u32 GetPageData(u32 page, const void*& data) const = 0;         // 4c
    // made at the first request. there are no adjacency and no edges when the mesh is not manifold.
    virtual const Opcode::Adjacencies* GetAdjacency() = 0;
    virtual const Opcode::EdgeList* GetEdges() = 0;
    virtual const NxVec3* GetNormals() = 0;
    virtual PenetrationMap* GetPenetrationMap() const = 0;            // b4

    u32 VertexCount = 0;                                // 04
    u32 TriangleCount = 0;                              // 08
    const NxVec3* Vertices = nullptr;                   // 0c
    const u32* Triangles = nullptr;                     // 10: three corners each
    const Opcode::HybridModel* Model = nullptr;         // 30
    const u8* EdgeFlags = nullptr;                      // 2c: for each triangle, a bit for an edge that needs no contacts
    const u16* Materials = nullptr;                     // 4c
    const u32* FaceRemap = nullptr;                     // 50: the triangle numbers of the game
    NxBounds3 Bounds;                                   // 7c
    NxSphere Sphere;                                    // 94
    NxReal GeomEpsilon = 0.0f;                          // a4: for rays
    u32 HeightFieldSide = NO_AXIS;                      // a8: the axis, with AXIS_ABOVE when the solid is above the surface
    u32 HeightFieldAxis = NO_AXIS;                      // ac
};
