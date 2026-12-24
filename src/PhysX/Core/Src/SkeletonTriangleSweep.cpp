// where the skeletons of a moving shape meet the triangles of a mesh or a convex shape first.
#include "ContinuousCollider.h"
#include "ConvexShapeSim.h"
#include "MeshTriangle.h"
#include "OpcodeTopology.h"
#include "NxBoxUtil.h"
#include "PxcOverlap.h"
#include "SdkParameters.h"
#include "SkeletonTriangles.h"

#include <cmath>

// 82938c00
const Opcode::EdgeList* SimConvexMesh::GetEdges()
{
    if (Edges)
        return Edges;
    Opcode::EdgeListCreate create;
    create.NbFaces = Hull->TriangleCount;
    create.DFaces = Hull->Triangles;
    create.FacesToEdges = true;
    create.EdgesToFaces = true;
    create.Vertices = Hull->Vertices;
    Edges = new Opcode::EdgeList;
    if (!Edges->Init(create))
    {
        delete Edges;
        Edges = nullptr;
    }
    return Edges;
}

SkeletonTriangles::SkeletonTriangles(const ShapeSim& shape, const NxMat34* pose) : ToWorld(pose)
{
    if (shape.Type == NX_SHAPE_MESH)
    {
        SimTriangleMesh& mesh = *static_cast<const MeshShapeSim&>(shape).Mesh;
        Edges = mesh.GetEdges();
        Triangles = mesh.Triangles;
        Vertices = mesh.Vertices;
    }
    else
    {
        SimConvexMesh& mesh = *static_cast<const ConvexShapeSim&>(shape).Mesh;
        Edges = mesh.GetEdges();
        Triangles = mesh.Hull->Triangles;
        Vertices = mesh.Hull->Vertices;
    }
}

NxVec3 SkeletonTriangles::GetEdgeNormal(u32 edge, const NxVec3& start, const NxVec3& end) const
{
    constexpr NxReal OPPOSITE = -0.99f;
    const Opcode::EdgeDesc& desc = Edges->GetEdgeToTriangles()[edge];
    const u32* faces = Edges->GetFacesByEdges() + desc.Offset;
    NxVec3 normal = UnitOrZero(GetTriangle(faces[0]).GetDirection());
    if (desc.Count <= 1)
        return normal;
    const MeshTriangle triangle = GetTriangle(faces[1]);
    const NxVec3 second = UnitOrZero(triangle.GetDirection());
    if (normal.Dot(second) > OPPOSITE)
        return UnitOrZero(normal + second);
    // the two faces of a thin sheet: out of the sheet, away from the second face.
    normal = UnitOrZero((end - start).Cross(second));
    const NxVec3 &a = triangle.Corners[0], &b = triangle.Corners[1], &c = triangle.Corners[2];
    const NxVec3 inside = a + (b - a + (c - a)) * 0.25f;
    return (inside - start).Dot(normal) > 0.0f ? -normal : normal;
}

namespace
{
constexpr u32 SKIPPED_EDGE = 0x1000000, VERTEX_MASK = 0xffffff;
// only so many vertices of the skeleton are tested against the faces.
constexpr u32 SIGN_COUNT = 64;
constexpr u32 CACHE_SIZE = 32;

// Thomas Wang's hash with the arithmetic shifts of the console. it decides what the small caches forget.
u32 GetCacheIndex(u32 number, u32 size = CACHE_SIZE)
{
    int key = int(number);
    const auto shiftLeft = [](int value, int bits) { return int(u32(value) << bits); };
    const auto add = [](int a, int b) { return int(u32(a) + u32(b)); };
    key = add(key, ~shiftLeft(key, 15));
    key ^= key >> 10;
    key = add(key, shiftLeft(key, 3));
    key ^= key >> 6;
    key = add(key, ~shiftLeft(key, 11));
    key ^= key >> 16;
    return u32(key) % size;
}

// on which side of an edge the first vertices of the skeleton pass, a set bit is a negative one.
struct EdgeSigns
{
    u32 Start = u32(-1), End = u32(-1);
    u64 Signs = 0;
};

// the way of a vertex of the mesh against the motion.
struct VertexPath
{
    u32 Stamp = 0;                                      // the vertex plus one
    // tested against the faces of the skeleton. the console writes the mark over the line, so the vertex does not limit an edge
    // that comes later.
    bool IsTested = false;
    SkeletonLine Line;
};

class VertexPaths
{
public:
    VertexPaths(const NxVec3* vertices, const NxVec3& direction) : Vertices(vertices), Direction(direction) {}

