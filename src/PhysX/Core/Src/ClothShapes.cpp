// attachments and contacts between a cloth and the shapes of the scene.
#include "Body.h"
#include "Cloth.h"
#include "ClothManager.h"
#include "ConvexShapeSim.h"
#include "HeightFieldShapeSim.h"
#include "MeshShapeSim.h"
#include "Scene.h"
#include "SceneQueries.h"
#include "SimpleShapes.h"

#include <algorithm>
#include <memory>

static PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }
static NxVec3 ToNx(const PxcVec3& v) { return {v.x, v.y, v.z}; }

static PxcMat34 ToPxc(const NxMat34& pose)
{
    const auto& m = pose.M.m;
    return {{m[0][0], m[1][0], m[2][0]}, {m[0][1], m[1][1], m[2][1]}, {m[0][2], m[1][2], m[2][2]}, ToPxc(pose.t)};
}

// the triangles of a mesh or height field shape, in its own space.
template<class Shape>
class ShapeTriangles final : public PxcTriangleSource
{
public:
    const Shape* Source = nullptr;

    bool FindTriangles(const PxcVec3& min, const PxcVec3& max, const u32*& triangles, u32& count) const override
    {
        return Source->OverlapAABBTriangles({ToNx(min), ToNx(max)}, 0, count, triangles);
    }
    void GetTriangle(u32 triangle, PxcVec3 (&corners)[3]) const override
    {
        NxTriangle found;
        Source->GetTriangle(found, nullptr, nullptr, triangle, false, false);
        for (int i = 0; i < 3; ++i)
            corners[i] = ToPxc(found.verts[i]);
    }
};

// a shape as the point tests want it.
struct PointShape
{
    PxcPointShape Data;
    ShapeTriangles<MeshShapeSim> Mesh;
    ShapeTriangles<HeightFieldShapeSim> HeightField;

    explicit PointShape(ShapeSim& shape)
    {
        Data.Type = static_cast<s32>(shape.Type);
        Data.World = ToPxc(shape.GetWorldPose());
        Data.Previous = ToPxc(shape.GetPreviousWorldPose());
        const NxBounds3& world = shape.GetBounds();
        Data.WorldMin = ToPxc(world.min);
        Data.WorldMax = ToPxc(world.max);
        Data.Shape = &shape;
        switch (Data.Type)
        {
        case PXC_POINT_PLANE:
            Data.Normal = ToPxc(Fill<PlaneShapeSim>(shape).Plane.normal);
            Data.Distance = static_cast<PlaneShapeSim&>(shape).Plane.d;
            break;
        case PXC_POINT_SPHERE:
            Data.Radius = Fill<SphereShapeSim>(shape).GetRadius();
            break;
        case PXC_POINT_BOX:
            Data.Extents = ToPxc(Fill<BoxShapeSim>(shape).GetDimensions());
            break;
        case PXC_POINT_CAPSULE:
            Data.Radius = Fill<CapsuleShapeSim>(shape).GetRadius();
            Data.Height = static_cast<CapsuleShapeSim&>(shape).GetHeight();
            break;
        case PXC_POINT_CONVEX:
            Data.Convex = &Fill<ConvexShapeSim>(shape).Mesh->ContactMesh;
            break;
        case PXC_POINT_MESH:
            Mesh.Source = &Fill<MeshShapeSim>(shape);
            Data.Vertices = reinterpret_cast<const PxcVec3*>(Mesh.Source->Mesh->Vertices);
            Data.Indices = Mesh.Source->Mesh->Triangles;
            Data.Triangles = &Mesh;
            break;
        case PXC_POINT_HEIGHTFIELD:
            HeightField.Source = &Fill<HeightFieldShapeSim>(shape);
            Data.Triangles = &HeightField;
            break;
        default:
            break;
        }
    }
    PointShape(const PointShape&) = delete;
    PointShape& operator=(const PointShape&) = delete;

private:
    template<class Shape> Shape& Fill(ShapeSim& base)
    {
        auto& shape = static_cast<Shape&>(base);
        NxBounds3 bounds;
        shape.GetLocalBounds(bounds);
        Data.Min = ToPxc(bounds.min);
        Data.Max = ToPxc(bounds.max);
        return shape;
    }
};

