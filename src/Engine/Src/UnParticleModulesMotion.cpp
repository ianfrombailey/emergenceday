// particle modules: color, acceleration and velocity.
#include "UnParticle.h"
#include "EngineEnums.h"
#include "UnLinker.h"
#include "UnMisc.h"

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

// ---- color

static FLinearColor MakeLinearColor(const FVector& color, FLOAT alpha)
{
    FLinearColor out;
    out.R = color.X;
    out.G = color.Y;
    out.B = color.Z;
    out.A = alpha;
    return out;
}

// 824e2cc0: colors were from 0 to 256
void UParticleModuleColor::PostLoad()
{
    Super::PostLoad();
    if (Linker && GetLinkerVersion() < 0xf6) {
        ScaleColorDistribution(StartColor.Distribution);
        ScaleColorDistribution(StartAlpha.Distribution);
        MarkPackageDirty();
    }
}
// 824e2cc0
void UParticleModuleColorOverLife::PostLoad()
{
    Super::PostLoad();
    if (Linker && GetLinkerVersion() < 0xf6) {
        ScaleColorDistribution(ColorOverLife.Distribution);
        ScaleColorDistribution(AlphaOverLife.Distribution);
        MarkPackageDirty();
    }
}
// 824e2d40
void UParticleModuleColor::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("bClampAlpha"))) {
        UObject* system = Outer;
        if (UParticleLODLevel* level = Cast<UParticleLODLevel>(system))
            system = Cast<UParticleEmitter>(level->Outer)->Outer;
        static_cast<UParticleSystem*>(system)->UpdateColorModuleClampAlpha(this);
    }
    Super::PostEditChange(property);
}
// 824e3098
void UParticleModuleColor::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector color = GetValue(StartColor, owner->EmitterTime, owner->Component);
    particle.Color = particle.BaseColor = MakeLinearColor(color, GetValue(StartAlpha, owner->EmitterTime, owner->Component));
}
// 824e3168
void UParticleModuleColor::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleColor* low = Cast<UParticleModuleColor>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector color = BlendedValue(StartColor, low->StartColor, owner->EmitterTime, owner->Component, multiplier);
    const FLOAT alpha = BlendedValue(StartAlpha, low->StartAlpha, owner->EmitterTime, owner->Component, multiplier);
    particle.Color = particle.BaseColor = MakeLinearColor(color, alpha);
}

static FLOAT ColorChannel(BYTE value)
{
    const FLOAT f = value * 0.003907776f;
    return f < 0.f ? 0.f : f < 1.f ? f : 1.f;
}
// 824e3308
void UParticleModuleColorByParameter::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const TArray<FParticleSysParam>& parameters = owner->Component->InstanceParameters;
    INT i = 0;
    while (i < parameters.Num() && parameters(i).Name != ColorParam)
        i++;
    if (i < parameters.Num()) {
        const FColor& color = parameters(i).Color;
        particle.Color.R = ColorChannel(color.R);
        particle.Color.G = ColorChannel(color.G);
        particle.Color.B = ColorChannel(color.B);
        particle.Color.A = ColorChannel(color.A);
    } else
        particle.Color = MakeLinearColor(DefaultColor);
    particle.BaseColor = particle.Color;
}
// 824d3a18, one function for all the modules whose lower level does not matter
void UParticleModuleColorByParameter::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule*, FLOAT)
{
    Spawn(owner, offset, spawnTime);
}
// 824e3510: gives the component the parameter so that the level designer finds it
void UParticleModuleColorByParameter::AutoPopulateInstanceProperties(UParticleSystemComponent* component)
{
    for (INT i = 0; i < component->InstanceParameters.Num(); i++)
        if (component->InstanceParameters(i).Name == ColorParam)
            return;
    FParticleSysParam& parameter = component->InstanceParameters(component->InstanceParameters.AddZeroed());
    parameter.Name = ColorParam;
    parameter.ParamType = PSPT_Color;
    parameter.Actor = nullptr;
}

// 824e3650
void UParticleModuleColorOverLife::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector color = GetValue(ColorOverLife, particle.RelativeTime, owner->Component);
    particle.Color = particle.BaseColor = MakeLinearColor(color, GetValue(AlphaOverLife, particle.RelativeTime, owner->Component));
}
// 824e3720
void UParticleModuleColorOverLife::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FVector color = GetValue(ColorOverLife, particle.RelativeTime, owner->Component);
        particle.Color = MakeLinearColor(color, GetValue(AlphaOverLife, particle.RelativeTime, owner->Component));
    });
}
static FLinearColor BlendedColor(const UParticleModuleColorOverLife& module, const UParticleModuleColorOverLife& low, FLOAT time,
                                 UObject* data, FLOAT multiplier)
{
    const FVector color = BlendedValue(module.ColorOverLife, low.ColorOverLife, time, data, multiplier);
    return MakeLinearColor(color, BlendedValue(module.AlphaOverLife, low.AlphaOverLife, time, data, multiplier));
}
// 824e3830
void UParticleModuleColorOverLife::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleColorOverLife* low = Cast<UParticleModuleColorOverLife>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    particle.Color = particle.BaseColor = BlendedColor(*this, *low, particle.RelativeTime, owner->Component, multiplier);
}
// 824e39a0
void UParticleModuleColorOverLife::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleColorOverLife* low = Cast<UParticleModuleColorOverLife>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        particle.Color = BlendedColor(*this, *low, particle.RelativeTime, owner->Component, multiplier);
    });
}

