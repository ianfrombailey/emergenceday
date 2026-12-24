#include "MeshBuilder2.h"

#include "IceCore.h"
#include "VertexWelder.h"

#include <cmath>
#include <cstring>

namespace
{
constexpr u32 VERTEX = 0, UV = 1, COLOR = 2;
}

bool MeshBuilder2::Init(const MeshBuilderCreate& create)
{
    *this = MeshBuilder2();
    Flags = create.Flags;
    const u32 counts[3] = {create.VertexCount, create.UVCount, create.ColorCount};
    const NxVec3* const lists[3] = {create.Vertices, create.UVs, create.Colors};
    for (u32 kind = 0; kind < 3; ++kind)
    {
        Points[kind].resize(counts[kind]);
        if (lists[kind])
            Points[kind].assign(lists[kind], lists[kind] + counts[kind]);
    }
    if (!Flags.UseW)
        for (NxVec3& uv : Points[UV])
            uv.z = 0.0f;
    MaxFaces = create.FaceCount;
    if (!MaxFaces)
        return false;
    Faces.reserve(MaxFaces);
    Corners.reserve(size_t(MaxFaces) * 3);
    return true;
}

bool MeshBuilder2::AddFace(const MeshBuilderFace& face)
{
    if (Faces.size() == MaxFaces || face.Index > MaxFaces)
        return false;
    if (Flags.RemoveZeroFaces && face.Vertices)
    {
        const u32* const v = face.Vertices;
        if (v[0] == v[1] || v[0] == v[2] || v[1] == v[2])
            return true;
        const std::vector<NxVec3>& points = Points[VERTEX];
        const NxVec3 cross = (points[v[0]] - points[v[1]]).Cross(points[v[0]] - points[v[2]]);
        if (cross.z * cross.z + (cross.x * cross.x + cross.y * cross.y) == 0.0f)
            return true;
    }

    Face added = {};
    added.Material = face.Material;
    added.SmoothingGroups = Flags.ComputeVertexNormals ? face.SmoothingGroups : 1;
    added.Index = face.Index;
    const u32* const lists[3] = {face.Vertices, face.UVs, face.Colors};
    const u32 order[3] = {0, face.Flip ? 2u : 1u, face.Flip ? 1u : 2u};
    for (u32 i = 0; i < 3; ++i)
    {
        Corner corner = {{MESH_NO_VALUE, MESH_NO_VALUE, MESH_NO_VALUE}};
        for (u32 kind = 0; kind < 3; ++kind)
            if (lists[kind])
            {
                corner.V[kind] = lists[kind][order[i]];
                if (corner.V[kind] >= Points[kind].size())
                    corner.V[kind] = 0;
            }
        added.Corners[i] = static_cast<u32>(Corners.size());
        Corners.push_back(corner);
    }
    Faces.push_back(added);
    return true;
}

// keeps the order of the used points when all are different.
void MeshBuilder2::WeldList(std::vector<NxVec3>& points, u32 kind)
{
    if (points.empty())
        return;
    std::vector<u32> numbers(points.size(), MESH_NO_VALUE);
    for (const Corner& corner : Corners)
        if (corner.V[kind] != MESH_NO_VALUE)
            numbers[corner.V[kind]] = 0;
    std::vector<NxVec3> used;
    for (size_t i = 0; i < points.size(); ++i)
        if (numbers[i] != MESH_NO_VALUE)
        {
            numbers[i] = static_cast<u32>(used.size());
            used.push_back(points[i]);
        }
    const auto renumber = [&](const std::vector<u32>& to) {
        for (Corner& corner : Corners)
            if (corner.V[kind] != MESH_NO_VALUE)
                corner.V[kind] = to[corner.V[kind]];
    };
    renumber(numbers);

    WeldedPoints welded = WeldPoints(used.data(), static_cast<u32>(used.size()));
    if (welded.Points.size() == used.size())
    {
        points = std::move(used);
        return;
    }
    renumber(welded.Remap);
    points = std::move(welded.Points);
    if (kind != VERTEX)
        return;
    std::vector<Face> kept;
    for (const Face& face : Faces)
    {
        const u32 a = Corners[face.Corners[0]].V[VERTEX], b = Corners[face.Corners[1]].V[VERTEX], c = Corners[face.Corners[2]].V[VERTEX];
        if (a != b && a != c && b != c)
            kept.push_back(face);
    }
    Faces = std::move(kept);
}

bool MeshBuilder2::WeldVertices()
{
    if (!Flags.KeepVertices)
        WeldList(Points[VERTEX], VERTEX);
    WeldList(Points[UV], UV);
    WeldList(Points[COLOR], COLOR);
    return !Faces.empty();
}

// a face without a smoothing group gets points of its own, so its normals stay sharp.
void MeshBuilder2::SplitUnsmoothedFaces()
{
    if (!Flags.ComputeVertexNormals)
        return;
    std::vector<NxVec3>& points = Points[VERTEX];
    for (Face& face : Faces)
    {
        if (face.SmoothingGroups)
            continue;
        if (!Flags.KeepVertices)
            for (u32 corner : face.Corners)
            {
                const NxVec3 point = points[Corners[corner].V[VERTEX]];
                Corners[corner].V[VERTEX] = static_cast<u32>(points.size());
                points.push_back(point);
            }
        face.SmoothingGroups = MESH_NO_VALUE;
    }
}

