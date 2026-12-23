// particle modules: several modules in one, for effects with many particles. every part does what the module of its own does.
#include "UnParticle.h"

static void SetLifetime(FBaseParticle& particle, FLOAT lifetime, FLOAT spawnTime)
{
    if (particle.OneOverMaxLifetime > 0.f)
        particle.OneOverMaxLifetime = 1.f / (1.f / particle.OneOverMaxLifetime + lifetime);
    else
        particle.OneOverMaxLifetime = lifetime > 0.f ? 1.f / lifetime : 0.f;
    particle.RelativeTime = particle.OneOverMaxLifetime * spawnTime;
}
static void AddSize(FBaseParticle& particle, const FVector& size)
{
    particle.Size = particle.Size + size;
    particle.BaseSize = particle.BaseSize + size;
}
// the uber modules look at the highest level of detail only
static UBOOL UsesLocalSpace(const FEmitterInstance* owner)
{
    const UParticleEmitter* emitter = owner->SpriteTemplate;
    const UParticleLODLevel* level = emitter->LODLevels.Num() > 0 ? emitter->LODLevels(0) : nullptr;
    return level->RequiredModule->bUseLocalSpace;
}

template<class Module>
static void SpawnLifetime(const Module& module, FEmitterInstance* owner, FBaseParticle& particle, FLOAT spawnTime)
{
    SetLifetime(particle, GetValue(module.Lifetime, owner->EmitterTime, owner->Component), spawnTime);
}
template<class Module>
static void SpawnSize(const Module& module, FEmitterInstance* owner, FBaseParticle& particle)
{
    AddSize(particle, GetValue(module.StartSize, owner->EmitterTime, owner->Component));
}
template<class Module>
static void SpawnLocation(const Module& module, FEmitterInstance* owner, FBaseParticle& particle)
{
    const FVector start = GetValue(module.StartLocation, owner->EmitterTime, owner->Component);
    particle.Location = particle.Location + (UsesLocalSpace(owner) ? start : TransformNormal(owner->Component->LocalToWorld, start));
}
template<class Module>
static void SpawnVelocity(const Module& module, FEmitterInstance* owner, FBaseParticle& particle)
{
    FVector velocity = GetValue(module.StartVelocity, owner->EmitterTime, owner->Component);
    FVector fromOrigin;
    if (UsesLocalSpace(owner))
        fromOrigin = SafeNormal(particle.Location);
    else {
        fromOrigin = SafeNormal(particle.Location - owner->Location);
        velocity = TransformNormal(owner->Component->LocalToWorld, velocity);
    }
    AddStartVelocity(particle, fromOrigin * GetValue(module.StartVelocityRadial, owner->EmitterTime, owner->Component) + velocity);
}
template<class Module>
static void SetColorOverLife(const Module& module, FEmitterInstance* owner, FBaseParticle& particle)
{
    const FVector color = GetValue(module.ColorOverLife, particle.RelativeTime, owner->Component);
    const FLOAT alpha = GetValue(module.AlphaOverLife, particle.RelativeTime, owner->Component);
    particle.Color.R = color.X;
    particle.Color.G = color.Y;
    particle.Color.B = color.Z;
    particle.Color.A = alpha;
}
static void MultiplySize(FBaseParticle& particle, const FVector& scale, UBOOL x, UBOOL y, UBOOL z)
{
    if (x)
        particle.Size.X *= scale.X;
    if (y)
        particle.Size.Y *= scale.Y;
    if (z)
        particle.Size.Z *= scale.Z;
}

// ---- lifetime, size, velocity, color over life

// 824da248
void UParticleModuleUberLTISIVCL::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    SpawnLifetime(*this, owner, particle, spawnTime);
    SpawnSize(*this, owner, particle);
    SpawnVelocity(*this, owner, particle);
    SetColorOverLife(*this, owner, particle);
}
// 824dacc0: the update of both kinds
void UParticleModuleUberLTISIVCL::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) { SetColorOverLife(*this, owner, particle); });
}

// ---- the same and location

// 824da6f0
void UParticleModuleUberLTISIVCLIL::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    SpawnLifetime(*this, owner, particle, spawnTime);
    SpawnLocation(*this, owner, particle);
    SpawnSize(*this, owner, particle);
    SpawnVelocity(*this, owner, particle);
    SetColorOverLife(*this, owner, particle);
}
void UParticleModuleUberLTISIVCLIL::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) { SetColorOverLife(*this, owner, particle); });
}

