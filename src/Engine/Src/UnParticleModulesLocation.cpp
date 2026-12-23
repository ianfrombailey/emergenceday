// particle modules: where particles start and where they are moved to.
#include "UnParticle.h"

static UBOOL UsesLocalSpace(FEmitterInstance* owner)
{
    return owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
}
static FVector TransformPoint(const FMatrix& m, const FVector& v)
{
    return TransformNormal(m, v) + MakeVector(m.WPlane.X, m.WPlane.Y, m.WPlane.Z);
}

// 824d24e0
void UParticleModuleLocation::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const UBOOL localSpace = UsesLocalSpace(owner);
    const FVector start = GetValue(StartLocation, owner->EmitterTime, owner->Component);
    particle.Location = particle.Location + (localSpace ? start : TransformNormal(owner->Component->LocalToWorld, start));
}
// 824d2670
void UParticleModuleLocation::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleLocation* low = Cast<UParticleModuleLocation>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    FVector start = GetValue(StartLocation, owner->EmitterTime, owner->Component);
    FVector lowStart = GetValue(low->StartLocation, owner->EmitterTime, owner->Component);
    if (!UsesLocalSpace(owner)) {
        start = TransformNormal(owner->Component->LocalToWorld, start);
        lowStart = TransformNormal(owner->Component->LocalToWorld, lowStart);
    }
    particle.Location = particle.Location + start * multiplier + lowStart * (1.f - multiplier);
}

// the direct location at the particle's time, in the space of the particles
static FVector GetDirectLocation(const UParticleModuleLocationDirect& module, FEmitterInstance* owner, FLOAT time, UBOOL localSpace)
{
    const FVector location = GetValue(module.Location, time, owner->Component);
    return localSpace ? location : TransformPoint(owner->Component->LocalToWorld, location);
}
static FVector& GetOffset(FBaseParticle& particle, INT offset)
{
    return *reinterpret_cast<FVector*>(reinterpret_cast<BYTE*>(&particle) + offset);
}
// 824d97d0: the particle keeps its offset
DWORD UParticleModuleLocationDirect::RequiredBytes(FEmitterInstance*) { return sizeof(FVector); }

// 824d2b58
void UParticleModuleLocationDirect::Spawn(FEmitterInstance* owner, INT offset, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    particle.Location = GetDirectLocation(*this, owner, particle.RelativeTime, UsesLocalSpace(owner));
    FVector& locationOffset = GetOffset(particle, offset);
    locationOffset = GetValue(LocationOffset, owner->EmitterTime, owner->Component);
    particle.Location = locationOffset + particle.Location;
}
// 824d2f60
void UParticleModuleLocationDirect::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleLocationDirect* low = Cast<UParticleModuleLocationDirect>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    const UBOOL localSpace = UsesLocalSpace(owner);
    const FVector location = GetDirectLocation(*this, owner, particle.RelativeTime, localSpace);
    const FVector lowLocation = GetDirectLocation(*low, owner, particle.RelativeTime, localSpace);
    particle.Location = BlendLOD(location, lowLocation, multiplier);
    FVector& locationOffset = GetOffset(particle, offset);
    locationOffset = BlendedValue(LocationOffset, low->LocationOffset, owner->EmitterTime, owner->Component, multiplier);
    particle.Location = locationOffset + particle.Location;
}
// the part scale of the way is left to the velocity, the rest is made at once
static void MoveTo(FBaseParticle& particle, const FVector& target, FLOAT scale, FLOAT deltaTime)
{
    const FVector way = target - particle.Location;
    particle.Velocity = way * scale * (1.f / deltaTime);
    particle.Location = way * (1.f - scale) + particle.Location;
}
// 824d2d00
void UParticleModuleLocationDirect::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FVector location = GetDirectLocation(*this, owner, particle.RelativeTime, UsesLocalSpace(owner));
        const FVector scale = GetValue(ScaleFactor, particle.RelativeTime, owner->Component);
        MoveTo(particle, GetOffset(particle, offset) + location, scale.X, deltaTime);
    });
}
// 824d3328
void UParticleModuleLocationDirect::UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower,
                                              FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleLocationDirect* low = Cast<UParticleModuleLocationDirect>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const UBOOL localSpace = UsesLocalSpace(owner);
        const FVector location = GetDirectLocation(*this, owner, particle.RelativeTime, localSpace);
        const FVector lowLocation = GetDirectLocation(*low, owner, particle.RelativeTime, localSpace);
        const FVector scale = BlendedValue(ScaleFactor, low->ScaleFactor, particle.RelativeTime, owner->Component, multiplier);
        MoveTo(particle, GetOffset(particle, offset) + BlendLOD(location, lowLocation, multiplier), scale.X, deltaTime);
    });
}
