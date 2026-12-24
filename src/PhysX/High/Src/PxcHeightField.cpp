#include "PxcHeightField.h"
#include "PxcMath.h"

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

// 82a872a0
PxcHeightField::PxcHeightField(const PxcHeightFieldDesc& desc)
    : HeightScale(desc.HeightScale), RowScale(desc.RowScale), ColumnScale(desc.ColumnScale), HoleMaterial(static_cast<u16>(desc.HoleMaterial)),
      Rows(desc.Rows), Columns(desc.Columns), SampleStride(desc.SampleStride), Samples(desc.Samples), Thickness(desc.Thickness),
      ConvexEdgeThreshold(desc.ConvexEdgeThreshold), Flags(desc.Flags)
{
    InvHeightScale = HeightScale > ScaleEpsilon ? 1.0f / HeightScale : FLT_MAX;
    InvRowScale = std::fabs(RowScale) > ScaleEpsilon ? 1.0f / RowScale : FLT_MAX;
    InvColumnScale = std::fabs(ColumnScale) > ScaleEpsilon ? 1.0f / ColumnScale : FLT_MAX;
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

// 82a864d0
bool PxcHeightField::IsInside(float x, float z) const
{
    const float row = InvRowScale * x;
    const float column = InvColumnScale * z;
    return row >= 0.0f && column >= 0.0f && row < float(Rows - 1) && column < float(Columns - 1);
}

// 82a86ee8
PxcHeightField::Cell PxcHeightField::FindCell(float row, float column) const
{
    const auto split = [](float at, u32 count, u32& index, float& rest) {
        if (at < 0.0f)
            at = 0.0f;
        index = u32(at);
        rest = at - float(index);
        if (index > count - 2)
        {
            index = count - 2;
            rest = 1.0f;
        }
    };
    Cell cell;
    split(row, Rows, cell.Row, cell.U);
    split(column, Columns, cell.Column, cell.V);
    return cell;
}

// 82a8b3a0
float PxcHeightField::GetHeight(float row, float column) const
{
    const Cell cell = FindCell(row, column);
    const u32 sample = Columns * cell.Row + cell.Column;
    const float base = GetSampleHeight(sample), across = GetSampleHeight(sample + Columns + 1);
    const float nextRow = GetSampleHeight(sample + Columns), nextColumn = GetSampleHeight(sample + 1);
    if (IsFirstDiagonal(sample))
    {
        if (cell.V > cell.U)
            return (across - nextColumn) * cell.U + (nextColumn - base) * cell.V + base;
        return (across - nextRow) * cell.V + (nextRow - base) * cell.U + base;
    }
    if (cell.U + cell.V >= 1.0f)
        return (nextRow - across) * (1.0f - cell.V) + (nextColumn - across) * (1.0f - cell.U) + across;
    return (nextColumn - base) * cell.V + (nextRow - base) * cell.U + base;
}

// 82a871d0
u32 PxcHeightField::GetTriangle(float row, float column) const
{
    const Cell cell = FindCell(row, column);
    const u32 sample = Columns * cell.Row + cell.Column;
    const bool second = IsFirstDiagonal(sample) ? cell.V > cell.U : cell.U + cell.V > 1.0f;
    return sample * 2 + second;
}

// 82a88ce8
s32 PxcHeightField::GetTriangleAt(float x, float z) const
{
    if (!IsInside(x, z))
        return -1;
    const u32 triangle = GetTriangle(InvRowScale * x, InvColumnScale * z);
    return IsHole(triangle) ? -1 : s32(triangle);
}

// 82a8b5f8
PxcVec3 PxcHeightField::GetNormal(float row, float column) const
{
    const Cell cell = FindCell(row, column);
    const u32 sample = Columns * cell.Row + cell.Column;
    const float base = GetSampleHeight(sample), across = GetSampleHeight(sample + Columns + 1);
    const float nextRow = GetSampleHeight(sample + Columns), nextColumn = GetSampleHeight(sample + 1);
    PxcVec3 normal;
    if (IsFirstDiagonal(sample))
        normal = cell.V < cell.U ? PxcVec3{-(nextRow - base), 1.0f, -(across - nextRow)} : PxcVec3{-(across - nextColumn), 1.0f, -(nextColumn - base)};
    else
        normal = cell.U + cell.V > 1.0f ? PxcVec3{-(across - nextColumn), 1.0f, -(across - nextRow)} : PxcVec3{-(nextRow - base), 1.0f, -(nextColumn - base)};
    return Thickness > 0.0f ? PxcVec3{-normal.x, -normal.y, -normal.z} : normal;
}

// 82a8c190
PxcVec3 PxcHeightField::GetNormalAt(float x, float z) const
{
    const PxcVec3 normal = GetNormal(InvRowScale * x, InvColumnScale * z);
    return {normal.x * InvRowScale, normal.y * InvHeightScale, normal.z * InvColumnScale};
}

static s32 Clamp(s32 value, s32 last)
{
    if (last < value)
        return last;
    return value < 0 ? 0 : value;
}

// 82a8c220
s32 PxcHeightField::GetFirstRow(float row) const
{
    return Clamp(s32(std::floor(row)), s32(Rows) - 2);
}

// 82a8c290
s32 PxcHeightField::GetLastRow(float row) const
{
    return Clamp(s32(std::ceil(row)), s32(Rows) - 1);
}

// 82a8c300
s32 PxcHeightField::GetFirstColumn(float column) const
{
    return Clamp(s32(std::floor(column)), s32(Columns) - 2);
}

// 82a8c370
s32 PxcHeightField::GetLastColumn(float column) const
{
    return Clamp(s32(std::ceil(column)), s32(Columns) - 1);
}

// 82a86960
u32 PxcHeightField::GetEdgeTriangles(u32 edge, u32* triangles) const
{
    const u32 sample = edge / 3;
    const u32 row = sample / Columns;
    const u32 column = sample - row * Columns;
    u32 count = 0;
    switch (edge % 3)
    {
    case 0:
        if (column >= Columns - 1)
            break;
        if (row > 0)
            triangles[count++] = (sample - Columns) * 2 + (IsFirstDiagonal(sample - Columns) ? 0 : 1);
        if (row < Rows - 1)
            triangles[count++] = sample * 2 + (IsFirstDiagonal(sample) ? 1 : 0);
        break;
    case 1:
        if (row < Rows - 1 && column < Columns - 1)
        {
            triangles[count++] = sample * 2;
            triangles[count++] = sample * 2 + 1;
        }
        break;
    case 2:
        if (row >= Rows - 1)
            break;
        if (column > 0)
            triangles[count++] = (sample - 1) * 2 + 1;
        if (column < Columns - 1)
            triangles[count++] = sample * 2;
        break;
    }
    return count;
}

// 82a88d98
s32 PxcHeightField::GetEdgeTriangle(u32 edge) const
{
    u32 triangles[2];
    const u32 count = GetEdgeTriangles(edge, triangles);
    for (u32 i = 0; i < count; ++i)
    {
        if (!IsHole(triangles[i]))
            return s32(triangles[i]);
    }
    return -1;
}

// 82a88ea8: every other edge is enough, since each one looks at both of its sides.
s32 PxcHeightField::GetVertexTriangle(u32 vertex) const
{
    u32 edges[8];
    u32 count;
    GetVertexEdges(vertex, edges, count);
    for (u32 i = 0; i < count; i += 2)
    {
        const s32 triangle = GetEdgeTriangle(edges[i]);
        if (triangle != -1)
            return triangle;
    }
    return -1;
}

// 82a86fb0
void PxcHeightField::GetTriangleVertices(u32 triangle, u32* vertices) const
{
    const u32 sample = triangle >> 1;
    const bool second = (triangle & 1) != 0;
    if (IsFirstDiagonal(sample))
    {
        vertices[0] = second ? sample + 1 : sample + Columns;
        vertices[1] = second ? sample + Columns + 1 : sample;
        vertices[2] = second ? sample : sample + Columns + 1;
    }
    else
    {
        vertices[0] = second ? sample + Columns + 1 : sample;
        vertices[1] = second ? sample + Columns : sample + 1;
        vertices[2] = second ? sample + 1 : sample + Columns;
    }
}

// 82a87078
PxcVec3 PxcHeightField::GetTriangleNormal(u32 triangle) const
{
    u32 vertices[3];
    GetTriangleVertices(triangle, vertices);
    const float corner = GetSampleHeight(vertices[0]);
    const float toFirst = GetSampleHeight(vertices[1]) - corner, toSecond = GetSampleHeight(vertices[2]) - corner;
    const bool second = (triangle & 1) != 0;
    if (IsFirstDiagonal(triangle >> 1))
        return second ? PxcVec3{-toFirst, 1.0f, toSecond} : PxcVec3{toFirst, 1.0f, -toSecond};
    return second ? PxcVec3{toSecond, 1.0f, toFirst} : PxcVec3{-toSecond, 1.0f, -toFirst};
}

// 82a89b08
PxcVec3 PxcHeightField::GetVertexNormal(u32 vertex) const
{
    u32 edges[8];
    u32 count;
    GetVertexEdges(vertex, edges, count);
    PxcVec3 sum = {};
    u32 used = 0;
    for (u32 i = 0; i < count; ++i)
    {
        u32 triangles[2];
        for (u32 left = GetEdgeTriangles(edges[i], triangles); left-- > 0;)
        {
            if (IsHole(triangles[left]))
                continue;
            const PxcVec3 normal = GetTriangleNormal(triangles[left]);
            const float lengthSq = normal.x * normal.x + (normal.z * normal.z + normal.y * normal.y);
            if (lengthSq > 0.0f)
                sum = PxcAdd(PxcScale(normal, 1.0f / std::sqrt(lengthSq)), sum);
            ++used;
        }
    }
    const float inverse = 1.0f / float(used);
    return {InvRowScale * (inverse * sum.x), InvHeightScale * (inverse * sum.y), InvColumnScale * (inverse * sum.z)};
}

// 82a8a4e8
PxcVec3 PxcHeightField::GetSmoothNormalAt(float x, float z) const
{
    const Cell cell = FindCell(x / RowScale, z / ColumnScale);
    const u32 sample = Columns * cell.Row + cell.Column;
    // from + (first - from) * s + (second - first or from) * t.
    const auto blend = [](const PxcVec3& from, const PxcVec3& first, float s, const PxcVec3& second, const PxcVec3& base, float t) {
        return PxcAdd(PxcAdd(PxcScale(PxcSub(first, from), s), from), PxcScale(PxcSub(second, base), t));
    };
    if (IsFirstDiagonal(sample))
    {
        const PxcVec3 base = GetVertexNormal(sample);
        const PxcVec3 across = GetVertexNormal(sample + Columns + 1);
        const PxcVec3 middle = GetVertexNormal(cell.V > cell.U ? sample + 1 : sample + Columns);
        return cell.V > cell.U ? blend(base, middle, cell.V, across, middle, cell.U) : blend(base, middle, cell.U, across, middle, cell.V);
    }
    const PxcVec3 nextRow = GetVertexNormal(sample + Columns);
    const PxcVec3 nextColumn = GetVertexNormal(sample + 1);
    if (cell.U + cell.V >= 1.0f)
    {
        const PxcVec3 across = GetVertexNormal(sample + Columns + 1);
        return blend(across, nextRow, 1.0f - cell.V, nextColumn, across, 1.0f - cell.U);
    }
    const PxcVec3 base = GetVertexNormal(sample);
    return blend(base, nextColumn, cell.V, nextRow, base, cell.U);
}

PxcVec3 PxcHeightField::GetVertex(u32 vertex) const
{
    const u32 row = vertex / Columns;
    return {float(row) * RowScale, HeightScale * GetSampleHeight(vertex), float(vertex - row * Columns) * ColumnScale};
}

// 82a89758
bool PxcHeightField::ProjectOnTriangle(u32 triangle, const PxcVec3& point, PxcVec3& closest) const
{
    const bool second = (triangle & 1) != 0;
    const bool firstDiagonal = IsFirstDiagonal(triangle >> 1);
    u32 vertices[3];
    GetTriangleVertices(triangle, vertices);
    const u32 corner = vertices[0];
    // the neighbour along the row is the second vertex when the cell is cut the first way, else the third.
    const u32 alongRow = vertices[firstDiagonal ? 1 : 2];
    const u32 alongColumn = vertices[firstDiagonal ? 2 : 1];
    const float invRow = firstDiagonal != second ? -InvRowScale : InvRowScale;
    const float invColumn = second ? -InvColumnScale : InvColumnScale;
    const PxcVec3 origin = GetVertex(corner);
    const PxcVec3 delta = PxcSub(point, origin);
    const float slopeRow = -((HeightScale * GetSampleHeight(alongRow) - origin.y) * invRow);
    const float slopeColumn = -((HeightScale * GetSampleHeight(alongColumn) - origin.y) * invColumn);
    const float height = (delta.x * slopeRow + delta.z * slopeColumn + delta.y) / (slopeRow * slopeRow + slopeColumn * slopeColumn + 1.0f);
    const float z = delta.z - height * slopeColumn;
    const float x = delta.x - height * slopeRow;
    const float v = z * invColumn;
    const float u = x * invRow;
    if (!(v > 0.0f) || !(u > 0.0f) || !(u + v < 1.0f))
        return false;
    closest = {origin.x + x, delta.y - height + origin.y, origin.z + z};
    return true;
}

// 82a88f08
void PxcHeightField::GetEdgeLine(u32 edge, PxcVec3& origin, PxcVec3& direction) const
{
    const u32 sample = edge / 3;
    u32 from = sample, to = sample + 1;
    direction = {0.0f, 0.0f, ColumnScale};
    if (edge % 3 == 1)
    {
        const bool first = IsFirstDiagonal(sample);
        from = first ? sample : sample + 1;
        to = first ? sample + Columns + 1 : sample + Columns;
        direction = {RowScale, 0.0f, first ? ColumnScale : -ColumnScale};
    }
    else if (edge % 3 == 2)
    {
        to = sample + Columns;
        direction = {RowScale, 0.0f, 0.0f};
    }
    origin = GetVertex(from);
    direction.y = HeightScale * GetSampleHeight(to) - origin.y;
}

// 82a893e0
float PxcHeightField::GetClosestOnEdge(u32 edge, const PxcVec3& point, PxcVec3& closest) const
{
    PxcVec3 origin, direction;
    GetEdgeLine(edge, origin, direction);
    const float at = PxcDot(PxcSub(point, origin), direction) / PxcDot(direction, direction);
    closest = at < 0.0f ? origin : PxcAddScaled(origin, direction, at > 1.0f ? 1.0f : at);
    return at;
}

// 82a89d50
u32 PxcHeightField::GetClosestInCell(u32 row, u32 column, const PxcVec3& point, PxcVec3* points, s32* triangles, bool border) const
{
    const u32 sample = Columns * row + column;
    const bool lastRow = border && row == Rows - 2;
    const bool lastColumn = border && column == Columns - 2;
    u32 count = 0;
    const auto add = [&](s32 triangle, const PxcVec3& closest) {
        if (triangle == -1)
            return;
        points[count] = closest;
        if (triangles)
            triangles[count] = triangle;
        ++count;
    };

    PxcVec3 closest;
    // a face that was hit makes its own edges and corners needless.
    const bool hitFirst = !IsHole(sample * 2) && ProjectOnTriangle(sample * 2, point, closest);
    if (hitFirst)
        add(s32(sample * 2), closest);
    const bool hitSecond = !IsHole(sample * 2 + 1) && ProjectOnTriangle(sample * 2 + 1, point, closest);
    if (hitSecond)
        add(s32(sample * 2 + 1), closest);

    bool corner = border && !hitFirst;
    const bool rowEdge = border && !hitFirst;
    const bool nextRowCorner = lastRow && !hitFirst;
    const bool nextColumnCorner = lastColumn && !hitSecond;

    if (corner || border || nextColumnCorner)
    {
        const float at = GetClosestOnEdge(sample * 3, point, closest);
        if (at <= 0.0f)
        {
            if (corner)
                add(GetVertexTriangle(sample), closest);
            corner = false;
        }
        else if (at < 1.0f)
        {
            if (border)
                add(GetEdgeTriangle(sample * 3), closest);
        }
        else if (nextColumnCorner)
            add(GetVertexTriangle(sample + 1), closest);
    }
    if (corner || rowEdge || nextRowCorner)
    {
        const float at = GetClosestOnEdge(sample * 3 + 2, point, closest);
        if (at <= 0.0f)
        {
            if (corner)
                add(GetVertexTriangle(sample), closest);
        }
        else if (at < 1.0f)
        {
            if (rowEdge)
                add(GetEdgeTriangle(sample * 3 + 2), closest);
        }
        else if (nextRowCorner)
            add(GetVertexTriangle(sample + Columns), closest);
    }
    const auto addInside = [&](u32 edge) {
        const float at = GetClosestOnEdge(edge, point, closest);
        if (at > 0.0f && at < 1.0f)
            add(GetEdgeTriangle(edge), closest);
    };
    if (lastRow)
        addInside((sample + Columns) * 3);
    if (lastColumn && !hitSecond)
        addInside((sample + 1) * 3 + 2);
    if (lastRow && lastColumn && !hitSecond)
        add(GetVertexTriangle(sample + Columns + 1), GetVertex(sample + Columns + 1));
    if (border && !hitFirst && !hitSecond)
        addInside(sample * 3 + 1);
    return count;
}

// 82a86788
bool PxcHeightField::IsConvexVertex(u32 vertex) const
{
    const u32 row = vertex / Columns;
    const u32 column = vertex - row * Columns;
    const float twice = GetSampleHeight(vertex) * 2.0f;
    const bool hasRows = row > 0 && row < Rows - 1;
    const bool hasColumns = column > 0 && column < Columns - 1;
    if (!hasRows && !hasColumns)
        return true;
    const float alongRows = hasRows ? twice - GetSampleHeight(vertex - Columns) - GetSampleHeight(vertex + Columns) : 0.0f;
    const float alongColumns = hasColumns ? twice - GetSampleHeight(vertex - 1) - GetSampleHeight(vertex + 1) : 0.0f;
    // a saddle does not count.
    if ((alongRows > 0.0f && alongColumns < 0.0f) || (alongRows < 0.0f && alongColumns > 0.0f))
        return false;
    const float bend = alongColumns + alongRows;
    return Thickness > 0.0f ? bend < -ConvexEdgeThreshold : bend > ConvexEdgeThreshold;
}

// 82a88a80
bool PxcHeightField::IsCollisionVertex(u32 vertex) const
{
    if (Flags & PXC_HF_NO_BOUNDARY_EDGES)
    {
        // divides by the rows where the columns are meant, as the original does. only right for square fields.
        const u32 row = vertex / Rows;
        const u32 column = vertex - row * Rows;
        if (row < 1 || column < 1 || row > Rows - 2 || column > Columns - 2)
            return false;
    }
    u32 edges[8];
    u32 count;
    GetVertexEdges(vertex, edges, count);
    bool solid = false;
    for (u32 i = 0; i < count; ++i)
    {
        u32 triangles[2];
        const u32 sides = GetEdgeTriangles(edges[i], triangles);
        const bool first = !IsHole(triangles[0]);
        const bool second = sides > 1 && !IsHole(triangles[1]);
        // an edge with one side is where the surface ends.
        if (first != second)
            return true;
        solid |= first;
    }
    return solid && IsConvexVertex(vertex);
}

// 82a86b00
bool PxcHeightField::IsConvexEdge(u32 edge) const
{
    const u32 sample = edge / 3;
    const u32 row = sample / Columns;
    const u32 column = sample - row * Columns;
    if (row > Rows - 2 || column > Columns - 2)
        return false;
    // the rise towards the edge on one side less the rise away from it on the other.
    float bend = 0.0f;
    switch (edge % 3)
    {
    case 0:
    {
        if (row < 1)
            return false;
        const u32 before = IsFirstDiagonal(sample - Columns) ? sample - Columns : sample - Columns + 1;
        const u32 after = IsFirstDiagonal(sample) ? sample + 1 : sample;
        bend = (GetSampleHeight(before + Columns) - GetSampleHeight(before)) - (GetSampleHeight(after + Columns) - GetSampleHeight(after));
        break;
    }
    case 1:
    {
        const float across = GetSampleHeight(sample) + GetSampleHeight(sample + Columns + 1);
        const float between = GetSampleHeight(sample + 1) + GetSampleHeight(sample + Columns);
        bend = IsFirstDiagonal(sample) ? across - between : between - across;
        break;
    }
    case 2:
    {
        if (column < 1)
            return false;
        const u32 before = IsFirstDiagonal(sample - 1) ? sample : sample + Columns;
        const u32 after = IsFirstDiagonal(sample) ? sample + Columns : sample;
        bend = (GetSampleHeight(before) - GetSampleHeight(before - 1)) - (GetSampleHeight(after + 1) - GetSampleHeight(after));
        break;
    }
    }
    return Thickness > 0.0f ? bend < -ConvexEdgeThreshold : bend > ConvexEdgeThreshold;
}

// 82a88928
bool PxcHeightField::IsCollisionEdge(u32 edge) const
{
    u32 triangles[2];
    if (GetEdgeTriangles(edge, triangles) <= 1)
        return !(Flags & PXC_HF_NO_BOUNDARY_EDGES) && !IsHole(triangles[0]);
    const bool first = !IsHole(triangles[0]);
    const bool second = !IsHole(triangles[1]);
    return first && second ? IsConvexEdge(edge) : first || second;
}

// removes the part of normal along side when it points that way.
static bool ClampSide(PxcVec3& normal, const PxcVec3& side)
{
    const float along = PxcDot(normal, side);
    if (!(along > 0.0f))
        return false;
    normal = PxcAddScaled(normal, side, -along * (1.0f / PxcDot(side, side)));
    return true;
}

// 82a877b0: when the second half of the cell before an edge along the rows is cut the other way, the original uses an edge vector it never set.
bool PxcHeightField::ClampToEdge(PxcVec3& normal, u32 edge) const
{
    PxcVec3 origin, direction;
    GetEdgeLine(edge, origin, direction);
    u32 ends[2] = {edge / 3, edge / 3 + 1};
    if (edge % 3 == 2)
        ends[1] = ends[0] + Columns;
    else if (edge % 3 == 1)
    {
        ends[1] = ends[0] + Columns + (IsFirstDiagonal(ends[0]) ? 1 : 0);
        if (!IsFirstDiagonal(ends[0]))
            ++ends[0];
    }
    bool changed = false;
    u32 triangles[2];
    const u32 count = GetEdgeTriangles(edge, triangles);
    for (u32 i = 0; i < count; ++i)
    {
        if (IsHole(triangles[i]))
            continue;
        u32 vertices[3];
        GetTriangleVertices(triangles[i], vertices);
        u32 opposite = vertices[0];
        for (const u32 vertex : vertices)
        {
            if (vertex != ends[0] && vertex != ends[1])
                opposite = vertex;
        }
        // from the edge into the face, at a right angle to the edge.
        PxcVec3 start = origin, along = direction;
        if (edge % 3 == 0 && triangles[i] == ends[0] * 2 + 1)
        {
            // the original takes the height of the sample in the next row for the end of this edge.
            start = GetVertex(ends[1]);
            along = {0.0f, HeightScale * GetSampleHeight(ends[0] + Columns) - start.y, -ColumnScale};
        }
        const PxcVec3 toOpposite = PxcSub(GetVertex(opposite), start);
        changed |= ClampSide(normal, PxcAddScaled(toOpposite, along, -PxcDot(toOpposite, along) * (1.0f / PxcDot(along, along))));
    }
    return changed;
}

// 82a88628
bool PxcHeightField::ClampToVertex(PxcVec3& normal, u32 vertex) const
{
    const u32 row = vertex / Columns;
    const u32 column = vertex - row * Columns;
    const float height = GetSampleHeight(vertex);
    const auto rise = [&](u32 other) { return (GetSampleHeight(other) - height) * HeightScale; };
    bool changed = false;
    if (row > 0)
        changed |= ClampSide(normal, {-RowScale, rise(vertex - Columns), 0.0f});
    if (row < Rows - 1)
        changed |= ClampSide(normal, {RowScale, rise(vertex + Columns), 0.0f});
    if (column > 0)
        changed |= ClampSide(normal, {0.0f, rise(vertex - 1), -ColumnScale});
    if (column < Columns - 1)
        changed |= ClampSide(normal, {0.0f, rise(vertex + 1), ColumnScale});
    return changed;
}

// 82a873e8
void PxcHeightField::UpdateHeights()
{
    LowestSample = FLT_MAX;
    HighestSample = -FLT_MAX;
    for (u32 i = 0; i < Rows * Columns; ++i)
    {
        const float height = *reinterpret_cast<const s16*>(static_cast<const char*>(Samples) + i * SampleStride);
        if (height < LowestSample)
            LowestSample = height;
        if (height > HighestSample)
            HighestSample = height;
    }
    SamplesValid = true;
}

// 82a87480
void PxcHeightField::UpdateBounds()
{
    if (!SamplesValid)
        UpdateHeights();
    Min.y = LowestSample * HeightScale;
    Max.y = HighestSample * HeightScale;
    if (Thickness <= 0.0f && Min.y > Thickness)
        Min.y = Thickness;
    else if (Thickness > 0.0f && Max.y < Thickness)
        Max.y = Thickness;
    const float rows = float(Rows - 1) * RowScale, columns = float(Columns - 1) * ColumnScale;
    Min.x = RowScale > 0.0f ? 0.0f : rows;
    Max.x = RowScale > 0.0f ? rows : 0.0f;
    Min.z = ColumnScale > 0.0f ? 0.0f : columns;
    Max.z = ColumnScale > 0.0f ? columns : 0.0f;
    BoundsValid = true;
}

// 82a89a88
void PxcHeightField::GetBounds(PxcVec3& min, PxcVec3& max)
{
    if (!BoundsValid || !SamplesValid)
        UpdateBounds();
    min = Min;
    max = Max;
}
