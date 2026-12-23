// particle modules: size, rotation, rotation rate and lifetime.
#include "UnParticle.h"
#include "UnClass.h"

// 824497d8: the last level whose setting the component's level has reached
UParticleLODLevel* UParticleEmitter::GetCurrentLODLevel(FEmitterInstance* instance)
{
    if (GIsGame)
        return instance->CurrentLODLevel;
    UParticleLODLevel* level = nullptr;
    const INT wanted = instance->Component->LODLevel;
    for (INT i = 0; i < LODLevels.Num() - 1; i++) {
        level = LODLevels(i);
        if (level->LevelSetting <= wanted && wanted < LODLevels(i + 1)->LevelSetting)
            break;
        level = LODLevels(i + 1);
    }
    instance->CurrentLODLevel = level;
    instance->CurrentLODLevelIndex = level->Level;
    instance->EmitterDuration = instance->EmitterDurations(level->Level);
    return level;
}

// ---- size

static void AddSize(FBaseParticle& particle, const FVector& size)
{
    particle.Size = particle.Size + size;
    particle.BaseSize = particle.BaseSize + size;
}

// 824d6ff8
void UParticleModuleSize::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    AddSize(*owner->GetNewParticle(), GetValue(StartSize, owner->EmitterTime, owner->Component));
}
// 824d70c0
void UParticleModuleSize::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleSize* low = Cast<UParticleModuleSize>(lower);
    AddSize(*owner->GetNewParticle(), BlendedValue(StartSize, low->StartSize, owner->EmitterTime, owner->Component, multiplier));
}

template<class Module>
static void ScaleSize(const Module& module, FBaseParticle& particle, const FVector& scale)
{
    if (module.MultiplyX)
        particle.Size.X *= scale.X;
    if (module.MultiplyY)
        particle.Size.Y *= scale.Y;
    if (module.MultiplyZ)
        particle.Size.Z *= scale.Z;
}

// 824d7728
void UParticleModuleSizeMultiplyLife::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    ScaleSize(*this, particle, GetValue(LifeMultiplier, particle.RelativeTime, owner->Component));
}
// 824d77f8
void UParticleModuleSizeMultiplyLife::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ScaleSize(*this, particle, GetValue(LifeMultiplier, particle.RelativeTime, owner->Component));
    });
}
// 824d78e0
void UParticleModuleSizeMultiplyLife::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleSizeMultiplyLife* low = Cast<UParticleModuleSizeMultiplyLife>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    ScaleSize(*this, particle, BlendedValue(LifeMultiplier, low->LifeMultiplier, particle.RelativeTime, owner->Component, multiplier));
}
// 824d7a10
void UParticleModuleSizeMultiplyLife::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleSizeMultiplyLife* low = Cast<UParticleModuleSizeMultiplyLife>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ScaleSize(*this, particle, BlendedValue(LifeMultiplier, low->LifeMultiplier, particle.RelativeTime, owner->Component, multiplier));
    });
}

static FLOAT GetSpeed(const FBaseParticle& particle) { return std::sqrt(Dot(particle.Velocity, particle.Velocity)); }

// 824d71e8
void UParticleModuleSizeMultiplyVelocity::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    ScaleSize(*this, particle, GetValue(VelocityMultiplier, particle.RelativeTime, owner->Component) * GetSpeed(particle));
}
// 824d72e8
void UParticleModuleSizeMultiplyVelocity::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ScaleSize(*this, particle, GetValue(VelocityMultiplier, particle.RelativeTime, owner->Component) * GetSpeed(particle));
    });
}
// 824d7400
void UParticleModuleSizeMultiplyVelocity::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleSizeMultiplyVelocity* low = Cast<UParticleModuleSizeMultiplyVelocity>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    ScaleSize(*this, particle,
              BlendedValue(VelocityMultiplier, low->VelocityMultiplier, particle.RelativeTime, owner->Component, multiplier) * GetSpeed(particle));
}
// 824d7558
void UParticleModuleSizeMultiplyVelocity::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleSizeMultiplyVelocity* low = Cast<UParticleModuleSizeMultiplyVelocity>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ScaleSize(*this, particle,
                  BlendedValue(VelocityMultiplier, low->VelocityMultiplier, particle.RelativeTime, owner->Component, multiplier) *
                      GetSpeed(particle));
    });
}

