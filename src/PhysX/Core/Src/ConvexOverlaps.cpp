// simple volumes, planes and convex shapes that are triggers.
#include "ContactFunctions.h"
#include "ConvexShapeSim.h"
#include "MeshRay.h"
#include "MeshShapeSim.h"
#include "OpcodeVolume.h"
#include "PxcPolyhedron.h"
#include "ShapeQueries.h"

#include <cstring>

namespace
{
// what an overlap cache holds.
enum CacheState : u32
{
    CACHE_FACE,         // no contact. the center was outside of the face Data[3].
    CACHE_SPHERE,       // the center was inside: a sphere that lies in the hull
    CACHE_TRIANGLE,     // the triangle Data[3] was touched
};

NxReal ToReal(u32 bits)
{
    NxReal value;
    std::memcpy(&value, &bits, sizeof(value));
    return value;
}

u32 ToBits(NxReal value)
{
    u32 bits;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits;
}

PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }

PxcMat34 ToPxc(const NxMat34& pose)
{
    return {ToPxc(pose.M.GetColumn(0)), ToPxc(pose.M.GetColumn(1)), ToPxc(pose.M.GetColumn(2)), ToPxc(pose.t)};
}

struct Triangle
{
    NxVec3 A, B, C;
};

Triangle GetTriangle(const ConvexHullData& hull, u32 index)
{
    const u32* corners = hull.Triangles + index * 3;
    return {hull.Vertices[corners[0]], hull.Vertices[corners[1]], hull.Vertices[corners[2]]};
}

// the first face that has the point outside, or -1 with the distance to the nearest face. the face of the last time goes first.
s32 FindFaceOutside(const ConvexHullData& hull, const NxVec3& point, const OverlapCache& cache, NxReal& nearest)
{
    nearest = -NX_MAX_REAL;
    for (u32 i = 0; i < hull.PolygonCount; ++i)
    {
        u32 face = i;
        if (cache.State == CACHE_FACE)
            face = i == 0 ? cache.Data[3] : i == cache.Data[3] ? 0 : i;
        const PxcPolygon& polygon = hull.Polygons[face];
        const NxReal distance = PxcDot(polygon.Normal, ToPxc(point)) + polygon.Distance;
        nearest = std::fmax(nearest, distance);
        if (distance > 0.0f)
            return face;
    }
    return -1;
}

// first the answer of the last question, then an axis between the centers, the center in the hull, and the triangles of the hull.
// the volume gives its size along a direction, a test against a triangle and one against the model.
template<class Volume>
bool OverlapsConvex(const Volume& volume, const ConvexShapeSim& convex, OverlapCache& cache)
{
    const SimConvexMesh& mesh = *convex.Mesh;
    const ConvexHullData& hull = *mesh.Hull;
    const NxMat34& pose = convex.GetWorldPose();
    const NxVec3& center = volume.Center;
    if (cache.State == CACHE_FACE)
    {
        NxVec3 direction = pose.Multiply(hull.Center) - center;
        NormalizeUnlessZero(direction);
        float hullMin, hullMax;
        PxcConvexPolyhedron(mesh.ContactMesh).Project(ToPxc(direction), ToPxc(pose), {}, hullMin, hullMax);
        NxReal min, max;
        volume.Project(direction, min, max);
        if (hullMax < min || max < hullMin)
            return false;
    }
    else if (cache.State == CACHE_TRIANGLE)
    {
        if (volume.TouchesTriangle(GetTriangle(hull, cache.Data[3])))
            return true;
    }
    else
    {
        const NxVec3 moved = center - NxVec3(ToReal(cache.Data[0]), ToReal(cache.Data[1]), ToReal(cache.Data[2]));
        const NxReal radius = ToReal(cache.Data[3]);
        if (moved.Dot(moved) <= radius * radius)
            return true;
    }

    NxReal nearest;
    const s32 face = FindFaceOutside(hull, pose.MultiplyByInverse(center), cache, nearest);
    if (nearest < 0.0f)
    {
        cache = {{ToBits(center.x), ToBits(center.y), ToBits(center.z), ToBits(-nearest)}, CACHE_SPHERE};
        return true;
    }
    u32 triangle;
    if (volume.FindTriangle(mesh.Model, triangle))
    {
        cache.Data[3] = triangle;
        cache.State = CACHE_TRIANGLE;
        return true;
    }
    cache.Data[3] = face == -1 ? 0 : face;
    cache.State = CACHE_FACE;
    return false;
}

