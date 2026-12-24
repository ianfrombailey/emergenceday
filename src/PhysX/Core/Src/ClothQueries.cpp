// rays, bounds and forces from the outside on a cloth.
#include "Cloth.h"
#include "Scene.h"

#include <algorithm>

static PxcVec3 ToPxc(const NxVec3& v) { return {v.x, v.y, v.z}; }
static NxReal GetDistanceSquared(const NxVec3& a, const NxVec3& b)
{
    const NxVec3 d = a - b;
    return d.x * d.x + (d.z * d.z + d.y * d.y);
}

// 82a39ce8. gives the corner next to the closest hit. a triangle behind the origin counts too, like on the console.
bool Cloth::Raycast(const NxRay& ray, NxVec3& hit, u32& vertex) const
{
    NxReal closest = NX_MAX_REAL;
    bool found = false;
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        const u32* triangle = &Triangles[i * 3];
        const NxVec3& a = Particles[triangle[0]].Position;
        const NxVec3& b = Particles[triangle[1]].Position;
        const NxVec3& c = Particles[triangle[2]].Position;
        PxcVec3 at;
        NxReal time;
        if (!PxcLineTriangle(ToPxc(ray.orig), ToPxc(ray.dir), ToPxc(a), ToPxc(b), ToPxc(c), at, time))
            continue;
        const NxVec3 position(at.x, at.y, at.z);
        const NxReal distance = GetDistanceSquared(position, ray.orig);
        if (distance >= closest)
            continue;
        const NxReal da = GetDistanceSquared(position, a), db = GetDistanceSquared(position, b), dc = GetDistanceSquared(position, c);
        vertex = da < db && da < dc ? triangle[0] : db < dc ? triangle[1] : triangle[2];
        hit = position;
        closest = distance;
        found = true;
    }
    return found;
}

// 82a3c4e0. the list belongs to the cloth.
bool Cloth::OverlapTriangles(const NxBounds3& bounds, u32& count, const u32*& indices)
{
    FoundTriangles.clear();
    for (u32 i = 0; i < TriangleCount; ++i)
    {
        const NxVec3& a = Particles[Triangles[i * 3]].Position;
        const NxVec3& b = Particles[Triangles[i * 3 + 1]].Position;
        const NxVec3& c = Particles[Triangles[i * 3 + 2]].Position;
        const NxVec3 low(std::min({a.x, b.x, c.x}), std::min({a.y, b.y, c.y}), std::min({a.z, b.z, c.z}));
        const NxVec3 high(std::max({a.x, b.x, c.x}), std::max({a.y, b.y, c.y}), std::max({a.z, b.z, c.z}));
        if (!(bounds.min.x > high.x) && !(low.x > bounds.max.x) && !(bounds.min.y > high.y) && !(low.y > bounds.max.y)
            && !(bounds.min.z > high.z) && low.z <= bounds.max.z)
            FoundTriangles.push_back(i);
    }
    indices = FoundTriangles.data();
    count = static_cast<u32>(FoundTriangles.size());
    return count != 0;
}

// 82a3d570. a force is shared by the mass in reach and gets weaker with the distance.
void Cloth::AddForceAtPos(const NxVec3& position, const NxVec3& force, NxReal radius, NxForceMode mode)
{
    if (radius <= 0.0f)
        return;
    const NxReal timeStep = GetScene()->TimeStep;
    const NxReal reach = radius * radius;
    const auto isInReach = [&](const ClothParticle& particle) {
        return !(particle.Flags & CLOTH_ATTACHED) && !(GetDistanceSquared(particle.Position, position) >= reach);
    };
    NxReal mass = 0.0f;
    bool any = false;
    for (const ClothParticle& particle : Particles)
        if (isInReach(particle))
        {
            any = true;
            if (particle.InverseMass != 0.0f)
                mass += 1.0f / particle.InverseMass;
        }
    // without any mass the console takes what is on the stack.
    const NxVec3 acceleration = mass == 0.0f ? NxVec3() : force * (1.0f / mass);
    NxVec3 change;
    switch (static_cast<u32>(mode))
    {
    case NX_FORCE: change = acceleration * timeStep; break;
    case NX_IMPULSE: change = acceleration; break;
    case NX_VELOCITY_CHANGE: change = force; break;
    case NX_ACCELERATION: change = force * timeStep; break;
    default: break;
    }
    for (ClothParticle& particle : Particles)
        if (isInReach(particle))
            particle.Velocity = particle.Velocity + change * (1.0f - GetDistanceSquared(particle.Position, position) / reach);
    if (any)
        WakeUp(WakeUpCounter);
}
