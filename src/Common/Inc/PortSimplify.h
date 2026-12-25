// port (vita): detail levels for meshes that ship with none. a mesh's triangles are thinned by collapsing edges onto
// vertices it already has, so the vertex data stays as it is and a level is only a shorter index list.
#pragma once

#include <cstdint>
#include <vector>

namespace port {

struct SimplifyMesh {
    const float* Positions = nullptr; // three floats a vertex
    uint32_t PositionStride = 12;     // bytes
    // what else must not shift: texture coordinates, normals, baked colours, each already scaled to the units of the
    // positions (a difference of 1 counts as much as moving a vertex by 1). null for none
    const float* Attributes = nullptr;
    uint32_t AttributeCount = 0; // floats a vertex, 8 at most
    uint32_t AttributeStride = 0; // bytes
    uint32_t VertexCount = 0;
    const uint32_t* Indices = nullptr;
    uint32_t IndexCount = 0;
    // vertices that share their place with another one (a seam) may be collapsed too: small cracks, for levels seen from afar
    bool FreeSeams = false;
};

// the triangles left when every collapse is done that costs no more than maxError (in the positions' units) and leaves no
// vertex of the mesh farther than maxError from the new faces. reached is the largest such distance, a bound (it adds up
// along chains of collapses). vertices on an open border, and those that share their place with another vertex (a seam), stay.
std::vector<uint32_t> Simplify(const SimplifyMesh& mesh, float maxError, float* reached = nullptr);
// the largest distance of a vertex the mesh uses from the faces of the triangle list given (what was thinned away, measured)
float SimplifyError(const SimplifyMesh& mesh, const std::vector<uint32_t>& triangles);
// thinned so that no vertex of the mesh lies farther than bound from the new faces, measured; the mesh as it is when that cannot be had
std::vector<uint32_t> SimplifyWithin(const SimplifyMesh& mesh, float bound, float* measured = nullptr);

}
