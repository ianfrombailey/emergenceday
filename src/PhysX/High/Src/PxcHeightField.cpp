#include "PxcHeightField.h"

#include <cfloat>
#include <cmath>

static void IgnoreError(int, const char*, const char*, const char*)
{
}

void (*PxcErrorHook)(int, const char*, const char*, const char*) = IgnoreError;

static const float ScaleEpsilon = 1.19e-07f;

static void InternalError(const char* message)
{
    PxcErrorHook(3, "Internal error: %s: \n", message, nullptr);
}

// 82a87398
void PxcHeightField::SetRows(u32 rows)
{
    Rows = rows;
    SamplesValid = false;
}

// 82a873a8
void PxcHeightField::SetColumns(u32 columns)
{
    Columns = columns;
    SamplesValid = false;
}

// 82a873b8
void PxcHeightField::SetSampleStride(u32 stride)
{
    SampleStride = stride;
}

// 82a873c0
void PxcHeightField::SetSamples(const void* samples)
{
    Samples = samples;
    SamplesValid = false;
}

// 82a873d0
void PxcHeightField::SetThickness(float thickness)
{
    Thickness = thickness;
    BoundsValid = false;
}

// 82a873e0
void PxcHeightField::SetConvexEdgeThreshold(float threshold)
{
    ConvexEdgeThreshold = threshold;
}

// 82a875c0
void PxcHeightField::SetFlags(u32 flags)
{
    Flags = flags;
    if (flags & ~(PXC_HF_SMOOTH_SPHERE_COLLISIONS | PXC_HF_NO_BOUNDARY_EDGES))
        InternalError("PxcHeightField::setFlags: The only allowed flags are PX_MESH_SMOOTH_SPHERE_COLLISIONS and PX_HF_NO_BOUNDARY_EDGES!");
}

// 82a875f0
void PxcHeightField::SetHeightScale(float scale)
{
    HeightScale = scale;
    InvHeightScale = scale > ScaleEpsilon ? 1.0f / scale : FLT_MAX;
    if (!(scale > ScaleEpsilon))
        InternalError("PxcHeightField::setHeightScale: Height scale must be positive!");
    BoundsValid = false;
}

// 82a87670: the message names setColumnScale in the original too.
void PxcHeightField::SetRowScale(float scale)
{
    RowScale = scale;
    InvRowScale = std::fabs(scale) > ScaleEpsilon ? 1.0f / scale : FLT_MAX;
    if (!(std::fabs(scale) > ScaleEpsilon))
        InternalError("PxcHeightField::setColumnScale: Row scale must be non-zero!");
    BoundsValid = false;
}

// 82a876f8
void PxcHeightField::SetColumnScale(float scale)
{
    ColumnScale = scale;
    InvColumnScale = std::fabs(scale) > ScaleEpsilon ? 1.0f / scale : FLT_MAX;
    if (!(std::fabs(scale) > ScaleEpsilon))
        InternalError("PxcHeightField::setColumnScale: Column scale must be non-zero!");
    BoundsValid = false;
}

// 82a87780
void PxcHeightField::SetHoleMaterial(u16 material)
{
    HoleMaterial = material;
    if ((material & 0x7f) != material)
        InternalError("PxcHeightField::setHoleMaterial: Only the lower seven bits may be set!");
}

// 82a86550
void PxcHeightField::GetVertexEdges(u32 vertex, u32* edges, u32& count) const
{
    const u32 row = vertex / Columns;
    const u32 column = vertex - row * Columns;
    count = 0;
    if (row > 0)
        edges[count++] = (vertex - Columns) * 3 + 2;
    if (column < Columns - 1)
    {
        if (row > 0 && !IsFirstDiagonal(vertex - Columns))
            edges[count++] = (vertex - Columns) * 3 + 1;
        edges[count++] = vertex * 3;
        if (row < Rows - 1 && IsFirstDiagonal(vertex))
            edges[count++] = vertex * 3 + 1;
    }
    if (row < Rows - 1)
        edges[count++] = vertex * 3 + 2;
    if (column > 0)
    {
        if (row < Rows - 1 && !IsFirstDiagonal(vertex - 1))
            edges[count++] = (vertex - 1) * 3 + 1;
        edges[count++] = (vertex - 1) * 3;
        if (row > 0 && IsFirstDiagonal(vertex - Columns - 1))
            edges[count++] = (vertex - Columns - 1) * 3 + 1;
    }
}
