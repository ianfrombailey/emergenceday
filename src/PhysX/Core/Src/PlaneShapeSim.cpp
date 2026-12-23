#include "Body.h"
#include "NxDebugRenderable.h"
#include "RaycastHit.h"
#include "Scene.h"
#include "SimpleShapes.h"

namespace
{
// no bounds, but small enough to calculate with.
constexpr NxReal ENDLESS = 1000000.0f;

PlaneShapeSim::Axis FindAxis(const NxVec3& normal)
{
    const NxReal x = std::fabs(normal.x), y = std::fabs(normal.y), z = std::fabs(normal.z);
    if (x == 1.0f && y == 0.0f && z == 0.0f)
        return PlaneShapeSim::AXIS_X;
    if (x == 0.0f && y == 1.0f && z == 0.0f)
        return PlaneShapeSim::AXIS_Y;
    if (x == 0.0f && y == 0.0f && z == 1.0f)
        return PlaneShapeSim::AXIS_Z;
    return PlaneShapeSim::AXIS_NONE;
}
}

// 829ef308
PlaneShapeSim::PlaneShapeSim(const PlaneCoreDesc& desc, Scene* scene, u32 id) : SingleShapeSim(desc, scene, id)
{
    Type = NX_SHAPE_PLANE;
    SetEquation(desc.plane);
    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_PLANE;
    PhysicalShape = PxdShapeCreate(scene->LowLevel, shape);
    if (PhysicalShape)
        CreateInstance(GetFixedPose());
}

void PlaneShapeSim::SetEquation(const NxPlane& plane)
{
    Plane = plane;
    MainAxis = FindAxis(plane.normal);
    NxNormalToTangents(plane.normal, Tangents[0], Tangents[1]);
}

// 829ef8c8
void PlaneShapeSim::SetPlane(const NxPlane& plane)
{
    SetEquation(plane);
    UpdateBodyBounds();
    PxdShapeSetPose(CollisionShape, GetFixedPose());
}

// 829ef0a8: the normal is x in the low level.
PxdAtomPose PlaneShapeSim::GetFixedPose() const
{
    NxVec3 normal = Plane.normal;
    normal.Normalize();
    // the original makes the inverse and turns it around, that decides the sign.
    const NxQuat inverse = MatrixFromColumns(normal, Tangents[0], Tangents[1]).Transposed().ToQuat();
    return {Plane.normal * -Plane.d, Conjugate(inverse)};
}

// 829eea50: only a plane along an axis of the world ends somewhere.
void PlaneShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    bounds = {{-ENDLESS, -ENDLESS, -ENDLESS}, {ENDLESS, ENDLESS, ENDLESS}};
    const auto limit = [this](NxReal normal, NxReal& min, NxReal& max) {
        if (normal > 0.0f)
            max = -Plane.d;
        else
            min = Plane.d;
    };
    switch (FindAxis(Plane.normal))
    {
    case AXIS_X: limit(Plane.normal.x, bounds.min.x, bounds.max.x); break;
    case AXIS_Y: limit(Plane.normal.y, bounds.min.y, bounds.max.y); break;
    case AXIS_Z: limit(Plane.normal.z, bounds.min.z, bounds.max.z); break;
    default: break;
    }
}

// 829eeda8: from the front only.
bool PlaneShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool) const
{
    if (Plane.normal.Dot(ray.dir) >= 0.0f)
        return false;
    NxReal distance;
    if (!NxRayPlaneIntersect(ray, Plane, distance, hit.worldImpact) || distance <= 0.0f || distance > maxDistance)
        return false;
    hit.distance = distance;
    SetHit(hit);
    if (hintFlags & NX_RAYCAST_NORMAL)
    {
        hit.worldNormal = Plane.normal;
        hit.flags |= NX_RAYCAST_NORMAL;
    }
    SetHitMaterial(hit, hintFlags);
    return true;
}

// 829eeef0
bool PlaneShapeSim::CheckOverlapSphere(const NxSphere& sphere) const
{
    return Plane.normal.Dot(sphere.center) + Plane.d - sphere.radius <= 0.0f;
}

// 829eef48
bool PlaneShapeSim::CheckOverlapOBB(const NxBox& box) const { return NxPlaneBoxOverlap(Plane, box); }

// 829eef50
bool PlaneShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const { return NxPlaneBoxOverlap(Plane, BoundsToBox(bounds)); }

// 829ef028
bool PlaneShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const { return NxPlaneCapsuleOverlap(Plane, capsule); }

// 829eec50: circles of growing size around the point next to the origin.
void PlaneShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (!VisualizeShape(renderable))
        return;
    const u32 color = GetVisualizationColor();
    const NxMat34 frame{MatrixFromColumns(Tangents[0], Tangents[1], Plane.normal), Plane.normal * -Plane.d};
    for (const NxReal radius : {1.0f, 10.0f, 100.0f, 1000.0f})
        renderable.AddCircle(20, frame, color, radius, false);
}

// 82a1d470
bool PlaneTouchesBox(const PlaneShapeSim& plane, const BoxShapeSim& box)
{
    for (s32 x = -1; x <= 1; x += 2)
        for (s32 y = -1; y <= 1; y += 2)
            for (s32 z = -1; z <= 1; z += 2)
                if (plane.Plane.normal.Dot(box.GetWorldCorner(x, y, z)) + plane.Plane.d <= 0.0f)
                    return true;
    return false;
}
