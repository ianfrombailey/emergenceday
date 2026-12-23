// particle modules: starting where the particles of another emitter are.
#include "UnParticle.h"
#include "EngineEnums.h"

// 824d3a10: the index of the last source particle, for the sequential selection
DWORD UParticleModuleLocationEmitter::RequiredBytesPerInstance(FEmitterInstance*) { return sizeof(INT); }

// 824d3700: takes the place of a particle of the other emitter, and shares of its velocity and rotation rate. one that has not moved from
// zero yet stands at the source's component.
void UParticleModuleLocationEmitter::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    if (EmitterName == NAME_None)
        return;
    FEmitterInstance* const source = FindEmitterInstance(owner->Component, EmitterName);
    if (!source)
        return;
    FBaseParticle& particle = *owner->GetNewParticle();
    INT index = 0;
    if (SelectionMethod == ELESM_Random) {
        index = static_cast<INT>(DistributionRand() * static_cast<FLOAT>(source->ActiveParticles));
        if (index >= source->ActiveParticles)
            index = source->ActiveParticles - 1;
    } else if (SelectionMethod == ELESM_Sequential) {
        if (INT* last = reinterpret_cast<INT*>(owner->GetModuleInstanceData(this))) {
            index = ++*last;
            if (index >= source->ActiveParticles)
                index = *last = 0;
        }
    }
    const FBaseParticle* from = source->GetLiveParticle(index);
    if (!from)
        return;
    const UBOOL fresh = from->RelativeTime == 0.f && from->Location == FVector{};
    particle.Location = fresh ? GetOrigin(source->Component) : from->Location;
    if (InheritSourceVelocity) {
        const FVector velocity = from->Velocity * InheritSourceVelocityScale;
        particle.BaseVelocity = particle.BaseVelocity + velocity;
        particle.Velocity = particle.Velocity + velocity;
    }
    if (bInheritSourceRotation)
        particle.Rotation = from->Rotation * InheritSourceRotationScale + particle.Rotation;
}

static void CopyMotion(FBaseParticle& particle, const FBaseParticle& from)
{
    particle.Location = from.Location;
    particle.OldLocation = from.OldLocation;
    particle.Velocity = from.Velocity;
    particle.RelativeTime = from.RelativeTime;
}

// 824d3a28: every particle follows the one of the same index
void UParticleModuleLocationEmitterDirect::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    if (EmitterName == NAME_None)
        return;
    FEmitterInstance* const source = FindEmitterInstance(owner->Component, EmitterName);
    if (!source)
        return;
    if (const FBaseParticle* from = source->GetLiveParticle(owner->ActiveParticles))
        CopyMotion(*owner->GetNewParticle(), *from);
}
// 824d3b70
void UParticleModuleLocationEmitterDirect::Update(FEmitterInstance* owner, INT, FLOAT)
{
    if (EmitterName == NAME_None)
        return;
    FEmitterInstance* const source = FindEmitterInstance(owner->Component, EmitterName);
    if (!source)
        return;
    for (INT i = owner->ActiveParticles - 1; i >= 0; i--) {
        FBaseParticle& particle = *owner->GetParticle(i);
        if (particle.Flags & PARTICLE_Frozen)
            continue;
        if (const FBaseParticle* from = source->GetLiveParticle(i))
            CopyMotion(particle, *from);
    }
}
