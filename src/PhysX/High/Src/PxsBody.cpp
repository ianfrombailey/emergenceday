#include "PxsContext.h"

#include <atomic>
#include <cmath>
#include <cstdio>

// 82a78328
void PxsBody::Initialize(const PxsBodyDesc& desc)
{
    new (&ContactManagers) PxcListLink<PxsContactManager>;
    Acceleration = desc.Acceleration;
    Velocity = desc.Velocity;
    Pose = desc.Pose;
    LinearDamping = desc.LinearDamping;
    AngularDamping = desc.AngularDamping;
    MaxLinearVelocitySq = desc.MaxLinearVelocity * desc.MaxLinearVelocity;
    MaxAngularVelocitySq = desc.MaxAngularVelocity * desc.MaxAngularVelocity;
    InvMass = desc.InvMass;
    InvInertia = desc.InvInertia;
    Frozen = 0;
    LimitRotation = 0;
    SolverIterations = desc.SolverIterations;
    Deactivate();
    IslandNext = nullptr;
    IslandLast = this;
    Solver = nullptr;
    IslandCount = 1;
}

// 82a6f9c0
PxsBody* PxsDynamicsContext::CreateBody(const PxsBodyDesc& desc)
{
    PxsBody* body = Bodies.Get();
    if (body)
        body->Initialize(desc);
    return body;
}

// 82a6f040
PxsBody* PxsDynamicsContext::FindBody(PxdHandle handle)
{
    return Bodies.Find(handle & 0xfffff);
}

// 82a77f98
PxdHandle PxsBody::GetHandle() const
{
    return PxdMakeHandle(Dynamics->GetContext()->GetIndex(), PXD_HANDLE_BODY, Index);
}

// 82a77f88
void PxsBody::Release()
{
    Dynamics->ReleaseBody(this);
}

// 82a77fc0
void PxsBody::SetPose(const PxcTransform& pose)
{
    MovedStamp = Dynamics->GetContext()->GetDynamicsStamp();
    Pose = pose;
}

// 82a780a0
void PxsBody::GetDamping(float& linear, float& angular) const
{
    linear = LinearDamping;
    angular = AngularDamping;
}

// 82a780b8
void PxsBody::SetDamping(float linear, float angular)
{
    LinearDamping = linear;
    AngularDamping = angular;
}

// 82a780c8
void PxsBody::GetMaxVelocity(float& linear, float& angular) const
{
    linear = std::sqrt(MaxLinearVelocitySq);
    angular = std::sqrt(MaxAngularVelocitySq);
}

// 82a780e8
void PxsBody::SetMaxVelocity(float linear, float angular)
{
    MaxLinearVelocitySq = linear * linear;
    MaxAngularVelocitySq = angular * angular;
}

// 82a78100
void PxsBody::GetMassProperties(PxcVec3& invInertia, float& invMass) const
{
    invInertia = InvInertia;
    invMass = InvMass;
}

// 82a78128
void PxsBody::SetMassProperties(const PxcVec3& invInertia, float invMass)
{
    InvInertia = invInertia;
    InvMass = invMass;
}

// 82a78148
void PxsBody::Activate()
{
    Dynamics->BodyActivated(this);
    Active = 1;
}

// 82a78188
void PxsBody::Deactivate()
{
    Dynamics->BodyDeactivated(this);
    Active = 0;
}

// 82a6e328
void PxsDynamicsContext::BodyActivated(PxsBody* body)
{
    ActiveBodies.Set(body->Index);
}

// 82a6e388
void PxsDynamicsContext::BodyDeactivated(PxsBody* body)
{
    ActiveBodies.Reset(body->Index);
}

// 82a6efa0
void PxsDynamicsContext::ReleaseBody(PxsBody* body)
{
    ActiveBodies.Reset(body->Index);
    Bodies.Put(body);
}

static void DampAndLimit(PxcVec3& velocity, float damping)
{
    // written this way round because a nan stops the body too.
    if (!(damping < 1.0f))
    {
        velocity = {0.0f, 0.0f, 0.0f};
        return;
    }
    const float keep = 1.0f - damping;
    velocity.x *= keep;
    velocity.y *= keep;
    velocity.z *= keep;
}

