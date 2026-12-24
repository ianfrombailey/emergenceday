#include "TriangleMeshBuilder.h"

#include "BoundingSphere.h"
#include "Decomp.h"
#include "FusedMath.h"
#include "HullTriangles.h"
#include "IceCore.h"
#include "MeshParts.h"
#include "NxCooking.h"
#include "NxStream.h"
#include "OpcodeModel.h"
#include "OpcodeTopology.h"

#include <algorithm>
#include <cstring>
#include <utility>

namespace
{
constexpr const char* BUILDER_FILE = NX_SOURCE_FILE("Cooking\\Src\\TriangleMeshBuilder.cpp");
constexpr const char* INTERNAL_FILE = NX_SOURCE_FILE("Cooking\\Src\\InternalTriangleMeshBuilder.cpp");
constexpr u32 MESH_VERSION = 0;
constexpr u32 MAX_TRIANGLES = 0x40000000;
constexpr u32 MAX_PARTS = 0x10000;

enum MeshFileFlags : u32
{
    MESH_HAS_MATERIALS = 1,
    MESH_HAS_FACE_REMAP = 2,
    MESH_IS_HARDWARE = 4,
    MESH_BYTE_INDICES = 8,
    MESH_WORD_INDICES = 0x10,
};

template <class T>
T* Allocate(u32 count, int type)
{
    return static_cast<T*>(GNxAllocator->malloc(count * sizeof(T), type));
}

template <class T>
void Replace(T*& old, T* memory)
{
    if (old)
        GNxAllocator->free(old);
    old = memory;
}

// takes the element order[i] of the old array to place i.
template <class T>
void Reorder(T*& items, const u32* order, u32 count, int type)
{
    if (!items)
        return;
    T* const sorted = Allocate<T>(count, type);
    for (u32 i = 0; i < count; ++i)
        sorted[i] = items[order[i]];
    Replace(items, sorted);
}

// one side of a triangle, its vertices in rising order.
struct MeshSide
{
    u32 V0, V1;
    u32 Triangle, Side;
    bool operator<(const MeshSide& other) const { return V0 != other.V0 ? V0 < other.V0 : V1 < other.V1; }
};

// 82916768: which triangle comes first of those at one side depends on this sort.
void SortSides(MeshSide* sides, s32 first, s32 last)
{
    while (true)
    {
        const MeshSide pivot = sides[(first + last) / 2];
        s32 low = first, high = last;
        while (low <= high)
        {
            while (sides[low] < pivot)
                ++low;
            while (pivot < sides[high])
                --high;
            if (low > high)
                break;
            std::swap(sides[low++], sides[high--]);
        }
        if (first < high)
            SortSides(sides, first, high);
        if (low >= last)
            return;
        first = low;
    }
}

NxVec3 UnitNormal(const Opcode::IndexedTriangle& triangle, const NxVec3* vertices)
{
    const NxVec3& corner = vertices[triangle.Vertex[0]];
    NxVec3 normal = FusedCross(vertices[triangle.Vertex[1]] - corner, vertices[triangle.Vertex[2]] - corner);
    const NxReal length = std::sqrt(FusedDot(normal.x, normal.x, normal.z, normal.z, normal.y, normal.y));
    if (length != 0.0f)
        normal *= 1.0f / length;
    return normal;
}

// moves a coordinate by some of its last bits.
void Nudge(NxReal& value, u32 bits)
{
    u32 word;
    std::memcpy(&word, &value, sizeof(word));
    word ^= bits;
    std::memcpy(&value, &word, sizeof(word));
}
}

