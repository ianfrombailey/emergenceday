#include "HullTriangles.h"

#include "FusedMath.h"

#include "NxFoundation.h"
#include "OpcodeTopology.h"
#include "VertexWelder.h"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
constexpr NxReal SLIVER_AREA = 0.0001f;
constexpr NxReal FLAT_EPSILON = 0.005f;

// 8292fa50
bool IsDegenerate(const HullTriangle& t) { return t.V[0] == t.V[1] || t.V[1] == t.V[2] || t.V[0] == t.V[2]; }

// 8292f840
NxReal TriangleArea(const HullTriangle& t, const std::vector<NxVec3>& v)
{
    const NxVec3 cross = (v[t.V[0]] - v[t.V[1]]).Cross(v[t.V[0]] - v[t.V[2]]);
    return std::sqrt(cross.z * cross.z + (cross.x * cross.x + cross.y * cross.y)) * 0.5f;
}

// 8292f908
bool LooksAt(const HullTriangle& t, const std::vector<NxVec3>& v, const NxVec3& point)
{
    const NxVec3 normal = (v[t.V[2]] - v[t.V[1]]).Cross(v[t.V[0]] - v[t.V[1]]);
    const NxVec3 to = point - v[t.V[0]];
    return to.x * normal.x + (to.z * normal.z + to.y * normal.y) >= 0.0f;
}

// 82925478
void FloodFill(const Opcode::AdjTriangle* faces, u32 triangle, std::vector<u8>& marked, std::vector<u32>& found)
{
    using Opcode::AdjTriangle;
    while (!marked[triangle])
    {
        marked[triangle] = 1;
        found.push_back(triangle);
        const u32 (&link)[3] = faces[triangle].Link;
        for (u32 i = 0; i < 2; ++i)
            if (!(link[i] & AdjTriangle::ACTIVE_EDGE))
                FloodFill(faces, link[i] & AdjTriangle::TRIANGLE_MASK, marked, found);
        if (link[2] & AdjTriangle::ACTIVE_EDGE)
            return;
        triangle = link[2] & AdjTriangle::TRIANGLE_MASK;
    }
}

// 829368b8
u32 CountBorderEdges(const Opcode::Adjacencies& adjacencies)
{
    u32 count = 0;
    for (u32 i = 0; i < adjacencies.NbFaces; ++i)
        for (u32 link : adjacencies.Faces[i].Link)
            count += (link & Opcode::AdjTriangle::TRIANGLE_MASK) == Opcode::AdjTriangle::TRIANGLE_MASK;
    return count;
}

struct ContourEdge
{
    u32 A, B;
};

// 829359a0: joins edges to a line around them, its first corner comes again at the end.
bool FindContour(std::vector<ContourEdge> edges, std::vector<u32>& contour)
{
    // edges that are there twice are inside.
    const auto removePair = [&edges] {
        for (size_t i = 0; i < edges.size(); ++i)
            for (size_t j = i + 1; j < edges.size(); ++j)
                if ((edges[j].A == edges[i].A && edges[j].B == edges[i].B) || (edges[j].B == edges[i].A && edges[j].A == edges[i].B))
                {
                    edges[j] = edges.back();
                    edges.pop_back();
                    edges[i] = edges.back();
                    edges.pop_back();
                    return true;
                }
        return false;
    };
    while (removePair())
        ;
    if (edges.empty())
        return true;

    contour.push_back(edges[0].A);
    contour.push_back(edges[0].B);
    u32 end = edges[0].B;
    edges[0] = edges.back();
    edges.pop_back();
    while (!edges.empty())
    {
        size_t i = 0;
        while (i < edges.size() && edges[i].A != end && edges[i].B != end)
            ++i;
        if (i == edges.size())
            return false;
        end = edges[i].A == end ? edges[i].B : edges[i].A;
        contour.push_back(end);
        edges[i] = edges.back();
        edges.pop_back();
    }
    return true;
}
}

HullPlane TrianglePlane(const NxVec3& a, const NxVec3& b, const NxVec3& c)
{
    NxVec3 normal = FusedCross(b - a, c - a);
    const NxReal squared = FusedDot(normal.z, normal.z, normal.x, normal.x, normal.y, normal.y);
    if (squared != 0.0f)
        normal *= 1.0f / std::sqrt(squared);
    return {normal, -FusedDot(a.x, normal.x, a.z, normal.z, a.y, normal.y)};
}

HullPlane PolygonPlane(const u8* corners, u32 count, const NxVec3* vertices)
{
    NxVec3 normal, sum;
    for (u32 i = 0, previous = count - 1; i < count; previous = i++)
    {
        const NxVec3 &p = vertices[corners[previous]], &b = vertices[corners[i]];
        normal.x = (p.y - b.y) * (p.z + b.z) + normal.x;
        normal.y = (p.x + b.x) * (p.z - b.z) + normal.y;
        normal.z = (p.x - b.x) * (p.y + b.y) + normal.z;
        sum += b;
    }
    const NxReal squared = normal.x * normal.x + (normal.z * normal.z + normal.y * normal.y);
    if (squared != 0.0f)
        normal *= 1.0f / std::sqrt(squared);
    return {normal, (sum.x * normal.x + (sum.z * normal.z + sum.y * normal.y)) * (-1.0f / NxReal(count))};
}

