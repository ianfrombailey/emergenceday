// height field of the low level library.
#pragma once

#include "PxcFoundation.h"

enum PxcHeightFieldFlags : u32
{
    PXC_HF_NO_BOUNDARY_EDGES = 1,
    PXC_HF_SMOOTH_SPHERE_COLLISIONS = 2,
};

// reports through the sdk's error stream (829aa1f0). type 1 is an invalid parameter, 3 an internal error, 4 unimplemented.
extern void (*PxcErrorHook)(int type, const char* format, const char* function, const char* message);

struct PxcHeightFieldDesc
{
    u32 Rows = 0;                      // 8
    u32 Columns = 0;                   // c
    u32 SampleStride = 0;              // 10
    const void* Samples = nullptr;     // 14
    float RowScale = 1.0f;             // 18
    float ColumnScale = 1.0f;          // 1c
    float HeightScale = 1.0f;          // 20
    float Thickness = 0.0f;            // 24
    u32 Flags = 0;                     // 28
    u32 HoleMaterial = 0;              // 2c
    float ConvexEdgeThreshold = 0.0f;  // 30
};

class PxcHeightField
{
public:
    PxcHeightField() = default;
    explicit PxcHeightField(const PxcHeightFieldDesc& desc);

    void SetRows(u32 rows);
    void SetColumns(u32 columns);
    void SetSampleStride(u32 stride);
    void SetSamples(const void* samples);
    void SetThickness(float thickness);
    void SetConvexEdgeThreshold(float threshold);
    void SetFlags(u32 flags);
    void SetHeightScale(float scale);
    void SetRowScale(float scale);
    void SetColumnScale(float scale);
    void SetHoleMaterial(u16 material);

    // the edges that meet in a vertex, at most 8. a sample owns three: 0 along the column, 1 its diagonal and 2 along the row.
    void GetVertexEdges(u32 vertex, u32* edges, u32& count) const;

    // the triangles on both sides of an edge, at most two and in rising order. returns how many.
    u32 GetEdgeTriangles(u32 edge, u32* triangles) const;
    // one triangle at an edge or a vertex that is not a hole, else -1.
    s32 GetEdgeTriangle(u32 edge) const;
    s32 GetVertexTriangle(u32 vertex) const;
    // the corner with the right angle comes first.
    void GetTriangleVertices(u32 triangle, u32* vertices) const;
    bool IsHole(u32 triangle) const { return GetMaterial(triangle) == HoleMaterial; }
    u8 GetMaterial(u32 triangle) const { return static_cast<const u8*>(Samples)[(triangle >> 1) * SampleStride + (triangle & 1 ? 3 : 2)] >> 1; }
    // in units of samples: x and z have to be divided by the scales of rows and columns, y by the height scale.
    PxcVec3 GetTriangleNormal(u32 triangle) const;
    PxcVec3 GetVertexNormal(u32 vertex) const;
    // the vertex normals blended over the triangle under a point.
    PxcVec3 GetSmoothNormalAt(float x, float z) const;

