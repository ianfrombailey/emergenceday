#include "ModelOverlap.h"
#include "MeshRay.h"
#include "OpcodeVolume.h"

namespace
{
// one touched triangle is enough. nothing is remembered between two questions, so the colliders do not have to live in a contact context.
template<class Collider, class Cache, class Volume>
bool TouchesAny(const Volume& volume, const Opcode::HybridModel* model, const NxMat34& pose)
{
    IceContainer touched;
    Cache cache;
    cache.Touched = &touched;
    Collider collider;
    collider.SetFlags(Opcode::VolumeCollider::FIRST_CONTACT);
    const Opcode::Matrix4x4 toWorld = ToRowVectorMatrix(pose);
    return collider.Collide(cache, volume, model, nullptr, &toWorld) && collider.HasContact();
}
}

// 82a17ae8
bool ModelTouchesSphere(const NxSphere& sphere, const Opcode::HybridModel* model, const NxMat34& pose)
{
    return TouchesAny<Opcode::SphereCollider, Opcode::SphereCache>(Opcode::Sphere{sphere.center, sphere.radius}, model, pose);
}

// 82a125e0
bool ModelTouchesBox(const NxBox& box, const Opcode::HybridModel* model, const NxMat34& pose)
{
    Opcode::OrientedBox volume{box.center, box.extents, {}};
    for (int axis = 0; axis < 3; ++axis)
        volume.Axes[axis] = {box.rot.m[0][axis], box.rot.m[1][axis], box.rot.m[2][axis]};
    return TouchesAny<Opcode::BoxCollider, Opcode::BoxCache>(volume, model, pose);
}

// 82a0be10
bool ModelTouchesCapsule(const NxCapsule& capsule, const Opcode::HybridModel* model, const NxMat34& pose)
{
    Opcode::Capsule volume;
    volume.P0 = capsule.p0;
    volume.P1 = capsule.p1;
    volume.Radius = capsule.radius;
    return TouchesAny<Opcode::CapsuleCollider, Opcode::CapsuleCache>(volume, model, pose);
}
