// which function tests which two shape types, and the pairs of compounds and meshes.
#include "CollisionDispatch.h"
#include "CompoundShapeSim.h"
#include "ContactCore.h"
#include "ContactFunctions.h"
#include "ConvexShapeSim.h"
#include "HeightFieldShapeSim.h"
#include "MeshShapeSim.h"
#include "Scene.h"
#include "ShapeQueries.h"
#include "SimpleShapes.h"

namespace
{

bool Overlap(const NxBounds3& a, const NxBounds3& b)
{
    return !(a.max.x < b.min.x || b.max.x < a.min.x || a.max.y < b.min.y || b.max.y < a.min.y || a.max.z < b.min.z || b.max.z < a.min.z);
}

// 82a2e2d0 is the filter. the two are parts of a pair that passed the other tests.
void CollideParts(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    if (Overlap(a.GetBounds(), b.GetBounds()) && context.OwnerScene->PassesFilter(a, b))
        GCollisionDispatch.GenerateContacts(&a, &b, pair, context);
}

// 82a068b0, 82a066e0
void CollideWithCompound(ShapeSim& shape, ShapeSim& compound, ContactPair& pair, ContactContext& context)
{
    for (u32 i = 0; i < compound.GetChildCount(); ++i)
        if (compound.GetChild(i) != &shape)
            CollideParts(*compound.GetChild(i), shape, pair, context);
}

// 82a068c0
void CollideCompounds(ShapeSim& a, ShapeSim& b, ContactPair& pair, ContactContext& context)
{
    const u32 count = a.GetChildCount();
    for (u32 i = 0; i < count; ++i)
    {
        // a compound against itself takes each two children once.
        const bool isSame = &a == &b;
        for (u32 k = isSame ? i + 1 : 0; k < (isSame ? count : b.GetChildCount()); ++k)
            CollideParts(*a.GetChild(i), *b.GetChild(k), pair, context);
    }
}

// 82a1d470
bool PlaneOverlapsBox(ShapeSim& plane, ShapeSim& box, OverlapCache&, ContactContext&)
{
    return PlaneTouchesBox(static_cast<PlaneShapeSim&>(plane), static_cast<BoxShapeSim&>(box));
}

// 82a1d530
bool PlaneOverlapsSphere(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxPlane& plane = static_cast<PlaneShapeSim&>(a).Plane;
    const NxSphere sphere = static_cast<SphereShapeSim&>(b).GetSphere();
    return sphere.center.Dot(plane.normal) + plane.d - sphere.radius <= 0.0f;
}

// 82a1d0f8
bool PlaneOverlapsCapsule(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxPlane& plane = static_cast<PlaneShapeSim&>(a).Plane;
    const NxCapsule capsule = static_cast<CapsuleShapeSim&>(b).GetCapsule();
    return capsule.p0.Dot(plane.normal) + plane.d < capsule.radius || capsule.p1.Dot(plane.normal) + plane.d < capsule.radius;
}

// 82a1bf08
bool SphereOverlapsSphere(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxSphere first = static_cast<SphereShapeSim&>(a).GetSphere(), second = static_cast<SphereShapeSim&>(b).GetSphere();
    const NxVec3 offset = second.center - first.center;
    const NxReal reach = first.radius + second.radius;
    return offset.Dot(offset) < reach * reach;
}

// 82a1b828
bool SphereOverlapsBox(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    return NxSphereBoxOverlap(static_cast<SphereShapeSim&>(a).GetSphere(), static_cast<BoxShapeSim&>(b).GetBox());
}

// 82a1b1e8
bool SphereOverlapsCapsule(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxSphere sphere = static_cast<SphereShapeSim&>(a).GetSphere();
    const NxCapsule capsule = static_cast<CapsuleShapeSim&>(b).GetCapsule();
    const NxReal reach = sphere.radius + capsule.radius;
    return NxComputeSquareDistance(SegmentOf(capsule), sphere.center, nullptr) < reach * reach;
}

// 82a16a70
bool BoxOverlapsBox(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxBox first = static_cast<BoxShapeSim&>(a).GetBox(), second = static_cast<BoxShapeSim&>(b).GetBox();
    return NxBoxBoxOverlap(first.extents, first.center, first.rot, second.extents, second.center, second.rot, true);
}

// 82a16308
bool BoxOverlapsCapsule(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxBox box = static_cast<BoxShapeSim&>(a).GetBox();
    const NxCapsule capsule = static_cast<CapsuleShapeSim&>(b).GetCapsule();
    return NxSphereBoxOverlap({capsule.p0, capsule.radius}, box) || NxSphereBoxOverlap({capsule.p1, capsule.radius}, box)
        || NxSegmentBoxDistanceSquared(SegmentOf(capsule), box, nullptr, nullptr) < capsule.radius * capsule.radius;
}

// 82a109d8
bool CapsuleOverlapsCapsule(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    const NxCapsule first = static_cast<CapsuleShapeSim&>(a).GetCapsule(), second = static_cast<CapsuleShapeSim&>(b).GetCapsule();
    NxReal s, t;
    const NxReal reach = first.radius + second.radius;
    return NxSegmentSegmentDistanceSquared(SegmentOf(first), SegmentOf(second), &s, &t) < reach * reach;
}

// 82a17c20, 82a175a0: a mesh, and a height field.
template<class Surface>
bool SphereOverlapsSurface(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    return static_cast<Surface&>(b).CheckOverlapSphere(static_cast<SphereShapeSim&>(a).GetSphere());
}

// 82a12ba8, 82a12240
template<class Surface>
bool BoxOverlapsSurface(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    return static_cast<Surface&>(b).CheckOverlapOBB(static_cast<BoxShapeSim&>(a).GetBox());
}

// 82a0bf60, 82a0b830
template<class Surface>
bool CapsuleOverlapsSurface(ShapeSim& a, ShapeSim& b, OverlapCache&, ContactContext&)
{
    return static_cast<Surface&>(b).CheckOverlapCapsule(static_cast<CapsuleShapeSim&>(a).GetCapsule());
}

// the bounds of a compound stand for it, its children are asked after that.
// 82a07080
bool SphereOverlapsCompound(ShapeSim& a, ShapeSim& compound, OverlapCache&, ContactContext&)
{
    return NxSphereBoxOverlap(static_cast<SphereShapeSim&>(a).GetSphere(), BoundsToBox(compound.GetBounds()));
}

// 82a073f0
bool BoxOverlapsCompound(ShapeSim& a, ShapeSim& compound, OverlapCache&, ContactContext&)
{
    if (!a.IsTrigger())
        return false;
    const NxBox bounds = BoundsToBox(compound.GetBounds()), box = static_cast<BoxShapeSim&>(a).GetBox();
    return NxBoxBoxOverlap(bounds.extents, bounds.center, bounds.rot, box.extents, box.center, box.rot, true);
}

// 82a06c98
bool CapsuleOverlapsCompound(ShapeSim& a, ShapeSim& compound, OverlapCache&, ContactContext&)
{
    const NxCapsule capsule = static_cast<CapsuleShapeSim&>(a).GetCapsule();
    return NxSegmentBoxDistanceSquared(SegmentOf(capsule), BoundsToBox(compound.GetBounds()), nullptr, nullptr) < capsule.radius * capsule.radius;
}

// 82a06660, 82a07820
bool OverlapsNothing(ShapeSim&, ShapeSim&, OverlapCache&, ContactContext&)
{
    return false;
}
}

