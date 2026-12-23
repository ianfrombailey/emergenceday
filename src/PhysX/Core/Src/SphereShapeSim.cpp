#include "Body.h"
#include "NxDebugRenderable.h"
#include "RaycastHit.h"
#include "Scene.h"
#include "SimpleShapes.h"

// 829ece70
SphereShapeSim::SphereShapeSim(const SphereCoreDesc& desc, Scene* scene, u32 id) : SingleShapeSim(desc, scene, id), Radius(desc.radius)
{
    Type = NX_SHAPE_SPHERE;
    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_SPHERE;
    shape.radius = Radius;
    CreateLowLevel(shape);
}

// 829ed368
void SphereShapeSim::SetRadius(NxReal radius)
{
    Radius = radius;
    if (!(radius > 0.0f))
        NxReportError(NXE_INVALID_PARAMETER, NX_SOURCE_FILE("SDKs\\Core\\Common\\src\\SphereShape.cpp"), 0x3d, nullptr,
                      "SphereShape::setRadius: radius should be positive!");
    UpdateBodyBounds();
    PxdShapeSetFloat(PhysicalShape, PXD_SHAPE_RADIUS, radius);
}

// 829ed408
void SphereShapeSim::GetLocalBounds(NxBounds3& bounds) { bounds = {{-Radius, -Radius, -Radius}, {Radius, Radius, Radius}}; }

// 829ed4a0
void SphereShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxVec3 center = GetWorldPose().t;
    const NxVec3 extents{Radius, Radius, Radius};
    bounds = {center - extents, center + extents};
}

// 829edcc0
bool SphereShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool) const
{
    const NxSphere sphere = GetSphere();
    if (!NxRaySphereIntersect(ray.orig, ray.dir, sphere, maxDistance, hit.distance, hit.worldImpact))
        return false;
    SetHit(hit);
    if (hintFlags & NX_RAYCAST_NORMAL)
    {
        hit.worldNormal = hit.worldImpact - sphere.center;
        hit.worldNormal.Normalize();
        hit.flags |= NX_RAYCAST_NORMAL;
    }
    SetHitMaterial(hit, hintFlags);
    return true;
}

// 829ee010
bool SphereShapeSim::CheckOverlapSphere(const NxSphere& sphere) const { return NxSphereSphereOverlap(sphere, GetSphere()); }

// 829ee270
bool SphereShapeSim::CheckOverlapOBB(const NxBox& box) const { return NxSphereBoxOverlap(GetSphere(), box); }

// 829ee4d0
bool SphereShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const { return NxSphereBoxOverlap(GetSphere(), BoundsToBox(bounds)); }

// 829ee7c8
bool SphereShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const { return NxSphereCapsuleOverlap(GetSphere(), capsule); }

// 829ed950: a circle around each axis.
void SphereShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (!VisualizeShape(renderable))
        return;
    const u32 color = GetVisualizationColor();
    NxMat34 frame = GetWorldPose();
    for (int i = 0; i < 3; ++i)
    {
        renderable.AddCircle(20, frame, color, Radius, false);
        const NxVec3 x = frame.M.GetColumn(0), y = frame.M.GetColumn(1), z = frame.M.GetColumn(2);
        frame.M = MatrixFromColumns(y, z, x);
    }
}
