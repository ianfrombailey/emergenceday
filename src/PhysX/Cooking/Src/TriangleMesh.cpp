#include "TriangleMesh.h"
#include "IceCore.h"
#include "PenetrationMap.h"
#include "VolumeIntegrals.h"

#include <cstring>
#include <new>

#define TRIANGLE_MESH_FILE NX_SOURCE_FILE("Core\\Common\\src\\TriangleMesh.cpp")

namespace
{
template<class T>
void FreeMember(T*& member)
{
    if (member)
    {
        GNxAllocator->free(member);
        member = nullptr;
    }
}

// 82908c08
void ReadWords(void* values, u32 count, bool mismatch, const NxStream& stream)
{
    ReadFloatBuffer(static_cast<f32*>(values), count, mismatch, stream);
}

void ReadHalves(u16* values, u32 count, bool mismatch, const NxStream& stream)
{
    stream.readBuffer(values, count * sizeof(u16));
    if (mismatch)
        for (u32 i = 0; i < count; ++i)
            values[i] = __builtin_bswap16(values[i]);
}
}

// 828fd430
TriangleMesh::TriangleMesh()
{
    Bounds.min = {NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL};
    Bounds.max = {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL};
}

// 828fd2e0
TriangleMesh::~TriangleMesh()
{
    ReleaseData();
}

// 828fc378
void TriangleMesh::ReleaseData()
{
    FreeMember(TriangleBounds);
    FreeMember(TriangleRanges);
    FreeMember(RangeData);
    Mesh.Release();
    ReleasePMap();
}

void TriangleMesh::ReleasePMap()
{
    if (!PMap)
        return;
    PMap->~PenetrationMap();
    GNxAllocator->free(PMap);
    PMap = nullptr;
}

// 828fc430: the extent has to be below or above the whole mesh.
void TriangleMesh::CheckHeightField()
{
    if (HeightFieldAxis == NO_AXIS)
        return;
    const NxReal low = (&Bounds.min.x)[HeightFieldAxis];
    const NxReal high = (&Bounds.max.x)[HeightFieldAxis];
    if (low >= HeightFieldExtent)
    {
        HeightFieldSide = HeightFieldAxis;
    }
    else if (high > HeightFieldExtent)
    {
        NxReportError(NXE_DB_WARNING, TRIANGLE_MESH_FILE, 0x66, 0,
                      "heightFieldVerticalExtent is not outside of the vertex coordinate range of the mesh along the "
                      "heightFieldVerticalAxis!  HeightField mode ignored!");
        HeightFieldExtent = 0.0f;
        HeightFieldAxis = NO_AXIS;
        HeightFieldSide = NO_AXIS;
    }
    else
    {
        HeightFieldSide = HeightFieldAxis | AXIS_ABOVE;
    }
}

