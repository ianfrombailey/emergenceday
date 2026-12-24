#include "PxcContact.h"
#include "PxcMath.h"
#include "PxcOverlap.h"
#include "PxsContext.h"
#include "TriangleMesh.h"

#include <cmath>

static void HalveBounds(const PxcVec3& min, const PxcVec3& max, PxcVec3& center, PxcVec3& extents)
{
    extents = PxcScale(PxcSub(max, min), 0.5f);
    center = PxcAdd(extents, min);
}

// 82a77530
void PxsShape::ComputeBounds(const PxcTransform& pose, PxcVec3& center, PxcVec3& extents) const
{
    static const float PlaneSize = 1e7f;
    PxcVec3 localCenter = {}, half = {};
    switch (Type)
    {
    case PXD_SHAPE_SPHERE:
        center = pose.p;
        extents = {Extents.x, Extents.x, Extents.x};
        return;
    case PXD_SHAPE_PLANE:
    {
        extents = {PlaneSize, PlaneSize, PlaneSize};
        center = {};
        // only a plane along an axis has bounds that end at it.
        const PxcVec3 normal = PxcAxisX(pose.q);
        const auto along = [](float value, float& sign) {
            sign = value >= 0.0f ? 1.0f : -1.0f;
            return std::fabs(value - sign) <= 1e-6f;
        };
        float sign;
        if (along(normal.x, sign))
            center.x = pose.p.x - sign * PlaneSize;
        else if (along(normal.y, sign))
            center.y = pose.p.y - sign * PlaneSize;
        else if (along(normal.z, sign))
            center.z = pose.p.z - sign * PlaneSize;
        return;
    }
    case PXD_SHAPE_CAPSULE:
    {
        const PxcVec3 axis = PxcAxisX(pose.q);
        center = pose.p;
        extents = {Extents.y * std::fabs(axis.x) + Extents.x, Extents.y * std::fabs(axis.y) + Extents.x, Extents.y * std::fabs(axis.z) + Extents.x};
        return;
    }
    case PXD_SHAPE_BOX:
        half = Extents;
        break;
    case PXD_SHAPE_CONVEX:
    {
        const auto& mesh = *static_cast<const PxcConvexMesh*>(Mesh);
        HalveBounds(mesh.Min, mesh.Max, localCenter, half);
        break;
    }
    case PXD_SHAPE_MESH:
    {
        const NxBounds3& bounds = static_cast<const InternalTriangleMesh*>(Mesh)->Bounds;
        HalveBounds({bounds.min.x, bounds.min.y, bounds.min.z}, {bounds.max.x, bounds.max.y, bounds.max.z}, localCenter, half);
        break;
    }
    case PXD_SHAPE_HEIGHTFIELD:
    {
        PxcVec3 min, max;
        HeightField->GetBounds(min, max);
        HalveBounds(min, max, localCenter, half);
        break;
    }
    default:
        PxcErrorHook(3, "Internal error: %s: \n", "PxsShape::computeBounds: Unknown shape type.", nullptr);
        break;
    }
    extents = PxcBoxHalfSize({PxcMat34::From(pose), half});
    center = PxcAdd(pose.p, PxcRotate(pose.q, localCenter));
}

// 82a70818
void PxsAtom::ComputeBounds(PxcVec3& center, PxcVec3& extents) const
{
    Shape->ComputeBounds(Body ? PxcCompose(Body->GetPose(), Pose) : Pose, center, extents);
}