// flags: 1 lets the cloth push the shape, 2 lets the attachment tear.
static void Attach(ClothParticle& particle, const ShapeSim* shape, const NxVec3& position, u32 flags)
{
    particle.Shape = const_cast<ShapeSim*>(shape);
    particle.Anchor = position;
    particle.Flags &= ~(CLOTH_IN_CONTACT | CLOTH_FOLLOWS | CLOTH_ATTACHMENT_TEARS);
    particle.Flags |= CLOTH_ATTACHED | (flags & 1 ? 0 : CLOTH_FOLLOWS) | (flags & 2 ? CLOTH_ATTACHMENT_TEARS : 0);
}

// 82a37428. every vertex inside of the shape is attached.
void Cloth::AttachToShape(const ShapeSim* shape, u32 flags)
{
    if (!shape)
        return;
    const PointShape data(*const_cast<ShapeSim*>(shape));
    for (ClothParticle& particle : Particles)
    {
        PxcVec3 position, away;
        if (PxcPushPointOut(ToPxc(particle.Position), Radius, data.Data, position, away))
            Attach(particle, shape, shape->GetWorldPose().MultiplyByInverse(particle.Position), flags);
    }
    WakeUp(WakeUpCounter);
}

// 82a3d958. each vertex goes to the first shape it is in.
void Cloth::AttachToCollidingShapes(u32 flags)
{
    const Scene& scene = *GetScene();
    NxShape* found[MAX_SHAPES];
    const u32 count = OverlapBounds(*GetScene(), Bounds, {NX_ALL_SHAPES, 0xffffffff, &GroupsMask}, {MAX_SHAPES, found, nullptr}, false);
    std::vector<std::unique_ptr<PointShape>> shapes;
    for (u32 i = 0; i < count; ++i)
    {
        auto& shape = dynamic_cast<ShapeSim&>(*found[i]->GetSimulationShape());
        if (Group == 0xffff || shape.Group == 0xffff || (scene.GetGroupMask(Group) & (1u << shape.Group)))
            shapes.push_back(std::make_unique<PointShape>(shape));
    }
    for (ClothParticle& particle : Particles)
        for (const auto& data : shapes)
        {
            PxcVec3 position, away;
            if (!PxcPushPointOut(ToPxc(particle.Position), Radius, data->Data, position, away))
                continue;
            const auto* shape = static_cast<const ShapeSim*>(data->Data.Shape);
            Attach(particle, shape, shape->GetWorldPose().MultiplyByInverse(particle.Position), flags);
            break;
        }
    WakeUp(WakeUpCounter);
}

// 82a378c8
void Cloth::AttachVertexToShape(u32 vertex, const ShapeSim* shape, const NxVec3& position, u32 flags)
{
    if (vertex >= Particles.size())
        return;
    Attach(Particles[vertex], shape, position, flags);
    WakeUp(WakeUpCounter);
}

// 82a37858
void Cloth::AttachVertexToGlobalPosition(u32 vertex, const NxVec3& position)
{
    if (vertex >= Particles.size())
        return;
    ClothParticle& particle = Particles[vertex];
    particle.Shape = nullptr;
    particle.Anchor = position;
    particle.Flags = (particle.Flags & ~CLOTH_IN_CONTACT) | CLOTH_ATTACHED | CLOTH_FOLLOWS;
    WakeUp(WakeUpCounter);
}

// 82a377d8
void Cloth::DetachFromShape(const ShapeSim* shape)
{
    for (ClothParticle& particle : Particles)
        if (particle.Shape == shape)
        {
            particle.Shape = nullptr;
            particle.Flags &= ~(CLOTH_ATTACHED | CLOTH_FOLLOWS);
        }
    WakeUp(WakeUpCounter);
}

// 82a37970
void Cloth::FreeVertex(u32 vertex)
{
    if (vertex >= Particles.size())
        return;
    Particles[vertex].Shape = nullptr;
    Particles[vertex].Flags &= ~(CLOTH_ATTACHED | CLOTH_FOLLOWS | CLOTH_ATTACHMENT_TEARS);
    WakeUp(WakeUpCounter);
}

