#include "PxcContact.h"
#include "PxcHeightField.h"

// 828f8798
static bool NoContact(const PxcGeometry&, const PxcGeometry&, const PxcTransform&, const PxcTransform&, PxcContactBuffer&, const PxcContactParams&)
{
    return false;
}

// 8207d738. rows and columns are the shape types: 1 sphere, 2 plane, 3 capsule, 5 box, 6 convex, 7 mesh, 8 height field.
static const PxcContactMethod Methods[9][9] = {
    {},
    {nullptr, PxcContactSphereSphere, PxcContactSpherePlane, PxcContactSphereCapsule, nullptr, PxcContactSphereBox, PxcContactSphereConvex, PxcContactSphereMesh,
     PxcContactSphereHeightField},
    {nullptr, nullptr, NoContact, PxcContactPlaneCapsule, nullptr, PxcContactPlaneBox, PxcContactPlaneConvex, PxcContactPlaneMesh, NoContact},
    {nullptr, nullptr, nullptr, PxcContactCapsuleCapsule, nullptr, PxcContactCapsuleBox, PxcContactCapsuleConvex, PxcContactCapsuleMesh, PxcContactCapsuleHeightField},
    {},
    {nullptr, nullptr, nullptr, nullptr, nullptr, PxcContactBoxBox, PxcContactBoxConvex, PxcContactBoxMesh, PxcContactBoxHeightField},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, PxcContactConvexConvex, PxcContactConvexMesh, PxcContactConvexHeightField},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, NoContact, NoContact},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, NoContact},
};

PxcContactMethod PxcGetContactMethod(s32 low, s32 high)
{
    return Methods[low][high];
}
