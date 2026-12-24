// reads a cooked convex mesh: the hull with its edges and neighbours, the collision model and the support map.
#include "ConvexShapeSim.h"

#include "IceCore.h"
#include "NxStream.h"
#include "OpcodeModel.h"
#include "OpcodeTopology.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr u32 SUPPORT_MAP_MIN_VERTICES = 32;

// the header of the inner parts, with ICE where the outer one has NXS.
bool ReadPartHeader(const char (&name)[5], u32& version, bool& mismatch, const NxStream& stream)
{
    s8 a, b, c, d;
    ReadChunk(a, b, c, d, stream);
    if (a != 'I' || b != 'C' || c != 'E')
        return false;
    mismatch = ((d & 1) != 0) == NxHostIsBigEndian;
    ReadChunk(a, b, c, d, stream);
    if (a != name[0] || b != name[1] || c != name[2] || d != name[3])
        return false;
    version = ReadDword(mismatch, stream);
    return true;
}

NxVec3 ReadVec3(bool mismatch, const NxStream& stream)
{
    NxVec3 v;
    v.x = ReadFloat(mismatch, stream);
    v.y = ReadFloat(mismatch, stream);
    v.z = ReadFloat(mismatch, stream);
    return v;
}

void ReadVectors(NxVec3* vectors, u32 count, bool mismatch, const NxStream& stream) { ReadFloatBuffer(&vectors->x, count * 3, mismatch, stream); }

// 8292ab00
u16 ReadShortIndex(u16 maxIndex, bool mismatch, const NxStream& stream) { return maxIndex > 0xff ? ReadWord(mismatch, stream) : stream.readByte(); }

// 8293a6d8: the order of the sizes of the three parts, their signs and two angles of an eighth of a turn at most.
NxVec3 DecodeNormal(u16 code)
{
    constexpr NxReal ANGLE_STEP = 3.141592741f / 124.0f;
    const NxReal a = NxReal(code >> 6 & 0x1f) * ANGLE_STEP, b = NxReal(code >> 11) * ANGLE_STEP;
    NxReal parts[3] = {std::sin(b) * std::cos(a), std::sin(a), std::cos(b) * std::cos(a)};
    std::sort(parts, parts + 3);
    const NxReal small = parts[0], middle = parts[1], large = parts[2];
    NxVec3 normal{small, small, small};
    switch (code & 7)
    {
    case 1: normal = {large, small, middle}; break;
    case 2: normal = {middle, large, small}; break;
    case 3: normal = {large, middle, small}; break;
    case 4: normal = {small, middle, large}; break;
    case 5: normal = {middle, small, large}; break;
    case 6: normal = {small, large, middle}; break;
    }
    if (code & 0x08)
        normal.x = -normal.x;
    if (code & 0x10)
        normal.y = -normal.y;
    if (code & 0x20)
        normal.z = -normal.z;
    return normal;
}

void ReadNormals(NxVec3* normals, u32 count, bool packed, bool mismatch, const NxStream& stream)
{
    if (!packed)
        return ReadVectors(normals, count, mismatch, stream);
    for (u32 i = 0; i < count; ++i)
        normals[i] = DecodeNormal(ReadWord(mismatch, stream));
}
}

