#include "ClothMeshBuilder.h"

#include "FusedMath.h"
#include "IndexSort.h"
#include "NxStream.h"

#include <algorithm>
#include <utility>

namespace
{
constexpr u32 CLOTH_VERSION = 2;

struct SortedTriangle
{
    u32 Vertices[3];
    u32 Index;

    bool operator<(const SortedTriangle& other) const
    {
        return std::lexicographical_compare(Vertices, Vertices + 3, other.Vertices, other.Vertices + 3);
    }
};

struct SortedEdge
{
    u32 V0, V1;
    u32 Opposite;
    u32 Triangle;

    bool operator<(const SortedEdge& other) const { return V0 != other.V0 ? V0 < other.V0 : V1 < other.V1; }
    bool operator==(const SortedEdge& other) const { return V0 == other.V0 && V1 == other.V1; }
};

SortedEdge MakeEdge(u32 a, u32 b, u32 opposite, u32 triangle)
{
    return {std::min(a, b), std::max(a, b), opposite, triangle};
}

template <class T>
const T& At(const void* items, u32 stride, u32 index)
{
    return *reinterpret_cast<const T*>(static_cast<const u8*>(items) + size_t(stride) * index);
}

void Scale(NxVec3& v, NxReal length)
{
    if (length != 0.0f)
        v *= 1.0f / length;
}

// the angle between the triangles a b c and a b d. the hardware gets an arc cosine from a series.
NxReal FoldAngle(const NxVec3& a, const NxVec3& b, const NxVec3& c, const NxVec3& d, u32 target)
{
    constexpr NxReal PI = 3.141592741f;
    constexpr NxReal HALF_PI = 1.570796371f;
    NxVec3 n0 = FusedCross(b - a, c - a);
    Scale(n0, std::sqrt(FusedDot(n0.y, n0.y, n0.x, n0.x, n0.z, n0.z)));
    NxVec3 n1 = FusedCross(b - a, d - a);
    Scale(n1, std::sqrt(FusedDot(n1.x, n1.x, n1.z, n1.z, n1.y, n1.y)));
    const NxReal cosine = FusedDot(n1.x, n0.x, n1.z, n0.z, n1.y, n0.y);
    if (target == NX_CLOTH_MESH_SOFTWARE)
        return !(cosine < 1.0f) ? 0.0f : !(cosine > -1.0f) ? PI : static_cast<NxReal>(std::acos(static_cast<f64>(cosine)));
    const NxReal square = cosine * cosine;
    NxReal series = std::fma(square * 0.030381944f, square, 0.044642858f);
    series = std::fma(series, square, 0.075000003f);
    series = std::fma(series, square, 0.166666672f);
    series = std::fma(series, square, 1.0f);
    return std::fma(-series, cosine, HALF_PI);
}

void WriteDwords(const std::vector<u32>& values, bool mismatch, NxStream& stream)
{
    WriteDword(static_cast<u32>(values.size()), mismatch, stream);
    for (u32 value : values)
        WriteDword(value, mismatch, stream);
}
}

bool IsValid(const NxClothMeshDesc& desc)
{
    if (desc.target != NX_CLOTH_MESH_SOFTWARE && desc.target != NX_CLOTH_MESH_PPU)
        return false;
    if (desc.vertexMasses && desc.vertexMassStrideBytes < sizeof(NxReal))
        return false;
    if (desc.vertexFlags && desc.vertexFlagStrideBytes < sizeof(u32))
        return false;
    if (desc.numVertices > 0xffff && desc.flags & NX_MF_16_BIT_INDICES)
        return false;
    if (!desc.points || desc.pointStrideBytes < sizeof(NxVec3))
        return false;
    return !desc.triangles
        || desc.triangleStrideBytes >= 3 * (desc.flags & NX_MF_16_BIT_INDICES ? sizeof(u16) : sizeof(u32));
}