// 828fc4f0
bool TriangleMesh::load(const NxStream& stream)
{
    Mesh.Release();
    u32 version;
    bool mismatch;
    if (!ReadHeader('M', 'E', 'S', 'H', version, mismatch, stream))
        return false;

    const u32 flags = ReadDword(mismatch, stream);
    Mesh.Flags = 0;
    Mesh.ConvexEdgeThreshold = ReadFloat(mismatch, stream);
    HeightFieldAxis = ReadDword(mismatch, stream);
    HeightFieldExtent = ReadFloat(mismatch, stream);

    NxVec3* vertices = Mesh.AllocateVertices(ReadDword(mismatch, stream));
    u32* indices = Mesh.AllocateTriangles(ReadDword(mismatch, stream))->Vertex;
    const u32 triangleCount = Mesh.NbTriangles;
    ReadWords(vertices, Mesh.NbVertices * 3, mismatch, stream);
    if (flags & MSF_8BIT_INDICES)
        for (u32 i = 0; i < triangleCount * 3; ++i)
            indices[i] = stream.readByte();
    else if (flags & MSF_16BIT_INDICES)
        for (u32 i = 0; i < triangleCount * 3; ++i)
            indices[i] = ReadWord(mismatch, stream);
    else
        ReadWords(indices, triangleCount * 3, mismatch, stream);

    if (flags & MSF_MATERIALS)
        ReadHalves(Mesh.AllocateMaterials(), triangleCount, mismatch, stream);
    if (flags & MSF_FACE_REMAP)
    {
        u32* remap = Mesh.AllocateFaceRemap();
        ReadIndices(ReadDword(mismatch, stream), triangleCount, remap, stream, mismatch);
    }

    Mesh.NbConvexParts = ReadDword(mismatch, stream);
    Mesh.NbFlatParts = ReadDword(mismatch, stream);
    if (Mesh.NbConvexParts)
    {
        Mesh.ConvexParts = static_cast<u16*>(GNxAllocator->malloc(triangleCount * sizeof(u16), 0x106));
        ReadHalves(Mesh.ConvexParts, triangleCount, mismatch, stream);
    }
    if (Mesh.NbFlatParts)
    {
        const bool bytes = Mesh.NbFlatParts < 0x100;
        const u32 size = bytes ? triangleCount : triangleCount * sizeof(u16);
        Mesh.FlatParts = GNxAllocator->malloc(size, bytes ? 0x107 : 0x106);
        if (bytes)
            stream.readBuffer(Mesh.FlatParts, size);
        else
            ReadHalves(static_cast<u16*>(Mesh.FlatParts), triangleCount, mismatch, stream);
    }

    const u32 modelSize = ReadDword(mismatch, stream);
    {
        CustomArray model(modelSize);
        model.SetSize(0);
        stream.readBuffer(model.GetCurrentAddress(), modelSize);
        if (!Mesh.LoadModel(model))
            return false;
    }

    GeomEpsilon = ReadFloat(mismatch, stream);
    ReadWords(&SphereCenter, 3, mismatch, stream);
    SphereRadius = ReadFloat(mismatch, stream);
    ReadWords(&Bounds.min, 3, mismatch, stream);
    ReadWords(&Bounds.max, 3, mismatch, stream);
    CheckHeightField();
    Mesh.Bounds = Bounds;

    MassInfo.mass = ReadFloat(mismatch, stream);
    if (MassInfo.mass != -1.0f)
    {
        ReadWords(MassInfo.inertia.m, 9, mismatch, stream);
        ReadWords(&MassInfo.center, 3, mismatch, stream);
    }

    const u32 extraSize = ReadDword(mismatch, stream);
    if (extraSize)
    {
        Mesh.ExtraTrigData = static_cast<u8*>(GNxAllocator->malloc(extraSize, 0x14));
        stream.readBuffer(Mesh.ExtraTrigData, extraSize);
    }
    return true;
}

// 828fcd38
bool TriangleMesh::saveToDesc(NxTriangleMeshDesc& desc) const
{
    desc.flags = 0;
    desc.numVertices = Mesh.NbVertices;
    desc.numTriangles = Mesh.NbTriangles;
    desc.points = Mesh.Vertices;
    desc.pointStrideBytes = sizeof(NxVec3);
    desc.triangleStrideBytes = sizeof(Opcode::IndexedTriangle);
    desc.triangles = Mesh.Triangles;
    desc.materialIndexStride = sizeof(u16);
    desc.materialIndices = Mesh.Materials;
    desc.heightFieldVerticalAxis = HeightFieldAxis;
    desc.heightFieldVerticalExtent = HeightFieldExtent;
    desc.convexEdgeThreshold = 0.0f;
    return true;
}

// 828fcda8
bool TriangleMesh::loadPMap(const NxPMap& pmap)
{
    if (!pmap.dataSize || !pmap.data)
    {
        NxReportError(NXE_INVALID_PARAMETER, TRIANGLE_MESH_FILE, 0x167, nullptr, "TriangleMesh::loadPMap: invalid pmap data!");
        return false;
    }
    ReleasePMap();
    void* memory = GNxAllocator->malloc(sizeof(PenetrationMap), 0x1f);
    if (memory)
        PMap = new (memory) PenetrationMap;
    CustomArray data(pmap.dataSize, pmap.data);
    data.SetSize(0);
    if (PMap && PMap->Create(this, 0, nullptr, &data, true, nullptr))
        return true;
    ReleasePMap();
    NxReportError(NXE_INVALID_PARAMETER, TRIANGLE_MESH_FILE, 0x174, nullptr, "TriangleMesh::loadPMap: pmap creation failed!");
    return false;
}

bool CreatePMap(NxPMap& pmap, const TriangleMesh& mesh, u32 density, NxUserOutputStream* errors)
{
    PenetrationMap map;
    CustomArray out;
    if (!map.Create(&mesh, density, nullptr, &out, false, errors))
        return false;
    pmap.dataSize = out.GetOffset();
    pmap.data = GNxAllocator->malloc(pmap.dataSize, 0x108);
    memcpy(pmap.data, out.Collapse(), pmap.dataSize);
    return true;
}

