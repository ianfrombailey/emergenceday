#include "CookedHull.h"

#include "FusedMath.h"
#include "HullTriangles.h"
#include "IceCore.h"
#include "OpcodeTopology.h"

#include <algorithm>
#include <cfloat>
#include <cmath>

namespace
{
constexpr NxReal CONVEX_TOLERANCE = 0.02f;

NxReal PolygonDot(const NxVec3& v, const NxVec3& n) { return v.x * n.x + (v.z * n.z + v.y * n.y); }
NxReal SignedDistance(const NxVec3& p, const CookedPolygon& polygon)
{
    return p.x * polygon.Normal.x + (p.y * polygon.Normal.y + p.z * polygon.Normal.z) + polygon.Distance;
}

void Turn(CookedPolygon& polygon, std::vector<u8>& corners)
{
    std::reverse(corners.begin() + polygon.FirstCorner, corners.begin() + polygon.FirstCorner + polygon.CornerCount);
    polygon.Normal = -polygon.Normal;
    polygon.Distance = -polygon.Distance;
}

// 82936108: the angle of a triangle at one of its corners.
NxReal CornerAngle(const NxVec3& corner, const NxVec3& a, const NxVec3& b)
{
    const NxVec3 u = a - corner, v = b - corner;
    const NxReal dot = FusedDot(u.z, v.z, v.x, u.x, v.y, u.y);
    const NxVec3 cross = FusedCross(u, v);
    const NxReal length = std::sqrt(FusedDot(cross.z, cross.z, cross.x, cross.x, cross.y, cross.y));
    return static_cast<NxReal>(std::atan2(static_cast<f64>(length), static_cast<f64>(dot)));
}
}

bool CookedHull::FromPoints(const NxVec3* points, u32 count)
{
    return Triangulate(points, count) && ComputeNeighbours();
}

// 829282f8
bool CookedHull::FromTriangles(const HullTriangleData& data, const CookedPolygonData* polygons)
{
    Vertices.assign(data.Vertices, data.Vertices + data.VertexCount);
    Triangles.assign(data.Triangles, data.Triangles + data.TriangleCount);
    if (polygons)
    {
        if (!LoadPolygons(*polygons))
            return false;
    }
    else
    {
        if (CleanMesh(Vertices, Triangles))
        {
            CheckEqualTriangles(Triangles, true);
            CheckOrientation(Vertices, Triangles, true);
            CheckOrientation(Vertices, Triangles, true);
            CheckEqualTriangles(Triangles, true);
        }
        if (!CheckEqualTriangles(Triangles, false) || !CheckOrientation(Vertices, Triangles, false) || !FindPolygons())
            return false;
    }
    Center = HullCenter(Triangles, Vertices);
    return CheckConvexity() && ComputeNeighbours();
}

bool CookedHull::LoadPolygons(const CookedPolygonData& data)
{
    Polygons.assign(data.Count, {});
    Corners.clear();
    const NxVec3 center = HullCenter(Triangles, Vertices);
    const u32* in = data.Corners;
    for (u32 i = 0; i < data.Count; ++i)
    {
        CookedPolygon& polygon = Polygons[i];
        polygon.CornerCount = static_cast<u16>(*in++);
        polygon.FirstCorner = static_cast<u32>(Corners.size());
        for (u32 j = 0; j < polygon.CornerCount; ++j)
            Corners.push_back(static_cast<u8>(*in++));
        const HullPlane plane = PolygonPlane(&Corners[polygon.FirstCorner], polygon.CornerCount, Vertices.data());
        polygon.Normal = plane.Normal;
        polygon.Distance = plane.Distance;
        if (SignedDistance(center, polygon) > 0.0f)
            Turn(polygon, Corners);
        if (data.Flags && data.Flags[i])
            polygon.Flags |= 1;
    }
    ComputeExtents();
    return true;
}

void CookedHull::ComputeExtents()
{
    for (CookedPolygon& polygon : Polygons)
    {
        polygon.Min = FLT_MAX;
        polygon.Max = -FLT_MAX;
        for (const NxVec3& v : Vertices)
        {
            const NxReal at = PolygonDot(v, polygon.Normal);
            if (at < polygon.Min)
                polygon.Min = at;
            if (at > polygon.Max)
                polygon.Max = at;
        }
    }
}

