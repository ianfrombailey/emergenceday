#include "PxcPolyhedron.h"
#include "PxcContactCache.h"
#include "NxMath.h"

#include <cfloat>
#include <cmath>

namespace
{
constexpr float H = 0.707106781f;
// 8207dc70, 8207dc88
const u8 BoxVertices[6][4] = {{0, 1, 2, 3}, {1, 5, 6, 2}, {5, 4, 7, 6}, {4, 0, 3, 7}, {3, 2, 6, 7}, {4, 5, 1, 0}};
const u16 BoxEdges[6][4] = {{0, 1, 2, 3}, {1, 8, 5, 9}, {6, 7, 4, 5}, {11, 3, 10, 7}, {2, 9, 4, 10}, {6, 8, 0, 11}};
const PxcVec3 BoxNormals[6] = {{0, 0, -1}, {1, 0, 0}, {0, 0, 1}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
// 82bb63e0, 82bb64e8
const PxcVec3 BoxEdgeNormals[12] = {{0, -H, -H}, {H, 0, -H}, {0, H, -H}, {-H, 0, -H}, {0, H, H}, {H, 0, H}, {0, -H, H}, {-H, 0, H}, {H, -H, 0}, {H, H, 0}, {-H, H, 0}, {-H, -H, 0}};
const u8 BoxEdgePolygons[12][2] = {{0, 5}, {0, 1}, {0, 4}, {0, 3}, {2, 4}, {1, 2}, {2, 5}, {2, 3}, {1, 5}, {1, 4}, {3, 4}, {3, 5}};

PxcVec3 ToSolid(const PxcVec3& direction, const PxcMat34* toWorld)
{
    return toWorld ? toWorld->RotateInverse(direction) : direction;
}

u32 BestPolygon(const PxcPolygon* polygons, u32 count, const PxcVec3& local, float& best)
{
    u32 index = 0;
    best = PxcDot(polygons[0].Normal, local);
    for (u32 i = 1; i < count; ++i)
    {
        const float fit = PxcDot(polygons[i].Normal, local);
        if (fit > best)
        {
            best = fit;
            index = i;
        }
    }
    return index;
}

u32 BestPolygonOrEdge(const PxcPolygon* polygons, u32 count, const PxcVec3* edgeNormals, const u8 (*edgePolygons)[2], u32 edgeCount, const PxcVec3& local, u32* isEdge)
{
    float best;
    const u32 polygon = BestPolygon(polygons, count, local, best);
    s32 edge = -1;
    for (u32 i = 0; i < edgeCount; ++i)
    {
        const float fit = PxcDot(edgeNormals[i], local);
        if (fit > best)
        {
            best = fit;
            edge = s32(i);
        }
    }
    if (isEdge)
        *isEdge = edge != -1;
    if (edge == -1)
        return polygon;
    const u32 first = edgePolygons[edge][0];
    const u32 second = edgePolygons[edge][1];
    return PxcDot(polygons[first].Normal, local) <= PxcDot(polygons[second].Normal, local) ? second : first;
}
}

PxcBoxPolyhedron::PxcBoxPolyhedron(const PxcVec3& extents) : Extents(extents)
{
    const PxcVec3& e = extents;
    for (u32 i = 0; i < 8; ++i)
    {
        const u32 corner = i & 3;
        Vertices[i] = {corner == 1 || corner == 2 ? e.x : -e.x, corner >= 2 ? e.y : -e.y, i >= 4 ? e.z : -e.z};
    }
    const float reach[6] = {e.z, e.x, e.z, e.x, e.y, e.y};
    for (u32 i = 0; i < 6; ++i)
        Polygons[i] = {4, BoxVertices[i], BoxEdges[i], BoxNormals[i], -reach[i], -reach[i], reach[i]};
}

// 82a9fb90
u32 PxcBoxPolyhedron::SelectPolygon(const PxcVec3& direction, const PxcMat34* toWorld) const
{
    float best;
    return BestPolygon(Polygons, 6, ToSolid(direction, toWorld), best);
}

// 82a9fd00
u32 PxcBoxPolyhedron::SelectPolygonOrEdge(const PxcVec3& direction, const PxcMat34* toWorld, u32* isEdge) const
{
    return BestPolygonOrEdge(Polygons, 6, BoxEdgeNormals, BoxEdgePolygons, 12, ToSolid(direction, toWorld), isEdge);
}

// 82aa0038
void PxcBoxPolyhedron::Project(const PxcVec3& direction, const PxcMat34& toWorld, const PxcContactParams&, float& min, float& max) const
{
    const PxcVec3 local = toWorld.RotateInverse(direction);
    const float reach = std::fabs(local.x) * Extents.x + (std::fabs(local.z) * Extents.z + std::fabs(local.y) * Extents.y);
    const float center = PxcDot(toWorld.p, direction);
    min = center - reach;
    max = center + reach;
}

// 82aa0110
void PxcBoxPolyhedron::GetBounds(PxcVec3& min, PxcVec3& max) const
{
    min = PxcScale(Extents, -1.0f);
    max = Extents;
}

// 82aa0158
const PxcVec3& PxcBoxPolyhedron::GetCenter() const
{
    static const PxcVec3 zero = {0.0f, 0.0f, 0.0f};
    return zero;
}

// 82a9f2f0
u32 PxcConvexPolyhedron::SelectPolygon(const PxcVec3& direction, const PxcMat34* toWorld) const
{
    float best;
    return BestPolygon(Mesh.Polygons, Mesh.PolygonCount, ToSolid(direction, toWorld), best);
}

// 82a9f4c0
u32 PxcConvexPolyhedron::SelectPolygonOrEdge(const PxcVec3& direction, const PxcMat34* toWorld, u32* isEdge) const
{
    return BestPolygonOrEdge(Mesh.Polygons, Mesh.PolygonCount, Mesh.EdgeNormals, Mesh.EdgePolygons, Mesh.EdgeCount, ToSolid(direction, toWorld), isEdge);
}

// 8293c0f8: walks from vertex to vertex as long as one is further along the direction.
static u32 ClimbHull(u32 start, const PxcVec3& direction, const PxcVec3* vertices, const PxcHullNeighbours& neighbours, u32 stamp, u32* stamps)
{
    float furthest = PxcDot(direction, vertices[start]);
    stamps[start] = stamp;
    u32 best = start;
    u32 current;
    do
    {
        current = best;
        const PxcHullNeighbours::Range range = neighbours.Ranges[current];
        for (u32 i = 0; i < range.Count; ++i)
        {
            const u32 next = neighbours.Vertices[range.Offset + i];
            if (stamps[next] == stamp)
                continue;
            stamps[next] = stamp;
            const float at = PxcDot(direction, vertices[next]);
            if (at > furthest)
            {
                furthest = at;
                best = next;
            }
        }
    } while (best != current);
    return best;
}

// 82aa01b8
void PxcConvexPolyhedron::Project(const PxcVec3& direction, const PxcMat34& toWorld, const PxcContactParams& params, float& min, float& max) const
{
    const PxcVec3 local = toWorld.RotateInverse(direction);
    const PxcVec3* const vertices = GetVertices();
    if (Mesh.VertexCount >= 128 && Mesh.CubeMap)
    {
        const u32 cell = PxcCubeMapIndex(Mesh.CubeMap->Size, local);
        PxcContactCache& cache = *params.Cache;
        cache.ReserveStamps(Mesh.VertexCount);
        const u32 high = ClimbHull(Mesh.CubeMap->Furthest[cell], local, vertices, *Mesh.Neighbours, cache.NextStamp(), cache.Stamps.data());
        const PxcVec3 opposite = {-local.x, -local.y, -local.z};
        const u32 low = ClimbHull(Mesh.CubeMap->Nearest[cell], opposite, vertices, *Mesh.Neighbours, cache.NextStamp(), cache.Stamps.data());
        const float center = PxcDot(toWorld.p, direction);
        const float atLow = PxcDot(vertices[low], local) + center, atHigh = PxcDot(vertices[high], local) + center;
        min = atHigh > atLow ? atLow : atHigh;
        max = atHigh > atLow ? atHigh : atLow;
        return;
    }
    float low = FLT_MAX;
    float high = -FLT_MAX;
    for (u32 i = 0; i < Mesh.VertexCount; ++i)
    {
        const float at = PxcDot(vertices[i], local);
        low = std::fmin(low, at);
        high = std::fmax(high, at);
    }
    const float center = PxcDot(toWorld.p, direction);
    min = low + center;
    max = high + center;
}

// 82a9f898
void PxcConvexPolyhedron::GetBounds(PxcVec3& min, PxcVec3& max) const
{
    min = Mesh.Min;
    max = Mesh.Max;
}

const PxcVec3* PxcConvexPolyhedron::GetVertices() const
{
    static_assert(sizeof(PxcVec3) == sizeof(NxVec3));
    return reinterpret_cast<const PxcVec3*>(Mesh.Vertices);
}

// 82aa3528
u32 PxcCubeMapIndex(u32 size, const PxcVec3& direction)
{
    const float d[3] = {direction.x, direction.y, direction.z};
    const float x = std::fabs(d[0]);
    const float y = std::fabs(d[1]);
    const float z = std::fabs(d[2]);
    const u32 axis = y > x && y > z ? 1 : z > x ? 2 : 0;
    const float inverse = 1.0f / std::fabs(d[axis]);
    const float half = float(size - 1) * 0.5f;
    const auto cell = [&](float at) {
        const float place = (at * inverse + 1.0f) * half;
        const u32 whole = u32(place);
        return place - float(whole) > 0.5f ? whole + 1 : whole;
    };
    const u32 side = axis * 2 + (std::signbit(d[axis]) ? 1 : 0);
    return (side * size + cell(d[(axis + 1) % 3])) * size + cell(d[(axis + 2) % 3]);
}