// 82a392b8
void Cloth::FindShapes()
{
    const NxReal margin = Radius + 0.1f;
    const NxVec3 extra(margin, margin, margin);
    const NxBounds3& a = Bounds;
    const NxBounds3& b = PredictedBounds;
    const NxVec3 low(std::min(a.min.x, b.min.x), std::min(a.min.y, b.min.y), std::min(a.min.z, b.min.z));
    const NxVec3 high(std::max(a.max.x, b.max.x), std::max(a.max.y, b.max.y), std::max(a.max.z, b.max.z));
    ShapeCount = OverlapBounds(*GetScene(), {low - extra, high + extra}, {NX_ALL_SHAPES, 0xffffffff, &GroupsMask},
                               {MAX_SHAPES, Shapes, nullptr}, false);
    bool awake = false;
    for (u32 i = 0; i < ShapeCount; ++i)
        awake |= !Shapes[i]->getActor()->isSleeping();
    if (awake)
        WakeUp(WakeUpCounter);
}

// 82a388f0
void Cloth::FindShapeContacts()
{
    const Scene& scene = *GetScene();
    std::vector<std::unique_ptr<PointShape>> shapes;
    for (u32 i = 0; i < ShapeCount; ++i)
    {
        auto& shape = dynamic_cast<ShapeSim&>(*Shapes[i]->GetSimulationShape());
        if (Group != 0xffff && shape.Group != 0xffff && !(scene.GetGroupMask(Group) & (1u << shape.Group)))
            continue;
        // triggers do not stop a cloth.
        if (!(shape.Flags & 7))
            shapes.push_back(std::make_unique<PointShape>(shape));
    }
    for (ClothParticle& particle : Particles)
    {
        if (particle.Flags & CLOTH_IN_CONTACT)
            particle.Flags &= ~(CLOTH_ATTACHED | CLOTH_IN_CONTACT);
        if (particle.Flags & (CLOTH_ATTACHED | CLOTH_FOLLOWS))
            continue;
        PxcMovingPoint point;
        point.Start = ToPxc(particle.Position);
        point.End = ToPxc(particle.Predicted);
        point.Radius = Radius;
        point.Time = -1.0f;
        for (const auto& shape : shapes)
            PxcMovePoint(point, shape->Data);
        if (point.Time == -1.0f)
            continue;

        particle.Flags |= CLOTH_IN_CONTACT;
        particle.Shape = static_cast<ShapeSim*>(const_cast<void*>(point.Shape));
        const NxVec3 p = ToNx(point.Position);
        if (point.Time > 1.0f)
        {
            // inside of more than one shape, it stays where it is on the last one.
            particle.Flags |= CLOTH_ATTACHED;
            particle.Anchor = particle.Shape->GetWorldPose().MultiplyByInverse(p);
            continue;
        }
        const NxVec3 n = ToNx(point.Normal);
        particle.ContactNormal = n;
        particle.PlaneDistance = n.y * p.y + (n.x * p.x + n.z * p.z);
        particle.Anchor = point.Time == 1.0f ? NxVec3(0.0f, 1.0f, 0.0f) : NxVec3(0.0f, 0.0f, 1.0f);
    }
}

// 82a38360
void Cloth::SolveAttachments(NxReal timeStep)
{
    const NxReal inverseTimeStep = 1.0f / timeStep;
    bool awake = false;
    for (ClothParticle& particle : Particles)
    {
        if (!(particle.Flags & CLOTH_ATTACHED))
            continue;
        NxVec3 anchor = particle.Anchor;
        NxReal bodyMass = 0.0f;
        if (particle.Shape)
        {
            anchor = particle.Shape->GetWorldPose().Multiply(particle.Anchor);
            if (const Body* body = particle.Shape->OwnerBody)
            {
                bodyMass = body->GetInverseMass();
                awake |= body->Active;
            }
        }
        if (particle.Flags & CLOTH_FOLLOWS)
        {
            particle.Predicted = anchor;
            continue;
        }
        const NxReal sum = bodyMass + particle.InverseMass;
        if (sum == 0.0f)
            continue;
        const NxVec3 delta = anchor - particle.Predicted;
        particle.Predicted = particle.Predicted + delta * particle.InverseMass * (1.0f / sum);
        particle.Force = particle.Force - delta * bodyMass * (1.0f / sum) * inverseTimeStep;
    }
    if (awake)
        WakeUp(WakeUpCounter);
}

// 82a387d0
void Cloth::SolveContacts(NxReal timeStep)
{
    const NxReal inverseTimeStep = 1.0f / timeStep;
    for (ClothParticle& particle : Particles)
    {
        if ((particle.Flags & CLOTH_ATTACHED) || !(particle.Flags & CLOTH_IN_CONTACT))
            continue;
        const NxVec3 n = particle.ContactNormal, p = particle.Predicted;
        const NxReal depth = n.z * p.z + (n.x * p.x + n.y * p.y) - particle.PlaneDistance;
        if (depth >= 0.0f)
            continue;
        particle.Predicted = p - n * depth;
        if (particle.InverseMass != 0.0f)
            particle.Force = particle.Force + n * (depth / particle.InverseMass * inverseTimeStep);
    }
}

