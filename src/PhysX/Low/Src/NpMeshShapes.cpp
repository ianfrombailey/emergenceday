// the api shapes that stand on a mesh: convex, triangle mesh and height field.
#include "NpShapes.h"

#include "NxWriteBuffer.h"

#include <cmath>
#include <cstring>

#if defined(EDAY_CENSUS)
bool WasConvexMeshReleased(const void* mesh); // NxQuickLoad.cpp
#endif

// 8299e358: the mesh counts the shapes that use it. the core may have become another type.
NpConvexShape::~NpConvexShape()
{
#if defined(EDAY_CENSUS)
    if (Core && Core->GetType() == NX_SHAPE_CONVEX && WasConvexMeshReleased(GetCore()->GetMesh()))
        return;
#endif
    if (Core && Core->GetType() == NX_SHAPE_CONVEX)
        --static_cast<NpConvexMesh*>(GetCore()->GetNxMesh())->UseCount;
}

// 8299e778
bool NpConvexShape::AddInertia(NxInertiaTensor& inertia) const
{
    NxInertiaTensor mesh = GetCore()->GetMesh()->GetMassInformation();
    mesh.Transform(getLocalPose());
    inertia.Add(mesh);
    return true;
}

// 8299e558
bool NpConvexShape::LoadFromDesc(const NxConvexShapeDesc& desc)
{
    LoadShared(desc);
    GNxRemoteDebugger->addChild(Base(), GetCore()->GetNxMesh(), NX_DBG_EVENTMASK_OBJECTS);
    return true;
}

// 8299e468
void NpConvexShape::saveToDesc(NxConvexShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        desc.meshData = GetCore()->GetNxMesh();
        desc.meshFlags = GetCore()->GetMeshFlags();
        SaveShared(desc);
    }, 47);
}

// 8299d1b8
NpTriangleMeshShape::~NpTriangleMeshShape()
{
    if (Core)
        --static_cast<NpTriangleMesh*>(GetCore()->GetNxMesh())->UseCount;
}

// 8299d6d0
bool NpTriangleMeshShape::AddInertia(NxInertiaTensor& inertia) const
{
    NxInertiaTensor mesh = GetCore()->GetMesh()->GetMassInformation();
    mesh.Transform(getLocalPose());
    inertia.Add(mesh);
    return true;
}

// 8299d3b8
bool NpTriangleMeshShape::LoadFromDesc(const NxTriangleMeshShapeDesc& desc)
{
    LoadShared(desc);
    GNxRemoteDebugger->addChild(Base(), GetCore()->GetNxMesh(), NX_DBG_EVENTMASK_OBJECTS);
    return true;
}

// 8299d2c8: the paging mode is not saved.
void NpTriangleMeshShape::saveToDesc(NxTriangleMeshShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        desc.meshData = GetCore()->GetNxMesh();
        desc.meshFlags = GetCore()->GetMeshFlags();
        SaveShared(desc);
    }, 59);
}

// 8299d480
void NpTriangleMeshShape::unmapPageInstance(u32 page)
{
    Locked("unmapPageInstance", [&] { GetCore()->UnmapPageInstance(page); }, 133);
}

// 8299b508
NpHeightFieldShape::~NpHeightFieldShape()
{
    if (Core)
        --static_cast<NpHeightField*>(GetCore()->GetHeightField())->UseCount;
}

// 8299c2f8: a box around the field. as on the console the position of the shape counts twice, and the box replaces
// what the other shapes have added before.
bool NpHeightFieldShape::AddInertia(NxInertiaTensor& inertia) const
{
    const NxReal x = static_cast<NxReal>(GetCore()->GetHeightField()->getNbRows()) * GetCore()->GetRowScale() * 0.5f;
    const NxReal z =
        static_cast<NxReal>(GetCore()->GetHeightField()->getNbColumns()) * GetCore()->GetColumnScale() * 0.5f;
    NxMat34 pose = getLocalPose();
    pose.t = pose.M.Multiply(NxVec3(x, 0.0f, z)) + pose.t + pose.t;
    inertia.SetBox(NxVec3(std::fabs(x), GetCore()->GetHeightScale() * 32767.5f, std::fabs(z)), &pose);
    return true;
}