// ---- the same, rotation, size over life and rotation rate

static void MultiplySizeOverLife(const UParticleModuleUberLTISIVCLILIRSSBLIRR& module, FEmitterInstance* owner, FBaseParticle& particle)
{
    const FVector scale = GetValue(module.SizeLifeMultiplier, particle.RelativeTime, owner->Component);
    MultiplySize(particle, scale, module.SizeMultiplyX, module.SizeMultiplyY, module.SizeMultiplyZ);
}
constexpr DOUBLE TURN = 2.0 * PI;

// 824dadd0
void UParticleModuleUberLTISIVCLILIRSSBLIRR::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    SpawnLifetime(*this, owner, particle, spawnTime);
    SpawnLocation(*this, owner, particle);
    SpawnSize(*this, owner, particle);
    SpawnVelocity(*this, owner, particle);
    SetColorOverLife(*this, owner, particle);
    const FLOAT rotation = GetValue(StartRotation, owner->EmitterTime, owner->Component);
    particle.Rotation = static_cast<FLOAT>(rotation * TURN + particle.Rotation);
    MultiplySizeOverLife(*this, owner, particle);
    const FLOAT rate = static_cast<FLOAT>(GetValue(StartRotationRate, owner->EmitterTime, owner->Component) * TURN);
    particle.RotationRate = rate + particle.RotationRate;
    particle.BaseRotationRate = rate + particle.BaseRotationRate;
}
// 824db470
void UParticleModuleUberLTISIVCLILIRSSBLIRR::Update(FEmitterInstance* owner, INT, FLOAT)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        SetColorOverLife(*this, owner, particle);
        MultiplySizeOverLife(*this, owner, particle);
    });
}

// ---- splashes of rain: lifetime, size, mesh rotation, size over life and color over life

// the values of a module, blended with those of the lower level when there is one
template<class Module>
struct TLevelValues {
    template<class Raw>
    auto operator()(Raw Module::*member, FLOAT time) const
    {
        return Lower ? BlendedValue(Current.*member, Lower->*member, time, Data, Multiplier) : GetValue(Current.*member, time, Data);
    }
    const Module& Current;
    UObject* Data;
    const Module* Lower = nullptr;
    FLOAT Multiplier = 1.f;
};
template<class Module>
static TLevelValues<Module> BlendWith(const Module& current, FEmitterInstance* owner, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    return {current, owner->Component, Cast<Module>(lower), multiplier};
}

template<class Module>
static void SpawnLifetimeAndSize(const TLevelValues<Module>& values, FEmitterInstance* owner, FBaseParticle& particle, FLOAT spawnTime)
{
    SetLifetime(particle, values(&Module::Lifetime, owner->EmitterTime), spawnTime);
    AddSize(particle, values(&Module::StartSize, owner->EmitterTime));
}
template<class Module>
static void MultiplyLife(const TLevelValues<Module>& values, FBaseParticle& particle)
{
    const Module& module = values.Current;
    MultiplySize(particle, values(&Module::LifeMultiplier, particle.RelativeTime), module.MultiplyX, module.MultiplyY, module.MultiplyZ);
}
template<class Module>
static void SetSplashColor(const TLevelValues<Module>& values, FBaseParticle& particle)
{
    const FVector color = values(&Module::ColorOverLife, particle.RelativeTime);
    particle.Color.R = color.X;
    particle.Color.G = color.Y;
    particle.Color.B = color.Z;
    particle.Color.A = values(&Module::AlphaOverLife, particle.RelativeTime);
}

template<class Module>
static void SpawnMeshRotation(const TLevelValues<Module>& values, FEmitterInstance* owner, FBaseParticle& particle)
{
    const FParticleMeshEmitterInstance* mesh = CastEmitterInstance<FParticleMeshEmitterInstance>(owner);
    if (!mesh)
        return;
    FVector rotation = values(&Module::StartRotation, owner->EmitterTime);
    if (values.Current.bInheritParent) {
        constexpr FLOAT degrees = 360.f / 65536.f, turns = 0.0027777778f;
        const FRotator parent = MatrixRotator(owner->Component->LocalToWorld);
        rotation = MakeVector(parent.Roll * degrees * turns, parent.Pitch * degrees * turns, parent.Yaw * degrees * turns) + rotation;
    }
    FMeshRotationPayloadData& payload = *mesh->GetRotation(&particle);
    payload.Rotation = rotation * 360.f + payload.Rotation;
}