    // for an edge.
    const VertexPath& Get(u32 vertex)
    {
        VertexPath& path = Paths[GetCacheIndex(vertex)];
        if (path.Stamp != vertex + 1)
            path = {vertex + 1, false, SkeletonLine::Along(Vertices[vertex], Direction)};
        return path;
    }
    // false when the vertex was tested not long ago.
    bool Begin(u32 vertex, SkeletonLine& line)
    {
        VertexPath& path = Paths[GetCacheIndex(vertex)];
        if (path.Stamp == vertex + 1)
        {
            line = path.Line;
            return !path.IsTested;
        }
        line = SkeletonLine::Along(Vertices[vertex], Direction);
        path = {vertex + 1, true, line};
        return true;
    }

private:
    const NxVec3* Vertices;
    NxVec3 Direction;
    VertexPath Paths[CACHE_SIZE];
};

bool IsInside(const NxBounds3& bounds, const NxVec3& point)
{
    const NxVec3 &min = bounds.min, &max = bounds.max;
    return point.x >= min.x && point.x <= max.x && point.y >= min.y && point.y <= max.y && point.z >= min.z && point.z <= max.z;
}

struct TriangleHit
{
    enum Kind { NONE, EDGE, FACE, VERTEX };

    Kind Type = NONE;
    NxReal Time = 1.0f;
    const MovingEdge* Edge = nullptr;
    u32 Start = 0, End = 0;                             // of the edge of the mesh
    const MovingVertex* Vertex = nullptr;
    u32 Triangle = 0;
    const SkeletonFace* Face = nullptr;
    u32 MeshVertex = 0;
};

// not negative, then the time is no later than the one of the hit.
bool IsEarlier(const TriangleHit& hit, NxReal height, NxReal speed, NxReal& time)
{
    const NxReal distance = height - GNxSdkParameters[SDK_CCD_EPSILON];
    time = distance < 0.0f ? 0.0f : distance / speed;
    return distance < 0.0f || time <= hit.Time;
}

// the edges of the skeleton against one edge of the mesh. the signs of the vertices are made on the way.
u64 SweepEdge(const MovingSkeletonVolume& volume, const NxVec3& motion, const NxVec3& a, const NxVec3& b, const NxVec3& normal, u32 start, u32 end,
              VertexPaths& paths, TriangleHit& hit)
{
    const NxVec3 offset = normal * GNxSdkParameters[SDK_CCD_EPSILON];
    const SkeletonLine inner = SkeletonLine::Between(a, b), outer = SkeletonLine::Between(a + offset, b + offset);
    const u32 signCount = std::min(volume.GetVertexCount(), SIGN_COUNT);
    u64 signs = 0;
    for (u32 i = 0; i < signCount; ++i)
        signs |= u64(std::signbit(volume.Vertices[i].Path.GetSide(outer))) << i;

    for (const MovingEdge* edge = volume.Edges; edge != volume.EdgesEnd; ++edge)
    {
        if (edge->Vertices[0] & SKIPPED_EDGE)
            continue;
        const SkeletonLine& line = edge->Line;
        const NxVec3 across = NxVec3(line.DirectionX, line.DirectionY, line.DirectionZ).Cross(motion);
        const auto getMeeting = [&](const SkeletonLine& other) {
            return -other.GetSide(line) / -across.Dot({other.DirectionX, other.DirectionY, other.DirectionZ});
        };
        const NxReal meeting = getMeeting(inner);
        if (meeting < 0.0f)
            continue;
        const NxReal arrival = getMeeting(outer);
        if (meeting < arrival || arrival > hit.Time)
            continue;
        // a copy, both vertices can share one place.
        const VertexPath startPath = paths.Get(start);
        const NxReal startSide = startPath.Line.GetSide(line);
        const VertexPath& endPath = paths.Get(end);
        if (!startPath.IsTested && !endPath.IsTested && endPath.Line.GetSide(line) * startSide > 0.0f)
            continue;
        const u32 first = edge->Vertices[0] & VERTEX_MASK, second = edge->Vertices[1] & VERTEX_MASK;
        const bool isOutside = first < SIGN_COUNT && second < SIGN_COUNT
            ? (((signs >> first) ^ (signs >> second)) & 1) == 0
            : volume.Vertices[first].Path.GetSide(outer) * volume.Vertices[second].Path.GetSide(outer) > 0.0f;
        if (isOutside)
            continue;
        hit.Type = TriangleHit::EDGE;
        hit.Time = arrival >= 0.0f ? arrival : 0.0f;
        hit.Edge = edge;
        hit.Start = start;
        hit.End = end;
    }
    return signs;
}

// a vertex of the mesh against the faces of the skeleton.
void SweepVertex(const MovingSkeletonVolume& volume, const NxVec3& motion, const NxVec3& vertex, u32 number, const SkeletonLine& path, TriangleHit& hit)
{
    for (const SkeletonFace* face = volume.Faces; face != volume.FacesEnd; ++face)
    {
        // the sign is the one of the console. the volume holds the faces that look along the motion, so hardly any gets past it.
        const NxReal speed = -motion.Dot(face->Normal);
        if (speed <= 0.0f)
            continue;
        const NxReal height = face->Normal.Dot(vertex) + face->D;
        if (height < 0.0f)
            continue;
        bool isInside = true;
        for (const u32 number : face->Edges)
        {
            const MovingEdge& edge = volume.Edges[number & ~SkeletonFace::REVERSED];
            const SkeletonLine& line = edge.Line;
            const SkeletonLine outer = {line.DirectionX, line.DirectionY, edge.OuterMomentZ, line.DirectionZ, edge.OuterMomentY, edge.OuterMomentX};
            isInside &= std::signbit(path.GetSide(outer)) != ((number & SkeletonFace::REVERSED) != 0);
        }
        NxReal time;
        if (!isInside || !IsEarlier(hit, height, speed, time))
            continue;
        hit.Type = TriangleHit::VERTEX;
        hit.Time = time;
        hit.Face = face;
        hit.MeshVertex = number;
    }
}
}

