#include "HeightFieldShapeSim.h"
#include "Body.h"
#include "Scene.h"

#include <cmath>

namespace
{
const char ShapeFile[] = NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\HeightFieldShape.cpp");

constexpr NxReal SCALE_EPSILON = 1.19e-07f;

NxReal Invert(NxReal scale) { return std::fabs(scale) <= SCALE_EPSILON ? NX_MAX_REAL : 1.0f / scale; }
bool IsSame(NxReal a, NxReal b) { return std::fabs(a - b) < SCALE_EPSILON; }
}

// 829caa08
HeightFieldShapeSim::HeightFieldShapeSim(const HeightFieldCoreDesc& desc, Scene* scene, u32 id)
    : SingleShapeSim(desc, scene, id), HeightScale(desc.heightScale), RowScale(desc.rowScale), ColumnScale(desc.columnScale),
      MaterialHighBits(desc.materialIndexHighBits), HoleMaterial(desc.holeMaterial), MeshFlags(desc.meshFlags)
{
    Type = NX_SHAPE_HEIGHTFIELD;
    SetHeightField(static_cast<SimHeightField*>(desc.heightField));
    InverseHeightScale = HeightScale <= SCALE_EPSILON ? NX_MAX_REAL : 1.0f / HeightScale;
    InverseRowScale = Invert(RowScale);
    InverseColumnScale = Invert(ColumnScale);

    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_HEIGHT_FIELD;
    shape.rows = Field->GetNbRows();
    shape.columns = Field->GetNbColumns();
    shape.sampleStride = Field->SampleStride;
    shape.samples = Field->GetCells();
    shape.rowScale = RowScale;
    shape.columnScale = ColumnScale;
    shape.heightScale = HeightScale;
    shape.verticalExtent = Field->VerticalExtent;
    if (Field->Flags & SimHeightField::NO_BOUNDARY_EDGES)
        shape.heightFieldFlags |= PXD_HEIGHT_FIELD_NO_BOUNDARY_EDGES;
    if (desc.meshFlags & 1)
        shape.heightFieldFlags |= PXD_HEIGHT_FIELD_SMOOTH_SPHERE;
    shape.holeMaterial = HoleMaterial;
    shape.convexEdgeThreshold = Field->ConvexEdgeThreshold;
    CreateLowLevel(shape);
}

// 829c81d0
void HeightFieldShapeSim::SetHeightField(SimHeightField* field)
{
    Field = field;
    OwnerScene->ReserveShapes(field->GetNbRows() * field->GetNbColumns() * 2);
}

// 829c7e78
void HeightFieldShapeSim::SetMeshFlags(u32 flags)
{
    if (MeshFlags == flags)
        return;
    MeshFlags = flags;
    if (flags & ~1u)
        NxReportError(NXE_INVALID_PARAMETER, ShapeFile, 0xb4, nullptr,
                      "HeightFieldShape::setMeshFlags: The only allowed flag is NX_MESH_SMOOTH_SPHERE_COLLISIONS!");
    PxdShapeSetInt(PhysicalShape, PXD_SHAPE_HEIGHT_FIELD_FLAGS, MeshFlags);
}

// 829c7ef0
void HeightFieldShapeSim::SetHeightScale(NxReal scale)
{
    if (IsSame(HeightScale, scale))
        return;
    HeightScale = scale;
    InverseHeightScale = scale <= SCALE_EPSILON ? NX_MAX_REAL : 1.0f / scale;
    if (scale <= SCALE_EPSILON)
        NxReportError(NXE_INVALID_PARAMETER, ShapeFile, 0xc2, nullptr, "HeightFieldShape::setHeightScale: Height scale must be positive!");
    UpdateBodyBounds();
    PxdShapeSetFloat(PhysicalShape, PXD_SHAPE_HEIGHT_SCALE, HeightScale);
}

// 829c7fa0: the message names the wrong function on the console too.
void HeightFieldShapeSim::SetRowScale(NxReal scale)
{
    if (IsSame(RowScale, scale))
        return;
    RowScale = scale;
    InverseRowScale = Invert(scale);
    if (std::fabs(scale) <= SCALE_EPSILON)
        NxReportError(NXE_INVALID_PARAMETER, ShapeFile, 0xd6, nullptr, "HeightFieldShape::setColumnScale: Row scale must be non-zero!");
    UpdateBodyBounds();
    PxdShapeSetFloat(PhysicalShape, PXD_SHAPE_ROW_SCALE, RowScale);
}