void MeshBuilder2::WeldCorners()
{
    // the welder only looks at the bits.
    std::vector<NxVec3> triples(Corners.size());
    static_assert(sizeof(Corner) == sizeof(NxVec3));
    std::memcpy(static_cast<void*>(triples.data()), Corners.data(), Corners.size() * sizeof(Corner));
    const WeldedPoints welded = WeldPoints(triples.data(), static_cast<u32>(triples.size()));
    for (Face& face : Faces)
        for (u32& corner : face.Corners)
            corner = welded.Remap[corner];
    Corners.resize(welded.Points.size());
    std::memcpy(static_cast<void*>(Corners.data()), welded.Points.data(), Corners.size() * sizeof(Corner));
}

bool MeshBuilder2::ComputeNormals()
{
    if (!Flags.ComputeFaceNormals && !Flags.ComputeVertexNormals)
        return true;
    const std::vector<NxVec3>& points = Points[VERTEX];
    if (points.empty() || Corners.empty() || Faces.empty())
        return false;
    for (Face& face : Faces)
    {
        const NxVec3& middle = points[Corners[face.Corners[1]].V[VERTEX]];
        const NxVec3 toLast = points[Corners[face.Corners[2]].V[VERTEX]] - middle;
        const NxVec3 toFirst = points[Corners[face.Corners[0]].V[VERTEX]] - middle;
        face.Normal = toLast.Cross(toFirst);
        const NxReal square = face.Normal.Dot(face.Normal);
        if (square != 0.0f)
            face.Normal = face.Normal * (1.0f / std::sqrt(square));
    }

    Valences.assign(points.size(), 0);
    for (const Face& face : Faces)
        for (u32 corner : face.Corners)
            ++Valences[Corners[corner].V[VERTEX]];
    Offsets.assign(points.size(), 0);
    for (size_t i = 1; i < points.size(); ++i)
        Offsets[i] = Offsets[i - 1] + Valences[i - 1];
    VertexFaces.resize(Faces.size() * 3);
    std::vector<u32> next = Offsets;
    for (size_t i = 0; i < Faces.size(); ++i)
        for (u32 corner : Faces[i].Corners)
            VertexFaces[next[Corners[corner].V[VERTEX]]++] = static_cast<u32>(i);
    return true;
}

void MeshBuilder2::WritePoints(MeshBuilderResult& result) const
{
    if (Flags.ComputeFaceNormals)
        for (const Face& face : Faces)
            result.FaceNormals.push_back(face.Normal);
    if (Flags.IndexedVertices)
        result.Vertices = Points[VERTEX];
    if (Flags.IndexedUVs)
        for (const NxVec3& uv : Points[UV])
            result.UVs.insert(result.UVs.end(), &uv.x, &uv.x + (Flags.UseW ? 3 : 2));
    if (Flags.IndexedColors)
        result.Colors = Points[COLOR];
}

// in the order the faces use them.
std::vector<MeshBuilder2::PartVertex> MeshBuilder2::NumberVertices(MeshBuilderResult& result, const std::vector<u32>& faces)
{
    std::vector<u32> numbers(Corners.size(), MESH_NO_VALUE);
    if (Flags.IndexParts)
        NextVertex = 0;
    std::vector<PartVertex> vertices;
    for (u32 index : faces)
    {
        Face& face = Faces[index];
        for (u32 i = 0; i < 3; ++i)
        {
            u32& number = numbers[face.Corners[i]];
            if (number == MESH_NO_VALUE)
            {
                vertices.push_back({Corners[face.Corners[i]], face.SmoothingGroups});
                number = NextVertex++;
            }
            face.V[i] = number;
        }
    }
    result.Parts.back().FaceCount = static_cast<u32>(faces.size());
    result.Parts.back().VertexCount = static_cast<u32>(vertices.size());
    return vertices;
}

NxVec3 MeshBuilder2::ComputeVertexNormal(MeshBuilderResult& result, const PartVertex& vertex) const
{
    NxVec3 sum;
    const size_t start = result.VertexFaces.size();
    if (Flags.WriteVertexFaces)
        result.VertexFaces.push_back(0);
    const std::vector<NxVec3>& points = Points[VERTEX];
    const u32 center = vertex.Refs.V[VERTEX];
    for (u32 i = 0; i < Valences[center]; ++i)
    {
        const u32 index = VertexFaces[Offsets[center] + i];
        const Face& face = Faces[index];
        if (!(face.SmoothingGroups & vertex.SmoothingGroups))
            continue;
        if (Flags.AngleWeights)
        {
            const u32 v[3] = {Corners[face.Corners[0]].V[VERTEX], Corners[face.Corners[1]].V[VERTEX], Corners[face.Corners[2]].V[VERTEX]};
            u32 a = 0, b = 0;
            if (center == v[0])
                a = 2, b = 1;
            else if (center == v[1])
                a = 2;
            else if (center == v[2])
                b = 1;
            const NxVec3 toA = points[v[a]] - points[center], toB = points[v[b]] - points[center];
            const NxVec3 cross = toA.Cross(toB);
            const double angle = std::atan2(static_cast<double>(std::sqrt(cross.Dot(cross))), static_cast<double>(toA.Dot(toB)));
            sum = sum + face.Normal * static_cast<NxReal>(angle);
        }
        else
            sum = sum + face.Normal;
        if (Flags.WriteVertexFaces)
        {
            result.VertexFaces.push_back(index);
            ++result.VertexFaces[start];
        }
    }
    const NxReal square = sum.Dot(sum);
    return square != 0.0f ? sum * (1.0f / std::sqrt(square)) : sum;
}