bool TriangleMeshBuilder::LoadFromDesc(const NxTriangleMeshDesc& userDesc)
{
    if (!IsValid(userDesc))
    {
        NxReportError(NXE_INVALID_PARAMETER, BUILDER_FILE, 0x23, nullptr, "TriangleMesh::loadFromDesc: desc.isValid() failed!");
        return false;
    }
    NxTriangleMeshDesc desc = userDesc;
    Mesh.ConvexEdgeThreshold = desc.convexEdgeThreshold;
    HeightFieldSide = desc.heightFieldVerticalAxis;
    HeightFieldExtent = desc.heightFieldVerticalExtent;
    Mesh.Flags = desc.flags;
    if (HeightFieldSide != NO_AXIS)
        Mesh.Flags &= ~NX_MF_HARDWARE_MESH;

    std::vector<u32> sequence;
    if (!desc.triangles)
    {
        for (u32 i = 0; i < desc.numVertices; ++i)
            sequence.push_back(i);
        desc.flags &= ~NX_MF_16_BIT_INDICES;
        desc.triangleStrideBytes = 3 * sizeof(u32);
        desc.numTriangles = desc.numVertices / 3;
        desc.triangles = sequence.data();
    }
    if (!LoadTriangles(desc) || !BuildModel())
        return false;
    if (desc.pmap)
        loadPMap(*desc.pmap);
    ComputeBounds();
    ComputeEdgeFlags();
    return true;
}

bool TriangleMeshBuilder::LoadTriangles(const NxTriangleMeshDesc& desc)
{
    Mesh.Release();
    NxVec3* const vertices = Mesh.AllocateVertices(desc.numVertices);
    Opcode::IndexedTriangle* const triangles = Mesh.AllocateTriangles(desc.numTriangles);
    for (u32 i = 0; i < desc.numVertices; ++i)
        std::memcpy(&vertices[i], static_cast<const u8*>(desc.points) + size_t(i) * desc.pointStrideBytes, sizeof(NxVec3));
    const u32 second = desc.flags & NX_MF_FLIPNORMALS ? 2 : 1;
    for (u32 i = 0; i < desc.numTriangles; ++i)
    {
        const u8* const from = static_cast<const u8*>(desc.triangles) + size_t(i) * desc.triangleStrideBytes;
        const u32 corners[3] = {0, second, 3 - second};
        for (u32 k = 0; k < 3; ++k)
            triangles[i].Vertex[k] = desc.flags & NX_MF_16_BIT_INDICES ? reinterpret_cast<const u16*>(from)[corners[k]]
                                                                  : reinterpret_cast<const u32*>(from)[corners[k]];
    }
    if (desc.materialIndices)
    {
        u16* const materials = Mesh.AllocateMaterials();
        for (u32 i = 0; i < desc.numTriangles; ++i)
            std::memcpy(&materials[i], static_cast<const u8*>(desc.materialIndices) + size_t(i) * desc.materialIndexStride, sizeof(u16));
    }
    if (!CleanTriangles())
    {
        NxReportError(NXE_INTERNAL_ERROR, BUILDER_FILE, 0x16b, nullptr, "cleaning the mesh failed");
        return false;
    }
    return desc.heightFieldVerticalAxis != NO_AXIS || ComputeParts();
}

bool TriangleMeshBuilder::CleanTriangles()
{
    std::vector<NxVec3> vertices(Mesh.Vertices, Mesh.Vertices + Mesh.NbVertices);
    std::vector<HullTriangle> triangles(Mesh.NbTriangles);
    for (u32 i = 0; i < Mesh.NbTriangles; ++i)
        std::copy(Mesh.Triangles[i].Vertex, Mesh.Triangles[i].Vertex + 3, triangles[i].V);
    std::vector<u32> remap;
    if (!CleanMesh(vertices, triangles, &remap))
        return false;

    const u32 count = static_cast<u32>(triangles.size());
    bool moved = false;
    for (u32 i = 0; i < count; ++i)
        moved |= remap[i] != i;
    Replace<u32>(Mesh.FaceRemap, nullptr);
    if (moved)
    {
        Mesh.FaceRemap = Allocate<u32>(count, 0x101);
        std::copy(remap.begin(), remap.end(), Mesh.FaceRemap);
        Reorder(Mesh.Materials, Mesh.FaceRemap, count, 0xfb);
    }
    Replace<NxVec3>(Mesh.Vertices, nullptr);
    Replace<Opcode::IndexedTriangle>(Mesh.Triangles, nullptr);
    std::copy(vertices.begin(), vertices.end(), Mesh.AllocateVertices(static_cast<u32>(vertices.size())));
    Mesh.AllocateTriangles(count);
    for (u32 i = 0; i < count; ++i)
        std::copy(triangles[i].V, triangles[i].V + 3, Mesh.Triangles[i].Vertex);
    SplitSharedEdges();
    return true;
}