// 82926bc0
bool CookedHull::FindPolygons()
{
    Polygons.clear();
    Corners.clear();
    FlatParts parts;
    if (!SplitFlatParts(Triangles, Vertices, parts))
        return false;
    Polygons.resize(parts.Count);
    const NxVec3 center = HullCenter(Triangles, Vertices);
    const u32 *contour = parts.Contours.data(), *part = parts.Triangles.data();
    for (CookedPolygon& polygon : Polygons)
    {
        polygon.CornerCount = static_cast<u16>(*contour++);
        polygon.FirstCorner = static_cast<u32>(Corners.size());
        for (u32 i = 0; i < polygon.CornerCount; ++i)
            Corners.push_back(static_cast<u8>(*contour++));
        const HullPlane plane = PolygonPlane(&Corners[polygon.FirstCorner], polygon.CornerCount, Vertices.data());
        polygon.Normal = plane.Normal;
        polygon.Distance = plane.Distance;

        // the contour runs in any direction, a triangle of the part has the right one.
        const u32 triangleCount = *part++;
        const HullTriangle& first = Triangles[*part];
        const NxVec3 n = TrianglePlane(Vertices[first.V[0]], Vertices[first.V[1]], Vertices[first.V[2]]).Normal;
        if (polygon.Normal.x * n.x + (polygon.Normal.y * n.y + polygon.Normal.z * n.z) < 0.0f)
            Turn(polygon, Corners);
        part += triangleCount;

        // moves the plane out until no point is in front of it.
        for (const NxVec3& v : Vertices)
            polygon.Distance = std::min(polygon.Distance, -PolygonDot(v, polygon.Normal));
        if (SignedDistance(center, polygon) > 0.0f)
            Turn(polygon, Corners);
    }
    ComputeExtents();
    TrianglesFromPolygons();
    return true;
}

// 82925c00
void CookedHull::TrianglesFromPolygons()
{
    Triangles.clear();
    for (const CookedPolygon& polygon : Polygons)
    {
        const u8* corners = &Corners[polygon.FirstCorner];
        const u32 count = polygon.CornerCount;
        for (u32 i = 2; i < count; ++i)
            Triangles.push_back({{corners[0], corners[i - 1], corners[i]}});
    }
    const NxVec3 center = HullCenter(Triangles, Vertices);
    for (HullTriangle& t : Triangles)
    {
        const HullPlane plane = TrianglePlane(Vertices[t.V[0]], Vertices[t.V[1]], Vertices[t.V[2]]);
        if (plane.Normal.z * center.z + (center.y * plane.Normal.y + plane.Normal.x * center.x) + plane.Distance > 0.0f)
            std::swap(t.V[1], t.V[2]);
    }
}

// 82925e80
bool CookedHull::CheckConvexity() const
{
    if (Vertices.empty() || Triangles.empty() || Polygons.empty())
        return false;
    for (const CookedPolygon& polygon : Polygons)
    {
        const auto first = Corners.begin() + polygon.FirstCorner, last = first + polygon.CornerCount;
        for (size_t i = 0; i < Vertices.size(); ++i)
        {
            const NxVec3 &v = Vertices[i], &n = polygon.Normal;
            if (std::find(first, last, static_cast<u8>(i)) == last && polygon.Distance + (v.x * n.x + (n.z * v.z + n.y * v.y)) > CONVEX_TOLERANCE)
                return false;
        }
    }
    return true;
}

// 82926160 with 82936228: the mean of the triangle normals by their angle at the vertex. the file has them pointing in.
void CookedHull::ComputeVertexNormals()
{
    Normals.assign(Vertices.size(), {});
    std::vector<NxVec3> faceNormals;
    for (const HullTriangle& t : Triangles)
    {
        const NxVec3 &v0 = Vertices[t.V[0]], &v1 = Vertices[t.V[1]], &v2 = Vertices[t.V[2]];
        NxVec3 normal = FusedCross(v1 - v2, v0 - v2);
        const NxReal squared = FusedDot(normal.z, normal.z, normal.x, normal.x, normal.y, normal.y);
        if (squared != 0.0f)
            normal *= 1.0f / std::sqrt(squared);
        faceNormals.push_back(normal);
    }
    for (size_t i = 0; i < Triangles.size(); ++i)
    {
        const HullTriangle& t = Triangles[i];
        const NxVec3 &v0 = Vertices[t.V[0]], &v1 = Vertices[t.V[1]], &v2 = Vertices[t.V[2]];
        Normals[t.V[0]] += faceNormals[i] * CornerAngle(v0, v1, v2);
        Normals[t.V[2]] += faceNormals[i] * CornerAngle(v2, v1, v0);
        Normals[t.V[1]] += faceNormals[i] * CornerAngle(v1, v0, v2);
    }
    for (NxVec3& n : Normals)
    {
        const NxReal squared = FusedDot(n.y, n.y, n.z, n.z, n.x, n.x);
        if (squared != 0.0f)
            n *= 1.0f / std::sqrt(squared);
        n = -n;
    }
}