void MeshBuilder2::BuildPart(MeshBuilderResult& result, const std::vector<u32>& faces, u32 material, u32 groups)
{
    result.Parts.push_back({material, groups, 0, 0, 0});
    for (const PartVertex& vertex : NumberVertices(result, faces))
    {
        const u32* const refs = vertex.Refs.V;
        if (!Points[UV].empty())
        {
            if (Flags.IndexedUVs)
                result.UVRefs.push_back(refs[UV]);
            else
            {
                const NxVec3 uv = refs[UV] == MESH_NO_VALUE ? NxVec3() : Points[UV][refs[UV]];
                result.UVs.insert(result.UVs.end(), &uv.x, &uv.x + (Flags.UseW ? 3 : 2));
            }
        }
        if (!Points[COLOR].empty())
        {
            if (Flags.IndexedColors)
                result.ColorRefs.push_back(refs[COLOR]);
            else
                result.Colors.push_back(refs[COLOR] == MESH_NO_VALUE ? NxVec3() : Points[COLOR][refs[COLOR]]);
        }
        if (Flags.ComputeVertexNormals)
            result.VertexNormals.push_back(ComputeVertexNormal(result, vertex));
        if (!Points[VERTEX].empty())
        {
            if (Flags.IndexedVertices)
                result.VertexRefs.push_back(refs[VERTEX]);
            else
                result.Vertices.push_back(Points[VERTEX][refs[VERTEX]]);
        }
    }
    result.FacesPerPart.push_back(static_cast<u32>(faces.size()));
    for (u32 index : faces)
    {
        result.Corners.insert(result.Corners.end(), Faces[index].V, Faces[index].V + 3);
        FaceOrder.push_back(index);
    }
}

void MeshBuilder2::BuildParts(MeshBuilderResult& result)
{
    const u32 count = static_cast<u32>(Faces.size());
    std::vector<u32> groups(count), materials(count);
    for (u32 i = 0; i < count; ++i)
    {
        groups[i] = Faces[i].SmoothingGroups;
        materials[i] = Faces[i].Material;
    }
    RadixSort sorter;
    const u32* const order = sorter.Sort(groups.data(), count, RADIX_UNSIGNED).Sort(materials.data(), count, RADIX_UNSIGNED).GetRanks();
    std::vector<u32> part;
    for (u32 i = 0; i < count; ++i)
    {
        const u32 face = order[i];
        if (!part.empty() && (materials[face] != materials[part[0]] || groups[face] != groups[part[0]]))
        {
            BuildPart(result, part, materials[part[0]], groups[part[0]]);
            part.clear();
        }
        part.push_back(face);
    }
    BuildPart(result, part, materials[part[0]], groups[part[0]]);
}

void MeshBuilder2::MakeMaterials(MeshBuilderResult& result)
{
    for (const MeshPart& part : result.Parts)
    {
        if (result.Materials.empty() || result.Materials.back().Material != part.Material)
            result.Materials.push_back({part.Material, 0, 0, 0});
        MeshMaterial& material = result.Materials.back();
        material.FaceCount += part.FaceCount;
        material.VertexCount += part.VertexCount;
        ++material.PartCount;
        result.VertexCount += part.VertexCount;
    }
}

bool MeshBuilder2::Build(MeshBuilderResult& result)
{
    result = MeshBuilderResult();
    if (Faces.empty() || !WeldVertices())
        return false;
    SplitUnsmoothedFaces();
    WeldCorners();
    if (!ComputeNormals())
        return false;
    WritePoints(result);
    BuildParts(result);
    MakeMaterials(result);

    // the faces around the vertices get the numbers of the new order.
    if (!result.VertexFaces.empty())
    {
        std::vector<u32> places(Faces.size());
        for (u32 i = 0; i < FaceOrder.size(); ++i)
            places[FaceOrder[i]] = i;
        for (size_t i = 0; i < result.VertexFaces.size();)
            for (u32 count = result.VertexFaces[i++]; count; --count, ++i)
                result.VertexFaces[i] = places[result.VertexFaces[i]];
    }
    bool moved = false;
    for (u32 i = 0; i < FaceOrder.size(); ++i)
    {
        FaceOrder[i] = Faces[FaceOrder[i]].Index;
        moved |= FaceOrder[i] != i;
    }
    if (moved)
        result.FaceRemap = std::move(FaceOrder);
    return true;
}