// an edge of more than two triangles gets new ends for each further pair, moved by their last bits.
void TriangleMeshBuilder::SplitSharedEdges()
{
    Opcode::EdgeListCreate create;
    create.NbFaces = Mesh.NbTriangles;
    create.DFaces = Mesh.Triangles->Vertex;
    create.EdgesToFaces = true;
    Opcode::EdgeList edges;
    if (!edges.Init(create))
        return;
    std::vector<NxVec3> vertices(Mesh.Vertices, Mesh.Vertices + Mesh.NbVertices);
    for (u32 e = 0; e < edges.GetNbEdges(); ++e)
    {
        const Opcode::EdgeDesc& desc = edges.GetEdgeToTriangles()[e];
        const u32 ends[2] = {edges.GetEdges()[e].Ref0, edges.GetEdges()[e].Ref1};
        u32 bits = 1, axes = 0;
        for (u32 i = 0; i + 2 < desc.Count; ++i)
        {
            if (i % 2 == 0)
            {
                if (++axes == 8)
                {
                    ++bits;
                    axes = 1;
                }
                for (u32 end : ends)
                {
                    NxVec3 p = Mesh.Vertices[end];
                    if (axes & 1)
                        Nudge(p.x, bits);
                    if (axes & 2)
                        Nudge(p.y, bits);
                    if (axes & 4)
                        Nudge(p.z, bits);
                    vertices.push_back(p);
                }
            }
            u32* const corners = Mesh.Triangles[edges.GetFacesByEdges()[desc.Offset + i]].Vertex;
            for (u32 k = 0; k < 2; ++k)
            {
                u32* const corner = std::find(corners, corners + 3, ends[k]);
                if (corner != corners + 3)
                    *corner = static_cast<u32>(vertices.size()) - 2 + k;
            }
        }
    }
    if (vertices.size() != Mesh.NbVertices)
    {
        Replace<NxVec3>(Mesh.Vertices, nullptr);
        std::copy(vertices.begin(), vertices.end(), Mesh.AllocateVertices(static_cast<u32>(vertices.size())));
    }
}

bool TriangleMeshBuilder::ComputeParts()
{
    MeshPartBuilder parts(Mesh.Vertices, Mesh.Triangles, Mesh.NbTriangles);
    if (!parts.Build())
        return false;
    Mesh.NbConvexParts = parts.NbConvexParts;
    Mesh.NbFlatParts = parts.NbFlatParts;
    if (Mesh.NbConvexParts > MAX_PARTS)
    {
        NxReportError(NXE_INTERNAL_ERROR, BUILDER_FILE, 0x19b, nullptr, "The mesh has more than 65536 convex parts. This is invalid. Please use a smaller mesh.");
        return false;
    }
    if (Mesh.NbFlatParts > MAX_PARTS)
    {
        NxReportError(NXE_INTERNAL_ERROR, BUILDER_FILE, 0x1a1, nullptr, "The mesh has a convex part made of more than 65536 flat parts. This is invalid. Please use a smaller mesh.");
        return false;
    }
    Mesh.ConvexParts = Allocate<u16>(Mesh.NbTriangles, 0x100);
    std::copy(parts.ConvexParts.begin(), parts.ConvexParts.end(), Mesh.ConvexParts);
    if (Mesh.NbFlatParts < 0x100)
    {
        Mesh.FlatParts = Allocate<u8>(Mesh.NbTriangles, 0xff);
        std::copy(parts.FlatParts.begin(), parts.FlatParts.end(), static_cast<u8*>(Mesh.FlatParts));
    }
    else
    {
        Mesh.FlatParts = Allocate<u16>(Mesh.NbTriangles, 0x100);
        std::copy(parts.FlatParts.begin(), parts.FlatParts.end(), static_cast<u16*>(Mesh.FlatParts));
    }
    return true;
}