// 8299bf60: sends the two triangles of every cell to a connected debugger, holes are left out.
bool NpHeightFieldShape::LoadFromDesc(const NxHeightFieldShapeDesc& desc)
{
    LoadShared(desc);
    GNxRemoteDebugger->addChild(Base(), GetCore()->GetHeightField(), NX_DBG_EVENTMASK_OBJECTS);
    if (!GNxRemoteDebugger->isConnected())
        return true;

    NxWriteBuffer buffer;
    buffer.StoreDword(0);
    const NxHeightField& field = *GetCore()->GetHeightField();
    const u32 rows = field.getNbRows();
    const u32 columns = field.getNbColumns();
    u32 count = 0;
    for (u32 row = 0; row + 1 < rows; ++row)
    {
        for (u32 column = 0; column + 1 < columns; ++column)
        {
            const u32 cell = (row * columns + column) * 2;
            for (u32 index = cell; index < cell + 2; ++index)
            {
                NxTriangle triangle;
                if (!getTriangle(triangle, nullptr, nullptr, index, false, false))
                    continue;
                for (const NxVec3& vertex : triangle.verts)
                    buffer.StoreVec3(vertex);
                ++count;
            }
        }
    }
    const u32 size = count * 9 * 4 + 4;
    std::memcpy(buffer.GetData(), &size, sizeof(size));
    GNxRemoteDebugger->writeParameterBlock(buffer.GetData(), Base(), true, "Triangle data", NX_DBG_EVENTMASK_OBJECTS);
    return true;
}

// 8299bbb8
void NpHeightFieldShape::saveToDesc(NxHeightFieldShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        const HeightFieldShape& core = *GetCore();
        desc.heightField = core.GetHeightField();
        desc.heightScale = core.GetHeightScale();
        desc.columnScale = core.GetColumnScale();
        desc.rowScale = core.GetRowScale();
        desc.materialIndexHighBits = core.GetMaterialIndexHighBits();
        desc.holeMaterial = core.GetHoleMaterial();
        desc.meshFlags = core.GetMeshFlags();
        SaveShared(desc);
    }, 152);
}

// 8299b6a8
void NpHeightFieldShape::setHeightScale(NxReal scale)
{
    Locked("setHeightScale", [&] { GetCore()->SetHeightScale(scale); }, 100);
}

// 8299b790
void NpHeightFieldShape::setRowScale(NxReal scale)
{
    Locked("setRowScale", [&] { GetCore()->SetRowScale(scale); }, 108);
}

// 8299b878
void NpHeightFieldShape::setColumnScale(NxReal scale)
{
    Locked("setColumnScale", [&] { GetCore()->SetColumnScale(scale); }, 116);
}

// 8299b960
void NpHeightFieldShape::setMaterialIndexHighBits(u16 bits)
{
    Locked("setMaterialIndexHighBits", [&] { GetCore()->SetMaterialIndexHighBits(bits); }, 124);
}

// 8299ba28
void NpHeightFieldShape::setHoleMaterial(u16 material)
{
    Locked("setHoleMaterial", [&] { GetCore()->SetHoleMaterial(material); }, 132);
}

// 8299baf0
void NpHeightFieldShape::setMeshFlags(u32 flags)
{
    Locked("setMeshFlags", [&] { GetCore()->SetMeshFlags(flags); }, 140);
}

template class NpShapeT<ConvexShape, NpConvexShapeInfo>;
template class NpShapeT<TriangleMeshShape, NpTriangleMeshShapeInfo>;
template class NpShapeT<HeightFieldShape, NpHeightFieldShapeInfo>;