static void LimitLength(PxcVec3& velocity, float maxSq)
{
    const float lengthSq = velocity.z * velocity.z + (velocity.x * velocity.x + velocity.y * velocity.y);
    if (!(lengthSq > maxSq))
        return;
    const float scale = std::sqrt(maxSq / lengthSq);
    velocity.x *= scale;
    velocity.y *= scale;
    velocity.z *= scale;
}

// 82a6e4b0
void PxsDynamicsContext::IntegrateVelocity(PxsBody& body) const
{
    PxsSpatial& velocity = body.Velocity;
    velocity.Linear.x += body.Acceleration.Linear.x * TimeStep;
    velocity.Linear.y += body.Acceleration.Linear.y * TimeStep;
    velocity.Linear.z += body.Acceleration.Linear.z * TimeStep;
    velocity.Angular.x += body.Acceleration.Angular.x * TimeStep;
    velocity.Angular.y += body.Acceleration.Angular.y * TimeStep;
    velocity.Angular.z += body.Acceleration.Angular.z * TimeStep;
    DampAndLimit(velocity.Linear, body.LinearDamping * TimeStep);
    DampAndLimit(velocity.Angular, body.AngularDamping * TimeStep);
    LimitLength(velocity.Linear, body.MaxLinearVelocitySq);
    LimitLength(velocity.Angular, body.MaxAngularVelocitySq);
    body.MotionVelocity = velocity;
}

// port: the solver now and then gives a limb of a pile of dead bodies a speed that takes it kilometres away in one step, and its skin
// is drawn out over the whole screen. nothing in the game moves at 100 m a second: such a speed is cut to that, one that is no
// number is dropped, and the joint has the limb back within a few steps
static void HoldSpeed(PxsSpatial& motionVelocity, PxsSpatial& ownVelocity, u32 index, float inverseMass, float timeStep)
{
    constexpr float MostSq = 100.0f * 100.0f;
    const auto squared = [](const PxcVec3& v) { return v.x * v.x + v.y * v.y + v.z * v.z; };
    const float motion = squared(motionVelocity.Linear), own = squared(ownVelocity.Linear);
    const float turns = squared(motionVelocity.Angular) + squared(ownVelocity.Angular);
    if (motion <= MostSq && own <= MostSq && turns < 3.0e38f)
        return;
    static std::atomic<unsigned> times;
    if (const unsigned time = ++times; (time & (time - 1)) == 0)
        std::fprintf(stderr, "physics: a body at %.0f m/s (its own %.0f) held to 100, body %u, inverse mass %g, step %.4f, time %u\n", double(std::sqrt(motion)), double(std::sqrt(own)), unsigned(index), double(inverseMass), double(timeStep), time);
    for (PxsSpatial* const velocity : {&motionVelocity, &ownVelocity})
    {
        if (!std::isfinite(squared(velocity->Linear)))
            velocity->Linear = {0.0f, 0.0f, 0.0f};
        if (!std::isfinite(squared(velocity->Angular)))
            velocity->Angular = {0.0f, 0.0f, 0.0f};
        LimitLength(velocity->Linear, MostSq);
    }
}