bool TriangleMeshBuilder::BuildModel()
{
    delete Mesh.CollisionModel;
    Mesh.CollisionModel = nullptr;
    Mesh.MeshInterface.NbVertices = Mesh.NbVertices;
    Mesh.MeshInterface.NbTriangles = Mesh.NbTriangles;
    Mesh.MeshInterface.SetPointers(Mesh.Triangles, Mesh.Vertices);
    // 82916588
    Mesh.MeshInterface.Remap = [](u32, const u32* order, void* builder) {
        static_cast<TriangleMeshBuilder*>(builder)->SortTriangles(order);
        return false;
    };
    Mesh.MeshInterface.RemapUser = this;

    Opcode::CreateSettings create;
    create.Mesh = &Mesh.MeshInterface;
    create.Settings.Limit = 1;
    create.Settings.Rules = 0x22;
    create.NoLeaf = true;
    create.Quantized = !NxGetCookingParams().hintCollisionSpeed;
    create.KeepOriginal = false;
    create.RemapMesh = true;
    if (HeightFieldSide != NO_AXIS)
    {
        create.Settings.HeightExtent = HeightFieldExtent;
        create.Settings.HeightAxis = static_cast<s32>(HeightFieldSide);
    }
    // the mesh gives it back to the same allocator
    void* const memory = GetIceAllocator()->malloc(sizeof(Opcode::HybridModel), 0xc);
    if (!memory)
        return false;
    Mesh.CollisionModel = new (memory) Opcode::HybridModel;
    if (Mesh.CollisionModel->Build(create))
        return true;
    NxReportError(NXE_INTERNAL_ERROR, INTERNAL_FILE, 0xa4, nullptr, "Opcode is not OK.");
    return false;
}

void TriangleMeshBuilder::SortTriangles(const u32* order)
{
    const u32 count = Mesh.NbTriangles;
    if (!count)
        return;
    Reorder(Mesh.Triangles, order, count, 0xfa);
    Mesh.MeshInterface.SetPointers(Mesh.Triangles, Mesh.Vertices);
    Reorder(Mesh.Materials, order, count, 0xfa);
    if (Mesh.FaceRemap)
        Reorder(Mesh.FaceRemap, order, count, 0xfc);
    else
        std::copy(order, order + count, Mesh.FaceRemap = Allocate<u32>(count, 0xfc));
    Reorder(Mesh.ConvexParts, order, count, 0x100);
    if (Mesh.NbFlatParts < 0x100)
    {
        u8* parts = static_cast<u8*>(Mesh.FlatParts);
        Reorder(parts, order, count, 0xff);
        Mesh.FlatParts = parts;
    }
    else
    {
        u16* parts = static_cast<u16*>(Mesh.FlatParts);
        Reorder(parts, order, count, 0x100);
        Mesh.FlatParts = parts;
    }
}