// 829c8058
void HeightFieldShapeSim::SetColumnScale(NxReal scale)
{
    if (IsSame(ColumnScale, scale))
        return;
    ColumnScale = scale;
    InverseColumnScale = Invert(scale);
    if (std::fabs(scale) <= SCALE_EPSILON)
        NxReportError(NXE_INVALID_PARAMETER, ShapeFile, 0xea, nullptr, "HeightFieldShape::setColumnScale: Column scale must be non-zero!");
    UpdateBodyBounds();
    PxdShapeSetFloat(PhysicalShape, PXD_SHAPE_COLUMN_SCALE, ColumnScale);
}

// 829c8110
void HeightFieldShapeSim::SetMaterialIndexHighBits(u16 bits)
{
    MaterialHighBits = bits;
    if (bits & 0x7f)
        NxReportError(NXE_INVALID_PARAMETER, ShapeFile, 0xfa, nullptr,
                      "HeightFieldShape::setMaterialIndexHighBits: Only the upper nine bits may be set!");
}

// 829c8148
void HeightFieldShapeSim::SetHoleMaterial(u16 material)
{
    HoleMaterial = material;
    if (material & ~0x7f)
        NxReportError(NXE_INVALID_PARAMETER, ShapeFile, 0x102, nullptr,
                      "HeightFieldShape::setHoleMaterial: Only the lower seven bits may be set!");
    PxdShapeSetInt(PhysicalShape, PXD_SHAPE_HOLE_MATERIAL, HoleMaterial);
}

// 829ca358
bool HeightFieldShapeSim::IsShapePointOnHeightField(NxReal x, NxReal z) const
{
    const NxReal row = InverseRowScale * x, column = InverseColumnScale * z;
    return !(row < 0.0f) && !(column < 0.0f) && row < NxReal(Field->Rows - 1) && column < NxReal(Field->Columns - 1);
}

HeightFieldShapeSim::Cell HeightFieldShapeSim::GetCell(NxReal row, NxReal column) const
{
    row = row < 0.0f ? 0.0f : row;
    column = column < 0.0f ? 0.0f : column;
    u32 cellRow = row > 0.0f ? u32(row) : 0, cellColumn = column > 0.0f ? u32(column) : 0;
    NxReal inRow = row - NxReal(cellRow), inColumn = column - NxReal(cellColumn);
    if (cellRow > Field->Rows - 2)
    {
        cellRow = Field->Rows - 2;
        inRow = 1.0f;
    }
    if (cellColumn > Field->Columns - 2)
    {
        cellColumn = Field->Columns - 2;
        inColumn = 1.0f;
    }
    return {cellRow * Field->Columns + cellColumn, inRow, inColumn};
}

// 829c9280
u32 HeightFieldShapeSim::GetTriangleAtShapePoint(NxReal x, NxReal z) const
{
    if (!IsShapePointOnHeightField(x, z))
        return NO_TRIANGLE;
    const Cell cell = GetCell(InverseRowScale * x, InverseColumnScale * z);
    const HeightFieldSample& sample = Field->GetSample(cell.Index);
    const bool second = cell.IsInSecondTriangle(sample.IsCutFromFirstCorner());
    return sample.GetMaterial(second) == HoleMaterial ? NO_TRIANGLE : cell.Index * 2 + second;
}

// 829ca3e0
NxReal HeightFieldShapeSim::GetHeightAtShapePoint(NxReal x, NxReal z) const
{
    return IsShapePointOnHeightField(x, z) ? GetSurfaceHeight(x, z) : 0.0f;
}

NxReal HeightFieldShapeSim::GetSurfaceHeight(NxReal x, NxReal z) const
{
    const Cell cell = GetCell(InverseRowScale * x, InverseColumnScale * z);
    const u32 nextRow = cell.Index + Field->Columns;
    const bool cut = Field->GetSample(cell.Index).IsCutFromFirstCorner();
    const NxReal first = Field->GetSampleHeight(cell.Index), last = Field->GetSampleHeight(nextRow + 1);
    const NxReal inColumn = Field->GetSampleHeight(cell.Index + 1), inRow = Field->GetSampleHeight(nextRow);
    if (cell.IsInSecondTriangle(cut))
        return HeightScale * (cut ? (last - inColumn) * cell.Row + (inColumn - first) * cell.Column + first
                                  : (inRow - last) * (1.0f - cell.Column) + (inColumn - last) * (1.0f - cell.Row) + last);
    return HeightScale * (cut ? (last - inRow) * cell.Column + (inRow - first) * cell.Row + first
                              : (inColumn - first) * cell.Column + (inRow - first) * cell.Row + first);
}