// 824d7b78: the enable flags are never looked at
void UParticleModuleSizeScale::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        particle.Size = particle.BaseSize * GetValue(SizeScale, particle.RelativeTime, owner->Component);
    });
}
// 824d7c48: blends the module with itself, the lower one is not used
void UParticleModuleSizeScale::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule*, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        particle.Size = particle.BaseSize * BlendedValue(SizeScale, SizeScale, particle.RelativeTime, owner->Component, multiplier);
    });
}

// ---- lifetime

static void SetLifetime(FBaseParticle& particle, FLOAT lifetime, FLOAT spawnTime)
{
    if (particle.OneOverMaxLifetime > 0.f)
        particle.OneOverMaxLifetime = 1.f / (1.f / particle.OneOverMaxLifetime + lifetime);
    else
        particle.OneOverMaxLifetime = lifetime > 0.f ? 1.f / lifetime : 0.f;
    particle.RelativeTime = particle.OneOverMaxLifetime * spawnTime;
}

// 824e43b0
void UParticleModuleLifetime::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    SetLifetime(*owner->GetNewParticle(), GetValue(Lifetime, owner->EmitterTime, owner->Component), spawnTime);
}
// 824e4460
void UParticleModuleLifetime::SpawnLOD(FEmitterInstance* owner, INT, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleLifetime* low = Cast<UParticleModuleLifetime>(lower);
    SetLifetime(*owner->GetNewParticle(), BlendedValue(Lifetime, low->Lifetime, owner->EmitterTime, owner->Component, multiplier), spawnTime);
}
// 824e4550
FLOAT UParticleModuleLifetime::GetMaxLifetime()
{
    if (Lifetime.LookupTable.Num())
        return Lifetime.LookupTable(1);
    FLOAT min, max;
    Lifetime.Distribution->GetOutRange(min, max);
    return max;
}

// ---- rotation, distributions are in turns

constexpr DOUBLE TURN = 2.0 * PI;

// 824d6a78
void UParticleModuleRotation::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    particle.Rotation = static_cast<FLOAT>(GetValue(StartRotation, owner->EmitterTime, owner->Component) * TURN + particle.Rotation);
}
// 824d6ae8
void UParticleModuleRotation::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleRotation* low = Cast<UParticleModuleRotation>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    const FLOAT turns = BlendedValue(StartRotation, low->StartRotation, owner->EmitterTime, owner->Component, multiplier);
    particle.Rotation = static_cast<FLOAT>(turns * TURN + particle.Rotation);
}

static void ApplyRotation(FBaseParticle& particle, FLOAT turns, UBOOL scale)
{
    if (scale)
        particle.Rotation = static_cast<FLOAT>(particle.Rotation * turns * TURN);
    else
        particle.Rotation = static_cast<FLOAT>(turns * TURN + particle.Rotation);
}
// 824d6d60
void UParticleModuleRotationOverLifetime::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        ApplyRotation(particle, GetValue(RotationOverLife, particle.RelativeTime, owner->Component), Scale);
    });
}
// 824d6e50
void UParticleModuleRotationOverLifetime::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleRotationOverLifetime* low = Cast<UParticleModuleRotationOverLifetime>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FLOAT turns = BlendedValue(RotationOverLife, low->RotationOverLife, particle.RelativeTime, owner->Component, multiplier);
        ApplyRotation(particle, turns, Scale);
    });
}

// the rotation of the component in turns
static FVector GetParentRotation(const UParticleSystemComponent* component)
{
    constexpr FLOAT degrees = 360.f / 65536.f, turns = 0.0027777778f;
    const FRotator rotation = MatrixRotator(component->LocalToWorld);
    return MakeVector(rotation.Roll * degrees * turns, rotation.Pitch * degrees * turns, rotation.Yaw * degrees * turns);
}