void TriangleMeshBuilder::ComputeBounds()
{
    constexpr NxReal EPSILON_SCALE = 2.3841858e-07f; // 2^-22
    NxVec3 low = Mesh.Vertices[0], high = low;
    for (u32 i = 1; i < Mesh.NbVertices; ++i)
    {
        const NxVec3& p = Mesh.Vertices[i];
        low = {std::min(low.x, p.x), std::min(low.y, p.y), std::min(low.z, p.z)};
        high = {std::max(high.x, p.x), std::max(high.y, p.y), std::max(high.z, p.z)};
    }
    GeomEpsilon = std::max(std::max(high.x, high.y), high.z) * EPSILON_SCALE;
    if (HeightFieldSide < 3)
        (&(HeightFieldExtent >= 0.0f ? high : low).x)[HeightFieldSide] = HeightFieldExtent;
    Bounds.min = low;
    Bounds.max = high;
    CheckHeightField();
    NxSphere sphere;
    ComputeBoundingSphere(Mesh.Vertices, Mesh.NbVertices, sphere);
    SphereCenter = sphere.center;
    SphereRadius = sphere.radius;
}

// with 829174a8: a side that another triangle takes care of gets its bit, and so does one that is flat or hollow.
void TriangleMeshBuilder::ComputeEdgeFlags()
{
    Replace<u8>(Mesh.ExtraTrigData, nullptr);
    const u32 count = Mesh.NbTriangles;
    if (count >= MAX_TRIANGLES)
    {
        NxReportError(NXE_INVALID_PARAMETER, INTERNAL_FILE, 0x2f0, nullptr, "TriangleMesh: mesh is too big for this algo!");
        return;
    }
    u8* const flags = Mesh.ExtraTrigData = Allocate<u8>(count, 0x14);
    std::fill(flags, flags + count, u8(0));
    std::vector<MeshSide> sides;
    for (u32 i = 0; i < count; ++i)
    {
        const u32* const v = Mesh.Triangles[i].Vertex;
        sides.push_back({std::min(v[0], v[1]), std::max(v[0], v[1]), i, 0});
        sides.push_back({std::min(v[0], v[2]), std::max(v[0], v[2]), i, 1});
        sides.push_back({std::min(v[1], v[2]), std::max(v[1], v[2]), i, 2});
    }
    SortSides(sides.data(), 0, static_cast<s32>(sides.size()) - 1);
    for (size_t i = 0; i < sides.size();)
    {
        const MeshSide& first = sides[i++];
        const size_t second = i;
        for (; i < sides.size() && !(first < sides[i]); ++i)
            flags[sides[i].Triangle] |= 1 << sides[i].Side;
        if (i == second)
            continue;
        const MeshSide& other = sides[second];
        const NxVec3 normal = UnitNormal(Mesh.Triangles[first.Triangle], Mesh.Vertices);
        const NxVec3 otherNormal = UnitNormal(Mesh.Triangles[other.Triangle], Mesh.Vertices);
        if (!(FusedDot(otherNormal.x, normal.x, otherNormal.z, normal.z, otherNormal.y, normal.y) > 1.0f - Mesh.ConvexEdgeThreshold))
        {
            const u32* const v = Mesh.Triangles[other.Triangle].Vertex;
            const NxVec3 up = Mesh.Vertices[v[2 - other.Side]] - Mesh.Vertices[v[other.Side == 2 ? 1 : 0]];
            if (!(FusedDot(up.x, normal.x, up.z, normal.z, up.y, normal.y) > 0.0f))
                continue;
        }
        flags[first.Triangle] |= 1 << first.Side;
    }
}