// 82928990
void CookedHull::ComputeEdges()
{
    // one half edge for each corner, sorted by its two vertices.
    std::vector<u32> low, high, polygonOf, cornerOf;
    for (size_t p = 0; p < Polygons.size(); ++p)
    {
        const CookedPolygon& polygon = Polygons[p];
        const u8* corners = &Corners[polygon.FirstCorner];
        for (u32 i = 0; i < polygon.CornerCount; ++i)
        {
            const u8 a = corners[i], b = corners[(i + 1) % polygon.CornerCount];
            low.push_back(std::min(a, b));
            high.push_back(std::max(a, b));
            polygonOf.push_back(static_cast<u32>(p));
            cornerOf.push_back(i);
        }
    }
    const u32 count = static_cast<u32>(low.size());
    RadixSort sorter;
    const u32* ranks = sorter.Sort(high.data(), count).Sort(low.data(), count).GetRanks();

    EdgeVertices.clear();
    std::vector<u32> sortedPolygon(count), sortedCorner(count), sortedEdge(count);
    for (u32 i = 0; i < count; ++i)
    {
        const u32 half = ranks[i];
        if (!i || low[half] != low[ranks[i - 1]] || high[half] != high[ranks[i - 1]])
        {
            EdgeVertices.push_back(static_cast<u8>(low[half]));
            EdgeVertices.push_back(static_cast<u8>(high[half]));
        }
        sortedPolygon[i] = polygonOf[half];
        sortedCorner[i] = cornerOf[half];
        sortedEdge[i] = static_cast<u32>(EdgeVertices.size() / 2) - 1;
    }

    // back to the order of the polygons.
    ranks = sorter.Sort(sortedCorner.data(), count).Sort(sortedPolygon.data(), count).GetRanks();
    const u32 edgeCount = static_cast<u32>(EdgeVertices.size() / 2);
    PolygonEdges.resize(count);
    EdgeFaces.assign(edgeCount, {});
    for (u32 i = 0; i < count; ++i)
    {
        PolygonEdges[i] = static_cast<u16>(sortedEdge[ranks[i]]);
        ++EdgeFaces[PolygonEdges[i]].Count;
    }
    for (u32 i = 1; i < edgeCount; ++i)
        EdgeFaces[i].Offset = EdgeFaces[i - 1].Offset + EdgeFaces[i - 1].Count;
    EdgePolygons.resize(count);
    std::vector<u32> filled(edgeCount);
    for (u32 i = 0; i < count; ++i)
    {
        const u16 edge = PolygonEdges[i];
        EdgePolygons[EdgeFaces[edge].Offset + filled[edge]++] = static_cast<u8>(sortedPolygon[ranks[i]]);
    }

    EdgeNormals.clear();
    for (const HullEdgeFaces& edge : EdgeFaces)
    {
        const u8* polygon = &EdgePolygons[edge.Offset];
        NxVec3 normal = Polygons[polygon[0]].Normal + Polygons[polygon[1]].Normal;
        const NxReal squared = normal.z * normal.z + (normal.x * normal.x + normal.y * normal.y);
        if (squared != 0.0f)
            normal *= 1.0f / std::sqrt(squared);
        EdgeNormals.push_back(normal);
    }
}

// 8290f0d8, 82929d10: the vertices at the other ends of the edges of each vertex.
bool CookedHull::ComputeNeighbours()
{
    Opcode::EdgeListCreate create;
    create.NbFaces = static_cast<u32>(Triangles.size());
    create.DFaces = Triangles.data()->V;
    create.FacesToEdges = true;
    Opcode::EdgeList edges;
    if (!edges.Init(create))
        return false;
    std::vector<std::vector<u8>> around(Vertices.size());
    for (u32 i = 0; i < edges.GetNbEdges(); ++i)
    {
        const Opcode::Edge& edge = edges.GetEdges()[i];
        around[edge.Ref0].push_back(static_cast<u8>(edge.Ref1));
        around[edge.Ref1].push_back(static_cast<u8>(edge.Ref0));
    }
    Around = {};
    for (const std::vector<u8>& vertices : around)
    {
        Around.Counts.push_back(static_cast<u16>(vertices.size()));
        Around.Vertices.insert(Around.Vertices.end(), vertices.begin(), vertices.end());
    }
    return true;
}

CookedHull::SupportMap CookedHull::MakeSupportMap(u32 size) const
{
    SupportMap map;
    map.Size = size;
    const NxReal step = 1.0f / (NxReal(size - 1) * 0.5f);
    const size_t unrolled = Vertices.size() & ~size_t(3);
    for (u32 face = 0; face < 6; ++face)
        for (u32 row = 0; row < size; ++row)
            for (u32 column = 0; column < size; ++column)
            {
                const u32 axis = face / 2;
                NxReal at[3];
                at[axis] = face & 1 ? 1.0f : -1.0f;
                at[(axis + 1) % 3] = 1.0f - NxReal(row) * step;
                at[(axis + 2) % 3] = 1.0f - NxReal(column) * step;
                NxVec3 d(at[0], at[1], at[2]);
                d *= 1.0f / std::sqrt(d.x * d.x + (d.z * d.z + d.y * d.y));
                NxReal lowest = FLT_MAX, highest = FLT_MAX;
                u8 lowestVertex = 0, highestVertex = 0;
                for (size_t i = 0; i < Vertices.size(); ++i)
                {
                    const NxVec3& v = Vertices[i];
                    // both orders of the sum are in the original loop, they decide between equal points.
                    const NxReal dot = i >= unrolled || i % 4 == 1 ? v.y * d.y + (v.x * d.x + v.z * d.z) : v.z * d.z + (v.x * d.x + v.y * d.y);
                    if (dot < lowest)
                        lowest = dot, lowestVertex = static_cast<u8>(i);
                    if (-dot < highest)
                        highest = -dot, highestVertex = static_cast<u8>(i);
                }
                map.Furthest.push_back(lowestVertex);
                map.Nearest.push_back(highestVertex);
            }
    return map;
}