bool ReleasePMap(NxPMap& pmap)
{
    if (pmap.data)
        GNxAllocator->free(pmap.data);
    pmap.data = nullptr;
    return true;
}

// 828fcf88
u32 TriangleMesh::getPMapSize() const
{
    if (!PMap)
        return 0;
    CustomArray out;
    PMap->Save(nullptr, &out);
    return out.GetOffset();
}

// 828fd038
bool TriangleMesh::getPMapData(NxPMap& pmap) const
{
    if (!PMap)
        return false;
    CustomArray out;
    PMap->Save(nullptr, &out);
    if (pmap.dataSize != out.GetOffset())
        return false;
    memcpy(pmap.data, out.Collapse(), pmap.dataSize);
    return true;
}

// 828fd100
u32 TriangleMesh::getPMapDensity() const
{
    return PMap ? PMap->GetDensity() : 0;
}

// 828fd120
u32 TriangleMesh::getCount(u32 submesh, NxInternalArray array) const
{
    if (submesh != 0)
        return 0;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: return Mesh.NbTriangles;
    case NX_ARRAY_VERTICES:
    case NX_ARRAY_NORMALS: return Mesh.NbVertices;
    }
    return 0;
}

// 828fd158
NxInternalFormat TriangleMesh::getFormat(u32 submesh, NxInternalArray array) const
{
    if (submesh != 0)
        return NX_FORMAT_NODATA;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: return NX_FORMAT_INT;
    case NX_ARRAY_VERTICES:
    case NX_ARRAY_NORMALS: return NX_FORMAT_FLOAT;
    }
    return NX_FORMAT_NODATA;
}

// 828fd190: normals are made at the first request.
const void* TriangleMesh::getBase(u32 submesh, NxInternalArray array)
{
    if (submesh != 0)
        return nullptr;
    switch (array)
    {
    case NX_ARRAY_TRIANGLES: return Mesh.Triangles;
    case NX_ARRAY_VERTICES: return Mesh.Vertices;
    case NX_ARRAY_NORMALS:
        if (!Mesh.Normals)
            Mesh.ComputeNormals();
        return Mesh.Normals;
    }
    return nullptr;
}

// 828fd238
u32 TriangleMesh::getStride(u32 submesh, NxInternalArray array) const
{
    return submesh == 0 && static_cast<u32>(array) <= NX_ARRAY_NORMALS ? 12 : 0;
}

// 829001a8
bool TriangleMesh::ComputeMassInfo()
{
    if (MassInfo.mass >= 0.0f)
        return true;
    NxSimpleTriangleMesh desc;
    desc.numVertices = Mesh.NbVertices;
    desc.numTriangles = Mesh.NbTriangles;
    desc.pointStrideBytes = sizeof(NxVec3);
    desc.triangleStrideBytes = sizeof(Opcode::IndexedTriangle);
    desc.points = Mesh.Vertices;
    desc.triangles = Mesh.Triangles;
    NxIntegrals integrals;
    if (!NxComputeVolumeIntegrals(desc, 1.0f, integrals))
        return false;

    bool finite = std::isfinite(integrals.mass);
    for (int row = 0; row < 3; ++row)
        for (int column = 0; column < 3; ++column)
        {
            MassInfo.inertia.m[row][column] = static_cast<NxReal>(integrals.inertiaTensor[row][column]);
            finite = finite && std::isfinite(MassInfo.inertia.m[row][column]);
        }
    MassInfo.center = integrals.COM;
    finite = finite && std::isfinite(MassInfo.center.x) && std::isfinite(MassInfo.center.y) && std::isfinite(MassInfo.center.z);
    if (!finite)
        return false;

    if (integrals.mass < 0.0)
    {
        NxReportError(NXE_DB_WARNING, NX_SOURCE_FILE("Cooking\\Src\\TriangleMeshBuilder.cpp"), 0x1ee, 0,
                      "TriangleMesh: Mesh has a negative volume! Is it open or do (some) faces have reversed winding? (Taking absolute value.)");
        for (auto& row : MassInfo.inertia.m)
            for (NxReal& element : row)
                element = -element;
        integrals.mass = -integrals.mass;
    }
    MassInfo.mass = static_cast<NxReal>(integrals.mass);
    return true;
}
