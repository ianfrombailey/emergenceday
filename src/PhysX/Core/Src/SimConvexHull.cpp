#include "ContactCore.h"
#include "ConvexShapeSim.h"
#include "PxcPolyhedron.h"

namespace
{
NxVec3 GetNormal(const PxcPolygon& polygon) { return {polygon.Normal.x, polygon.Normal.y, polygon.Normal.z}; }

// 8293c0f8: walks from vertex to vertex as long as one is further along the direction.
u32 ClimbHull(u32 start, const NxVec3& direction, const NxVec3* vertices, const PxcHullNeighbours& neighbours, VisitedSet& visited)
{
    NxReal furthest = direction.Dot(vertices[start]);
    visited.Add(start);
    u32 best = start;
    u32 current;
    do
    {
        current = best;
        const PxcHullNeighbours::Range range = neighbours.Ranges[current];
        for (u32 i = 0; i < range.Count; ++i)
        {
            const u32 next = neighbours.Vertices[range.Offset + i];
            if (!visited.Add(next))
                continue;
            const NxReal at = direction.Dot(vertices[next]);
            if (at > furthest)
            {
                furthest = at;
                best = next;
            }
        }
    } while (best != current);
    return best;
}

u32 FindPolygon(const LoadedConvexHull& hull, const NxVec3& local, NxReal& furthest)
{
    u32 best = 0;
    furthest = GetNormal(hull.Polygons[0]).Dot(local);
    for (u32 i = 1; i < hull.PolygonCount; ++i)
    {
        const NxReal at = GetNormal(hull.Polygons[i]).Dot(local);
        if (at > furthest)
        {
            furthest = at;
            best = i;
        }
    }
    return best;
}
}

const NxVec3& SimConvexHull::GetCenter() const { return Mesh.LoadedHull->Center; }
u32 SimConvexHull::GetCornerCount() const { return Mesh.LoadedHull->VertexCount; }
const NxVec3* SimConvexHull::GetCorners() const { return Mesh.LoadedHull->Vertices; }
u32 SimConvexHull::GetPolygonCount() const { return Mesh.LoadedHull->PolygonCount; }
u32 SimConvexHull::GetEdgeCount() const { return Mesh.LoadedHull->EdgeCount; }
void SimConvexHull::GetSphere(NxSphere& sphere) const { sphere = Mesh.Sphere; }

HullPolygon SimConvexHull::GetPolygon(u32 index) const
{
    const PxcPolygon& polygon = Mesh.LoadedHull->Polygons[index];
    HullPolygon result;
    result.cornerCount = polygon.VertexCount;
    result.corners = polygon.Vertices;
    result.edges = polygon.Edges;
    result.plane.normal = GetNormal(polygon);
    result.plane.d = polygon.Distance;
    result.minimum = polygon.Min;
    result.maximum = polygon.Max;
    return result;
}

// 8293b7d0
u32 SimConvexHull::SelectPolygon(const NxVec3& direction, const NxMat33* toWorld) const
{
    NxReal furthest;
    return FindPolygon(*Mesh.LoadedHull, toWorld ? toWorld->MultiplyByTranspose(direction) : direction, furthest);
}

// 8293b9d0
u32 SimConvexHull::SelectPolygonOrEdge(const NxVec3& direction, const NxMat33* toWorld, u32* isEdge) const
{
    const LoadedConvexHull& hull = *Mesh.LoadedHull;
    const NxVec3 local = toWorld ? toWorld->MultiplyByTranspose(direction) : direction;
    NxReal furthest;
    const u32 polygon = FindPolygon(hull, local, furthest);
    s32 edge = -1;
    for (u32 i = 0; i < hull.EdgeCount; ++i)
    {
        const NxReal at = hull.EdgeNormals[i].Dot(local);
        if (at > furthest)
        {
            furthest = at;
            edge = static_cast<s32>(i);
        }
    }
    if (isEdge)
        *isEdge = edge >= 0;
    if (edge < 0)
        return polygon;
    const u8* const faces = hull.EdgePolygons + hull.Edges[edge].Offset;
    return GetNormal(hull.Polygons[faces[1]]).Dot(local) < GetNormal(hull.Polygons[faces[0]]).Dot(local) ? faces[0] : faces[1];
}

// 82939330
void SimConvexHull::Project(VisitedSet& visited, NxReal& minimum, NxReal& maximum, const NxVec3& direction, const NxMat34& toWorld) const
{
    const LoadedConvexHull& hull = *Mesh.LoadedHull;
    const NxVec3 local = toWorld.M.MultiplyByTranspose(direction);
    const NxReal center = toWorld.t.Dot(direction);
    if (!Mesh.SupportMap)
    {
        minimum = NX_MAX_REAL;
        maximum = -NX_MAX_REAL;
        for (u32 i = 0; i < hull.VertexCount; ++i)
        {
            const NxReal at = hull.Vertices[i].Dot(local);
            if (at < minimum)
                minimum = at;
            if (at > maximum)
                maximum = at;
        }
        minimum += center;
        maximum += center;
        return;
    }
    // many vertices: the map has a good one to start from for each direction.
    const PxcHullCubeMap& map = Mesh.SupportMap->Map;
    const u32 cell = PxcCubeMapIndex(map.Size, {local.x, local.y, local.z});
    visited.Begin(hull.VertexCount);
    const u32 high = ClimbHull(map.Furthest[cell], local, hull.Vertices, hull.Neighbours, visited);
    visited.Begin(hull.VertexCount);
    const u32 low = ClimbHull(map.Nearest[cell], -local, hull.Vertices, hull.Neighbours, visited);
    minimum = hull.Vertices[high].Dot(local) + center;
    maximum = hull.Vertices[low].Dot(local) + center;
    if (minimum > maximum)
        std::swap(minimum, maximum);
}