static void ScaleColor(FBaseParticle& particle, const FVector& color, FLOAT alpha)
{
    particle.Color.R *= color.X;
    particle.Color.G *= color.Y;
    particle.Color.B *= color.Z;
    particle.Color.A *= alpha;
}
// 824e3b80
void UParticleModuleColorScaleOverLife::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const FLOAT time = bEmitterTime ? owner->EmitterTime : particle.RelativeTime;
    const FVector color = GetValue(ColorScaleOverLife, time, owner->Component);
    ScaleColor(particle, color, GetValue(AlphaScaleOverLife, time, owner->Component));
}
// 824e3c60
void UParticleModuleColorScaleOverLife::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FLOAT time = bEmitterTime ? owner->EmitterTime : particle.RelativeTime;
        const FVector color = GetValue(ColorScaleOverLife, time, owner->Component);
        ScaleColor(particle, color, GetValue(AlphaScaleOverLife, time, owner->Component));
    });
}
static void ScaleColorBlended(const UParticleModuleColorScaleOverLife& module, const UParticleModuleColorScaleOverLife& low,
                              FEmitterInstance* owner, FBaseParticle& particle, FLOAT multiplier)
{
    const FLOAT time = module.bEmitterTime ? owner->EmitterTime : particle.RelativeTime;
    const FVector color = BlendedValue(module.ColorScaleOverLife, low.ColorScaleOverLife, time, owner->Component, multiplier);
    ScaleColor(particle, color, BlendedValue(module.AlphaScaleOverLife, low.AlphaScaleOverLife, time, owner->Component, multiplier));
}
// 824e3e00
void UParticleModuleColorScaleOverLife::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    ScaleColorBlended(*this, *Cast<UParticleModuleColorScaleOverLife>(lower), owner, *owner->GetNewParticle(), multiplier);
}
// 824e4030: blends the module with itself, the lower one is not used
void UParticleModuleColorScaleOverLife::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    ForEachParticle(owner, [&](FBaseParticle& particle) { ScaleColorBlended(*this, *this, owner, particle, multiplier); });
}

// ---- acceleration

static void AddVelocity(FBaseParticle& particle, const FVector& velocity)
{
    particle.Velocity = particle.Velocity + velocity;
    particle.BaseVelocity = particle.BaseVelocity + velocity;
}

// 824d97d0: the particle keeps its acceleration
DWORD UParticleModuleAcceleration::RequiredBytes(FEmitterInstance*) { return sizeof(FVector); }

static FVector& GetAcceleration(FBaseParticle& particle, INT offset)
{
    return *reinterpret_cast<FVector*>(reinterpret_cast<BYTE*>(&particle) + offset);
}
// 824d9328
void UParticleModuleAcceleration::Spawn(FEmitterInstance* owner, INT offset, FLOAT spawnTime)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    FVector& acceleration = GetAcceleration(particle, offset);
    acceleration = GetValue(Acceleration, owner->EmitterTime, owner->Component);
    AddVelocity(particle, acceleration * spawnTime);
}
// 824d9438
void UParticleModuleAcceleration::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) { AddVelocity(particle, GetAcceleration(particle, offset) * deltaTime); });
}
// 824d97d8
void UParticleModuleAcceleration::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT spawnTime, UParticleModule* lower,
                                           FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleAcceleration* low = Cast<UParticleModuleAcceleration>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    FVector& acceleration = GetAcceleration(particle, offset);
    acceleration = BlendedValue(Acceleration, low->Acceleration, owner->EmitterTime, owner->Component, multiplier);
    AddVelocity(particle, acceleration * spawnTime);
}
// 824d3cd0, one function for all the modules whose lower level does not matter
void UParticleModuleAcceleration::UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule*, FLOAT)
{
    Update(owner, offset, deltaTime);
}

