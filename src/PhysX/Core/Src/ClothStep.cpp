// the step of a cloth: predicted positions, velocities and what follows from them.
#include "Cloth.h"
#include "ClothManager.h"
#include "Scene.h"

#include <cmath>

static NxVec3 Cross(const NxVec3& a, const NxVec3& b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

static NxReal Dot(const NxVec3& a, const NxVec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static NxBounds3 EmptyBounds()
{
    return {{NX_MAX_REAL, NX_MAX_REAL, NX_MAX_REAL}, {-NX_MAX_REAL, -NX_MAX_REAL, -NX_MAX_REAL}};
}

static void Include(NxBounds3& bounds, const NxVec3& p)
{
    const auto low = [](NxReal a, NxReal b) { return a - b >= 0.0f ? b : a; };
    const auto high = [](NxReal a, NxReal b) { return a - b >= 0.0f ? a : b; };
    bounds.min = {low(bounds.min.x, p.x), low(bounds.min.y, p.y), low(bounds.min.z, p.z)};
    bounds.max = {high(bounds.max.x, p.x), high(bounds.max.y, p.y), high(bounds.max.z, p.z)};
}

// 82a36b18
void ClothSegment::Shorten(NxReal length)
{
    NxVec3 direction = To - From;
    if (Dot(direction, direction) < length * length)
        return;
    const NxReal size = std::sqrt(Dot(direction, direction));
    if (size != 0.0f)
        direction = direction * (1.0f / size);
    From = To - direction * length;
}

// 82a369f8
void ClothSegment::GetBounds(NxBounds3& bounds) const
{
    bounds = EmptyBounds();
    Include(bounds, From);
    Include(bounds, To);
}

// 82a38300
void Cloth::ClearForces()
{
    for (ClothParticle& particle : Particles)
        particle.Force = {};
}

// 82a3b7d8
void Cloth::Predict(NxReal timeStep)
{
    if (timeStep == 0.0f)
        return;
    NxVec3 acceleration = ExternalAcceleration;
    if (Flags & NX_CLF_GRAVITY)
        acceleration = GetScene()->GetGravity() + acceleration;
    PredictedBounds = EmptyBounds();
    for (ClothParticle& particle : Particles)
    {
        particle.Velocity = particle.Velocity + acceleration * timeStep;
        particle.Flags &= ~CLOTH_SLOW;
        particle.Predicted = particle.Position + particle.Velocity * timeStep;
        Include(PredictedBounds, particle.Predicted);
    }
    ClearForces();
    if (Flags & NX_CLF_PRESSURE)
        SolvePressure();
}

// 82a3b660
void Cloth::AddToHash(ClothHash& hash) const
{
    if ((Flags & NX_CLF_DISABLE_COLLISION) && !(Flags & NX_CLF_SELFCOLLISION))
        return;
    const NxReal length = 1.0f / hash.InverseCellSize;
    const NxVec3 extra(Radius, Radius, Radius);
    for (u32 i = 0; i < Particles.size(); ++i)
    {
        ClothSegment path = GetPath(i);
        path.Shorten(length);
        NxBounds3 bounds;
        path.GetBounds(bounds);
        hash.Add({bounds.min - extra, bounds.max + extra}, {Handle, i});
    }
}

// 82a3e578
void Cloth::FindContacts(const ClothHash& hash)
{
    if (!(Flags & NX_CLF_DISABLE_COLLISION))
        FindShapeContacts();
    Touches.clear();
    if (!(Flags & NX_CLF_DISABLE_COLLISION) || (Flags & NX_CLF_SELFCOLLISION))
        FindTouches(hash);
}

// 82a39458
void Cloth::Iterate(NxReal timeStep)
{
    SolveConstraints();
    SolveAttachments(timeStep);
    if (!(Flags & NX_CLF_DISABLE_COLLISION))
        SolveContacts(timeStep);
    if (!(Flags & NX_CLF_DISABLE_COLLISION) || (Flags & NX_CLF_SELFCOLLISION))
        SolveTouches();
}

// 82a3ff68
void Cloth::FinishStep(NxReal timeStep)
{
    if (Flags & NX_CLF_STATIC)
        return;
    const NxReal inverseTimeStep = 1.0f / timeStep;
    for (ClothParticle& particle : Particles)
    {
        particle.Velocity = (particle.Predicted - particle.Position) * inverseTimeStep;
        particle.Position = particle.Predicted;
        if (Dot(particle.Velocity, particle.Velocity) < SleepVelocity * SleepVelocity)
            particle.Flags |= CLOTH_SLOW;
    }
    if (Flags & NX_CLF_DAMPING)
    {
        if (Flags & NX_CLF_COMDAMPING)
            DampAroundCenter();
        else
            DampEdges();
    }
    ApplyFriction();
    PushShapes(timeStep);
    if (Flags & NX_CLF_TEARABLE)
        Tear();
    ComputeNormals();
    UpdateBounds(timeStep);
}

// 82a37d98
void Cloth::DampEdges()
{
    for (const ClothEdge& edge : Edges)
    {
        ClothParticle& a = Particles[edge.V0];
        ClothParticle& b = Particles[edge.V1];
        if ((a.Flags | b.Flags) & CLOTH_FOLLOWS)
            continue;
        const NxVec3 change = (b.Velocity - a.Velocity) * (Damping * 0.5f);
        a.Velocity = a.Velocity + change;
        b.Velocity = b.Velocity - change;
    }
}

// 82a37ed0. only what differs from the motion of a rigid body is damped. a particle without inverse mass breaks it.
void Cloth::DampAroundCenter()
{
    NxVec3 center, velocity;
    NxReal mass = 0.0f;
    for (const ClothParticle& particle : Particles)
    {
        const NxReal m = particle.InverseMass == 0.0f ? 1.0f : 1.0f / particle.InverseMass;
        center = center + particle.Position * m;
        velocity = velocity + particle.Velocity * m;
        mass += m;
    }
    center = center * (1.0f / mass);
    velocity = velocity * (1.0f / mass);

    NxVec3 momentum;
    NxReal xx = 0.0f, yy = 0.0f, zz = 0.0f, xy = 0.0f, xz = 0.0f, yz = 0.0f;
    for (const ClothParticle& particle : Particles)
    {
        const NxReal m = 1.0f / particle.InverseMass;
        const NxVec3 r = particle.Position - center;
        momentum = momentum + Cross(r, particle.Velocity) * m;
        xx += (r.y * r.y + r.z * r.z) * m;
        yy += (r.x * r.x + r.z * r.z) * m;
        zz += (r.x * r.x + r.y * r.y) * m;
        xy -= r.x * r.y * m;
        xz -= r.x * r.z * m;
        yz -= r.y * r.z * m;
    }
    const NxReal cx = yy * zz - yz * yz, cy = xz * yz - xy * zz, cz = xy * yz - xz * yy;
    const NxReal cyz = xy * xz - xx * yz;
    const NxReal determinant = xx * cx + xy * cy + xz * cz;
    NxVec3 spin = momentum;
    if (determinant != 0.0f)
        spin = NxVec3(cx * momentum.x + cy * momentum.y + cz * momentum.z,
                      cy * momentum.x + (xx * zz - xz * xz) * momentum.y + cyz * momentum.z,
                      cz * momentum.x + cyz * momentum.y + (xx * yy - xy * xy) * momentum.z) * (1.0f / determinant);
    for (ClothParticle& particle : Particles)
    {
        const NxVec3 rigid = Cross(spin, particle.Position - center) + velocity;
        particle.Velocity = (particle.Velocity - rigid) * (1.0f - Damping) + rigid;
    }
}

// 82a394e0
void Cloth::ComputeNormals()
{
    for (ClothParticle& particle : Particles)
        particle.Normal = {};
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        // a triangle that is there twice counts once.
        if (!TriangleMap.empty() && TriangleMap[i] != i)
            continue;
        ClothParticle& a = Particles[Triangles[i * 3]];
        ClothParticle& b = Particles[Triangles[i * 3 + 1]];
        ClothParticle& c = Particles[Triangles[i * 3 + 2]];
        const NxVec3 n = Cross(b.Position - a.Position, c.Position - a.Position);
        a.Normal = a.Normal + n;
        b.Normal = b.Normal + n;
        c.Normal = c.Normal + n;
    }
    for (ClothParticle& particle : Particles)
    {
        const NxReal size = std::sqrt(Dot(particle.Normal, particle.Normal));
        if (size != 0.0f)
            particle.Normal = particle.Normal * (1.0f / size);
    }
}

// 82a39768
void Cloth::UpdateBounds(NxReal timeStep)
{
    NxVec3 acceleration = ExternalAcceleration;
    if (Flags & NX_CLF_GRAVITY)
        acceleration = GetScene()->GetGravity() + acceleration;
    Bounds = EmptyBounds();
    PredictedBounds = EmptyBounds();
    for (const ClothParticle& particle : Particles)
    {
        Include(Bounds, particle.Position);
        Include(PredictedBounds, particle.Position + (particle.Velocity + acceleration * timeStep) * timeStep);
    }
}
