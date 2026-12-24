#include "NpMeshes.h"

#include "NpAllScenes.h"
#include "NxWriteBuffer.h"

#define NX_MESH_FILE(name) NX_SOURCE_FILE("Physics\\src\\" name ".cpp")

namespace
{
// sends the triangles of submesh 0 to a connected debugger: the size in bytes, then three points each.
template<class Mesh>
void WriteTriangleData(Mesh& mesh, u32 count)
{
    if (!GNxRemoteDebugger->isConnected())
        return;
    NxWriteBuffer buffer;
    buffer.StoreDword(count * 9 * 4 + 4);
    for (u32 i = 0; i < count; ++i)
    {
        for (int corner = 0; corner < 3; ++corner)
        {
            const NxVec3* vertices = static_cast<const NxVec3*>(mesh.getBase(0, NX_ARRAY_VERTICES));
            const u32* triangles = static_cast<const u32*>(mesh.getBase(0, NX_ARRAY_TRIANGLES));
            buffer.StoreVec3(vertices[triangles[i * 3 + corner]]);
        }
    }
    GNxRemoteDebugger->writeParameterBlock(buffer.GetData(), &mesh, true, "Triangle data", NX_DBG_EVENTMASK_OBJECTS);
}
}

// 829668b8
NpConvexMesh::NpConvexMesh(ConvexMesh* core) : Core(core)
{
    GNxRemoteDebugger->createObject(this, NX_DBG_OBJECTTYPE_MESH, "NxConvexMesh", NX_DBG_EVENTMASK_OBJECTS);
}

// 829667d8
NpConvexMesh::~NpConvexMesh()
{
    delete Core;
    GNxRemoteDebugger->removeObject(this, NX_DBG_EVENTMASK_OBJECTS);
}

// 829669d0
bool NpConvexMesh::saveToDesc(NxConvexMeshDesc& desc) const
{
    return NpWithAllScenes(NX_MESH_FILE("NpConvexMesh"), 45, "NpConvexMesh::saveToDesc", false,
                           [&] { return Core->SaveToDesc(desc); });
}

// 82966b50
bool NpConvexMesh::load(const NxStream& stream)
{
    return NpWithAllScenes(NX_MESH_FILE("NpConvexMesh"), 85, "NpConvexMesh::load", false, [&] {
        const bool loaded = Core->Load(stream);
        if (loaded)
            WriteTriangleData(*this, Core->GetCount(0, NX_ARRAY_TRIANGLES));
        return loaded;
    });
}

// 82966fb0
ConvexMesh* NpConvexMesh::GetInternal() const
{
    return NpWithAllScenes(NX_MESH_FILE("NpConvexMesh"), 108, "NpConvexMesh::getInternal",
                           static_cast<ConvexMesh*>(nullptr), [&] { return Core; });
}

// 82965ef0
NpTriangleMesh::NpTriangleMesh(CoreTriangleMesh* core) : Core(core)
{
    GNxRemoteDebugger->createObject(this, NX_DBG_OBJECTTYPE_MESH, "NxTriangleMesh", NX_DBG_EVENTMASK_OBJECTS);
}

// 82965b70
NpTriangleMesh::~NpTriangleMesh()
{
    delete Core;
    GNxRemoteDebugger->removeObject(this, NX_DBG_EVENTMASK_OBJECTS);
}

// 82966020
bool NpTriangleMesh::saveToDesc(NxTriangleMeshDesc& desc) const
{
    return NpWithAllScenes(NX_MESH_FILE("NpTriangleMesh"), 50, "NpTriangleMesh::saveToDesc", false,
                           [&] { return Core->SaveToDesc(desc); });
}

// 829661a0
bool NpTriangleMesh::loadPMap(const NxPMap& pmap)
{
    return NpWithAllScenes(NX_MESH_FILE("NpTriangleMesh"), 58, "NpTriangleMesh::loadPMap", false,
                           [&] { return Core->LoadPMap(pmap); });
}

// 82966320
bool NpTriangleMesh::load(const NxStream& stream)
{
    return NpWithAllScenes(NX_MESH_FILE("NpTriangleMesh"), 143, "NpTriangleMesh::load", false, [&] {
        const bool loaded = Core->Load(stream);
        if (loaded)
            WriteTriangleData(*this, Core->GetCount(0, NX_ARRAY_TRIANGLES));
        return loaded;
    });
}

// 82967248: the debugger gets the type "generic" here.
NpHeightField::NpHeightField(HeightField* core) : Core(core)
{
    GNxRemoteDebugger->createObject(this, NX_DBG_OBJECTTYPE_GENERIC, "NxHeightField", NX_DBG_EVENTMASK_OBJECTS);
}

// 82967168
NpHeightField::~NpHeightField()
{
    delete Core;
    GNxRemoteDebugger->removeObject(this, NX_DBG_EVENTMASK_OBJECTS);
}

// 82967378
bool NpHeightField::saveToDesc(NxHeightFieldDesc& desc) const
{
    return NpWithAllScenes(NX_MESH_FILE("NpHeightField"), 32, "NpHeightField::saveToDesc", false,
                           [&] { return Core->SaveToDesc(desc); });
}

// 829674f8
bool NpHeightField::loadFromDesc(const NxHeightFieldDesc& desc)
{
    return NpWithAllScenes(NX_MESH_FILE("NpHeightField"), 40, "NpHeightField::loadFromDesc", false,
                           [&] { return Core->LoadFromDesc(desc); });
}

// 82967678
u32 NpHeightField::saveCells(void* buffer, u32 size) const
{
    return NpWithAllScenes(NX_MESH_FILE("NpHeightField"), 49, "NpHeightField::saveCells", 0u,
                           [&] { return Core->SaveCells(buffer, size); });
}