    // the point of a triangle straight below or above point along its normal. false when that is outside the triangle.
    bool ProjectOnTriangle(u32 triangle, const PxcVec3& point, PxcVec3& closest) const;
    void GetEdgeLine(u32 edge, PxcVec3& origin, PxcVec3& direction) const;
    // the closest point of an edge. returns where it is from 0 to 1, or a value outside that when it is an end.
    float GetClosestOnEdge(u32 edge, const PxcVec3& point, PxcVec3& closest) const;
    // candidates for the closest point within a cell, each with a triangle it belongs to. at most 12.
    // a cell answers for its first corner and the edges there, border also adds the outer edges of the last row and column.
    u32 GetClosestInCell(u32 row, u32 column, const PxcVec3& point, PxcVec3* points, s32* triangles, bool border) const;
    PxcVec3 GetVertex(u32 vertex) const;
    // whether the surface bulges out at a vertex by more than the threshold.
    bool IsConvexVertex(u32 vertex) const;
    // false for vertices nothing can rest on: inside a flat or hollow part, in a hole, or at the border when that is left out.
    bool IsCollisionVertex(u32 vertex) const;
    bool IsConvexEdge(u32 edge) const;
    bool IsCollisionEdge(u32 edge) const;
    // takes out of a direction what leans over one of the faces next to an edge, or over an edge that meets in a vertex. false when nothing did.
    bool ClampToEdge(PxcVec3& normal, u32 edge) const;
    bool ClampToVertex(PxcVec3& normal, u32 vertex) const;
    // which way the cell of a sample is cut in two: from the sample to the one across, or between its two neighbours.
    bool IsFirstDiagonal(u32 sample) const { return (static_cast<const u8*>(Samples)[sample * SampleStride + 2] & 1) != 0; }
    // without the height scale.
    float GetSampleHeight(u32 sample) const { return *reinterpret_cast<const s16*>(static_cast<const u8*>(Samples) + sample * SampleStride); }

    // x runs along the rows and z along the columns, both in units of the shape.
    bool IsInside(float x, float z) const;
    // the triangle under a point: twice the sample, plus one for the second half of the cell. -1 outside and over a hole.
    s32 GetTriangleAt(float x, float z) const;
    // not normalized. it points down when the field has a thickness.
    PxcVec3 GetNormalAt(float x, float z) const;
    // in units of samples, without the height scale.
    float GetHeight(float row, float column) const;
    u32 GetTriangle(float row, float column) const;
    PxcVec3 GetNormal(float row, float column) const;
    // the range of cells for an interval of rows or columns, the end is not part of it.
    s32 GetFirstRow(float row) const;
    s32 GetLastRow(float row) const;
    s32 GetFirstColumn(float column) const;
    s32 GetLastColumn(float column) const;

    u32 GetRows() const { return Rows; }
    u32 GetColumns() const { return Columns; }
    u32 GetSampleStride() const { return SampleStride; }
    const void* GetSamples() const { return Samples; }
    float GetHeightScale() const { return HeightScale; }
    float GetRowScale() const { return RowScale; }
    float GetColumnScale() const { return ColumnScale; }
    float GetInvRowScale() const { return InvRowScale; }
    float GetInvColumnScale() const { return InvColumnScale; }
    float GetThickness() const { return Thickness; }
    float GetConvexEdgeThreshold() const { return ConvexEdgeThreshold; }
    u32 GetFlags() const { return Flags; }
    u16 GetHoleMaterial() const { return HoleMaterial; }

    // the local bounds, brought up to date first.
    void GetBounds(PxcVec3& min, PxcVec3& max);

private:
    void UpdateHeights();
    void UpdateBounds();

    struct Cell
    {
        u32 Row;
        u32 Column;
        float U;  // along the row
        float V;  // along the column
    };

    Cell FindCell(float row, float column) const;

    float HeightScale = 1.0f;             // 4
    float RowScale = 1.0f;                // 8
    float ColumnScale = 1.0f;             // c
    u16 HoleMaterial = 0;                 // 12
    float InvRowScale = 1.0f;             // 14
    float InvColumnScale = 1.0f;          // 18
    float InvHeightScale = 1.0f;          // 1c
    u32 Rows = 0;                         // 20
    u32 Columns = 0;                      // 24
    u32 SampleStride = 0;                 // 2c
    const void* Samples = nullptr;        // 30
    float Thickness = 0.0f;               // 34
    float ConvexEdgeThreshold = 0.0f;     // 38
    u32 Flags = 0;                        // 3c
    bool SamplesValid = false;            // 40
    float LowestSample = 0.0f;            // 44
    float HighestSample = 0.0f;           // 48
    bool BoundsValid = false;             // 4c
    PxcVec3 Min = {};                     // 50
    PxcVec3 Max = {};                     // 5c
};