// 824d99e0
void UParticleModuleAccelerationOverLifetime::Update(FEmitterInstance* owner, INT, FLOAT deltaTime)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        AddVelocity(particle, GetValue(AccelOverLife, particle.RelativeTime, owner->Component) * deltaTime);
    });
}
// 824d9af0
void UParticleModuleAccelerationOverLifetime::UpdateLOD(FEmitterInstance* owner, INT, FLOAT deltaTime, UParticleModule* lower,
                                                        FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleAccelerationOverLifetime* low = Cast<UParticleModuleAccelerationOverLifetime>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        AddVelocity(particle,
                    BlendedValue(AccelOverLife, low->AccelOverLife, particle.RelativeTime, owner->Component, multiplier) * deltaTime);
    });
}

// ---- velocity

// a start velocity in the space of the particles, and the direction that points away from the emitter
static FVector StartVelocityToWorld(FEmitterInstance* owner, const FBaseParticle& particle, const FVector& velocity, FVector& fromOrigin)
{
    if (owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace) {
        fromOrigin = SafeNormal(particle.Location);
        return velocity;
    }
    fromOrigin = SafeNormal(particle.Location - owner->Location);
    return TransformNormal(owner->Component->LocalToWorld, velocity);
}
// 824e1c70
void UParticleModuleVelocity::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector velocity = GetValue(StartVelocity, owner->EmitterTime, owner->Component);
    FVector fromOrigin;
    const FVector start = StartVelocityToWorld(owner, particle, velocity, fromOrigin);
    AddVelocity(particle, fromOrigin * GetValue(StartVelocityRadial, owner->EmitterTime, owner->Component) + start);
}
// 824e1fb8
void UParticleModuleVelocity::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleVelocity* low = Cast<UParticleModuleVelocity>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    const FVector velocity = BlendedValue(StartVelocity, low->StartVelocity, owner->EmitterTime, owner->Component, multiplier);
    FVector fromOrigin;
    const FVector start = StartVelocityToWorld(owner, particle, velocity, fromOrigin);
    const FLOAT radial = BlendedValue(StartVelocityRadial, low->StartVelocityRadial, owner->EmitterTime, owner->Component, multiplier);
    AddVelocity(particle, fromOrigin * radial + start);
}

static FVector GetParentVelocity(FEmitterInstance* owner)
{
    const UParticleSystemComponent* component = owner->Component;
    if (owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace)
        return InverseTransformNormal(component->LocalToWorld, component->PartSysVelocity);
    return component->PartSysVelocity;
}
// 824e2368
void UParticleModuleVelocityInheritParent::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    const FVector velocity = GetParentVelocity(owner);
    AddVelocity(*owner->GetNewParticle(), GetValue(Scale, owner->EmitterTime, owner->Component) * velocity);
}
// 824e24e8
void UParticleModuleVelocityInheritParent::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    const UParticleModuleVelocityInheritParent* low = Cast<UParticleModuleVelocityInheritParent>(lower);
    const FVector velocity = GetParentVelocity(owner);
    AddVelocity(*owner->GetNewParticle(), BlendedValue(Scale, low->Scale, owner->EmitterTime, owner->Component, multiplier) * velocity);
}

// 824e2718
void UParticleModuleVelocityOverLifetime::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    if (Absolute) {
        FBaseParticle& particle = *owner->GetNewParticle();
        particle.Velocity = particle.BaseVelocity = GetValue(VelOverLife, particle.RelativeTime, owner->Component);
    }
}
// 824e2970
void UParticleModuleVelocityOverLifetime::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleVelocityOverLifetime* low = Cast<UParticleModuleVelocityOverLifetime>(lower);
    if (Absolute) {
        FBaseParticle& particle = *owner->GetNewParticle();
        particle.Velocity = particle.BaseVelocity =
            BlendedValue(VelOverLife, low->VelOverLife, particle.RelativeTime, owner->Component, multiplier);
    }
}
static void ApplyVelocity(const UParticleModuleVelocityOverLifetime& module, UBOOL localSpace, const FEmitterInstance* owner,
                          FBaseParticle& particle, const FVector& velocity)
{
    if (!module.Absolute)
        particle.Velocity = particle.Velocity * velocity;
    else
        particle.Velocity = localSpace ? velocity : TransformNormal(owner->Component->LocalToWorld, velocity);
}
// 824e27c0
void UParticleModuleVelocityOverLifetime::Update(FEmitterInstance* owner, INT, FLOAT)
{
    const UBOOL localSpace = owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ApplyVelocity(*this, localSpace, owner, particle, GetValue(VelOverLife, particle.RelativeTime, owner->Component));
    });
}
// 824e2a90: blends the module with itself, the lower one is not used
void UParticleModuleVelocityOverLifetime::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT multiplier)
{
    const UBOOL localSpace = owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ApplyVelocity(*this, localSpace, owner, particle,
                      BlendedValue(VelOverLife, VelOverLife, particle.RelativeTime, owner->Component, multiplier));
    });
}