static void SpawnSplashA(const TLevelValues<UParticleModuleUberRainSplashA>& values, FEmitterInstance* owner, FLOAT spawnTime)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    SpawnLifetimeAndSize(values, owner, particle, spawnTime);
    SpawnMeshRotation(values, owner, particle);
    MultiplyLife(values, particle);
    SetSplashColor(values, particle);
    particle.BaseColor = particle.Color;
}
// 824dfbd0
void UParticleModuleUberRainSplashA::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    SpawnSplashA({*this, owner->Component}, owner, spawnTime);
}
// 824e00a8
void UParticleModuleUberRainSplashA::SpawnLOD(FEmitterInstance* owner, INT, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier)
{
    SpawnSplashA(BlendWith(*this, owner, lower, multiplier), owner, spawnTime);
}
template<class Module>
static void UpdateSizeAndColor(const TLevelValues<Module>& values, FEmitterInstance* owner)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        MultiplyLife(values, particle);
        SetSplashColor(values, particle);
    });
}
// 824dff20
void UParticleModuleUberRainSplashA::Update(FEmitterInstance* owner, INT, FLOAT)
{
    UpdateSizeAndColor<UParticleModuleUberRainSplashA>({*this, owner->Component}, owner);
}
// 824e0540
void UParticleModuleUberRainSplashA::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    UpdateSizeAndColor(BlendWith(*this, owner, lower, multiplier), owner);
}

// StartRotationRate of the second kind is not used by any of its functions
static void SpawnSplashB(const TLevelValues<UParticleModuleUberRainSplashB>& values, FEmitterInstance* owner, FLOAT spawnTime)
{
    FBaseParticle& particle = *owner->GetNewParticle();
    SpawnLifetimeAndSize(values, owner, particle, spawnTime);
    SetSplashColor(values, particle);
    particle.BaseColor = particle.Color;
    MultiplyLife(values, particle);
}
// 824e0d30
void UParticleModuleUberRainSplashB::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    SpawnSplashB({*this, owner->Component}, owner, spawnTime);
}
// 824e10f8
void UParticleModuleUberRainSplashB::SpawnLOD(FEmitterInstance* owner, INT, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier)
{
    SpawnSplashB(BlendWith(*this, owner, lower, multiplier), owner, spawnTime);
}
static void UpdateSplashB(const TLevelValues<UParticleModuleUberRainSplashB>& values, FEmitterInstance* owner)
{
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        SetSplashColor(values, particle);
        MultiplyLife(values, particle);
    });
}
// 824e0f70
void UParticleModuleUberRainSplashB::Update(FEmitterInstance* owner, INT, FLOAT) { UpdateSplashB({*this, owner->Component}, owner); }
// 824e1450
void UParticleModuleUberRainSplashB::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    UpdateSplashB(BlendWith(*this, owner, lower, multiplier), owner);
}

// ---- impacts of rain: the first kind of splash, started in a cylinder

// 824df228
void UParticleModuleUberRainImpacts::DetermineUnitDirection(FEmitterInstance*, FVector& direction)
{
    const FLOAT x = DistributionRand();
    const FLOAT y = DistributionRand();
    const FLOAT z = DistributionRand();
    direction.X = PickSide(x, bPositive_X, bNegative_X);
    direction.Y = PickSide(y, bPositive_Y, bNegative_Y);
    direction.Z = PickSide(z, bPositive_Z, bNegative_Z);
}