// 82a3a020
static NxVec3 GetVelocityAt(const Body* body, const NxVec3& position)
{
    if (!body)
        return {};
    NxMat33 rotation;
    rotation.FromQuat(body->GetOrientation());
    const NxVec3 arm = position - (rotation.Multiply(body->GetCMassLocalPosition()) + body->GetPosition());
    const NxVec3 w = body->AngularVelocity, v = body->LinearVelocity;
    return {w.y * arm.z - w.z * arm.y + v.x, w.z * arm.x - w.x * arm.z + v.y, w.x * arm.y - w.y * arm.x + v.z};
}

// 82a3b488
void Cloth::ApplyFriction()
{
    if (Friction == 0.0f)
        return;
    for (ClothParticle& particle : Particles)
    {
        if ((particle.Flags & CLOTH_ATTACHED) || !(particle.Flags & CLOTH_IN_CONTACT) || !particle.Shape)
            continue;
        const NxVec3 ground = GetVelocityAt(particle.Shape->OwnerBody, particle.Position);
        const NxVec3 velocity = particle.Velocity - ground;
        const NxVec3 n = particle.ContactNormal;
        const NxReal speed = n.x * velocity.x + (n.z * velocity.z + n.y * velocity.y);
        const NxVec3 slide = velocity - n * speed;
        const NxVec3 lost = slide * Friction;
        particle.Velocity = n * (speed >= 0.0f ? speed : 0.0f) + (slide - lost) + ground;
        if (particle.InverseMass != 0.0f)
            particle.Force = particle.Force + lost * (1.0f / particle.InverseMass);
    }
}

// 82a3ba90. a sleeping body only takes what is above its sleep velocity.
void Cloth::PushBody(Body* body, const NxVec3& impulse, const NxVec3& position)
{
    constexpr NxReal awakeTime = 0.4f;
    if (!body)
        return;
    const NxVec3 linear = impulse * body->InverseMass;
    if (body->Active || linear.x * linear.x + (linear.z * linear.z + linear.y * linear.y) > body->GetSleepLinearVelocitySquared())
    {
        const NxVec3 velocity = body->LinearVelocity + linear;
        body->MarkChanged();
        body->VelocityChanged = true;
        body->LinearVelocity = velocity;
        body->KeepAwake(awakeTime);
    }
    const NxVec3 torque = (position - body->MassPose.p).Cross(impulse);
    const NxVec3 angular = body->GetWorldInverseInertia().Multiply(torque);
    if (body->Active || angular.x * angular.x + (angular.z * angular.z + angular.y * angular.y) > body->GetSleepAngularVelocitySquared())
    {
        const NxVec3 velocity = body->AngularVelocity + angular;
        body->MarkChanged();
        body->VelocityChanged = true;
        body->AngularVelocity = velocity;
        body->KeepAwake(awakeTime);
    }
}

// 82a3c928. also counts down to sleep while all particles are slow.
void Cloth::PushShapes(NxReal timeStep)
{
    u32 slow = CLOTH_SLOW;
    for (const ClothParticle& particle : Particles)
    {
        slow &= particle.Flags;
        if ((particle.Flags & CLOTH_FOLLOWS) || !particle.Shape || !particle.Shape->OwnerBody)
            continue;
        Body* body = particle.Shape->OwnerBody;
        const bool canMove = !(body->GetFlags() & BODY_KINEMATIC);
        if (particle.Flags & CLOTH_IN_CONTACT)
        {
            if ((Flags & NX_CLF_COLLISION_TWOWAY) && canMove)
                PushBody(body, particle.Force * CollisionResponse, particle.Position);
        }
        else if ((particle.Flags & CLOTH_ATTACHED) && canMove)
            PushBody(body, particle.Force * AttachmentResponse, particle.Shape->GetWorldPose().Multiply(particle.Anchor));
    }
    if (slow)
    {
        WakeCounter -= timeStep;
        if (!(WakeCounter > 0.0f))
            PutToSleep();
    }
    else
        WakeCounter = WakeUpCounter;
    MeshDataOutdated = true;
}
