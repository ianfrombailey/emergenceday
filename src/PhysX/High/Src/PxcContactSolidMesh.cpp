#include "IceCore.h"
#include "PxcContactMesh.h"
#include "PxcPolygonContact.h"
#include "PxcPolyhedron.h"

#include <vector>

namespace
{
constexpr float Unlimited = 3.4028235e+38f;
constexpr u32 NoPart = ~0u;

struct Interval
{
    float Min = Unlimited;
    float Max = -Unlimited;

    void Add(float value)
    {
        if (value < Min)
            Min = value;
        if (value > Max)
            Max = value;
    }
};

// how far two intervals overlap. false when they do not.
bool Overlap(const Interval& a, const Interval& b, float& depth)
{
    if (a.Max < b.Min || b.Max < a.Min)
        return false;
    const float over = a.Max - b.Min, under = b.Max - a.Min;
    depth = over - under >= 0.0f ? under : over;
    return true;
}

struct FlatPatch
{
    u32 Start;       // 0
    u32 Count;       // 4
    PxcVec3 Normal;  // 8, in the world
};

struct SolidMeshPair
{
    const PxcPolyhedron& Solid;
    const InternalTriangleMesh& Mesh;
    PxcMat34 SolidWorld, MeshWorld, SolidToMesh, MeshToSolid;
    PxcVec3 SolidCenter;        // in the world
    PxcVec3 SolidCenterInMesh;
    const PxcContactParams& Params;
    PxcContactBuffer& Contacts;
    std::vector<u32> Faces;     // faces of the solid that look at the part
    u32 FaceCount = 0;

    PxcTriangle Triangle(u32 index) const { return GetTriangle(Mesh.Triangles, Mesh.Vertices, index); }

    void Extend(Interval& interval, const PxcVec3& direction, const std::vector<u32>& triangles) const
    {
        for (const u32 index : triangles)
        {
            const PxcTriangle t = Triangle(index);
            interval.Add(PxcDot(t.A, direction));
            interval.Add(PxcDot(t.B, direction));
            interval.Add(PxcDot(t.C, direction));
        }
    }

    // direction is in the space of the mesh. 82a8da40 is the part for the triangles.
    bool OverlapOn(const PxcVec3& direction, const std::vector<u32>& triangles, float& depth) const
    {
        Interval solid, mesh;
        Solid.Project(direction, SolidToMesh, Params, solid.Min, solid.Max);
        Extend(mesh, direction, triangles);
        return Overlap(solid, mesh, depth);
    }

