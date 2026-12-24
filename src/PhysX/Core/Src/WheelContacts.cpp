// the contacts of a wheel: a ray from the axle down to where the tire ends.
#include "ContactFunctions.h"
#include "HeightFieldShapeSim.h"
#include "MeshRay.h"
#include "MeshShapeSim.h"
#include "RaycastHit.h"
#include "WheelShapeSim.h"

namespace
{
bool CastWheelRay(const WheelShapeSim& wheel, ShapeSim& other, u32 hintFlags, NxRaycastHit& hit)
{
    const NxMat34& pose = wheel.GetWorldPose();
    NxRay ray;
    ray.orig = pose.t;
    ray.dir = pose.t - pose.M.GetColumn(1) * (wheel.GetSuspensionTravel() + wheel.GetRadius()) - pose.t;
    const NxReal length = std::sqrt(ray.dir.Dot(ray.dir));
    NormalizeUnlessZero(ray.dir);
    return other.GetShape()->Raycast(ray, length, hintFlags, hit, false);
}

void CollideWheel(ShapeSim& wheel, ShapeSim& other, u32 hintFlags, ContactPair& pair)
{
    NxRaycastHit hit;
    if (CastWheelRay(static_cast<WheelShapeSim&>(wheel), other, hintFlags, hit))
        pair.AddContact(&wheel, &other, hit.worldImpact, hit.worldNormal, wheel.Material, other.Material, 0.0f);
}
}

// 82a1d7d0
void CollidePlaneWithWheel(ShapeSim& plane, ShapeSim& wheel, ContactPair& pair, ContactContext&)
{
    NxRaycastHit hit;
    if (CastWheelRay(static_cast<WheelShapeSim&>(wheel), plane, 0, hit))
        pair.AddContact(&wheel, &plane, hit.worldImpact, static_cast<PlaneShapeSim&>(plane).Plane.normal, wheel.Material, plane.Material, 0.0f);
}

// 82a1dec0, 82a1e5b8
void CollideShapeWithWheel(ShapeSim& shape, ShapeSim& wheel, ContactPair& pair, ContactContext&)
{
    CollideWheel(wheel, shape, NX_RAYCAST_NORMAL, pair);
}

// 82a1efa0
void CollideWheelWithConvex(ShapeSim& wheel, ShapeSim& convex, ContactPair& pair, ContactContext&)
{
    CollideWheel(wheel, convex, NX_RAYCAST_FACE_NORMAL, pair);
}

// 82a1f690: a mesh or a height field. a smooth mesh gives the normal between its corners.
void CollideWheelWithMesh(ShapeSim& wheel, ShapeSim& mesh, ContactPair& pair, ContactContext&)
{
    constexpr u32 NX_MF_SMOOTH_SPHERE_COLLISIONS = 0x1;
    const u32 meshFlags = mesh.Type == NX_SHAPE_HEIGHTFIELD ? static_cast<HeightFieldShapeSim&>(mesh).GetMeshFlags() : static_cast<MeshShapeSim&>(mesh).GetMeshFlags();
    const u32 normal = meshFlags & NX_MF_SMOOTH_SPHERE_COLLISIONS ? NX_RAYCAST_NORMAL : NX_RAYCAST_FACE_NORMAL;
    NxRaycastHit hit;
    if (CastWheelRay(static_cast<WheelShapeSim&>(wheel), mesh, normal | NX_RAYCAST_MATERIAL, hit))
        pair.AddContact(&wheel, &mesh, hit.worldImpact, hit.worldNormal, wheel.Material, hit.materialIndex, 0.0f);
}
