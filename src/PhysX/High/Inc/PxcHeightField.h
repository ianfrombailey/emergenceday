// height field of the low level library. most of the triangle queries are not written yet.
#pragma once

#include "PxcFoundation.h"

enum PxcHeightFieldFlags : u32
{
    PXC_HF_SMOOTH_SPHERE_COLLISIONS = 1,
    PXC_HF_NO_BOUNDARY_EDGES = 2,
};

// reports through the sdk's error stream (829aa1f0). type 1 is an invalid parameter, 3 an internal error, 4 unimplemented.
extern void (*PxcErrorHook)(int type, const char* format, const char* function, const char* message);

class PxcHeightField
{
public:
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

    u32 GetRows() const { return Rows; }
    u32 GetColumns() const { return Columns; }
    u32 GetSampleStride() const { return SampleStride; }
    const void* GetSamples() const { return Samples; }
    float GetHeightScale() const { return HeightScale; }
    float GetRowScale() const { return RowScale; }
    float GetColumnScale() const { return ColumnScale; }
    float GetThickness() const { return Thickness; }
    float GetConvexEdgeThreshold() const { return ConvexEdgeThreshold; }
    u32 GetFlags() const { return Flags; }
    u16 GetHoleMaterial() const { return HoleMaterial; }

private:
    // which way the cell of a sample is cut in two.
    bool IsFirstDiagonal(u32 sample) const { return (static_cast<const u8*>(Samples)[sample * SampleStride + 2] & 1) != 0; }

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
    bool BoundsValid = false;             // 4c
};
