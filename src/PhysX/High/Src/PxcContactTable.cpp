#include "PxcContact.h"
#include "PxcHeightField.h"

// 828f8798
static bool NoContact(const PxcGeometry&, const PxcGeometry&, const PxcTransform&, const PxcTransform&, PxcContactBuffer&, const PxcContactParams&)
{
    return false;
}

template <u32 Address>
static bool Open(const PxcGeometry&, const PxcGeometry&, const PxcTransform&, const PxcTransform&, PxcContactBuffer&, const PxcContactParams&)
{
    NOT_DECOMPILED(Address);
}

// 8207d738. rows and columns are the shape types: 1 sphere, 2 plane, 3 capsule, 5 box, 6 convex, 7 mesh, 8 height field.
static const PxcContactMethod Methods[9][9] = {
    {},
    {nullptr, PxcContactSphereSphere, PxcContactSpherePlane, PxcContactSphereCapsule, nullptr, PxcContactSphereBox, Open<0x82a9ce10>, Open<0x82a9c2f0>,
     Open<0x82a9af50>},
    {nullptr, nullptr, NoContact, PxcContactPlaneCapsule, nullptr, PxcContactPlaneBox, Open<0x82a9a408>, Open<0x82a9a0f0>, NoContact},
    {nullptr, nullptr, nullptr, PxcContactCapsuleCapsule, nullptr, PxcContactCapsuleBox, Open<0x82a985c0>, Open<0x82a97c20>, Open<0x82a95680>},
    {},
    {nullptr, nullptr, nullptr, nullptr, nullptr, PxcContactBoxBox, Open<0x82a93808>, Open<0x82a937b8>, Open<0x82a92548>},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, Open<0x82a923a0>, Open<0x82a90a48>, Open<0x82a8c838>},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, NoContact, NoContact},
    {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, NoContact},
};

PxcContactMethod PxcGetContactMethod(s32 low, s32 high)
{
    return Methods[low][high];
}