bool TriangleMeshBuilder::Save(NxStream& stream)
{
    const bool mismatch = NxPlatformMismatch();
    if (!WriteHeader('M', 'E', 'S', 'H', MESH_VERSION, mismatch, stream))
        return false;
    const u32 count = Mesh.NbTriangles;
    const u32* const indices = Mesh.Triangles->Vertex;
    const u32 highest = count ? *std::max_element(indices, indices + count * 3) : 0;
    u32 flags = highest <= 0xff ? MESH_BYTE_INDICES : highest <= 0xffff ? MESH_WORD_INDICES : 0;
    if (Mesh.Materials)
        flags |= MESH_HAS_MATERIALS;
    if (Mesh.FaceRemap)
        flags |= MESH_HAS_FACE_REMAP;
    if (Mesh.Flags & NX_MF_HARDWARE_MESH)
        flags |= MESH_IS_HARDWARE;
    WriteDword(flags, mismatch, stream);
    WriteFloat(Mesh.ConvexEdgeThreshold, mismatch, stream);
    WriteDword(HeightFieldSide, mismatch, stream);
    WriteFloat(HeightFieldExtent, mismatch, stream);
    WriteDword(Mesh.NbVertices, mismatch, stream);
    WriteDword(count, mismatch, stream);
    WriteFloatBuffer(&Mesh.Vertices->x, Mesh.NbVertices * 3, mismatch, stream);
    for (u32 i = 0; i < count * 3; ++i)
    {
        if (flags & MESH_BYTE_INDICES)
            stream.storeByte(static_cast<NxU8>(indices[i]));
        else if (flags & MESH_WORD_INDICES)
            WriteWord(static_cast<u16>(indices[i]), mismatch, stream);
        else
            WriteDword(indices[i], mismatch, stream);
    }
    if (Mesh.Materials)
        WriteWordBuffer(Mesh.Materials, count, mismatch, stream);
    if (Mesh.FaceRemap)
    {
        const u32 last = ComputeMaxIndex(Mesh.FaceRemap, count);
        WriteDword(last, mismatch, stream);
        StoreIndices(last, count, Mesh.FaceRemap, stream, mismatch);
    }
    WriteDword(Mesh.NbConvexParts, mismatch, stream);
    WriteDword(Mesh.NbFlatParts, mismatch, stream);
    if (Mesh.NbConvexParts)
        WriteWordBuffer(Mesh.ConvexParts, count, mismatch, stream);
    if (Mesh.FlatParts && Mesh.NbFlatParts < 0x100)
        stream.storeBuffer(Mesh.FlatParts, count);
    else if (Mesh.FlatParts)
        WriteWordBuffer(static_cast<const u16*>(Mesh.FlatParts), count, mismatch, stream);

    // 82916930
    CustomArray model;
    Mesh.CollisionModel->Save(mismatch == NxHostIsBigEndian, model);
    const u32 modelSize = model.GetOffset();
    WriteDword(modelSize, mismatch, stream);
    stream.storeBuffer(model.Collapse(), modelSize);

    WriteFloat(GeomEpsilon, mismatch, stream);
    WriteFloatBuffer(&SphereCenter.x, 3, mismatch, stream);
    WriteFloat(SphereRadius, mismatch, stream);
    WriteFloatBuffer(&Bounds.min.x, 3, mismatch, stream);
    WriteFloatBuffer(&Bounds.max.x, 3, mismatch, stream);
    if (ComputeMassInfo())
    {
        WriteFloat(MassInfo.mass, mismatch, stream);
        WriteFloatBuffer(&MassInfo.inertia.m[0][0], 9, mismatch, stream);
        WriteFloatBuffer(&MassInfo.center.x, 3, mismatch, stream);
    }
    else
        WriteFloat(-1.0f, mismatch, stream);

    u8* const edgeFlags = Mesh.ExtraTrigData;
    if (!edgeFlags)
    {
        WriteDword(0, mismatch, stream);
        return true;
    }
    if (!Mesh.Edges)
        Mesh.ComputeEdges();
    if (Mesh.Edges && Mesh.Edges->GetNbFaces() == count)
    {
        // the sides 01, 12 and 20 that are active.
        for (u32 i = 0; i < count; ++i)
            for (u32 side = 0; side < 3; ++side)
                if (Mesh.Edges->GetEdgeTriangles()[i].Link[side] >> 31)
                    edgeFlags[i] |= 8 << side;
    }
    WriteDword(count, mismatch, stream);
    stream.storeBuffer(edgeFlags, count);
    return true;
}