// 82a23a10
NxReal ContinuousCollider::SweepTriangles(const ShapeSim& shape, const u32* triangles, u32 count, const NxVec3& worldDirection, const NxVec3& worldMotion,
                                          NxVec3& point, NxVec3& normal) const
{
    const NxMat34& pose = shape.GetWorldPose();
    const NxVec3 direction = pose.M.MultiplyByTranspose(worldDirection), motion = pose.M.MultiplyByTranspose(worldMotion);
    const SkeletonTriangles mesh(shape);
    VertexPaths paths(mesh.Vertices, direction);
    EdgeSigns signCache[CACHE_SIZE];
    TriangleHit hit;
    for (u32 i = 0; i < count; ++i)
    {
        const u32* corners = mesh.Triangles + triangles[i] * 3;
        const MeshTriangle triangle = mesh.GetTriangle(triangles[i]);
        NxVec3 faceNormal = triangle.GetDirection();
        if (direction.Dot(faceNormal) > 0.0f)
            continue;
        faceNormal = UnitOrZero(faceNormal);

        // the vertices that pass inside of all three edges.
        u64 inside = ~u64(0);
        for (u32 k = 0; k < 3; ++k)
        {
            const u32 corner = corners[k], next = corners[(k + 1) % 3];
            const u32 start = std::min(corner, next), end = std::max(corner, next);
            EdgeSigns& cached = signCache[GetCacheIndex((start << 16) | (end & 0xffff))];
            if (cached.Start != start || cached.End != end)
            {
                const u32 edge = mesh.Edges->GetEdgeTriangles()[triangles[i]].Link[k] & Opcode::EdgeTriangle::EDGE_MASK;
                const NxVec3 &a = mesh.Vertices[start], &b = mesh.Vertices[end];
                cached = {start, end, SweepEdge(Moving, motion, a, b, mesh.GetEdgeNormal(edge, a, b), start, end, paths, hit)};
            }
            inside &= corner > next ? ~cached.Signs : cached.Signs;
        }

        const NxReal speed = -motion.Dot(faceNormal);
        const NxReal d = -faceNormal.Dot(triangle.Corners[0]);
        const u32 vertexCount = speed > 0.0f ? std::min(Moving.GetVertexCount(), SIGN_COUNT) : 0;
        for (u32 k = 0; k < vertexCount; ++k)
        {
            const NxReal height = Moving.Vertices[k].Position.Dot(faceNormal) + d;
            NxReal time;
            if (height < 0.0f || !((inside >> k) & 1) || !IsEarlier(hit, height, speed, time))
                continue;
            hit.Type = TriangleHit::FACE;
            hit.Time = time;
            hit.Vertex = Moving.Vertices + k;
            hit.Triangle = triangles[i];
        }

        for (u32 k = 0; k < 3; ++k)
        {
            SkeletonLine path;
            if (paths.Begin(corners[k], path))
                SweepVertex(Moving, motion, triangle.Corners[k], corners[k], path, hit);
        }
    }

    switch (hit.Type)
    {
    case TriangleHit::NONE:
        return hit.Time;
    case TriangleHit::EDGE:
    {
        const auto pxc = [](const NxVec3& v) { return PxcVec3{v.x, v.y, v.z}; };
        const SkeletonLine& line = hit.Edge->Line;
        const NxVec3 along(line.DirectionX, line.DirectionY, line.DirectionZ);
        const NxVec3 start = mesh.Vertices[hit.Start], meshAlong = mesh.Vertices[hit.End] - start;
        const PxcVec3 meeting = PxcIntersectLines(pxc(Moving.Vertices[hit.Edge->Vertices[0] & VERTEX_MASK].Position), pxc(along), pxc(start), pxc(meshAlong));
        point = {meeting.x, meeting.y, meeting.z};
        normal = UnitOrZero(along.Cross(meshAlong));
        if (normal.Dot(direction) > 0.0f)
            normal = -normal;
        break;
    }
    case TriangleHit::FACE:
        point = hit.Vertex->Position + motion * hit.Time;
        normal = UnitOrZero(mesh.GetTriangle(hit.Triangle).GetDirection());
        break;
    case TriangleHit::VERTEX:
        point = mesh.Vertices[hit.MeshVertex] + motion * hit.Time;
        normal = hit.Face->Normal;
        break;
    }
    point = pose.Multiply(point);
    normal = pose.M.Multiply(normal);
    return hit.Time;
}