NxVec3 HullCenter(const std::vector<HullTriangle>& triangles, const std::vector<NxVec3>& vertices)
{
    NxVec3 center;
    NxReal total = 0.0f;
    for (const HullTriangle& t : triangles)
    {
        const NxReal area = TriangleArea(t, vertices);
        const NxVec3 middle = (vertices[t.V[0]] + vertices[t.V[1]] + vertices[t.V[2]]) * 0.333333343f;
        center += middle * area;
        total += area;
    }
    return center * (1.0f / total);
}

bool CheckEqualTriangles(std::vector<HullTriangle>& triangles, bool repair)
{
    if (triangles.empty())
        return false;
    std::vector<NxVec3> bits(triangles.size());
    std::memcpy(static_cast<void*>(bits.data()), triangles.data(), triangles.size() * sizeof(HullTriangle));
    const WeldedPoints welded = WeldPoints(bits.data(), static_cast<u32>(bits.size()));
    if (welded.Points.size() >= triangles.size())
        return true;
    if (repair)
    {
        triangles.resize(welded.Points.size());
        std::memcpy(triangles.data(), welded.Points.data(), triangles.size() * sizeof(HullTriangle));
    }
    return false;
}

bool CheckOrientation(const std::vector<NxVec3>& vertices, std::vector<HullTriangle>& triangles, bool repair)
{
    if (vertices.empty() || triangles.empty())
        return false;
    const NxReal part = 1.0f / NxReal(vertices.size());
    NxVec3 center;
    for (const NxVec3& v : vertices)
    {
        center.x = v.x * part + center.x;
        center.y = v.y * part + center.y;
        center.z = v.z * part + center.z;
    }
    bool good = true;
    for (HullTriangle& t : triangles)
        if (LooksAt(t, vertices, center))
        {
            if (repair)
                std::swap(t.V[1], t.V[2]);
            good = false;
        }
    return good;
}

bool RemoveSlivers(std::vector<HullTriangle>& triangles, const std::vector<NxVec3>& vertices, bool repair)
{
    if (triangles.empty() || vertices.empty())
        return false;
    const auto length = [](const NxVec3& v) { return std::sqrt(v.x * v.x + (v.y * v.y + v.z * v.z)); };
    for (;;)
    {
        const auto isSliver = [&vertices](const HullTriangle& t) {
            const NxVec3 cross = (vertices[t.V[2]] - vertices[t.V[1]]).Cross(vertices[t.V[0]] - vertices[t.V[1]]);
            return std::sqrt(cross.y * cross.y + (cross.z * cross.z + cross.x * cross.x)) < SLIVER_AREA;
        };
        const auto sliver = std::find_if(triangles.begin(), triangles.end(), isSliver);
        if (sliver == triangles.end())
            return true;
        if (!repair)
            return false;

        const u32 a = sliver->V[0], b = sliver->V[1], c = sliver->V[2];
        const NxReal ab = length(vertices[a] - vertices[b]), ac = length(vertices[a] - vertices[c]),
                     bc = length(vertices[b] - vertices[c]);
        u32 keep, drop;
        if (bc < std::min(ab, ac))
            keep = b, drop = c;
        else if (ac < ab)
            keep = a, drop = c;
        else
            keep = a, drop = b;
        for (HullTriangle& t : triangles)
            for (u32& v : t.V)
                if (v == drop)
                    v = keep;
        // the last triangle takes the place of a removed one.
        const size_t count = triangles.size();
        for (size_t i = 0, step = 0; step < count; ++step)
            if (IsDegenerate(triangles[i]))
            {
                triangles[i] = triangles.back();
                triangles.pop_back();
            }
            else
                ++i;
        if (triangles.size() <= 4)
            return false;
    }
}

bool SplitFlatParts(const std::vector<HullTriangle>& triangles, const std::vector<NxVec3>& vertices, FlatParts& parts)
{
    Opcode::AdjacenciesCreate create;
    create.NbFaces = static_cast<u32>(triangles.size());
    create.DFaces = triangles.data()->V;
    create.Vertices = vertices.data();
    create.Epsilon = FLAT_EPSILON;
    Opcode::Adjacencies adjacencies;
    if (!adjacencies.Init(create) || CountBorderEdges(adjacencies))
        return false;

    std::vector<u8> marked(triangles.size());
    for (u32 first = 0;; )
    {
        while (first < marked.size() && marked[first])
            ++first;
        if (first == marked.size())
            return true;
        std::vector<u32> found;
        FloodFill(adjacencies.Faces, first, marked, found);
        std::vector<ContourEdge> edges;
        for (u32 triangle : found)
        {
            const HullTriangle& t = triangles[triangle];
            const u32 (&link)[3] = adjacencies.Faces[triangle].Link;
            if (link[0] & Opcode::AdjTriangle::ACTIVE_EDGE)
                edges.push_back({t.V[0], t.V[1]});
            if (link[1] & Opcode::AdjTriangle::ACTIVE_EDGE)
                edges.push_back({t.V[0], t.V[2]});
            if (link[2] & Opcode::AdjTriangle::ACTIVE_EDGE)
                edges.push_back({t.V[1], t.V[2]});
        }
        std::vector<u32> contour;
        if (!FindContour(std::move(edges), contour))
            return IceError(nullptr, NX_SOURCE_FILE("SDKs\\Cooking\\Src\\ConvexHullBuilder.cpp"), 0xa2);
        if (contour.empty())
            continue;
        parts.Contours.push_back(static_cast<u32>(contour.size()) - 1);
        parts.Contours.insert(parts.Contours.end(), contour.begin(), contour.end() - 1);
        parts.Triangles.push_back(static_cast<u32>(found.size()));
        parts.Triangles.insert(parts.Triangles.end(), found.begin(), found.end());
        ++parts.Count;
    }
}
