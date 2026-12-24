#include "PxsContext.h"

#include <new>

void PxsShape::Touch()
{
    Stamp = Context->GetStamp();
}

void PxsShape::MarkChanged()
{
    Context->GetChangedShapes().Set(Index);
    Touch();
}

// 82a76cf0
void PxsShape::Initialize(const PxsShapeDesc& desc)
{
    Type = desc.Type;
    UserData = desc.UserData;
    Touch();
    switch (desc.Type)
    {
    case PXD_SHAPE_SPHERE:
        Extents.x = desc.Extents.x;
        break;
    case PXD_SHAPE_CAPSULE:
        Extents.x = desc.Extents.x;
        Extents.y = desc.Extents.y;
        break;
    case PXD_SHAPE_BOX:
        Extents = desc.Extents;
        break;
    case PXD_SHAPE_CONVEX:
    case PXD_SHAPE_MESH:
        Mesh = desc.Mesh;
        MeshFlag = desc.MeshFlag;
        break;
    case PXD_SHAPE_HEIGHTFIELD:
        HeightField = static_cast<PxcHeightField*>(PXC_ALLOC(sizeof(PxcHeightField)));
        if (HeightField)
            new (HeightField) PxcHeightField(desc.Field);
        break;
    default:
        break;
    }
}

// 82a76e00
void PxsShape::Release()
{
    if (Type == PXD_SHAPE_HEIGHTFIELD && HeightField)
    {
        HeightField->~PxcHeightField();
        PXC_FREE(HeightField);
        HeightField = nullptr;
    }
    Context->ReleaseShape(this);
}

// 82a76e78
PxdHandle PxsShape::GetHandle() const
{
    return PxdMakeHandle(Context->GetIndex(), PXD_HANDLE_SHAPE, Index);
}

// 82a76e98
void PxsShape::SetRadius(float radius)
{
    Extents.x = radius;
    MarkChanged();
}

// 82a76ef8
void PxsShape::SetHalfHeight(float halfHeight)
{
    Extents.y = halfHeight;
    MarkChanged();
}

// 82a76f58
void PxsShape::SetHalfExtents(const PxcVec3& extents)
{
    Extents = extents;
    MarkChanged();
}

// 82a76fd0
void PxsShape::SetMesh(const void* mesh)
{
    Mesh = mesh;
    MarkChanged();
}

// 82a774f8
void PxsShape::SetMeshFlag(u8 flag)
{
    MeshFlag = flag;
    Touch();
}

// 82a770f8
void PxsShape::SetRows(u32 rows)
{
    HeightField->SetRows(rows);
    MarkChanged();
}

// 82a77160
void PxsShape::SetColumns(u32 columns)
{
    HeightField->SetColumns(columns);
    MarkChanged();
}

// 82a771c8
void PxsShape::SetSampleStride(u32 stride)
{
    HeightField->SetSampleStride(stride);
    MarkChanged();
}

// 82a77230
void PxsShape::SetSamples(const void* samples)
{
    HeightField->SetSamples(samples);
    MarkChanged();
}

// 82a77298
void PxsShape::SetRowScale(float scale)
{
    HeightField->SetRowScale(scale);
    MarkChanged();
}

// 82a77300
void PxsShape::SetColumnScale(float scale)
{
    HeightField->SetColumnScale(scale);
    MarkChanged();
}

// 82a77368
void PxsShape::SetHeightScale(float scale)
{
    HeightField->SetHeightScale(scale);
    MarkChanged();
}

// 82a773d0
void PxsShape::SetThickness(float thickness)
{
    HeightField->SetThickness(thickness);
    MarkChanged();
}

// 82a77438
void PxsShape::SetHeightFieldFlags(u32 flags)
{
    HeightField->SetFlags(flags);
    Touch();
}

// 82a77478
void PxsShape::SetHoleMaterial(u32 material)
{
    HeightField->SetHoleMaterial(static_cast<u16>(material));
    Touch();
}

// 82a774b8
void PxsShape::SetConvexEdgeThreshold(float threshold)
{
    HeightField->SetConvexEdgeThreshold(threshold);
    Touch();
}