    bool TestAllFaces(const std::vector<u32>& triangles, float& depth, PxcVec3& axis, s32& face) const;
    bool TestFaces(const PxcVec3& partCenter, const std::vector<u32>& triangles, float& depth, PxcVec3& axis, s32& face);
    void CollectEdges(const u32* triangles, u32 count, u32 face, std::vector<PxcVec3>& directions) const;
    bool TestFlatPart(const PxcVec3& normal, const u32* part, u32 partCount, const std::vector<u32>& triangles, float faceDepth, const PxcVec3& faceAxis, s32 face,
                      float& depth, PxcVec3& axis) const;
    bool TestEdges(const TrianglePlane& plane, const std::vector<u32>& triangles, float& depth, PxcVec3& axis) const;
    bool CollideTriangle(u32 index, u32& count) const;
    bool CollidePart(const std::vector<u32>& triangles);
};

// 82a8dd78
bool SolidMeshPair::TestAllFaces(const std::vector<u32>& triangles, float& depth, PxcVec3& axis, s32& face) const
{
    const u32 count = Solid.GetPolygonCount();
    for (u32 i = 0; i < count; ++i)
    {
        const PxcVec3 normal = SolidToMesh.Rotate(Solid.GetPolygon(i).Normal);
        float d;
        if (!OverlapOn(normal, triangles, d))
            return false;
        if (d < depth)
        {
            depth = d;
            axis = normal;
            face = s32(i);
        }
    }
    return true;
}

// 82a8ea00: the faces with the center of the part in front of them, or all of them when there is none.
bool SolidMeshPair::TestFaces(const PxcVec3& partCenter, const std::vector<u32>& triangles, float& depth, PxcVec3& axis, s32& face)
{
    const u32 count = Solid.GetPolygonCount();
    const PxcPolygon* const polygons = Solid.GetPolygons();
    // a face that was dropped for an earlier part stays dropped until its slot is written again.
    for (u32 i = 0; i < count; ++i)
    {
        if (PxcDot(polygons[i].Normal, partCenter) + polygons[i].Distance < 0.0f)
            Faces[i] = NoPart;
    }

    // the interval of the triangles is never reset, so it grows from face to face.
    Interval mesh;
    u32 used = 0;
    for (u32 i = 0; i < count; ++i)
    {
        if (Faces[i] == NoPart)
            continue;
        Faces[used++] = i;
        const PxcVec3 normal = SolidToMesh.Rotate(polygons[i].Normal);
        const float offset = PxcDot(normal, SolidToMesh.p);
        Extend(mesh, normal, triangles);
        float d;
        if (!Overlap({polygons[i].Min + offset, polygons[i].Max + offset}, mesh, d))
            return false;
        if (depth > d)
        {
            depth = d;
            axis = normal;
            face = s32(i);
        }
    }
    FaceCount = used;
    if (face != -1)
        return true;

    if (!TestAllFaces(triangles, depth, axis, face))
        return false;
    for (u32 i = 0; i < count; ++i)
        Faces[i] = i;
    FaceCount = count;
    return true;
}

// 82a8df58: the active edges that are not wholly in front of a face of the solid.
void SolidMeshPair::CollectEdges(const u32* triangles, u32 count, u32 face, std::vector<PxcVec3>& directions) const
{
    const PxcPolygon& polygon = Solid.GetPolygon(face);
    const PxcVec3 normal = SolidToMesh.Rotate(polygon.Normal);
    const float distance = polygon.Distance - PxcDot(normal, SolidToMesh.p);
    const auto add = [&](const PxcVec3& from, const PxcVec3& to) {
        if (PxcDot(from, normal) + distance <= 0.0f || !(PxcDot(to, normal) + distance > 0.0f))
            AddDirection(directions, NormalizeOrZero(PxcSub(from, to)));
    };
    for (u32 i = 0; i < count; ++i)
    {
        const u8 flags = Mesh.ExtraTrigData[triangles[i]];
        const PxcTriangle t = Triangle(triangles[i]);
        if (flags & 0x08)
            add(t.A, t.B);
        if (flags & 0x10)
            add(t.B, t.C);
        if (flags & 0x20)
            add(t.C, t.A);
    }
}

// 82a8e330
bool SolidMeshPair::TestFlatPart(const PxcVec3& normal, const u32* part, u32 partCount, const std::vector<u32>& triangles, float faceDepth, const PxcVec3& faceAxis,
                                 s32 face, float& depth, PxcVec3& axis) const
{
    if (!OverlapOn(normal, triangles, depth))
        return false;
    axis = normal;
    if (!(depth < faceDepth))
    {
        depth = faceDepth;
        axis = faceAxis;
    }
    CollectEdges(part, partCount, u32(face), Params.Cache->EdgesA);
    return true;
}

// 82a8ef90: the edges of the solid that are behind the best plane of the part, against the edges of the part.
bool SolidMeshPair::TestEdges(const TrianglePlane& plane, const std::vector<u32>& triangles, float& depth, PxcVec3& axis) const
{
    depth = Unlimited;
    const PxcVec3 normal = MeshToSolid.Rotate(plane.Normal);
    const float distance = plane.Distance - PxcDot(normal, MeshToSolid.p);
    const PxcVec3* const vertices = Solid.GetVertices();
    std::vector<PxcVec3>& directions = Params.Cache->EdgesB;
    directions.clear();
    for (u32 f = 0; f < FaceCount; ++f)
    {
        const PxcPolygon& polygon = Solid.GetPolygon(Faces[f]);
        for (const PxcVec3& edge : Params.Cache->EdgesA)
        {
            for (u32 i = 0; i < polygon.VertexCount; ++i)
            {
                const u8 first = polygon.Vertices[i];
                const u8 second = polygon.Vertices[i + 1 < polygon.VertexCount ? i + 1 : 0];
                const PxcVec3& low = vertices[first < second ? first : second];
                const PxcVec3& high = vertices[first < second ? second : first];
                if (!(PxcDot(low, normal) + distance <= 0.0f) && PxcDot(high, normal) + distance > 0.0f)
                    continue;
                const PxcVec3 cross = PxcCross(SolidToMesh.Rotate(PxcSub(low, high)), edge);
                if (std::fabs(cross.x) <= 1e-6 && std::fabs(cross.y) <= 1e-6 && std::fabs(cross.z) <= 1e-6)
                    continue;
                AddDirection(directions, NormalizeOrZero(cross));
            }
        }
    }
    for (const PxcVec3& direction : directions)
    {
        float d;
        if (!OverlapOn(direction, triangles, d))
            return false;
        if (d < depth)
        {
            depth = d;
            axis = direction;
        }
    }
    return true;
}

// 82a8e490: only when the bounding sphere of the solid is over the inside of the triangle. false leaves it to the full test.
bool SolidMeshPair::CollideTriangle(u32 index, u32& count) const
{
    count = 0;
    const PxcTriangle t = Triangle(index);
    const PxcVec3 corners[3] = {MeshWorld.Transform(t.A), MeshWorld.Transform(t.B), MeshWorld.Transform(t.C)};
    PxcVec3 min, max;
    Solid.GetBounds(min, max);
    const PxcVec3 half = PxcScale(PxcSub(max, min), 0.5f);
    const PxcVec3 center = SolidWorld.Transform(PxcScale(PxcAdd(min, max), 0.5f));
    const float radius = std::sqrt(PxcDot(half, half));
    const PxcVec3 normal = PxcCross(PxcSub(corners[1], corners[0]), PxcSub(corners[2], corners[0]));
    for (u32 i = 0; i < 3; ++i)
    {
        const TrianglePlane side(corners[i], PxcAdd(corners[i], normal), corners[i < 2 ? i + 1 : 0]);
        if (side.At(center) < radius)
            return false;
    }

    const TrianglePlane plane(corners[0], corners[1], corners[2]);
    const PxcVec3* const vertices = Solid.GetVertices();
    const u32 vertexCount = Solid.GetVertexCount();
    for (u32 i = 0; i < vertexCount; ++i)
    {
        const PxcVec3 point = SolidWorld.Transform(vertices[i]);
        const float separation = plane.At(point);
        if (separation > 0.0f)
            continue;
        Contacts.Add(point, plane.Normal, separation, 0, index);
        ++count;
    }
    return true;
}

// one convex part of the mesh. its triangles are split again into flat parts.
bool SolidMeshPair::CollidePart(const std::vector<u32>& triangles)
{
    const u32 count = u32(triangles.size());
    std::vector<u32> flat(count);
    PxcVec3 center = {0.0f, 0.0f, 0.0f};
    float area = 0.0f;
    for (u32 i = 0; i < count; ++i)
    {
        flat[i] = Mesh.NbFlatParts < 0x100 ? static_cast<const u8*>(Mesh.FlatParts)[triangles[i]] : static_cast<const u16*>(Mesh.FlatParts)[triangles[i]];
        const PxcTriangle t = Triangle(triangles[i]);
        const PxcVec3 cross = PxcCross(PxcSub(t.A, t.B), PxcSub(t.A, t.C));
        const float size = std::sqrt(PxcDot(cross, cross)) * 0.5f;
        center = PxcAddScaled(center, PxcScale(PxcAdd(t.C, PxcAdd(t.B, t.A)), 0.333333343f), size);
        area += size;
    }
    center = PxcScale(center, 1.0f / area);

    float faceDepth = Unlimited;
    PxcVec3 faceAxis = {};
    s32 face = -1;
    if (!TestFaces(MeshToSolid.Transform(center), triangles, faceDepth, faceAxis, face))
        return false;
    const PxcVec3 centerDelta = PxcSub(SolidCenter, MeshWorld.Transform(center));

    Params.Cache->EdgesA.clear();
    RadixSort sort;
    const u32* const ranks = sort.Sort(flat.data(), count, RADIX_UNSIGNED).GetRanks();
    std::vector<FlatPatch> patches;
    std::vector<u32> part;
    TrianglePlane best({}, {}, {});
    PxcVec3 axis = {};
    float depth = Unlimited;
    s32 bestFace = -1;
    u32 current = flat[ranks[0]];
    for (u32 i = 0; i <= count; ++i)
    {
        const u32 next = i < count ? flat[ranks[i]] : NoPart;
        if (next != current)
        {
            const PxcTriangle first = Triangle(part[0]);
            const TrianglePlane plane(first.A, first.B, first.C);
            patches.push_back({0, u32(part.size()), MeshWorld.Rotate(plane.Normal)});
            current = next;
            float partDepth;
            PxcVec3 partAxis;
            if (PxcDot(PxcSub(SolidCenterInMesh, first.A), plane.Normal) > 0.0f &&
                TestFlatPart(plane.Normal, part.data(), u32(part.size()), triangles, faceDepth, faceAxis, face, partDepth, partAxis) && partDepth < depth)
            {
                best = plane;
                depth = partDepth;
                axis = MeshWorld.Rotate(partAxis);
                bestFace = face;
            }
            part.clear();
        }
        if (i < count)
            part.push_back(triangles[ranks[i]]);
    }
    if (bestFace == -1)
        return false;

    float edgeDepth;
    PxcVec3 edgeAxis;
    if (!TestEdges(best, triangles, edgeDepth, edgeAxis))
        return false;
    if (edgeDepth < depth)
        axis = MeshWorld.Rotate(edgeAxis);

    for (size_t i = 1; i < patches.size(); ++i)
        patches[i].Start = patches[i - 1].Start + patches[i - 1].Count;
    if (!(PxcDot(axis, centerDelta) >= 0.0f))
        axis = {-axis.x, -axis.y, -axis.z};
    const FlatPatch* patch = nullptr;
    float most = -Unlimited;
    for (const FlatPatch& p : patches)
    {
        const float along = PxcDot(p.Normal, axis);
        if (along > most)
        {
            most = along;
            patch = &p;
        }
    }
    if (!patch)
        return false;

    static const u8 Corners[3] = {0, 1, 2};
    const PxcPolygon& polygon = Solid.GetPolygon(Solid.SelectPolygon({-axis.x, -axis.y, -axis.z}, &SolidWorld));
    const PxcVec3 polygonNormal = SolidWorld.Rotate(polygon.Normal);
    const PxcFace solidFace = {polygon.VertexCount, Solid.GetVertices(), polygon.Vertices, &SolidWorld, &polygon.Normal, polygon.Distance};
    const float solidAlong = std::fabs(PxcDot(polygonNormal, axis));
    bool touching = false;
    for (u32 i = 0; i < patch->Count; ++i)
    {
        const u32 index = triangles[ranks[patch->Start + i]];
        const PxcTriangle t = Triangle(index);
        const TrianglePlane plane(t.A, t.B, t.C);
        const PxcVec3 normal = MeshWorld.Rotate(plane.Normal);
        const PxcVec3 vertices[3] = {t.A, t.B, t.C};
        const PxcFace meshFace = {3, vertices, Corners, &MeshWorld, &plane.Normal, plane.Distance};
        if (solidAlong <= std::fabs(PxcDot(normal, axis)))
            touching |= PxcContactPolygonPolygon(meshFace, solidFace, normal, MeshToSolid, SolidToMesh, 0, index, false, Contacts);
        else
            touching |= PxcContactPolygonPolygon(solidFace, meshFace, polygonNormal, SolidToMesh, MeshToSolid, 0, index, true, Contacts);
    }
    return touching;
}

// 82a8f428
bool CollideSolidMesh(const PxcPolyhedron& solid, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                      const PxcContactParams& params)
{
    const InternalTriangleMesh& mesh = *static_cast<const InternalTriangleMesh*>(b.Mesh);
    PxcVec3 min, max;
    solid.GetBounds(min, max);
    const PxcVec3 center = ToWorld(poseA, PxcScale(PxcAdd(min, max), 0.5f)), extents = PxcScale(PxcSub(max, min), 0.5f);
    const PxcMat34 worldA = PxcMat34::From(poseA), worldB = PxcMat34::From(poseB);
    Opcode::OrientedBox box;
    box.Center = {center.x, center.y, center.z};
    box.Extents = {extents.x, extents.y, extents.z};
    box.Axes[0] = {worldA.X.x, worldA.X.y, worldA.X.z};
    box.Axes[1] = {worldA.Y.x, worldA.Y.y, worldA.Y.z};
    box.Axes[2] = {worldA.Z.x, worldA.Z.y, worldA.Z.z};

    PxcContactCache& cache = *params.Cache;
    const Opcode::Matrix4x4 meshToWorld = ToMatrix(poseB);
    cache.Box.SetFlags(0);
    if (!cache.Box.Collide(cache.BoxQuery, box, mesh.CollisionModel, nullptr, &meshToWorld) || !cache.Box.HasContact())
        return false;
    const IceContainer* const container = cache.Box.GetTouched();
    const u32 count = container ? container->GetNbEntries() : 0;
    const u32* const touched = container ? container->GetEntries() : nullptr;

    const PxcMat34 aToB = PxcMat34::From(PxcToLocal(poseB, poseA)), bToA = PxcMat34::From(PxcToLocal(poseA, poseB));
    SolidMeshPair pair = {solid, mesh, worldA, worldB, aToB, bToA, worldA.Transform(solid.GetCenter()), aToB.Transform(solid.GetCenter()), params, contacts, {}};
    u32 added;
    if (count == 1 && pair.CollideTriangle(touched[0], added))
        return added != 0;
    if (count == 0)
        return false;

    std::vector<u32> parts(count);
    for (u32 i = 0; i < count; ++i)
        parts[i] = mesh.ConvexParts[touched[i]];
    RadixSort sort;
    const u32* const ranks = sort.Sort(parts.data(), count, RADIX_UNSIGNED).GetRanks();
    pair.Faces.assign(solid.GetPolygonCount(), 0);
    std::vector<u32> triangles;
    bool touching = false;
    u32 current = parts[ranks[0]];
    for (u32 i = 0; i <= count; ++i)
    {
        const u32 next = i < count ? parts[ranks[i]] : NoPart;
        if (next != current)
        {
            touching |= pair.CollidePart(triangles);
            triangles.clear();
            current = next;
        }
        if (i < count)
            triangles.push_back(touched[ranks[i]]);
    }
    return touching;
}
}

// 82a937b8
bool PxcContactBoxMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                       const PxcContactParams& params)
{
    return CollideSolidMesh(PxcBoxPolyhedron(a.Extents), b, poseA, poseB, contacts, params);
}

// 82a90a48
bool PxcContactConvexMesh(const PxcGeometry& a, const PxcGeometry& b, const PxcTransform& poseA, const PxcTransform& poseB, PxcContactBuffer& contacts,
                          const PxcContactParams& params)
{
    return CollideSolidMesh(PxcConvexPolyhedron(*static_cast<const PxcConvexMesh*>(a.Mesh)), b, poseA, poseB, contacts, params);
}
