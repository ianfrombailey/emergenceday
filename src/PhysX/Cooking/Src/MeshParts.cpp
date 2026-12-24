#include "MeshParts.h"

#include "FusedMath.h"
#include "HullTriangles.h"

#include <algorithm>
#include <cmath>

namespace
{
constexpr u32 NONE = 0xffffffff;
constexpr NxReal FLAT_ANGLE = 0.01f;
constexpr NxReal CONVEX_TOLERANCE = 0.001f;

NxReal Side(const HullPlane& plane, const NxVec3& point)
{
    return FusedDot(point.x, plane.Normal.x, point.y, plane.Normal.y, point.z, plane.Normal.z) + plane.Distance;
}

NxVec3 FaceNormal(const Opcode::IndexedTriangle& triangle, const NxVec3* vertices)
{
    const NxVec3& corner = vertices[triangle.Vertex[0]];
    NxVec3 normal = FusedCross(corner - vertices[triangle.Vertex[1]], corner - vertices[triangle.Vertex[2]]);
    const NxReal square = FusedDot(normal.z, normal.z, normal.x, normal.x, normal.y, normal.y);
    if (square != 0.0f)
        normal *= 1.0f / std::sqrt(square);
    return normal;
}

NxReal FoldBetween(const Opcode::IndexedTriangle& a, const Opcode::IndexedTriangle& b, const NxVec3* vertices)
{
    const NxVec3 normal0 = FaceNormal(a, vertices);
    const NxVec3 normal1 = FaceNormal(b, vertices);
    const NxVec3 cross = FusedCross(normal0, normal1);
    const NxReal sine = std::sqrt(FusedDot(cross.z, cross.z, cross.x, cross.x, cross.y, cross.y));
    const NxReal cosine = FusedDot(normal1.x, normal0.x, normal1.z, normal0.z, normal1.y, normal0.y);
    return static_cast<NxReal>(std::fabs(std::atan2(static_cast<f64>(sine), static_cast<f64>(cosine))));
}

// the corner that is not on the edge a, b.
u32 OppositeCorner(const Opcode::IndexedTriangle& triangle, u32 a, u32 b)
{
    const u32* const v = triangle.Vertex;
    const auto isEdge = [a, b](u32 p, u32 q) { return (p == a && q == b) || (p == b && q == a); };
    if (isEdge(v[0], v[1]))
        return v[2];
    if (isEdge(v[0], v[2]))
        return v[1];
    if (isEdge(v[1], v[2]))
        return v[0];
    return NONE;
}
}

bool MeshPartBuilder::Build()
{
    Opcode::EdgeListCreate create;
    create.NbFaces = NbTriangles;
    create.DFaces = Triangles->Vertex;
    create.FacesToEdges = true;
    create.EdgesToFaces = true;
    create.Vertices = Vertices;
    if (!Edges.Init(create) || !Edges.GetNbEdges())
        return false;
    MarkEdges();
    FindFlatParts();
    FindConvexParts();
    NumberFlatParts();
    return true;
}

void MeshPartBuilder::MarkEdges()
{
    const u32 count = Edges.GetNbEdges();
    FlatBorders.assign(count, true);
    ConvexBorders.assign(count, true);
    for (u32 i = 0; i < count; ++i)
    {
        const Opcode::EdgeDesc& desc = Edges.GetEdgeToTriangles()[i];
        if (desc.Count != 2)
            continue;
        const Opcode::Edge& edge = Edges.GetEdges()[i];
        const u32* const faces = Edges.GetFacesByEdges() + desc.Offset;
        const Opcode::IndexedTriangle& a = Triangles[faces[0]];
        const Opcode::IndexedTriangle& b = Triangles[faces[1]];
        const HullPlane plane = TrianglePlane(Vertices[b.Vertex[0]], Vertices[b.Vertex[1]], Vertices[b.Vertex[2]]);
        const bool folded = FoldBetween(a, b, Vertices) > FLAT_ANGLE;
        FlatBorders[i] = folded;
        ConvexBorders[i] = folded && Side(plane, Vertices[OppositeCorner(a, edge.Ref0, edge.Ref1)]) > 0.0f;
    }
}

void MeshPartBuilder::FindFlatParts()
{
    FlatParts.assign(NbTriangles, NONE);
    for (u32 seed = 0; seed < NbTriangles; ++seed)
        if (FlatParts[seed] == NONE)
            Fill(FlatParts, NbFlatParts++, FlatBorders, false, seed);
}

