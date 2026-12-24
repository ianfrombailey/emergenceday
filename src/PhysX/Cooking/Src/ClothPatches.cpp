#include "ClothMeshBuilder.h"
#include "IndexSort.h"

#include <algorithm>
#include <array>
#include <cfloat>
#include <cmath>

namespace
{
constexpr s32 NONE = -1;
constexpr s32 PATCH_BYTES = 0x3c0;
constexpr s32 TEARABLE_PATCH_BYTES = 0x230;
constexpr s32 VERTEX_BYTES = 16;
constexpr s32 CONSTRAINT_BYTES = 8;
constexpr u32 MAX_GROUPS = 9;

struct Box
{
    NxVec3 Min{FLT_MAX, FLT_MAX, FLT_MAX};
    NxVec3 Max{-FLT_MAX, -FLT_MAX, -FLT_MAX};

    void Include(const NxVec3& p)
    {
        Min = {std::min(Min.x, p.x), std::min(Min.y, p.y), std::min(Min.z, p.z)};
        Max = {std::max(Max.x, p.x), std::max(Max.y, p.y), std::max(Max.z, p.z)};
    }
    bool Contains(const NxVec3& p) const
    {
        return p.x >= Min.x && p.x <= Max.x && p.y >= Min.y && p.y <= Max.y && p.z >= Min.z && p.z <= Max.z;
    }
};

// where a vertex goes: its patch, its place in that patch and its old number.
struct VertexPlace
{
    s32 Patch;
    s32 Index;
    s32 Vertex;

    bool operator<(const VertexPlace& other) const { return Patch != other.Patch ? Patch < other.Patch : Index < other.Index; }
};

// packs the edges into patches that fit the memory of the hardware. patches of one group share no vertex.
class ClothPatchBuilder
{
public:
    ClothPatchBuilder(bool tearable, const std::vector<NxVec3>& points, const std::vector<ClothEdge>& edges,
                      std::vector<u32>& vertexMap, std::vector<u32>& groupStarts, std::vector<std::unique_ptr<ClothPatch>>& patches)
        : MaxBytes(tearable ? TEARABLE_PATCH_BYTES : PATCH_BYTES), Points(points), Edges(edges), VertexMap(vertexMap),
          GroupStarts(groupStarts), Patches(patches)
    {
    }

    void Build();                                       // 8291d798
    void BuildVertexMap();                              // 8291fb78

private:
    struct Best
    {
        s32 Edge = NONE;
        s32 Count = NONE;
        NxReal Size = FLT_MAX;
    };

    void ListVertexEdges();                             // 8291cea8
    void Rate(u32 edge, Best& best) const;              // 8291cbc8
    void PlaceFreeVertices();
    void AddEdge(u32 edge);
    void FinishPatch();
    static std::array<u32, 4> Corners(const ClothEdge& edge) { return {edge.V0, edge.V1, edge.Opposite0, edge.Opposite1}; }
    s32 PatchNumber() const { return static_cast<s32>(Patches.size()); }

    s32 MaxBytes;
    const std::vector<NxVec3>& Points;
    const std::vector<ClothEdge>& Edges;
    std::vector<u32>& VertexMap;
    std::vector<u32>& GroupStarts;
    std::vector<std::unique_ptr<ClothPatch>>& Patches;