// 828fba28
bool NxCookClothMesh(const NxClothMeshDesc& desc, NxStream& stream)
{
    if (!NxCookingReady() || !IsValid(desc))
        return false;
    ClothMeshBuilder builder;
    return builder.LoadFromDesc(desc) && builder.Save(stream, NxPlatformMismatch());
}

bool NxCookClothMesh(const NxSimpleTriangleMesh& desc, NxStream& stream)
{
    NxClothMeshDesc cloth;
    static_cast<NxSimpleTriangleMesh&>(cloth) = desc;
    return NxCookClothMesh(cloth, stream);
}

// 82901980
void ClothMeshBuilder::Clear()
{
    Points.clear();
    Triangles.clear();
    Masses.clear();
    VertexFlags.clear();
    TriangleMap.clear();
    Edges.clear();
    Patches.clear();
}

// 82903f58
bool ClothMeshBuilder::LoadFromDesc(const NxClothMeshDesc& desc)
{
    if (!IsValid(desc) || !desc.numVertices || !desc.numTriangles)
        return false;
    Clear();
    Target = desc.target;
    Flags = desc.flags;
    for (u32 i = 0; i < desc.numVertices; ++i)
    {
        Points.push_back(At<NxVec3>(desc.points, desc.pointStrideBytes, i));
        if (desc.vertexMasses)
            Masses.push_back(At<NxReal>(desc.vertexMasses, desc.vertexMassStrideBytes, i));
        if (desc.vertexFlags)
            VertexFlags.push_back(At<u32>(desc.vertexFlags, desc.vertexFlagStrideBytes, i));
    }
    const u32 second = desc.flags & NX_MF_FLIPNORMALS ? 2 : 1;
    for (u32 i = 0; i < desc.numTriangles; ++i)
        for (u32 corner : {0u, second, 3 - second})
        {
            if (desc.flags & NX_MF_16_BIT_INDICES)
                Triangles.push_back((&At<u16>(desc.triangles, desc.triangleStrideBytes, i))[corner]);
            else
                Triangles.push_back((&At<u32>(desc.triangles, desc.triangleStrideBytes, i))[corner]);
        }

    FindEqualTriangles();
    BuildEdges(Target);
    if (Target != NX_CLOTH_MESH_SOFTWARE)
    {
        BuildPatches();
        Edges.clear();
        ApplyVertexMap();
        ReversePatchGroups();
    }
    return true;
}

// 82901a78: triangles with the same three vertices take part in the edges once.
void ClothMeshBuilder::FindEqualTriangles()
{
    std::vector<SortedTriangle> sorted;
    for (u32 i = 0; i < GetTriangleCount(); ++i)
    {
        SortedTriangle triangle{{Triangles[i * 3], Triangles[i * 3 + 1], Triangles[i * 3 + 2]}, i};
        std::sort(triangle.Vertices, triangle.Vertices + 3);
        sorted.push_back(triangle);
    }
    Sort(sorted);
    TriangleMap.assign(GetTriangleCount(), 0);
    for (size_t i = 0; i < sorted.size();)
    {
        const SortedTriangle& first = sorted[i];
        for (; i < sorted.size() && std::equal(first.Vertices, first.Vertices + 3, sorted[i].Vertices); ++i)
            TriangleMap[sorted[i].Index] = first.Index;
    }
}