// 82a6f4b0
void PxsDynamicsContext::IntegratePose(PxsBody& body) const
{
    HoldSpeed(body.MotionVelocity, body.Velocity, body.Index, body.InvMass, TimeStep);
    PxcVec3& linear = body.MotionVelocity.Linear;
    PxcVec3& angular = body.MotionVelocity.Angular;
    PxcTransform& pose = body.Pose;
    pose.p.x += TimeStep * linear.x;
    pose.p.y += linear.y * TimeStep;
    pose.p.z += linear.z * TimeStep;

    const float speedSq = angular.z * angular.z + (angular.x * angular.x + angular.y * angular.y);
    if (speedSq != 0.0f)
    {
        float speed = std::sqrt(speedSq);
        if (body.LimitRotation)
        {
            // at most a quarter turn a step.
            const float maxAngle = 1.570482254f;
            if (speed * TimeStep > maxAngle)
            {
                const float scale = maxAngle / (speed * TimeStep);
                angular.x *= scale;
                angular.y *= scale;
                angular.z *= scale;
                speed = maxAngle / TimeStep;
            }
        }
        else if (speed > 1.0e18f)
        {
            const float scale = 1.0e18f / speed;
            angular.x *= scale;
            angular.y *= scale;
            angular.z *= scale;
            speed = std::sqrt(angular.z * angular.z + (angular.x * angular.x + angular.y * angular.y));
        }
        if (speed != 0.0f)
        {
            const float half = speed * TimeStep * 0.5f;
            const float cosine = static_cast<float>(std::cos(static_cast<double>(half)));
            const float scale = static_cast<float>(std::sin(static_cast<double>(half))) / speed;
            const float x = angular.x * scale;
            const float y = angular.y * scale;
            const float z = angular.z * scale;
            // the terms with 0 are the w of the rate, they stay because they turn an infinity into a nan.
            const float zero = 0.0f;
            const PxcQuat q = pose.q;
            pose.q.w = q.w * cosine + (q.w * zero - (q.x * x + (q.y * y + q.z * z)));
            pose.q.x = q.x * cosine + (q.z * y - q.y * z + q.x * zero + q.w * x);
            pose.q.y = q.y * cosine + (q.x * z - q.z * x + q.y * zero + y * q.w);
            pose.q.z = q.z * cosine + (q.y * x - q.x * y + q.z * zero + z * q.w);
        }
    }

    if (TimeStep == 0.0f)
        return;
    const bool still = linear.x == 0.0f && linear.y == 0.0f && linear.z == 0.0f && angular.x == 0.0f && angular.y == 0.0f && angular.z == 0.0f;
    if (!still)
        body.MovedStamp = Context->GetDynamicsStamp();
}

// 82a75f80
void PxsSolverBody::Load(PxsBody& body)
{
    Body = &body;
    body.Solver = this;
    LinearVelocity = body.Velocity.Linear;
    AngularVelocity = body.Velocity.Angular;
    MotionLinearVelocity = LinearVelocity;
    MotionAngularVelocity = AngularVelocity;
    InvMass = body.InvMass;

    // rotation matrix of the pose, then r * diagonal * transposed r.
    const PxcQuat& q = body.Pose.q;
    const float x2 = q.x * 2.0f, y2 = q.y * 2.0f, z2 = q.z * 2.0f;
    const float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
    const float xy = q.y * x2, xz = q.z * x2, yz = q.z * y2;
    const float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
    const float r00 = 1.0f - (zz + yy), r01 = xy - wz, r02 = wy + xz;
    const float r10 = wz + xy, r11 = 1.0f - (zz + xx), r12 = yz - wx;
    const float r20 = xz - wy, r21 = yz + wx, r22 = 1.0f - (yy + xx);
    const PxcVec3& d = body.InvInertia;
    InvInertia[0][0] = r02 * r02 * d.z + (d.x * r00 * r00 + d.y * r01 * r01);
    InvInertia[0][1] = r12 * r02 * d.z + (d.x * r10 * r00 + d.y * r11 * r01);
    InvInertia[0][2] = r22 * r02 * d.z + (d.x * r20 * r00 + d.y * r21 * r01);
    InvInertia[1][0] = InvInertia[0][1];
    InvInertia[1][1] = r12 * r12 * d.z + (d.x * r10 * r10 + d.y * r11 * r11);
    InvInertia[1][2] = r22 * r12 * d.z + (d.x * r20 * r10 + d.y * r21 * r11);
    InvInertia[2][0] = InvInertia[0][2];
    InvInertia[2][1] = InvInertia[1][2];
    InvInertia[2][2] = r22 * r22 * d.z + (d.x * r20 * r20 + d.y * r21 * r21);
    SolverIterations = body.SolverIterations;
}

// 82a75e60: the immovable body the static side of a contact uses.
void PxsSolverBody::LoadWorld()
{
    LinearVelocity = {};
    AngularVelocity = {};
    InvMass = 0.0f;
    for (auto& row : InvInertia)
        for (float& value : row)
            value = 0.0f;
    SolverIterations = 1;
    Body = nullptr;
}

// 82a75da8
void PxsSolverBody::Store() const
{
    if (!Body)
        return;
    Body->Velocity.Linear = LinearVelocity;
    Body->Velocity.Angular = AngularVelocity;
    Body->MotionVelocity.Linear = MotionLinearVelocity;
    Body->MotionVelocity.Angular = MotionAngularVelocity;
}
