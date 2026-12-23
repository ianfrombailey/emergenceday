#include "Body.h"
#include "NxDebugRenderable.h"
#include "RaycastHit.h"
#include "Scene.h"
#include "SimpleShapes.h"

// 829e7818
CapsuleShapeSim::CapsuleShapeSim(const CapsuleCoreDesc& desc, Scene* scene, u32 id)
    : SingleShapeSim(desc, scene, id), Radius(desc.radius), HalfHeight(desc.height * 0.5f), CapsuleFlags(desc.flags)
{
    Type = NX_SHAPE_CAPSULE;
    // the axis is x in the low level.
    constexpr double angle = -0.7853981573134661;
    CollisionLocal.q.x = CollisionLocal.q.y = static_cast<NxReal>(0.0f * std::sin(angle));
    CollisionLocal.q.z = static_cast<NxReal>(std::sin(angle));
    CollisionLocal.q.w = static_cast<NxReal>(std::cos(angle));
    PxdShapeDesc shape;
    shape.type = PXD_SHAPE_CAPSULE;
    shape.radius = Radius;
    shape.halfHeight = HalfHeight;
    CreateLowLevel(shape);
}

// 829e7dc8
void CapsuleShapeSim::SetRadius(NxReal radius)
{
    Radius = radius;
    UpdateBodyBounds();
    PxdShapeSetFloat(PhysicalShape, PXD_SHAPE_RADIUS, radius);
}

// 829e7e18
void CapsuleShapeSim::SetHeight(NxReal height)
{
    HalfHeight = height * 0.5f;
    UpdateBodyBounds();
    PxdShapeSetFloat(PhysicalShape, PXD_SHAPE_HALF_HEIGHT, HalfHeight);
}

// 829e7ec8
NxCapsule CapsuleShapeSim::GetCapsule() const
{
    const NxMat34& pose = GetWorldPose();
    const NxVec3 half = pose.M.GetColumn(1) * HalfHeight;
    return {pose.t - half, pose.t + half, Radius};
}

// 829e8228
void CapsuleShapeSim::GetWorldSphere(NxSphere& sphere) const { sphere = {GetWorldPose().t, HalfHeight + Radius}; }

// 829e7e90
void CapsuleShapeSim::GetLocalBounds(NxBounds3& bounds)
{
    bounds = {{-Radius, -HalfHeight - Radius, -Radius}, {Radius, HalfHeight + Radius, Radius}};
}

// 829e9da0
void CapsuleShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxCapsule capsule = GetCapsule();
    const auto lower = [this](NxReal a, NxReal b) { return std::min(a - Radius, b - Radius); };
    const auto upper = [this](NxReal a, NxReal b) { return std::max(a + Radius, b + Radius); };
    const NxVec3 &a = capsule.p0, &b = capsule.p1;
    bounds = {{lower(a.x, b.x), lower(a.y, b.y), lower(a.z, b.z)}, {upper(a.x, b.x), upper(a.y, b.y), upper(a.z, b.z)}};
}

// 829e8cf0
bool CapsuleShapeSim::Raycast(const NxRay& ray, NxReal maxDistance, u32 hintFlags, NxRaycastHit& hit, bool) const
{
    const NxCapsule capsule = GetCapsule();
    NxReal distances[2];
    const u32 count = NxRayCapsuleIntersect(ray.orig, ray.dir, capsule, distances);
    if (!count)
        return false;
    NxReal distance = distances[0];
    if (count > 1)
    {
        if (distances[0] < 0.0f && distances[1] < 0.0f)
            return false;
        distance = std::max(std::min(distances[0], distances[1]), 0.0f);
    }
    if (distance > maxDistance)
        return false;
    hit.worldImpact = ray.orig + ray.dir * distance;
    hit.distance = distance;
    SetHit(hit);
    if (hintFlags & NX_RAYCAST_NORMAL)
    {
        hit.flags |= NX_RAYCAST_NORMAL;
        NxReal t;
        NxComputeSquareDistance(SegmentOf(capsule), hit.worldImpact, &t);
        hit.worldNormal = hit.worldImpact - (capsule.p0 + (capsule.p1 - capsule.p0) * t);
        hit.worldNormal.Normalize();
    }
    SetHitMaterial(hit, hintFlags);
    return true;
}

// 829e9190
bool CapsuleShapeSim::CheckOverlapSphere(const NxSphere& sphere) const { return NxSphereCapsuleOverlap(sphere, GetCapsule()); }

// 829e9450
bool CapsuleShapeSim::CheckOverlapOBB(const NxBox& box) const
{
    return NxSegmentBoxDistanceSquared(SegmentOf(GetCapsule()), box, nullptr, nullptr) < Radius * Radius;
}

// 829e9730
bool CapsuleShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const { return CheckOverlapOBB(BoundsToBox(bounds)); }

// 829e9ab0
bool CapsuleShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const
{
    NxReal s, t;
    const NxReal radius = capsule.radius + Radius;
    return NxSegmentSegmentDistanceSquared(SegmentOf(GetCapsule()), SegmentOf(capsule), &s, &t) < radius * radius;
}

// 829e8478: the four sides, two half circles over each end and a circle around it.
void CapsuleShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (!VisualizeShape(renderable))
        return;
    const u32 color = GetVisualizationColor();
    const NxCapsule capsule = GetCapsule();
    const NxMat33& rotation = GetWorldPose().M;
    const NxVec3 x = rotation.GetColumn(0), y = rotation.GetColumn(1), z = rotation.GetColumn(2);
    for (const NxVec3& side : {x * Radius, x * -Radius, z * Radius, z * -Radius})
        renderable.AddLine(capsule.p0 + side, capsule.p1 + side, color);
    renderable.AddCircle(20, {MatrixFromColumns(-y, -x, z), capsule.p0}, color, Radius, true);
    renderable.AddCircle(20, {MatrixFromColumns(y, -x, z), capsule.p1}, color, Radius, true);
    renderable.AddCircle(20, {MatrixFromColumns(-y, z, x), capsule.p0}, color, Radius, true);
    renderable.AddCircle(20, {MatrixFromColumns(y, z, x), capsule.p1}, color, Radius, true);
    renderable.AddCircle(20, {MatrixFromColumns(z, x, y), capsule.p0}, color, Radius, false);
    renderable.AddCircle(20, {MatrixFromColumns(z, x, y), capsule.p1}, color, Radius, false);
}