// starts from the triangles whose flat part has the most inward edges.
void MeshPartBuilder::FindConvexParts()
{
    std::vector<u32> sums(NbFlatParts, 0);
    for (u32 i = 0; i < NbTriangles; ++i)
        for (u32 link : Edges.GetEdgeTriangles()[i].Link)
            sums[FlatParts[i]] += ConvexBorders[link & Opcode::EdgeTriangle::EDGE_MASK];
    std::vector<u32> keys(NbTriangles);
    for (u32 i = 0; i < NbTriangles; ++i)
        keys[i] = sums[FlatParts[i]];

    RadixSort sorter;
    const u32* const ranks = sorter.Sort(keys.data(), NbTriangles, RADIX_UNSIGNED).GetRanks();
    ConvexParts.assign(NbTriangles, NONE);
    for (u32 i = NbTriangles; i-- > 0;)
        if (ConvexParts[ranks[i]] == NONE)
            Fill(ConvexParts, NbConvexParts++, ConvexBorders, true, ranks[i]);
}

u32 MeshPartBuilder::Fill(std::vector<u32>& parts, u32 part, const std::vector<bool>& borders, bool convex, u32 seed)
{
    PartTriangles.clear();
    PartCorners.clear();
    Steps.assign(1, Step(seed, NONE));
    u32 count = 0;
    for (size_t next = 0; next < Steps.size(); ++next)
    {
        const Step step = Steps[next];
        if (parts[step.first] != NONE || (convex && !KeepsConvex(step.first, step.second)))
            continue;
        ++count;
        Visit(parts, part, borders, step);
    }
    return count;
}

void MeshPartBuilder::Visit(std::vector<u32>& parts, u32 part, const std::vector<bool>& borders, Step step)
{
    parts[step.first] = part;
    const u32* const v = Triangles[step.first].Vertex;
    for (u32 side = 0; side < 3; ++side)
    {
        const u32 edge = Edges.GetEdgeTriangles()[step.first].Link[side] & Opcode::EdgeTriangle::EDGE_MASK;
        if (borders[edge])
            continue;
        const Opcode::EdgeDesc& desc = Edges.GetEdgeToTriangles()[edge];
        for (u32 i = 0; i < desc.Count; ++i)
        {
            const u32 other = Edges.GetFacesByEdges()[desc.Offset + i];
            if (other != step.first && parts[other] == NONE)
                Steps.emplace_back(other, OppositeCorner(Triangles[other], v[side], v[(side + 1) % 3]));
        }
    }
}

// a triangle fits when no corner of the part is in front of it, and its new corner is behind every triangle of the part.
bool MeshPartBuilder::KeepsConvex(u32 triangle, u32 corner)
{
    const auto planeOf = [this](const u32* v) { return TrianglePlane(Vertices[v[0]], Vertices[v[1]], Vertices[v[2]]); };
    const u32* const corners = Triangles[triangle].Vertex;
    if (corner != NONE)
    {
        for (u32 other : PartTriangles)
        {
            const u32* const v = Triangles[other].Vertex;
            if (corner != v[0] && corner != v[1] && corner != v[2] && Side(planeOf(v), Vertices[corner]) > CONVEX_TOLERANCE)
                return false;
        }
        const HullPlane plane = planeOf(corners);
        for (u32 other : PartCorners)
            if (Side(plane, Vertices[other]) > CONVEX_TOLERANCE)
                return false;
        PartCorners.push_back(corner);
    }
    else
        PartCorners.insert(PartCorners.end(), corners, corners + 3);
    PartTriangles.push_back(triangle);
    return true;
}

void MeshPartBuilder::NumberFlatParts()
{
    RadixSort sorter;
    const u32* const ranks = sorter.Sort(ConvexParts.data(), NbTriangles, RADIX_UNSIGNED).GetRanks();
    std::vector<u32> group;
    for (u32 i = 0; i < NbTriangles; ++i)
    {
        group.push_back(ranks[i]);
        if (i + 1 < NbTriangles && ConvexParts[ranks[i + 1]] == ConvexParts[ranks[i]])
            continue;
        JoinFlatParts(group);
        CompactFlatParts(group);
        group.clear();
    }
    NbFlatParts = *std::max_element(FlatParts.begin(), FlatParts.end()) + 1;
}

// gives parts of one plane the same number, also when they do not touch.
void MeshPartBuilder::JoinFlatParts(const std::vector<u32>& group)
{
    for (size_t i = 0; i < group.size(); ++i)
    {
        const u32 part = FlatParts[group[i]];
        for (size_t k = i; k < group.size(); ++k)
            if (FlatParts[group[k]] != part && FoldBetween(Triangles[group[i]], Triangles[group[k]], Vertices) < FLAT_ANGLE)
                FlatParts[group[k]] = part;
    }
}

void MeshPartBuilder::CompactFlatParts(const std::vector<u32>& group)
{
    std::vector<u32> numbers(NbFlatParts, NONE);
    u32 count = 0;
    for (u32 triangle : group)
    {
        u32& number = numbers[FlatParts[triangle]];
        if (number == NONE)
            number = count++;
        FlatParts[triangle] = number;
    }
}
