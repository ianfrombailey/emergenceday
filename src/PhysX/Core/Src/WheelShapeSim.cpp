#include "WheelShapeSim.h"

#include "Body.h"
#include "NxDebugRenderable.h"
#include "Scene.h"

namespace
{
constexpr NxReal TWO_PI = 6.2831854820251465f;
constexpr NxReal HALF_PI = 1.5707963705062866f;
constexpr int CONSTRAINT_FORCE = 8;
constexpr u32 COLOR = 0xffffffff;

NxMat33 RotationAroundY(NxReal angle)
{
    const NxReal c = std::cos(angle), s = std::sin(angle);
    return MatrixFromColumns({c, 0.0f, -s}, {0.0f, 1.0f, 0.0f}, {s, 0.0f, c});
}

NxMat33 RotationAroundZ(NxReal angle)
{
    const NxReal c = std::cos(angle), s = std::sin(angle);
    return MatrixFromColumns({c, s, 0.0f}, {-s, c, 0.0f}, {0.0f, 0.0f, 1.0f});
}
}

// 829dead0
WheelShapeSim::WheelShapeSim(const WheelCoreDesc& desc, Scene* scene, u32 id) : SingleShapeSim(desc, scene, id)
{
    Type = NX_SHAPE_WHEEL;
    Settings.radius = desc.radius;
    Settings.suspensionTravel = desc.suspensionTravel;
    Settings.suspension = desc.suspension;
    Settings.longitudalTireForceFunction = desc.longitudalTireForceFunction;
    Settings.lateralTireForceFunction = desc.lateralTireForceFunction;
    Settings.inverseWheelMass = desc.inverseWheelMass;
    Settings.wheelFlags = desc.wheelFlags;
    Settings.motorTorque = desc.motorTorque;
    Settings.brakeTorque = desc.brakeTorque;
    Settings.steerAngle = desc.steerAngle;
    scene->AddWheel(this);
}

// 829df078
WheelShapeSim::~WheelShapeSim()
{
    OwnerScene->RemoveWheel(this);
    ReleaseConstraints();
}

void WheelShapeSim::ReleaseConstraints()
{
    for (PxdHandle& constraint : Constraints)
        if (constraint)
        {
            PxdConstraintRelease(constraint);
            constraint = 0;
        }
}

// 829def58
void WheelShapeSim::SetAxleSpeed(NxReal speed)
{
    if (Settings.wheelFlags & NX_WF_AXLE_SPEED_OVERRIDE)
        Next.AxleSpeed = Current.AxleSpeed = speed;
}

// 829de9a0
Shape* WheelShapeSim::GetContact(NxWheelContactData& contact) const
{
    if (ContactDistance == NX_MAX_REAL)
        return nullptr;
    contact.contactPoint = Current.Point;
    contact.contactNormal = Current.Normal;
    contact.longitudalDirection = Current.LongitudalDirection;
    contact.lateralDirection = Current.LateralDirection;
    contact.contactForce = Current.Force;
    contact.longitudalSlip = Current.LongitudalSlip;
    contact.lateralSlip = Current.LateralSlip;
    contact.longitudalImpulse = Current.LongitudalImpulse;
    contact.lateralImpulse = Current.LateralImpulse;
    contact.otherShapeMaterialIndex = Current.Material;
    return Current.Other ? Current.Other->GetShape() : nullptr;
}

NxSegment WheelShapeSim::GetWorldSegment() const
{
    const NxMat34& pose = GetWorldPose();
    return {pose.t, pose.t - pose.M.GetColumn(1) * GetReach()};
}

// 829e3cb0
void WheelShapeSim::GetWorldSphere(NxSphere& sphere) const
{
    const NxSegment segment = GetWorldSegment();
    sphere = {(segment.p1 + segment.p0) * 0.5f, GetReach() * 0.5f};
}

// 829e3588
void WheelShapeSim::ComputeWorldBounds(NxBounds3& bounds)
{
    const NxSegment segment = GetWorldSegment();
    for (int i = 0; i < 3; ++i)
    {
        const NxReal a = (&segment.p0.x)[i], b = (&segment.p1.x)[i];
        (&bounds.min.x)[i] = std::min(a, b);
        (&bounds.max.x)[i] = std::max(a, b);
    }
}

// 829e1ab8
bool WheelShapeSim::CheckOverlapSphere(const NxSphere& sphere) const
{
    return NxComputeSquareDistance(GetWorldSegment(), sphere.center, nullptr) < sphere.radius * sphere.radius;
}

// 829e2158
bool WheelShapeSim::CheckOverlapOBB(const NxBox& box) const
{
    return NxSegmentBoxDistanceSquared(GetWorldSegment(), box, nullptr, nullptr) < 0.0001f;
}