// 82a216f8
void ContinuousCollider::SetPlacedTriangles(const ShapeSim& shape, const NxBounds3& bounds, const u32* triangles, u32 count)
{
    // what was added not long ago is used again. the edge remembers where its first triangle started.
    struct AddedEdge
    {
        u32 First = u32(-1), Second = u32(-1);          // the vertices in order
        u32 Start = 0, Number = 0;
    };
    struct AddedVertex
    {
        u32 Vertex = u32(-1), Number = 0;
    };
    AddedEdge edges[CACHE_SIZE];
    AddedVertex vertices[CACHE_SIZE];

    PlacedTriangles.Reserve(count, count * 3, count * 6);
    const SkeletonTriangles mesh(shape, &shape.GetWorldPose());
    for (u32 i = 0; i < count; ++i)
    {
        const u32* corners = mesh.Triangles + triangles[i] * 3;
        const MeshTriangle triangle = mesh.GetTriangle(triangles[i]);
        SkeletonFace& face = *PlacedTriangles.FacesEnd;
        for (u32 k = 0; k < 3; ++k)
        {
            const u32 next = (k + 1) % 3;
            const u32 ends[2] = {k, next};
            const u32 first = std::min(corners[k], corners[next]), second = std::max(corners[k], corners[next]);
            AddedEdge& added = edges[GetCacheIndex((first << 16) | (second & 0xffff))];
            if (added.First == first && added.Second == second)
            {
                face.Edges[k] = added.Start == corners[k] ? added.Number : added.Number | SkeletonFace::REVERSED;
                continue;
            }
            PlacedEdge edge;
            edge.IsUsed = NxSegmentBoundsOverlap(triangle.Corners[k], triangle.Corners[next], bounds.min, bounds.max);
            for (int end = 0; end < 2; ++end)
            {
                const u32 vertex = corners[ends[end]];
                AddedVertex& place = vertices[GetCacheIndex(vertex)];
                if (place.Vertex != vertex)
                {
                    const NxVec3& position = triangle.Corners[ends[end]];
                    place = {vertex, PlacedTriangles.GetVertexCount()};
                    *PlacedTriangles.VerticesEnd++ = {position, IsInside(bounds, position)};
                }
                edge.Vertices[end] = place.Number;
            }
            const NxVec3 &start = PlacedTriangles.Vertices[edge.Vertices[0]].Position, &end = PlacedTriangles.Vertices[edge.Vertices[1]].Position;
            const u32 number = mesh.Edges->GetEdgeTriangles()[triangles[i]].Link[k] & Opcode::EdgeTriangle::EDGE_MASK;
            edge.Line = SkeletonLine::Between(start, end);
            edge.Normal = mesh.GetEdgeNormal(number, start, end);
            added = {first, second, corners[k], PlacedTriangles.GetEdgeCount()};
            face.Edges[k] = added.Number;
            *PlacedTriangles.EdgesEnd++ = edge;
        }
        const auto getStart = [&](int k) -> const NxVec3& { return PlacedTriangles.Vertices[PlacedTriangles.GetStart(face.Edges[k])].Position; };
        SetPlane(face, getStart(0), getStart(1), getStart(2));
        ++PlacedTriangles.FacesEnd;
    }
}