// 824d64f8
void UParticleModuleMeshRotation::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle* particle = owner->GetNewParticle();
    const FParticleMeshEmitterInstance* mesh = CastEmitterInstance<FParticleMeshEmitterInstance>(owner);
    if (!mesh)
        return;
    FVector rotation = GetValue(StartRotation, owner->EmitterTime, owner->Component);
    if (bInheritParent)
        rotation = GetParentRotation(owner->Component) + rotation;
    FMeshRotationPayloadData* payload = mesh->GetRotation(particle);
    payload->Rotation = rotation * 360.f + payload->Rotation;
}
// 824d6648
void UParticleModuleMeshRotation::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleMeshRotation* low = Cast<UParticleModuleMeshRotation>(lower);
    FBaseParticle* particle = owner->GetNewParticle();
    const FParticleMeshEmitterInstance* mesh = CastEmitterInstance<FParticleMeshEmitterInstance>(owner);
    if (!mesh)
        return;
    FVector rotation = BlendedValue(StartRotation, low->StartRotation, owner->EmitterTime, owner->Component, multiplier);
    if (bInheritParent)
        rotation = GetParentRotation(owner->Component) + rotation;
    FMeshRotationPayloadData* payload = mesh->GetRotation(particle);
    payload->Rotation = rotation * 360.f + payload->Rotation;
}

static void AddMeshRotationRate(FMeshRotationPayloadData* payload, const FVector& rate)
{
    payload->RotationRateBase = payload->RotationRateBase + rate;
    payload->RotationRate = payload->RotationRate + rate;
}
// 824d6808
void UParticleModuleMeshRotationRate::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle* particle = owner->GetNewParticle();
    const FParticleMeshEmitterInstance* mesh = CastEmitterInstance<FParticleMeshEmitterInstance>(owner);
    if (mesh)
        AddMeshRotationRate(mesh->GetRotation(particle), GetValue(StartRotationRate, owner->EmitterTime, owner->Component) * 360.f);
}
// 824d68e8
void UParticleModuleMeshRotationRate::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleMeshRotationRate* low = Cast<UParticleModuleMeshRotationRate>(lower);
    FBaseParticle* particle = owner->GetNewParticle();
    const FParticleMeshEmitterInstance* mesh = CastEmitterInstance<FParticleMeshEmitterInstance>(owner);
    if (mesh)
        AddMeshRotationRate(mesh->GetRotation(particle), BlendedValue(StartRotationRate, low->StartRotationRate, owner->EmitterTime,
                                                                      owner->Component, multiplier) * 360.f);
}

static void AddRotationRate(FBaseParticle& particle, FLOAT turns)
{
    const FLOAT rate = static_cast<FLOAT>(turns * TURN);
    particle.RotationRate += rate;
    particle.BaseRotationRate += rate;
}
// 824d6bd8
void UParticleModuleRotationRate::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    AddRotationRate(*owner->GetNewParticle(), GetValue(StartRotationRate, owner->EmitterTime, owner->Component));
}
// 824d6c58
void UParticleModuleRotationRate::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleRotationRate* low = Cast<UParticleModuleRotationRate>(lower);
    AddRotationRate(*owner->GetNewParticle(),
                    BlendedValue(StartRotationRate, low->StartRotationRate, owner->EmitterTime, owner->Component, multiplier));
}

// 824d9008
void UParticleModuleRotationRateMultiplyLife::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    particle.RotationRate *= GetValue(LifeMultiplier, particle.RelativeTime, owner->Component);
}
// 824d9068
void UParticleModuleRotationRateMultiplyLife::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        particle.RotationRate *= GetValue(LifeMultiplier, particle.RelativeTime, owner->Component);
    });
}
// 824d9128
void UParticleModuleRotationRateMultiplyLife::SpawnLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower,
                                                       FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleRotationRateMultiplyLife* low = Cast<UParticleModuleRotationRateMultiplyLife>(lower);
    FBaseParticle& particle = *owner->GetNewParticle();
    particle.RotationRate *= BlendedValue(LifeMultiplier, low->LifeMultiplier, particle.RelativeTime, owner->Component, multiplier);
}
// 824d91d8
void UParticleModuleRotationRateMultiplyLife::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower,
                                                        FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleRotationRateMultiplyLife* low = Cast<UParticleModuleRotationRateMultiplyLife>(lower);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        particle.RotationRate *= BlendedValue(LifeMultiplier, low->LifeMultiplier, particle.RelativeTime, owner->Component, multiplier);
    });
}