static void SpawnImpact(UParticleModuleUberRainImpacts& module, const TLevelValues<UParticleModuleUberRainImpacts>& values,
                        FEmitterInstance* owner, FLOAT spawnTime)
{
    using Module = UParticleModuleUberRainImpacts;
    const UBOOL localSpace = owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
    FBaseParticle& particle = *owner->GetNewParticle();
    const FLOAT time = owner->EmitterTime;
    SpawnLifetimeAndSize(values, owner, particle, spawnTime);
    SpawnMeshRotation(values, owner, particle);
    MultiplyLife(values, particle);
    if (module.bIsUsingCylinder) {
        const FCylinderAxes axes(module.PC_HeightAxis);
        const FVector start = values(&Module::PC_StartLocation, time);
        FVector direction;
        module.DetermineUnitDirection(owner, direction);
        const FLOAT radius = values(&Module::PC_StartRadius, time);
        const FLOAT halfHeight = values(&Module::PC_StartHeight, time) * 0.5f;
        const FVector offset = GetCylinderOffset(axes, direction, radius, halfHeight, module.bSurfaceOnly);
        FVector way = PlaceParticle(owner, localSpace, particle, start, offset);
        if (module.bVelocity) {
            if (module.bRadialVelocity)
                Axis(way, axes.Height) = 0.f;
            AddStartVelocity(particle, way * values(&Module::PC_VelocityScale, time));
        }
    }
    SetSplashColor(values, particle);
    particle.BaseColor = particle.Color;
}
// 824dd248
void UParticleModuleUberRainImpacts::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    SpawnImpact(*this, {*this, owner->Component}, owner, spawnTime);
}
// 824de0a0
void UParticleModuleUberRainImpacts::SpawnLOD(FEmitterInstance* owner, INT, FLOAT spawnTime, UParticleModule* lower, FLOAT multiplier)
{
    SpawnImpact(*this, BlendWith(*this, owner, lower, multiplier), owner, spawnTime);
}
// 824ddf18
void UParticleModuleUberRainImpacts::Update(FEmitterInstance* owner, INT, FLOAT)
{
    UpdateSizeAndColor<UParticleModuleUberRainImpacts>({*this, owner->Component}, owner);
}
// 824def88
void UParticleModuleUberRainImpacts::UpdateLOD(FEmitterInstance* owner, INT, FLOAT, UParticleModule* lower, FLOAT multiplier)
{
    UpdateSizeAndColor(BlendWith(*this, owner, lower, multiplier), owner);
}

// ---- drops of rain: plain ranges instead of distributions, and nothing to do after the spawn

// 824dc830
void UParticleModuleUberRainDrops::DetermineUnitDirection(FEmitterInstance*, FVector& direction)
{
    const FLOAT x = DistributionRand();
    const FLOAT y = DistributionRand();
    const FLOAT z = DistributionRand();
    direction.X = PickSide(x, bPositive_X, bNegative_X);
    direction.Y = PickSide(y, bPositive_Y, bNegative_Y);
    direction.Z = PickSide(z, bPositive_Z, bNegative_Z);
}

static FLOAT Between(FLOAT low, FLOAT high, FLOAT share) { return (1.f - share) * low + high * share; }
static FVector RandomBetween(const FVector& low, const FVector& high, FLOAT& lastShare)
{
    const FLOAT x = DistributionRand();
    const FLOAT y = DistributionRand();
    lastShare = DistributionRand();
    return MakeVector(Between(low.X, high.X, x), Between(low.Y, high.Y, y), Between(low.Z, high.Z, lastShare));
}
// 824db680
void UParticleModuleUberRainDrops::Spawn(FEmitterInstance* owner, INT, FLOAT spawnTime)
{
    const UBOOL localSpace = owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
    const FMatrix& matrix = owner->Component->LocalToWorld;
    FBaseParticle& particle = *owner->GetNewParticle();
    FLOAT share;
    SetLifetime(particle, Between(LifetimeMin, LifetimeMax, DistributionRand()), spawnTime);
    AddSize(particle, RandomBetween(StartSizeMin, StartSizeMax, share));

    FVector velocity = RandomBetween(StartVelocityMin, StartVelocityMax, share);
    FVector away = localSpace ? particle.Location : particle.Location - owner->Location;
    if (!NormalizeInPlace(away))
        away = FVector{};
    if (!localSpace)
        velocity = TransformNormal(matrix, velocity);
    // the original takes the larger end of the radial range for both ends
    AddStartVelocity(particle, away * Between(StartVelocityRadialMax, StartVelocityRadialMax, share) + velocity);

    particle.Color = {ColorOverLife.X, ColorOverLife.Y, ColorOverLife.Z, AlphaOverLife};
    particle.BaseColor = particle.Color;

    if (bIsUsingCylinder) {
        const FCylinderAxes axes(PC_HeightAxis);
        FVector direction;
        DetermineUnitDirection(owner, direction);
        // the height counts to both sides here, the module of the cylinder takes half of it
        const FVector offset = GetCylinderOffset(axes, direction, PC_StartRadius, PC_StartHeight, bSurfaceOnly);
        FVector way = PlaceParticle(owner, localSpace, particle, PC_StartLocation, offset);
        if (bVelocity) {
            if (bRadialVelocity)
                Axis(way, axes.Height) = 0.f;
            AddStartVelocity(particle, way * PC_VelocityScale);
        }
    }
    FVector location = RandomBetween(StartLocationMin, StartLocationMax, share);
    if (!localSpace)
        location = TransformNormal(matrix, location);
    particle.Location = particle.Location + location;
}