// 82903490
void ClothMeshBuilder::BuildEdges(u32 target)
{
    std::vector<SortedEdge> sorted;
    for (u32 i = 0; i < GetTriangleCount(); ++i)
    {
        if (TriangleMap[i] != i)
            continue;
        const u32 a = Triangles[i * 3], b = Triangles[i * 3 + 1], c = Triangles[i * 3 + 2];
        sorted.push_back(MakeEdge(a, b, c, i));
        sorted.push_back(MakeEdge(b, c, a, i));
        sorted.push_back(MakeEdge(c, a, b, i));
    }
    Sort(sorted);
    for (size_t i = 0; i < sorted.size();)
    {
        const SortedEdge& first = sorted[i++];
        ClothEdge edge;
        edge.V0 = first.V0;
        edge.V1 = first.V1;
        edge.Opposite0 = first.Opposite;
        const NxVec3 &a = Points[first.V0], &b = Points[first.V1];
        const NxVec3 along = b - a;
        edge.Length = std::sqrt(FusedDot(along.z, along.z, along.x, along.x, along.y, along.y));
        if (i < sorted.size() && sorted[i] == first)
        {
            edge.Opposite1 = sorted[i].Opposite;
            const NxVec3 &c = Points[edge.Opposite0], &d = Points[edge.Opposite1];
            const NxVec3 across = d - c;
            edge.BendLength = std::sqrt(FusedDot(across.z, across.z, across.x, across.x, across.y, across.y));
            edge.Angle = FoldAngle(a, b, c, d, target);
        }
        // a third triangle at the same edge gets nothing.
        while (i < sorted.size() && sorted[i] == first)
            ++i;
        Edges.push_back(edge);
    }
}

void ClothMeshBuilder::ApplyVertexMap()
{
    const auto move = [this](auto& items) {
        auto moved = items;
        for (size_t i = 0; i < items.size(); ++i)
            moved[VertexMap[i]] = items[i];
        items = std::move(moved);
    };
    move(Points);
    move(Masses);
    move(VertexFlags);
    for (u32& vertex : Triangles)
        vertex = VertexMap[vertex];
    for (const auto& patch : Patches)
    {
        bool inOrder = true;
        for (size_t i = 0; i < patch->Vertices.size(); ++i)
        {
            patch->Vertices[i] = VertexMap[patch->Vertices[i]];
            inOrder &= !i || patch->Vertices[i - 1] + 1 == patch->Vertices[i];
        }
        if (inOrder)
            patch->Flags |= ClothPatch::VERTICES_IN_ORDER;
    }
}

// the last group goes first.
void ClothMeshBuilder::ReversePatchGroups()
{
    std::vector<std::unique_ptr<ClothPatch>> patches = std::move(Patches);
    const std::vector<u32> starts = std::move(GroupStarts);
    Patches.clear();
    GroupStarts.clear();
    for (size_t group = starts.size(); group-- > 0;)
    {
        GroupStarts.push_back(static_cast<u32>(Patches.size()));
        const size_t end = group + 1 == starts.size() ? patches.size() : starts[group + 1];
        for (size_t i = starts[group]; i < end; ++i)
        {
            if (!group)
                patches[i]->Flags |= ClothPatch::IN_FIRST_GROUP;
            Patches.push_back(std::move(patches[i]));
        }
    }
}

// 82900f00
bool ClothMeshBuilder::Save(NxStream& stream, bool mismatch) const
{
    if (!WriteHeader('C', 'L', 'T', 'H', CLOTH_VERSION, mismatch, stream))
        return false;
    WriteDword(Target, mismatch, stream);
    WriteDword(Flags, mismatch, stream);
    WriteDword(static_cast<u32>(Points.size()), mismatch, stream);
    for (const NxVec3& p : Points)
        for (NxReal value : {p.x, p.y, p.z})
            WriteFloat(value, mismatch, stream);
    WriteDword(GetTriangleCount(), mismatch, stream);
    for (u32 vertex : Triangles)
        WriteDword(vertex, mismatch, stream);
    WriteDword(static_cast<u32>(Masses.size()), mismatch, stream);
    for (NxReal mass : Masses)
        WriteFloat(mass, mismatch, stream);
    WriteDwords(VertexFlags, mismatch, stream);
    for (u32 first : TriangleMap)
        WriteDword(first, mismatch, stream);
    WriteDword(static_cast<u32>(Edges.size()), mismatch, stream);
    for (const ClothEdge& edge : Edges)
    {
        for (u32 vertex : {edge.V0, edge.V1, edge.Opposite0, edge.Opposite1})
            WriteDword(vertex, mismatch, stream);
        for (NxReal value : {edge.Length, edge.BendLength, edge.Angle})
            WriteFloat(value, mismatch, stream);
    }
    WriteDwords(VertexMap, mismatch, stream);
    WriteDwords(GroupStarts, mismatch, stream);
    WriteDword(static_cast<u32>(Patches.size()), mismatch, stream);
    for (const auto& patch : Patches)
    {
        WriteDword(patch->Flags, mismatch, stream);
        WriteDwords(patch->Vertices, mismatch, stream);
        WriteDword(static_cast<u32>(patch->Constraints.size()), mismatch, stream);
        for (const ClothPatchConstraint& constraint : patch->Constraints)
        {
            for (u16 word : constraint.Words)
                WriteWord(word, mismatch, stream);
            for (NxReal value : constraint.Values)
                WriteFloat(value, mismatch, stream);
        }
    }
    return true;
}

