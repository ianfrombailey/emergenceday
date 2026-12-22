#include "NpShapes.h"

// 829a3288
NpPlaneShape::NpPlaneShape()
{
    Write("Plane", NxPlane(), true);
}

// 829a3178
bool NpPlaneShape::LoadFromDesc(const NxPlaneShapeDesc& desc)
{
    LoadShared(desc);
    Write("Plane", GetCore()->GetPlane());
    return true;
}

// 829a2f48: inside, points on the plane have normal.p + d = 0.
void NpPlaneShape::saveToDesc(NxPlaneShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        const NxPlane plane = GetCore()->GetPlane();
        desc.normal = plane.normal;
        desc.d = -plane.d;
        SaveShared(desc);
    }, 47);
}

// 829a3048
void NpPlaneShape::setPlane(const NxVec3& normal, NxReal d)
{
    Locked("setPlane", [&] {
        NxPlane plane;
        plane.normal = normal;
        plane.d = -d;
        GetCore()->SetPlane(plane);
        Write("Plane", plane);
    }, 58);
}

// 829a3228
NxPlane NpPlaneShape::getPlane() const
{
    NxPlane plane = GetCore()->GetPlane();
    plane.d = -plane.d;
    return plane;
}

// 829a1fe8
NpSphereShape::NpSphereShape()
{
    Write("Radius", 0.0f, true);
}

// 829a1f50
bool NpSphereShape::AddInertia(NxInertiaTensor& inertia) const
{
    const NxMat34 pose = getLocalPose();
    inertia.AddSphere(1.0f, GetCore()->GetRadius(), &pose);
    return true;
}

// 829a1ea8
bool NpSphereShape::LoadFromDesc(const NxSphereShapeDesc& desc)
{
    LoadShared(desc);
    Write("Radius", GetCore()->GetRadius());
    return true;
}

// 829a1c98
void NpSphereShape::saveToDesc(NxSphereShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        desc.radius = GetCore()->GetRadius();
        SaveShared(desc);
    }, 39);
}

// 829a1d70
void NpSphereShape::setRadius(NxReal radius)
{
    Locked("setRadius", [&] {
        GetCore()->SetRadius(radius);
        Write("Radius", radius);
    }, 49);
}

// 829a0d78
NpBoxShape::NpBoxShape()
{
    Write("Corner", NxVec3(), true);
}

// 829a0ce0
bool NpBoxShape::AddInertia(NxInertiaTensor& inertia) const
{
    const NxMat34 pose = getLocalPose();
    inertia.AddBox(1.0f, GetCore()->GetDimensions(), &pose);
    return true;
}

// 829a0c30
bool NpBoxShape::LoadFromDesc(const NxBoxShapeDesc& desc)
{
    LoadShared(desc);
    Write("Corner", GetCore()->GetDimensions());
    return true;
}

// 829a09f0
void NpBoxShape::saveToDesc(NxBoxShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        desc.dimensions = GetCore()->GetDimensions();
        SaveShared(desc);
    }, 38);
}

// 829a0ae8
void NpBoxShape::setDimensions(const NxVec3& dimensions)
{
    Locked("setDimensions", [&] {
        GetCore()->SetDimensions(dimensions);
        Write("Corner", dimensions);
    }, 48);
}

// 829a0f18
void NpBoxShape::getWorldOBB(NxBox& box) const
{
    const NxMat34 pose = Actor->getGlobalPose() * getLocalPose();
    box.center = pose.t;
    box.rot = pose.M;
    box.extents = GetCore()->GetDimensions();
}

// 8299fb78
NpCapsuleShape::NpCapsuleShape()
{
    Write("Radius", 0.0f, true);
    Write("Height", 0.0f, true);
}

// 8299fab0: the inertia is that of a cylinder as long as the capsule with its caps.
bool NpCapsuleShape::AddInertia(NxInertiaTensor& inertia) const
{
    const NxReal radius = GetCore()->GetRadius();
    const NxMat34 pose = getLocalPose();
    inertia.AddCylinder(1.0f, 1, radius, GetCore()->GetHeight() * 0.5f + radius, &pose);
    return true;
}

// 8299f9d0
bool NpCapsuleShape::LoadFromDesc(const NxCapsuleShapeDesc& desc)
{
    LoadShared(desc);
    Write("Radius", desc.radius);
    Write("Height", desc.height);
    return true;
}

// 8299f508
void NpCapsuleShape::saveToDesc(NxCapsuleShapeDesc& desc) const
{
    Locked("saveToDesc", [&] {
        desc.radius = GetCore()->GetRadius();
        desc.height = GetCore()->GetHeight();
        desc.flags = GetCore()->GetCapsuleFlags();
        SaveShared(desc);
    }, 41);
}

// 8299f618
void NpCapsuleShape::setDimensions(NxReal radius, NxReal height)
{
    Locked("setDimensions", [&] {
        GetCore()->SetRadius(radius);
        GetCore()->SetHeight(height);
        Write("Radius", radius);
        Write("Height", height);
    }, 53);
}

// 8299f788
void NpCapsuleShape::setRadius(NxReal radius)
{
    Locked("setRadius", [&] {
        GetCore()->SetRadius(radius);
        Write("Radius", radius);
    }, 64);
}

// 8299f898
void NpCapsuleShape::setHeight(NxReal height)
{
    Locked("setHeight", [&] {
        GetCore()->SetHeight(height);
        Write("Height", height);
    }, 73);
}

template class NpShapeT<PlaneShape, NpPlaneShapeInfo>;
template class NpShapeT<SphereShape, NpSphereShapeInfo>;
template class NpShapeT<BoxShape, NpBoxShapeInfo>;
template class NpShapeT<CapsuleShape, NpCapsuleShapeInfo>;