// 8293a8d0
bool LoadedConvexHull::LoadHull(const NxStream& stream)
{
    u32 version;
    bool mismatch;
    if (!ReadPartHeader("CVHL", version, mismatch, stream))
        return false;
    VertexCount = ReadDword(mismatch, stream);
    TriangleCount = ReadDword(mismatch, stream);
    EdgeCount = ReadDword(mismatch, stream);
    PolygonCount = ReadDword(mismatch, stream);
    const u32 cornerCount = ReadDword(mismatch, stream), edgePolygonCount = ReadDword(mismatch, stream);

    NxVec3* vertices = VertexData.Allocate(VertexCount);
    u32* triangles = TriangleData.Allocate(TriangleCount * 3);
    NxVec3* normals = NormalData.Allocate(VertexCount);
    PxcPolygon* polygons = PolygonData.Allocate(PolygonCount);
    u8* corners = CornerData.Allocate(cornerCount);
    u16* polygonEdges = PolygonEdgeData.Allocate(cornerCount);
    u8 (*edgeVertices)[2] = EdgeVertexData.Allocate(EdgeCount);
    NxVec3* edgeNormals = EdgeNormalData.Allocate(EdgeCount);
    EdgeFaces* edges = EdgeFaceData.Allocate(EdgeCount);
    u8* edgePolygons = EdgePolygonData.Allocate(edgePolygonCount);
    Vertices = vertices;
    Triangles = triangles;
    Normals = normals;
    Polygons = polygons;
    PolygonCorners = corners;
    PolygonEdges = polygonEdges;
    EdgeVertices = edgeVertices;
    EdgeNormals = edgeNormals;
    Edges = edges;
    EdgePolygons = edgePolygons;

    ReadVectors(vertices, VertexCount, mismatch, stream);
    const u32 maxVertex = ReadDword(mismatch, stream);
    ReadIndices(maxVertex, TriangleCount * 3, triangles, stream, mismatch);

    const bool plainNormals = version >= 5 && ReadWord(mismatch, stream) != 0;
    const bool packedNormals = version >= 4 && !plainNormals;
    ReadNormals(normals, VertexCount, packedNormals, mismatch, stream);
    if (version < 2)
        for (u32 i = 0; i < VertexCount; ++i)
            normals[i] = -normals[i];
    Center = ReadVec3(mismatch, stream);

    // a face has the addresses of its corners and edges from the time of cooking, the two bases come later.
    HullBuffer<u32> addresses;
    u32* address = addresses.Allocate(PolygonCount * 2);
    for (u32 i = 0; i < PolygonCount; ++i)
    {
        PxcPolygon& polygon = polygons[i];
        polygon.VertexCount = ReadWord(mismatch, stream);
        ReadWord(mismatch, stream);
        address[i * 2] = ReadDword(mismatch, stream);
        address[i * 2 + 1] = ReadDword(mismatch, stream);
        const NxVec3 normal = ReadVec3(mismatch, stream);
        polygon.Normal = {normal.x, normal.y, normal.z};
        polygon.Distance = ReadFloat(mismatch, stream);
        polygon.Min = ReadFloat(mismatch, stream);
        polygon.Max = ReadFloat(mismatch, stream);
    }
    if (version >= 3)
    {
        stream.readBuffer(corners, cornerCount);
        const u16 maxEdge = static_cast<u16>(ReadDword(mismatch, stream));
        for (u32 i = 0; i < cornerCount; ++i)
            polygonEdges[i] = ReadShortIndex(maxEdge, mismatch, stream);
    }
    const u32 cornerBase = ReadDword(mismatch, stream), edgeBase = ReadDword(mismatch, stream);
    for (u32 i = 0; i < PolygonCount; ++i)
    {
        polygons[i].Vertices = corners + (address[i * 2] - cornerBase);
        polygons[i].Edges = polygonEdges + (address[i * 2 + 1] - edgeBase) / sizeof(u16);
    }

    if (version >= 3)
        stream.readBuffer(edgeVertices, EdgeCount * 2);
    ReadNormals(edgeNormals, EdgeCount, packedNormals, mismatch, stream);
    const u16 maxCount = static_cast<u16>(ReadDword(mismatch, stream));
    for (u32 i = 0; i < EdgeCount; ++i)
        edges[i].Count = ReadShortIndex(maxCount, mismatch, stream);
    const u16 maxTotal = static_cast<u16>(ReadDword(mismatch, stream));
    for (u32 i = 0; i < EdgeCount; ++i)
        edges[i].TotalCount = ReadShortIndex(maxTotal, mismatch, stream);
    HullBuffer<u32> offsets;
    u32* offset = offsets.Allocate(EdgeCount);
    const u32 maxOffset = ReadDword(mismatch, stream);
    ReadIndices(maxOffset, EdgeCount, offset, stream, mismatch);
    for (u32 i = 0; i < EdgeCount; ++i)
        edges[i].Offset = offset[i];
    stream.readBuffer(edgePolygons, edgePolygonCount);
    return true;
}

// 8293bf08, with the offsets of 8293be80
bool LoadedConvexHull::LoadNeighbours(const NxStream& stream)
{
    u32 version;
    bool mismatch;
    if (!ReadPartHeader("VALE", version, mismatch, stream))
        return false;
    const u32 count = ReadDword(mismatch, stream), neighbourCount = ReadDword(mismatch, stream);
    PxcHullNeighbours::Range* ranges = NeighbourRanges.Allocate(count);
    u8* neighbours = NeighbourData.Allocate(neighbourCount);
    const u16 maxCount = static_cast<u16>(ReadDword(mismatch, stream));
    for (u32 i = 0; i < count; ++i)
        ranges[i].Count = ReadShortIndex(maxCount, mismatch, stream);
    stream.readBuffer(neighbours, neighbourCount);
    for (u32 i = 1; i < count; ++i)
        ranges[i].Offset = ranges[i - 1].Offset + ranges[i - 1].Count;
    NeighbourVertexCount = count;
    NeighbourCount = neighbourCount;
    Neighbours.Ranges = ranges;
    Neighbours.Vertices = neighbours;
    return true;
}

// 8293a0c0
bool LoadedConvexHull::Load(const NxStream& stream)
{
    u32 version;
    bool mismatch;
    if (!ReadPartHeader("CLHL", version, mismatch, stream) || !LoadHull(stream))
        return false;
    LoadNeighbours(stream);
    return true;
}