// 82900e60
bool ClothMeshBuilder::SaveToDesc(NxClothMeshDesc& desc) const
{
    desc.numVertices = static_cast<u32>(Points.size());
    desc.numTriangles = GetTriangleCount();
    desc.pointStrideBytes = sizeof(NxVec3);
    desc.triangleStrideBytes = 3 * sizeof(u32);
    desc.points = Points.data();
    desc.triangles = Triangles.data();
    desc.flags = Flags;
    desc.vertexMassStrideBytes = sizeof(NxReal);
    desc.vertexFlagStrideBytes = sizeof(u32);
    desc.vertexMasses = Masses.data();
    desc.vertexFlags = VertexFlags.data();
    desc.target = Target;
    return true;
}

// 829024e0: the lists that the console does not empty first grow with a second load.
bool ClothMeshBuilder::Load(const NxStream& stream)
{
    u32 version;
    bool mismatch = false;
    if (!ReadHeader('C', 'L', 'T', 'H', version, mismatch, stream))
        return false;
    const auto dword = [&] { return ReadDword(mismatch, stream); };
    const auto real = [&] { return ReadFloat(mismatch, stream); };
    const auto readDwords = [&](std::vector<u32>& list, u32 count) {
        for (u32 i = 0; i < count; ++i)
            list.push_back(dword());
    };
    Target = dword();
    Flags = dword();
    Clear();
    for (u32 count = dword(); count; --count)
    {
        const NxReal x = real(), y = real(), z = real();
        Points.push_back({x, y, z});
    }
    const u32 triangleCount = dword();
    readDwords(Triangles, triangleCount * 3);
    for (u32 count = dword(); count; --count)
        Masses.push_back(real());
    readDwords(VertexFlags, dword());
    readDwords(TriangleMap, triangleCount);
    for (u32 count = dword(); count; --count)
    {
        ClothEdge edge;
        for (u32* vertex : {&edge.V0, &edge.V1, &edge.Opposite0, &edge.Opposite1})
            *vertex = dword();
        for (NxReal* value : {&edge.Length, &edge.BendLength, &edge.Angle})
            *value = real();
        Edges.push_back(edge);
    }
    readDwords(VertexMap, dword());
    readDwords(GroupStarts, dword());
    for (u32 count = dword(); count; --count)
    {
        auto patch = std::make_unique<ClothPatch>();
        patch->Flags = dword();
        readDwords(patch->Vertices, dword());
        for (u32 left = dword(); left; --left)
        {
            ClothPatchConstraint constraint{};
            for (u16& word : constraint.Words)
                word = ReadWord(mismatch, stream);
            for (NxReal& value : constraint.Values)
                value = real();
            patch->Constraints.push_back(constraint);
        }
        Patches.push_back(std::move(patch));
    }
    return true;
}