template<class Collider, class Cache, class Shape>
bool FindFirstTriangle(const Shape& shape, const Opcode::HybridModel* model, const Opcode::Matrix4x4* modelToWorld, u32& triangle)
{
    IceContainer touched;
    Cache cache;
    cache.Touched = &touched;
    Collider collider;
    collider.SetFlags(Opcode::VolumeCollider::FIRST_CONTACT);
    if (!collider.Collide(cache, shape, model, nullptr, modelToWorld) || !collider.HasContact())
        return false;
    triangle = touched.GetEntries()[0];
    return true;
}

struct SphereVolume
{
    SphereVolume(const NxSphere& sphere, const NxMat34& hullPose)
        : Center(sphere.center), Radius(sphere.radius), LocalCenter(hullPose.MultiplyByInverse(sphere.center)) {}

    void Project(const NxVec3& direction, NxReal& min, NxReal& max) const
    {
        const NxReal middle = Center.Dot(direction);
        min = middle - Radius;
        max = middle + Radius;
    }
    bool TouchesTriangle(const Triangle& t) const { return Opcode::DistancePointTriangleSquared(LocalCenter, t.A, t.B, t.C) < Radius * Radius; }
    bool FindTriangle(const Opcode::HybridModel* model, u32& triangle) const
    {
        return FindFirstTriangle<Opcode::SphereCollider, Opcode::SphereCache>(Opcode::Sphere{LocalCenter, Radius}, model, nullptr, triangle);
    }

    NxVec3 Center;
    NxReal Radius;
    NxVec3 LocalCenter;
};

struct CapsuleVolume
{
    CapsuleVolume(const CapsuleShapeSim& shape, const NxMat34& hullPose) : Center(shape.GetWorldPose().t), World(shape.GetCapsule())
    {
        Local.P0 = hullPose.MultiplyByInverse(World.p0);
        Local.P1 = hullPose.MultiplyByInverse(World.p1);
        Local.Radius = World.radius;
    }

    void Project(const NxVec3& direction, NxReal& min, NxReal& max) const
    {
        const NxReal end0 = direction.Dot(World.p0), end1 = direction.Dot(World.p1);
        min = std::fmin(end0, end1) - World.radius;
        max = std::fmax(end0, end1) + World.radius;
    }
    bool TouchesTriangle(const Triangle& t) const { return Opcode::DistanceSegmentTriangleSquared(Local, t.A, t.B, t.C) < Local.Radius * Local.Radius; }
    bool FindTriangle(const Opcode::HybridModel* model, u32& triangle) const
    {
        return FindFirstTriangle<Opcode::CapsuleCollider, Opcode::CapsuleCache>(Local, model, nullptr, triangle);
    }

    NxVec3 Center;
    NxCapsule World;
    Opcode::Capsule Local;
};

struct BoxVolume
{
    BoxVolume(const NxBox& box, const NxMat34& hullPose) : Center(box.center), HullPose(hullPose), World{box.center, box.extents, {}}
    {
        for (int axis = 0; axis < 3; ++axis)
            World.Axes[axis] = box.rot.GetColumn(axis);
    }