// 8293a478, with the header part 8293c360
bool ConvexSupportMap::Load(const NxStream& stream)
{
    u32 version;
    bool mismatch;
    if (!ReadPartHeader("SUPM", version, mismatch, stream) || !ReadPartHeader("GAUS", version, mismatch, stream))
        return false;
    Map.Size = ReadDword(mismatch, stream);
    const u32 count = ReadDword(mismatch, stream);
    u8 *furthest = Furthest.Allocate(count), *nearest = Nearest.Allocate(count);
    stream.readBuffer(furthest, count);
    stream.readBuffer(nearest, count);
    Map.Furthest = furthest;
    Map.Nearest = nearest;
    return true;
}

// 82939710
SimConvexMesh::~SimConvexMesh() { Release(); }

// 82938dc8
void SimConvexMesh::Release()
{
    delete LoadedModel;
    delete ModelMesh;
    delete Edges;
    delete LoadedHull;
    delete SupportMap;
    LoadedModel = nullptr;
    ModelMesh = nullptr;
    Edges = nullptr;
    LoadedHull = nullptr;
    SupportMap = nullptr;
}

// 829387f0
void SimConvexMesh::LoadModel(CustomArray& in)
{
    delete LoadedModel;
    delete ModelMesh;
    ModelMesh = new Opcode::MeshInterface;
    Opcode::MeshInterface& mesh = *ModelMesh;
    mesh.NbTriangles = Hull->TriangleCount;
    mesh.NbVertices = Hull->VertexCount;
    mesh.SetPointers(reinterpret_cast<const Opcode::IndexedTriangle*>(Hull->Triangles), Hull->Vertices);
    LoadedModel = new Opcode::HybridModel;
    Model = LoadedModel;
    if (!LoadedModel->Load(mesh, in))
        NxReportError(NXE_INTERNAL_ERROR, NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\ConvexMesh.cpp"), 0x159, nullptr, "Opcode is not OK.");
}

// 82938e98
bool SimConvexMesh::Load(const NxStream& stream)
{
    u32 version;
    bool mismatch;
    if (!ReadHeader('C', 'V', 'X', 'M', version, mismatch, stream))
        return false;
    ReadDword(mismatch, stream);
    delete LoadedHull;
    LoadedHull = new LoadedConvexHull;
    Hull = LoadedHull;
    if (!LoadedHull->Load(stream))
        return false;

    const u32 modelSize = ReadDword(mismatch, stream);
    {
        CustomArray in(modelSize, nullptr);
        in.SetSize(0);
        stream.readBuffer(in.GetCurrentAddress(), modelSize);
        LoadModel(in);
    }
    GeomEpsilon = ReadFloat(mismatch, stream);
    Sphere.center = ReadVec3(mismatch, stream);
    Sphere.radius = ReadFloat(mismatch, stream);
    Bounds.min = ReadVec3(mismatch, stream);
    Bounds.max = ReadVec3(mismatch, stream);
    Mass.Mass = ReadFloat(mismatch, stream);
    if (Mass.Mass != -1.0f)
    {
        ReadFloatBuffer(&Mass.Tensor.m[0][0], 9, mismatch, stream);
        ReadFloatBuffer(&Mass.CenterOfMass.x, 3, mismatch, stream);
    }

    delete SupportMap;
    SupportMap = nullptr;
    if (version < 2 || Hull->VertexCount > SUPPORT_MAP_MIN_VERTICES)
    {
        SupportMap = new ConvexSupportMap;
        SupportMap->Load(stream);
    }

    ContactMesh.Model = Model;
    ContactMesh.Triangles = reinterpret_cast<const Opcode::IndexedTriangle*>(Hull->Triangles);
    ContactMesh.Vertices = Hull->Vertices;
    ContactMesh.VertexCount = Hull->VertexCount;
    ContactMesh.Min = {Bounds.min.x, Bounds.min.y, Bounds.min.z};
    ContactMesh.Max = {Bounds.max.x, Bounds.max.y, Bounds.max.z};
    ContactMesh.Center = {Hull->Center.x, Hull->Center.y, Hull->Center.z};
    ContactMesh.PolygonCount = Hull->PolygonCount;
    ContactMesh.Polygons = Hull->Polygons;
    ContactMesh.EdgeCount = Hull->EdgeCount;
    ContactMesh.EdgeVertices = Hull->EdgeVertices;
    ContactMesh.EdgeNormals = reinterpret_cast<const PxcVec3*>(Hull->EdgeNormals);
    // every edge of a closed hull has two faces, so its part starts at twice its number.
    ContactMesh.EdgePolygons = reinterpret_cast<const u8 (*)[2]>(LoadedHull->EdgePolygons);
    ContactMesh.Neighbours = &LoadedHull->Neighbours;
    ContactMesh.CubeMap = SupportMap ? &SupportMap->Map : nullptr;
    return true;
}