// 829ca770
u16 HeightFieldShapeSim::GetMaterialAtShapePoint(NxReal x, NxReal z) const
{
    const u32 triangle = GetTriangleAtShapePoint(x, z);
    return triangle == NO_TRIANGLE ? 0xffff : Field->GetSample(triangle >> 1).GetMaterial(triangle & 1);
}

// 829d0528: on the line between the triangles the second one counts when the cell is cut from its first corner.
NxVec3 HeightFieldShapeSim::GetNormalAtShapePoint(NxReal x, NxReal z) const
{
    if (!IsShapePointOnHeightField(x, z))
        return {0.0f, 0.0f, 0.0f};
    const Cell cell = GetCell(InverseRowScale * x, InverseColumnScale * z);
    const u32 nextRow = cell.Index + Field->Columns;
    const bool cut = Field->GetSample(cell.Index).IsCutFromFirstCorner();
    const NxReal first = Field->GetSampleHeight(cell.Index), last = Field->GetSampleHeight(nextRow + 1);
    const NxReal inColumn = Field->GetSampleHeight(cell.Index + 1), inRow = Field->GetSampleHeight(nextRow);
    NxVec3 normal{0.0f, 1.0f, 0.0f};
    if (cut ? cell.Column >= cell.Row : cell.Row + cell.Column > 1.0f)
    {
        normal.x = -(last - inColumn);
        normal.z = cut ? -(inColumn - first) : -(last - inRow);
    }
    else
    {
        normal.x = -(inRow - first);
        normal.z = cut ? -(last - inRow) : -(inColumn - first);
    }
    if (Field->VerticalExtent > 0.0f)
        normal = {-normal.x, -1.0f, -normal.z};
    return {InverseRowScale * normal.x, InverseHeightScale * normal.y, InverseColumnScale * normal.z};
}

// 829c7d20: the vertical extent has no height scale.
void HeightFieldShapeSim::GetLocalBounds(NxBounds3& bounds)
{
    bounds.min.y = Field->MinHeight * HeightScale;
    bounds.max.y = Field->MaxHeight * HeightScale;
    if (Field->VerticalExtent > 0.0f)
        bounds.max.y = std::max(bounds.max.y, Field->VerticalExtent);
    else
        bounds.min.y = std::min(bounds.min.y, Field->VerticalExtent);
    const NxReal rows = NxReal(Field->Rows - 1) * RowScale, columns = NxReal(Field->Columns - 1) * ColumnScale;
    bounds.min.x = RowScale > 0.0f ? 0.0f : rows;
    bounds.max.x = RowScale > 0.0f ? rows : 0.0f;
    bounds.min.z = ColumnScale > 0.0f ? 0.0f : columns;
    bounds.max.z = ColumnScale > 0.0f ? columns : 0.0f;
}

// 829d0900
NxSphere HeightFieldShapeSim::GetLocalSphere() const
{
    NxBounds3 bounds;
    const_cast<HeightFieldShapeSim*>(this)->GetLocalBounds(bounds);
    const NxVec3 extents = (bounds.max - bounds.min) * 0.5f;
    return {bounds.min + extents, Length(extents)};
}

// 829cb0f8
void HeightFieldShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxMat34& pose = GetWorldPose();
    GetLocalBounds(bounds);
    const NxVec3 center = pose.Multiply((bounds.max + bounds.min) * 0.5f);
    const NxVec3 extents = RotatedExtents(pose.M, (bounds.max - bounds.min) * 0.5f);
    bounds = {center - extents, center + extents};
}

// 829cb4b8
void HeightFieldShapeSim::GetWorldSphere(NxSphere& sphere) const
{
    sphere = GetLocalSphere();
    sphere.center = GetWorldPose().Multiply(sphere.center);
}