// 82996300
CollisionDispatch::CollisionDispatch()
{
    ContactFunction (&c)[SHAPE_TYPE_COUNT][SHAPE_TYPE_COUNT] = Contacts;
    c[NX_SHAPE_PLANE][NX_SHAPE_WHEEL] = CollidePlaneWithWheel;
    c[NX_SHAPE_PLANE][NX_SHAPE_MESH] = CollidePlaneWithMesh;
    c[NX_SHAPE_SPHERE][NX_SHAPE_WHEEL] = CollideShapeWithWheel;
    c[NX_SHAPE_SPHERE][NX_SHAPE_MESH] = CollideSphereWithMesh;
    c[NX_SHAPE_BOX][NX_SHAPE_WHEEL] = CollideShapeWithWheel;
    c[NX_SHAPE_BOX][NX_SHAPE_MESH] = CollideBoxWithMesh;
    c[NX_SHAPE_CAPSULE][NX_SHAPE_WHEEL] = CollideShapeWithWheel;
    c[NX_SHAPE_CAPSULE][NX_SHAPE_MESH] = CollideCapsuleWithMesh;
    c[NX_SHAPE_WHEEL][NX_SHAPE_CONVEX] = CollideWheelWithConvex;
    c[NX_SHAPE_WHEEL][NX_SHAPE_MESH] = CollideWheelWithMesh;
    c[NX_SHAPE_WHEEL][NX_SHAPE_HEIGHTFIELD] = CollideWheelWithMesh;
    c[NX_SHAPE_CONVEX][NX_SHAPE_MESH] = CollideConvexWithMesh;
    c[NX_SHAPE_MESH][NX_SHAPE_MESH] = CollideMeshes;
    for (u32 type = NX_SHAPE_PLANE; type <= NX_SHAPE_HEIGHTFIELD; ++type)
        c[type][NX_SHAPE_COMPOUND] = CollideWithCompound;
    c[NX_SHAPE_COMPOUND][NX_SHAPE_COMPOUND] = CollideCompounds;

    MeshContacts[NX_SHAPE_WHEEL] = CollideWheelWithMesh;
    MeshContacts[NX_SHAPE_MESH] = CollideMeshes;
    MeshContacts[NX_SHAPE_COMPOUND] = CollideWithCompound;

    OverlapFunction (&o)[SHAPE_TYPE_COUNT][SHAPE_TYPE_COUNT] = Overlaps;
    o[NX_SHAPE_PLANE][NX_SHAPE_SPHERE] = PlaneOverlapsSphere;
    o[NX_SHAPE_PLANE][NX_SHAPE_BOX] = PlaneOverlapsBox;
    o[NX_SHAPE_PLANE][NX_SHAPE_CAPSULE] = PlaneOverlapsCapsule;
    o[NX_SHAPE_PLANE][NX_SHAPE_CONVEX] = PlaneOverlapsConvex;
    o[NX_SHAPE_PLANE][NX_SHAPE_MESH] = PlaneOverlapsMesh;
    o[NX_SHAPE_PLANE][NX_SHAPE_COMPOUND] = OverlapsNothing;
    o[NX_SHAPE_SPHERE][NX_SHAPE_SPHERE] = SphereOverlapsSphere;
    o[NX_SHAPE_SPHERE][NX_SHAPE_BOX] = SphereOverlapsBox;
    o[NX_SHAPE_SPHERE][NX_SHAPE_CAPSULE] = SphereOverlapsCapsule;
    o[NX_SHAPE_SPHERE][NX_SHAPE_CONVEX] = SphereOverlapsConvex;
    o[NX_SHAPE_SPHERE][NX_SHAPE_MESH] = SphereOverlapsSurface<MeshShapeSim>;
    o[NX_SHAPE_SPHERE][NX_SHAPE_HEIGHTFIELD] = SphereOverlapsSurface<HeightFieldShapeSim>;
    o[NX_SHAPE_SPHERE][NX_SHAPE_COMPOUND] = SphereOverlapsCompound;
    o[NX_SHAPE_BOX][NX_SHAPE_BOX] = BoxOverlapsBox;
    o[NX_SHAPE_BOX][NX_SHAPE_CAPSULE] = BoxOverlapsCapsule;
    o[NX_SHAPE_BOX][NX_SHAPE_CONVEX] = BoxOverlapsConvex;
    o[NX_SHAPE_BOX][NX_SHAPE_MESH] = BoxOverlapsSurface<MeshShapeSim>;
    o[NX_SHAPE_BOX][NX_SHAPE_HEIGHTFIELD] = BoxOverlapsSurface<HeightFieldShapeSim>;
    o[NX_SHAPE_BOX][NX_SHAPE_COMPOUND] = BoxOverlapsCompound;
    o[NX_SHAPE_CAPSULE][NX_SHAPE_CAPSULE] = CapsuleOverlapsCapsule;
    o[NX_SHAPE_CAPSULE][NX_SHAPE_CONVEX] = CapsuleOverlapsConvex;
    o[NX_SHAPE_CAPSULE][NX_SHAPE_MESH] = CapsuleOverlapsSurface<MeshShapeSim>;
    o[NX_SHAPE_CAPSULE][NX_SHAPE_HEIGHTFIELD] = CapsuleOverlapsSurface<HeightFieldShapeSim>;
    o[NX_SHAPE_CAPSULE][NX_SHAPE_COMPOUND] = CapsuleOverlapsCompound;
    o[NX_SHAPE_CONVEX][NX_SHAPE_CONVEX] = ConvexOverlapsConvex;
    o[NX_SHAPE_CONVEX][NX_SHAPE_HEIGHTFIELD] = ConvexOverlapsHeightField;
    o[NX_SHAPE_MESH][NX_SHAPE_MESH] = OverlapsNothing;
    o[NX_SHAPE_MESH][NX_SHAPE_COMPOUND] = OverlapsNothing;
    o[NX_SHAPE_HEIGHTFIELD][NX_SHAPE_COMPOUND] = OverlapsNothing;
}