// 829e27f8
bool WheelShapeSim::CheckOverlapAABB(const NxBounds3& bounds) const
{
    const NxMat34& pose = GetWorldPose();
    const NxVec3& p = pose.t;
    if (p.x >= bounds.min.x && p.x <= bounds.max.x && p.y >= bounds.min.y && p.y <= bounds.max.y && p.z >= bounds.min.z && p.z <= bounds.max.z)
        return true;
    NxVec3 point;
    NxReal distance;
    return NxRayAABBIntersect2(bounds.min, bounds.max, pose.t, pose.M.GetColumn(1) * -1.0f, point, distance) && distance <= GetReach();
}

// 829e2ee0
bool WheelShapeSim::CheckOverlapCapsule(const NxCapsule& capsule) const
{
    NxReal s, t;
    return NxSegmentSegmentDistanceSquared(GetWorldSegment(), SegmentOf(capsule), &s, &t) < capsule.radius * capsule.radius;
}

// part of 8298f430
void WheelShapeSim::ForgetContactShape(const ShapeSim* shape)
{
    if (Next.Other != shape)
        return;
    Next.Other = nullptr;
    ContactDistance = NX_MAX_REAL;
    Current = Next;
}

// 829df158
void WheelShapeSim::AddContact(Body* const bodies[2], const NxVec3& point, const NxVec3& normal, ShapeSim& other, u16 material)
{
    const NxMat34& pose = GetWorldPose();
    const NxVec3 axis = pose.M.GetColumn(1);
    const NxReal distance = -axis.Dot(point - pose.t);
    if (distance >= ContactDistance)
        return;
    if (ContactDistance == NX_MAX_REAL)
        OwnerScene->TouchingWheels.PushBack(this);
    ContactDistance = distance;
    Next.Point = point;
    const bool up = !(normal.Dot(axis) <= 0.0f);
    ContactBodies[0] = bodies[up ? 0 : 1];
    ContactBodies[1] = bodies[up ? 1 : 0];
    Next.Normal = up ? normal : normal * -1.0f;
    Next.Other = &other;
    Next.Material = material;
}

NxReal WheelShapeSim::ApplyTorques(NxReal speed, NxReal dt) const
{
    speed = Settings.motorTorque * dt * Settings.inverseWheelMass + speed;
    const NxReal brake = Settings.brakeTorque * Settings.inverseWheelMass * dt;
    if (speed <= 0.0f)
    {
        speed += brake;
        return speed <= 0.0f ? speed : 0.0f;
    }
    speed -= brake;
    return speed >= 0.0f ? speed : 0.0f;
}

// 829df888
void WheelShapeSim::Advance(NxReal dt, NxReal inverseDt)
{
    NxReal& speed = Next.AxleSpeed;
    if (!(Settings.wheelFlags & NX_WF_AXLE_SPEED_OVERRIDE))
    {
        if (OwnerBody && !OwnerBody->Active)
        {
            speed = 0.0f;
            return;
        }
        if (ContactDistance != NX_MAX_REAL && Settings.longitudalTireForceFunction.stiffnessFactor != 0.0f)
            speed = ContactSpeed / Settings.radius;
        speed = ApplyTorques(speed, dt);
    }

    RollAngle = speed * dt + RollAngle;
    // the console takes off one turn at a time, which never ends for an angle too large to change by one.
    if (!(std::fabs(RollAngle) <= TWO_PI))
        RollAngle = std::isfinite(RollAngle) ? std::fmod(RollAngle, TWO_PI) : 0.0f;

    if (ContactDistance == NX_MAX_REAL)
        ReleaseConstraints();
    ContactDistance = NX_MAX_REAL;
    Next.Force = 0.0f;
    for (int i = 0; i < 2; ++i)
        if (Constraints[i])
            Next.Force = PxdConstraintGetFloat(Constraints[i], CONSTRAINT_FORCE) * inverseDt + Next.Force;
}

// 829e11e0
void WheelShapeSim::Visualize(NxDebugRenderable& renderable)
{
    if (!VisualizeShape(renderable))
        return;
    const NxMat34& pose = GetWorldPose();
    const NxVec3 down = pose.M.GetColumn(1) * -1.0f;
    renderable.AddArrow(pose.t, down, GetReach(), 1.0f, COLOR);

    NxMat34 frame;
    frame.t = ContactDistance == NX_MAX_REAL ? down * Settings.suspensionTravel + pose.t
                                             : down * ContactDistance + pose.t - down * Settings.radius;
    frame.M = pose.M * RotationAroundY(Settings.steerAngle) * RotationAroundY(HALF_PI) * RotationAroundZ(RollAngle);
    renderable.AddCircle(21, frame, COLOR, Settings.radius, false);
    renderable.AddCircle(3, frame, COLOR, Settings.radius, false);
}

// 8298f750
void Scene::AddWheel(WheelShapeSim* wheel)
{
    wheel->SceneIndex = Wheels.Size();
    Wheels.PushBack(wheel);
}

// 8298d928
void Scene::RemoveWheel(WheelShapeSim* wheel)
{
    const u32 index = wheel->SceneIndex;
    if (index != Wheels.Size() - 1)
    {
        WheelShapeSim* last = Wheels[Wheels.Size() - 1];
        last->SceneIndex = index;
        Wheels[index] = last;
    }
    Wheels.PopBack();
}
