#include "Body.h"
#include "NxDebugRenderable.h"
#include "RaycastHit.h"
#include "Scene.h"
#include "SimpleShapes.h"

namespace
{
constexpr u32 EDGE_COUNT = 12;
constexpr NxReal H = 0.7071067690849304f;

// 82077838, 82077850: the corners and edges around each face.
constexpr u8 FACE_CORNERS[6][4] = {{0, 1, 2, 3}, {1, 5, 6, 2}, {5, 4, 7, 6}, {4, 0, 3, 7}, {3, 2, 6, 7}, {4, 5, 1, 0}};
constexpr u16 FACE_EDGES[6][4] = {{0, 1, 2, 3}, {1, 8, 5, 9}, {6, 7, 4, 5}, {11, 3, 10, 7}, {2, 9, 4, 10}, {6, 8, 0, 11}};
// 82bb5ec8: between the normals of the two faces at an edge.
const NxVec3 EDGE_NORMALS[EDGE_COUNT] = {{0, -H, -H}, {H, 0, -H}, {0, H, -H}, {-H, 0, -H}, {0, H, H}, {H, 0, H},
                                             {0, -H, H}, {-H, 0, H}, {H, -H, 0}, {H, H, 0}, {-H, H, 0}, {-H, -H, 0}};
// 82bb5fd0
constexpr u8 EDGE_FACES[EDGE_COUNT][2] = {{0, 5}, {0, 1}, {0, 4}, {0, 3}, {2, 4}, {1, 2}, {2, 5}, {2, 3}, {1, 5}, {1, 4}, {3, 4}, {3, 5}};
}

// 829ea1c0
void BoxHull::Set(const NxVec3& extents)
{
    Extents = extents;
    const NxVec3 e = extents;
    const NxVec3 corners[8] = {{-e.x, -e.y, -e.z}, {e.x, -e.y, -e.z}, {e.x, e.y, -e.z}, {-e.x, e.y, -e.z},
                               {-e.x, -e.y, e.z},  {e.x, -e.y, e.z},  {e.x, e.y, e.z},  {-e.x, e.y, e.z}};
    for (int i = 0; i < 8; ++i)
        Corners[i] = corners[i];

    const NxPlane planes[6] = {{{0, 0, -e.z}, {0, 0, -1}}, {{e.x, 0, 0}, {1, 0, 0}}, {{0, 0, e.z}, {0, 0, 1}},
                               {{-e.x, 0, 0}, {-1, 0, 0}}, {{0, e.y, 0}, {0, 1, 0}}, {{0, -e.y, 0}, {0, -1, 0}}};
    for (int i = 0; i < 6; ++i)
    {
        HullPolygon& polygon = Polygons[i];
        polygon.cornerCount = 4;
        polygon.corners = FACE_CORNERS[i];
        polygon.edges = FACE_EDGES[i];
        polygon.plane = planes[i];
        polygon.minimum = NX_MAX_REAL;
        polygon.maximum = -NX_MAX_REAL;
        for (const NxVec3& corner : Corners)
        {
            const NxReal height = polygon.plane.normal.Dot(corner);
            polygon.minimum = std::min(polygon.minimum, height);
            polygon.maximum = std::max(polygon.maximum, height);
        }
    }
}

// 829ec780
const NxVec3& BoxHull::GetCenter() const
{
    static const NxVec3 center;
    return center;
}

// 829ec808
u32 BoxHull::SelectPolygon(const NxVec3& direction, const NxMat33* toWorld) const
{
    const NxVec3 local = toWorld ? toWorld->MultiplyByTranspose(direction) : direction;
    u32 best = 0;
    for (u32 i = 1; i < GetPolygonCount(); ++i)
        if (Polygons[i].plane.normal.Dot(local) > Polygons[best].plane.normal.Dot(local))
            best = i;
    return best;
}

// 829eca30
u32 BoxHull::SelectPolygonOrEdge(const NxVec3& direction, const NxMat33* toWorld, u32* isEdge) const
{
    const NxVec3 local = toWorld ? toWorld->MultiplyByTranspose(direction) : direction;
    const u32 polygon = SelectPolygon(local, nullptr);
    NxReal best = Polygons[polygon].plane.normal.Dot(local);
    s32 edge = -1;
    for (u32 i = 0; i < GetEdgeCount(); ++i)
        if (EDGE_NORMALS[i].Dot(local) > best)
        {
            best = EDGE_NORMALS[i].Dot(local);
            edge = static_cast<s32>(i);
        }
    if (isEdge)
        *isEdge = edge >= 0;
    if (edge < 0)
        return polygon;
    const u32 first = EDGE_FACES[edge][0], second = EDGE_FACES[edge][1];
    return Polygons[first].plane.normal.Dot(local) > Polygons[second].plane.normal.Dot(local) ? first : second;
}

