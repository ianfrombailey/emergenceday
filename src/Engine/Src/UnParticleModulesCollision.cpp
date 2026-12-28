// particle modules: collision with the world.
#include "UnParticle.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnNavigation.h"
#include "UnWorld.h"
#include <cmath>

struct FParticleCollisionPayload {
    FVector DampingFactor;
    FVector DampingFactorRotation;
    INT MaxCollisions; // how many are left
};

static FParticleCollisionPayload& GetPayload(FBaseParticle& particle, INT offset)
{
    return *reinterpret_cast<FParticleCollisionPayload*>(reinterpret_cast<BYTE*>(&particle) + offset);
}
static FVector TransformPoint(const FMatrix& m, const FVector& v)
{
    return TransformNormal(m, v) + MakeVector(m.WPlane.X, m.WPlane.Y, m.WPlane.Z);
}
// v thrown back by a surface
static FVector Mirrored(const FVector& v, const FVector& normal) { return v - normal * (2.f * Dot(v, normal)); }

// 824e6108
DWORD UParticleModuleCollision::RequiredBytes(FEmitterInstance*) { return sizeof(FParticleCollisionPayload); }

// 824e6110
void UParticleModuleCollision::Spawn(FEmitterInstance* owner, INT offset, FLOAT)
{
    FParticleCollisionPayload& payload = GetPayload(*owner->GetNewParticle(), offset);
    payload.DampingFactor = GetValue(DampingFactor, owner->EmitterTime, owner->Component);
    payload.DampingFactorRotation = GetValue(DampingFactorRotation, owner->EmitterTime, owner->Component);
    payload.MaxCollisions = static_cast<INT>(GetValue(MaxCollisions, owner->EmitterTime, owner->Component));
}
// 824e6fb8
void UParticleModuleCollision::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    const UParticleModuleCollision* low = Cast<UParticleModuleCollision>(lower);
    const FLOAT time = owner->EmitterTime;
    UObject* const data = owner->Component;
    FParticleCollisionPayload& payload = GetPayload(*owner->GetNewParticle(), offset);
    payload.DampingFactor = BlendedValue(DampingFactor, low->DampingFactor, time, data, multiplier);
    payload.DampingFactorRotation = BlendedValue(DampingFactorRotation, low->DampingFactorRotation, time, data, multiplier);
    payload.MaxCollisions = static_cast<INT>(BlendedValue(MaxCollisions, low->MaxCollisions, time, data, multiplier));
}

// if the hit uses up one of the particle's collisions
static bool CountsAsCollision(const UParticleModuleCollision& module, const FCheckResult& hit)
{
    if (module.bPawnsDoNotDecrementCount && Cast<APawn>(hit.Actor))
        return false;
    if (module.bOnlyVerticalNormalsDecrementCount) {
        const FVector& n = hit.Normal;
        const bool nearlyZero = std::fabs(n.X) < 0.0001f && std::fabs(n.Y) < 0.0001f && std::fabs(n.Z) < 0.0001f;
        return nearlyZero || !(std::fabs(n.Z) + module.VerticalFudgeFactor < 1.f);
    }
    return true;
}

// 824e61e0: moves the particle back from what it hits in this tick, and does what the option says when it has no collision left
void UParticleModuleCollision::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    UParticleSystemComponent* const component = owner->Component;
    if (!component->Owner && GIsGame)
        return;
    const FParticleMeshEmitterInstance* const meshOwner = CastEmitterInstance<FParticleMeshEmitterInstance>(owner);
    const UBOOL localSpace = owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
    const FMatrix& toWorld = component->LocalToWorld;
    const FMatrix& toLocal = component->WorldToLocal;

    for (INT i = owner->ActiveParticles - 1; i >= 0; i--) {
        const WORD current = owner->ParticleIndices[i];
        FBaseParticle& particle = *owner->GetParticle(i);
        if (particle.Flags & (PARTICLE_Frozen | PARTICLE_IgnoreCollisions))
            continue;
        FParticleCollisionPayload& payload = GetPayload(particle, offset);

        FVector start = particle.OldLocation;
        FVector end = particle.Location + particle.Velocity * deltaTime;
        if (localSpace) {
            start = TransformPoint(toWorld, start);
            end = TransformPoint(toWorld, end);
        }
        const FVector direction = SafeNormal(end - start);
        const FLOAT size = std::sqrt(Dot(particle.Size, particle.Size));

        FCheckResult hit;
        const FVector traceEnd = direction * size * (1.f / 3.5f) + end;
        if (component->SingleLineCheck(hit, component->Owner, traceEnd, start, 0x20ff, FVector{}))
            continue;

        if (payload.MaxCollisions > 0) {
            const bool counts = CountsAsCollision(*this, hit);

            const FVector oldVelocity = localSpace ? TransformNormal(toWorld, particle.Velocity) : particle.Velocity;
            const FVector base = localSpace ? TransformNormal(toWorld, particle.BaseVelocity) : particle.BaseVelocity;
            const FVector newBase = Mirrored(base, hit.Normal) * payload.DampingFactor;
            particle.BaseVelocity = localSpace ? TransformNormal(toLocal, newBase) : newBase;

            particle.BaseRotationRate *= payload.DampingFactorRotation.X;
            if (meshOwner && meshOwner->MeshRotationActive) {
                FVector& rate = meshOwner->GetRotation(&particle)->RotationRateBase;
                rate = rate * payload.DampingFactorRotation;
            }

            // the velocity of this tick is made here, the rest of the way goes along the mirrored direction
            particle.Velocity = FVector{};
            const FVector way = end - start;
            const FVector newVelocity = Mirrored(direction, hit.Normal) * std::sqrt(Dot(way, way)) * payload.DampingFactor;
            const FVector rest = newVelocity * (1.f - hit.Time);
            particle.Location = localSpace ? TransformPoint(toLocal, end + rest) : particle.Location + rest;

            if (bApplyPhysics && hit.Component) {
                const FLOAT mass = GetValue(ParticleMass, particle.RelativeTime, component);
                if (NxActor* const body = hit.Component->GetNxActor(hit.BoneName))
                    AddImpulseToInstance((newVelocity - oldVelocity) * -mass, hit.Location, 0, body);
            }
            if (counts)
                payload.MaxCollisions--;
            continue;
        }

        switch (CollisionCompletionOption) {
        case EPCC_Kill:
            owner->ParticleIndices[i] = owner->ParticleIndices[owner->ActiveParticles - 1];
            owner->ParticleIndices[owner->ActiveParticles - 1] = current;
            owner->ActiveParticles--;
            break;
        case EPCC_Freeze: particle.Flags |= PARTICLE_Frozen; break;
        case EPCC_HaltCollisions: particle.Flags |= PARTICLE_IgnoreCollisions; break;
        case EPCC_FreezeTranslation: particle.Flags |= PARTICLE_FreezeTranslation; break;
        case EPCC_FreezeRotation: particle.Flags |= PARTICLE_FreezeRotation; break;
        case EPCC_FreezeMovement: particle.Flags |= PARTICLE_FreezeTranslation | PARTICLE_FreezeRotation; break;
        }
    }
}