    void Project(const NxVec3& direction, NxReal& min, NxReal& max) const
    {
        const NxReal middle = Center.Dot(direction);
        const NxReal reach = std::fabs(World.Axes[0].Dot(direction)) * World.Extents.x + std::fabs(World.Axes[1].Dot(direction)) * World.Extents.y
            + std::fabs(World.Axes[2].Dot(direction)) * World.Extents.z;
        min = middle - reach;
        max = middle + reach;
    }
    // 82a15248 is the test in the frame of the box.
    bool TouchesTriangle(const Triangle& t) const
    {
        return Opcode::TriangleTouchesBox({0.0f, 0.0f, 0.0f}, World.Extents, World.ToLocal(HullPose.Multiply(t.A)), World.ToLocal(HullPose.Multiply(t.B)),
                                          World.ToLocal(HullPose.Multiply(t.C)));
    }
    bool FindTriangle(const Opcode::HybridModel* model, u32& triangle) const
    {
        const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(HullPose);
        return FindFirstTriangle<Opcode::BoxCollider, Opcode::BoxCache>(World, model, &toWorld, triangle);
    }

    NxVec3 Center;
    const NxMat34& HullPose;
    Opcode::OrientedBox World;
};

bool PlaneTouchesModel(const NxPlane& plane, const Opcode::HybridModel* model, const NxMat34& pose)
{
    IceContainer touched;
    Opcode::VolumeCache cache;
    cache.Touched = &touched;
    Opcode::PlanesCollider collider;
    collider.SetFlags(Opcode::VolumeCollider::FIRST_CONTACT);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    return collider.Collide(cache, reinterpret_cast<const Opcode::Plane*>(&plane), 1, model, &toWorld) && collider.HasContact();
}
}

// 82a1a8e8
bool SphereOverlapsConvex(ShapeSim& sphere, ShapeSim& convex, OverlapCache& cache, ContactContext&)
{
    return OverlapsConvex(SphereVolume(static_cast<SphereShapeSim&>(sphere).GetSphere(), convex.GetWorldPose()), static_cast<ConvexShapeSim&>(convex), cache);
}

// 82a15718
bool BoxOverlapsConvex(ShapeSim& box, ShapeSim& convex, OverlapCache& cache, ContactContext&)
{
    return OverlapsConvex(BoxVolume(static_cast<BoxShapeSim&>(box).GetBox(), convex.GetWorldPose()), static_cast<ConvexShapeSim&>(convex), cache);
}

// 82a0fde8
bool CapsuleOverlapsConvex(ShapeSim& capsule, ShapeSim& convex, OverlapCache& cache, ContactContext&)
{
    return OverlapsConvex(CapsuleVolume(static_cast<CapsuleShapeSim&>(capsule), convex.GetWorldPose()), static_cast<ConvexShapeSim&>(convex), cache);
}

// 82a1cd58
bool PlaneOverlapsConvex(ShapeSim& plane, ShapeSim& convex, OverlapCache&, ContactContext&)
{
    return PlaneTouchesModel(static_cast<PlaneShapeSim&>(plane).Plane, static_cast<ConvexShapeSim&>(convex).Mesh->Model, convex.GetWorldPose());
}

// 82a1c378
bool PlaneOverlapsMesh(ShapeSim& plane, ShapeSim& mesh, OverlapCache&, ContactContext&)
{
    return PlaneTouchesModel(static_cast<PlaneShapeSim&>(plane).Plane, static_cast<MeshShapeSim&>(mesh).Mesh->Model, mesh.GetWorldPose());
}

// 82a0aae8
bool ConvexOverlapsConvex(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext& context)
{
    PxcContactParams params;
    params.Cache = &context.Solids;
    const NxBounds3 bounds[2] = {a.GetBounds(), b.GetBounds()};
    const PxcSolidBounds worldBounds[2] = {{ToPxc(bounds[0].min), ToPxc(bounds[0].max)}, {ToPxc(bounds[1].min), ToPxc(bounds[1].max)}};
    return PxcSolidsTouch(PxcConvexPolyhedron(static_cast<ConvexShapeSim&>(a).Mesh->ContactMesh), PxcConvexPolyhedron(static_cast<ConvexShapeSim&>(b).Mesh->ContactMesh),
                          ToPxc(a.GetWorldPose()), ToPxc(b.GetWorldPose()), worldBounds, params);
}