// 829ea4b8
void BoxHull::Project(VisitedSet&, NxReal& minimum, NxReal& maximum, const NxVec3& direction, const NxMat34& toWorld) const
{
    const NxVec3 local = toWorld.M.MultiplyByTranspose(direction);
    // the corner that is furthest along the direction.
    const NxVec3 corner(std::copysign(Extents.x, local.x), std::copysign(Extents.y, local.y), std::copysign(Extents.z, local.z));
    const NxReal reach = corner.Dot(local);
    const NxReal center = toWorld.t.Dot(direction);
    maximum = reach + center;
    minimum = center - reach;
}

// 829ea638
void BoxHull::GetSphere(NxSphere& sphere) const { sphere = {{}, std::sqrt(Extents.Dot(Extents))}; }

// 829ea678
BoxShapeSim::BoxShapeSim(const BoxCoreDesc& desc, Scene* scene, u32 id) : SingleShapeSim(desc, scene, id)
{
    Type = NX_SHAPE_BOX;
    Hull.Set(desc.dimensions);
    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_BOX;
    shape.extents = desc.dimensions;
    CreateLowLevel(shape);
}

// 829eac58
void BoxShapeSim::SetDimensions(const NxVec3& dimensions)
{
    Hull.Set(dimensions);
    UpdateBodyBounds();
    PxdShapeSetVec(PhysicalShape, PXD_SHAPE_EXTENTS, dimensions);
}

NxBox BoxShapeSim::GetBox() const { return {GetWorldPose().t, Hull.Extents, GetWorldPose().M}; }

// 829eafc0
void BoxShapeSim::GetWorldSphere(NxSphere& sphere) const { sphere = {GetWorldPose().t, Length(Hull.Extents)}; }

// 829ea0f8
NxSphere BoxShapeSim::GetLocalSphere() const { return {{}, Length(Hull.Extents)}; }

// 829ea130
void BoxShapeSim::GetLocalBounds(NxBounds3& bounds) { bounds = {-Hull.Extents, Hull.Extents}; }

// 829eacc8
void BoxShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxMat34& pose = GetWorldPose();
    const NxVec3 extents = RotatedExtents(pose.M, Hull.Extents);
    bounds = {pose.t - extents, pose.t + extents};
}

// 829eb220
NxVec3 BoxShapeSim::GetWorldCorner(s32 x, s32 y, s32 z) const
{
    return GetWorldPose().Multiply({Hull.Extents.x * static_cast<NxReal>(x), Hull.Extents.y * static_cast<NxReal>(y),
                                    Hull.Extents.z * static_cast<NxReal>(z)});
}

// 829eb7f8
bool BoxShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool) const
{
    const NxMat34& pose = GetWorldPose();
    NxVec3 point;
    NxReal distance;
    const u32 axis = NxRayAABBIntersect2(-Hull.Extents, Hull.Extents, pose.MultiplyByInverse(ray.orig),
                                         pose.M.MultiplyByTranspose(ray.dir), point, distance);
    if (!axis)
        return false;
    hit.worldImpact = pose.Multiply(point);
    hit.distance = distance;
    if (distance > maxDistance)
        return false;
    SetHit(hit);
    if (hintFlags & NX_RAYCAST_NORMAL)
    {
        hit.flags |= NX_RAYCAST_NORMAL;
        const NxReal along = axis == 1 ? point.x : axis == 2 ? point.y : point.z;
        const NxReal side = along > 0.0f ? 1.0f : -1.0f;
        hit.worldNormal = pose.M.Multiply({axis == 1 ? side : 0.0f, axis == 2 ? side : 0.0f, axis == 3 ? side : 0.0f});
    }
    SetHitMaterial(hit, hintFlags);
    return true;
}

// 829ebce0
bool BoxShapeSim::CheckOverlapSphere(const NxSphere& sphere) const { return NxSphereBoxOverlap(sphere, GetBox()); }

// 829ebf78
bool BoxShapeSim::CheckOverlapOBB(const NxBox& box) const
{
    return NxBoxBoxOverlap(Hull.Extents, GetWorldPose().t, GetWorldPose().M, box.extents, box.center, box.rot, true);
}

// 829ec1c8
bool BoxShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const { return CheckOverlapOBB(BoundsToBox(bounds)); }

// 829ec4b0
bool BoxShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const
{
    return NxSegmentBoxDistanceSquared(SegmentOf(capsule), GetBox(), nullptr, nullptr) < capsule.radius * capsule.radius;
}

// 829eb510
void BoxShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (VisualizeShape(renderable))
        renderable.AddBox(GetBox(), GetVisualizationColor(), false);
}