    std::vector<std::vector<u32>> VertexEdges;
    std::vector<std::vector<s32>> VertexPatch;          // for each group the patch of each vertex
    std::vector<s32> EdgePatch;
    std::unique_ptr<ClothPatch> Current;
    Box Bounds;
    s32 Bytes = 0;
    std::vector<u32> Frontier;                          // edges at the vertices of the current patch
};

void ClothPatchBuilder::ListVertexEdges()
{
    VertexEdges.assign(Points.size(), {});
    for (u32 i = 0; i < Edges.size(); ++i)
        for (u32 vertex : Corners(Edges[i]))
            if (vertex != ClothEdge::NONE)
                VertexEdges[vertex].push_back(i);
}

// counts the corners that are in the patch already. an edge at another patch of the group does not count.
void ClothPatchBuilder::Rate(u32 index, Best& best) const
{
    const ClothEdge& edge = Edges[index];
    s32 count = 0;
    for (u32 vertex : Corners(edge))
    {
        const s32 patch = vertex == ClothEdge::NONE ? PatchNumber() : VertexPatch.back()[vertex];
        if (patch == PatchNumber())
            ++count;
        else if (patch >= 0)
            count = -10;
    }
    NxReal size = best.Size;
    if (count >= 1)
    {
        Box box = Bounds;
        box.Include(Points[edge.V0]);
        box.Include(Points[edge.V1]);
        if (edge.Opposite1 != ClothEdge::NONE)
        {
            box.Include(Points[edge.Opposite0]);
            box.Include(Points[edge.Opposite1]);
        }
        const NxVec3 d = box.Max - box.Min;
        size = std::fabs(d.z - d.x) + std::fabs(d.y - d.z) + std::fabs(d.x - d.y);
    }
    if (count > best.Count || (count == best.Count && size < best.Size))
        best = {static_cast<s32>(index), count, size};
}

void ClothPatchBuilder::FinishPatch()
{
    Patches.push_back(std::move(Current));
    Current = std::make_unique<ClothPatch>();
    Bounds = Box();
    Bytes = 0;
    Frontier.clear();
}

// puts the vertices without an edge into the first group, in a patch around them if one has room.
void ClothPatchBuilder::PlaceFreeVertices()
{
    std::vector<s32>& vertexPatch = VertexPatch.front();
    std::vector<s32> room;
    std::vector<Box> boxes;
    for (const auto& patch : Patches)
    {
        const s32 used = static_cast<s32>(patch->Vertices.size() * 2 + patch->Constraints.size()) * CONSTRAINT_BYTES;
        room.push_back((MaxBytes - used) / VERTEX_BYTES);
        Box box;
        for (u32 vertex : patch->Vertices)
            box.Include(Points[vertex]);
        boxes.push_back(box);
    }
    for (u32 vertex = 0; vertex < Points.size(); ++vertex)
    {
        if (vertexPatch[vertex] != NONE)
            continue;
        s32 place = NONE;
        for (s32 i = 0; i < PatchNumber(); ++i)
        {
            if (room[i] <= 0)
                continue;
            if (boxes[i].Contains(Points[vertex]))
            {
                place = i;
                break;
            }
            if (place == NONE)
                place = i;
        }
        if (place == NONE)
        {
            // the patch in work takes the vertex, its room is not checked.
            FinishPatch();
            room.push_back(MaxBytes / VERTEX_BYTES);
            boxes.emplace_back();
            place = PatchNumber() - 1;
        }
        vertexPatch[vertex] = place;
        --room[place];
        boxes[place].Include(Points[vertex]);
        Patches[place]->Vertices.push_back(vertex);
    }
}

void ClothPatchBuilder::AddEdge(u32 index)
{
    const ClothEdge& edge = Edges[index];
    std::vector<s32>& vertexPatch = VertexPatch.back();
    EdgePatch[index] = PatchNumber();
    Bytes += CONSTRAINT_BYTES;
    ClothPatchConstraint constraint{{0xffff, 0xffff, 0xffff, 0xffff}, ClothEdge::NONE, {edge.Length, edge.BendLength, edge.Angle}, {}};
    const std::array<u32, 4> corners = Corners(edge);
    for (size_t i = 0; i < corners.size(); ++i)
    {
        const u32 vertex = corners[i];
        if (vertex == ClothEdge::NONE)
            continue;
        std::vector<u32>& vertices = Current->Vertices;
        if (vertexPatch[vertex] != PatchNumber())
        {
            Bytes += VERTEX_BYTES;
            vertexPatch[vertex] = PatchNumber();
            vertices.push_back(vertex);
            for (u32 other : VertexEdges[vertex])
                if (EdgePatch[other] == NONE)
                    Frontier.push_back(other);
        }
        const auto found = std::find(vertices.begin(), vertices.end(), vertex);
        if (found != vertices.end())
            constraint.Words[i] = static_cast<u16>(found - vertices.begin());
    }
    Current->Constraints.push_back(constraint);
    Bounds.Include(Points[edge.V0]);
    Bounds.Include(Points[edge.V1]);
    if (edge.Opposite1 != ClothEdge::NONE)
    {
        Bounds.Include(Points[edge.Opposite0]);
        Bounds.Include(Points[edge.Opposite1]);
    }
}

void ClothPatchBuilder::Build()
{
    EdgePatch.assign(Edges.size(), NONE);
    VertexPatch.assign(1, std::vector<s32>(Points.size(), NONE));
    Current = std::make_unique<ClothPatch>();
    GroupStarts.assign(1, 0);
    ListVertexEdges();
    while (true)
    {
        Best best;
        bool open = false;
        for (u32 edge : Frontier)
            if (EdgePatch[edge] == NONE)
            {
                Rate(edge, best);
                open = true;
            }
        if (best.Edge == NONE)
            for (u32 edge = 0; edge < Edges.size(); ++edge)
                if (EdgePatch[edge] == NONE)
                {
                    Rate(edge, best);
                    open = true;
                }
        if (!open)
            break;
        if (best.Edge != NONE)
        {
            AddEdge(static_cast<u32>(best.Edge));
            if (Bytes + CONSTRAINT_BYTES + 4 * VERTEX_BYTES > MaxBytes)
                FinishPatch();
            continue;
        }
        // every edge that is left touches a patch of this group.
        if (VertexPatch.size() == 1)
            PlaceFreeVertices();
        if (VertexPatch.size() == MAX_GROUPS)
            break;
        VertexPatch.emplace_back(Points.size(), NONE);
        if (Bytes > 0)
            FinishPatch();
        GroupStarts.push_back(static_cast<u32>(Patches.size()));
    }
    if (!Current->Vertices.empty() && !Current->Constraints.empty())
        Patches.push_back(std::move(Current));
}

// numbers the vertices in the order of the patches of the first three groups.
void ClothPatchBuilder::BuildVertexMap()
{
    const u32 count = static_cast<u32>(Points.size());
    std::vector<VertexPlace> places;
    for (u32 i = 0; i < count; ++i)
    {
        s32 patch = NONE;
        for (size_t group = 0; group < VertexPatch.size() && group < 3 && patch == NONE; ++group)
            patch = VertexPatch[group][i];
        places.push_back({patch, NONE, static_cast<s32>(i)});
    }
    for (s32 i = 0; i < PatchNumber(); ++i)
    {
        const std::vector<u32>& vertices = Patches[i]->Vertices;
        for (size_t k = 0; k < vertices.size(); ++k)
            if (places[vertices[k]].Patch == i)
                places[vertices[k]].Index = static_cast<s32>(k);
    }
    Sort(places);
    VertexMap.assign(count, 0);
    for (u32 i = 0; i < count; ++i)
        VertexMap[places[i].Vertex] = i;
}
}

void ClothMeshBuilder::BuildPatches()
{
    ClothPatchBuilder builder(Flags & NX_CLOTH_MESH_TEARABLE, Points, Edges, VertexMap, GroupStarts, Patches);
    builder.Build();
    builder.BuildVertexMap();
}
