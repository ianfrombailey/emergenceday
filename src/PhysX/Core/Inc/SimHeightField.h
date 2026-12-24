// what the simulation reads of a height field. numbers are console offsets and slots.
#pragma once

#include "NpMeshes.h"

// the start of a cell, the stride can be larger. the row runs along x, the column along z.
struct HeightFieldSample
{
    s16 Height;                                         // 00
    u8 FirstMaterial;                                   // 02: from bit 1. bit 0 is set when the cell is cut from this corner to the far one.
    u8 SecondMaterial;                                  // 03: from bit 1

    bool IsCutFromFirstCorner() const { return FirstMaterial & 1; }
    u16 GetMaterial(bool second) const { return (second ? SecondMaterial : FirstMaterial) >> 1; }
};

class SimHeightField : public HeightField
{
public:
    static constexpr u32 NO_BOUNDARY_EDGES = 1;

    virtual NxHeightField* GetNxHeightField() const = 0;    // 10

    const HeightFieldSample& GetSample(u32 index) const
    {
        return *reinterpret_cast<const HeightFieldSample*>(static_cast<const u8*>(Samples) + index * SampleStride);
    }
    NxReal GetSampleHeight(u32 index) const { return GetSample(index).Height; }
    bool IsCell(u32 index) const { return index / Columns < Rows - 1 && index % Columns < Columns - 1; }
    u16 GetTriangleMaterial(u32 triangle) const { return GetSample(triangle >> 1).GetMaterial(triangle & 1); }

    // the first vertex is the one with the right angle.
    void GetTriangleVertices(u32 triangle, u32 (&vertices)[3]) const;
    // an edge is three times its first vertex, plus 0 along the column, 1 for the diagonal and 2 along the row.
    void GetTriangleEdges(u32 triangle, u32 (&edges)[3]) const;
    void GetEdgeVertices(u32 edge, u32& start, u32& end) const;
    // gives the number of triangles, at most two.
    u32 GetEdgeTriangles(u32 edge, u32 (&triangles)[2]) const;
    // gives the number of edges, at most eight.
    u32 GetVertexEdges(u32 vertex, u32 (&edges)[8]) const;
    // seen from the empty side. an edge on the border is not convex.
    bool IsConvexEdge(u32 edge) const;
    // in samples, towards positive heights and not of unit length.
    NxVec3 GetTriangleNormal(u32 triangle) const;

    // on the surface at a place in samples, 0 outside of the field.
    NxReal GetHeight(NxReal row, NxReal column) const;

    u32 Rows = 0;                                       // 08
    u32 Columns = 0;                                    // 0c
    u32 SampleStride = 0;                               // 14
    const void* Samples = nullptr;                      // 18
    NxReal VerticalExtent = 0.0f;                       // 1c: the solid part ends here, above or below the surface
    NxReal ConvexEdgeThreshold = 0.0f;                  // 20
    u32 Flags = 0;                                      // 24
    NxReal MinHeight = 0.0f, MaxHeight = 0.0f;          // 28, 2c: of the samples
};
