// particle modules: how the editor puts an uber module in the place of the modules that it stands for.
#include "UnParticle.h"
#include "UnClass.h"
#include "UnMisc.h"

template<class... Modules>
static UBOOL HasModules(const TArray<UParticleModule*>& modules)
{
    INT i = 0;
    return modules.Num() == static_cast<INT>(sizeof...(Modules)) && (modules(i++)->IsA(Modules::StaticClass()) && ...);
}
// the first module of a class, any more of it stay in the emitter
template<class Module>
static Module* FindModule(const TArray<UParticleModule*>& modules)
{
    for (INT i = 0; i < modules.Num(); i++)
        if (modules(i)->IsA(Module::StaticClass()))
            return static_cast<Module*>(modules(i));
    return nullptr;
}
static UParticleLODLevel* GetConvertibleLevel(UParticleEmitter* emitter)
{
    if (emitter->LODLevels.Num() < 3)
        return emitter->LODLevels(0);
    appMsgf(0, TEXT("Can't convert an emitter with specific LOD levels!"));
    return nullptr;
}
static void ReplaceModules(UParticleLODLevel* level, std::initializer_list<UParticleModule*> old, UParticleModule* module)
{
    for (UParticleModule* gone : old)
        for (INT i = level->Modules.FindItem(gone); i != -1; i = level->Modules.FindItem(gone))
            level->Modules.Remove(i);
    level->Modules.AddItem(module);
    level->UpdateModuleLists();
}
template<class Raw>
static void CopyDistribution(Raw& to, const Raw& from, UObject* outer)
{
    using Distribution = std::remove_reference_t<decltype(*to.Distribution)>;
    to.Distribution = Cast<Distribution>(UObject::StaticDuplicateObject(from.Distribution, from.Distribution, outer, TEXT("None")));
}

// the parts, each does nothing when the emitter does not have the module
template<class Uber>
static UParticleModuleLifetime* TakeLifetime(Uber* uber, const UParticleLODLevel* level)
{
    auto* module = FindModule<UParticleModuleLifetime>(level->Modules);
    if (module)
        CopyDistribution(uber->Lifetime, module->Lifetime, uber);
    return module;
}
template<class Uber>
static UParticleModuleSize* TakeSize(Uber* uber, const UParticleLODLevel* level)
{
    auto* module = FindModule<UParticleModuleSize>(level->Modules);
    if (module)
        CopyDistribution(uber->StartSize, module->StartSize, uber);
    return module;
}
template<class Uber>
static UParticleModuleMeshRotation* TakeMeshRotation(Uber* uber, const UParticleLODLevel* level)
{
    auto* module = FindModule<UParticleModuleMeshRotation>(level->Modules);
    if (module) {
        CopyDistribution(uber->StartRotation, module->StartRotation, uber);
        uber->bInheritParent = module->bInheritParent;
    }
    return module;
}
template<class Uber>
static UParticleModuleSizeMultiplyLife* TakeSizeMultiplyLife(Uber* uber, const UParticleLODLevel* level)
{
    auto* module = FindModule<UParticleModuleSizeMultiplyLife>(level->Modules);
    if (module) {
        CopyDistribution(uber->LifeMultiplier, module->LifeMultiplier, uber);
        uber->MultiplyX = module->MultiplyX;
        uber->MultiplyY = module->MultiplyY;
        uber->MultiplyZ = module->MultiplyZ;
    }
    return module;
}
template<class Uber>
static UParticleModuleColorOverLife* TakeColorOverLife(Uber* uber, const UParticleLODLevel* level)
{
    auto* module = FindModule<UParticleModuleColorOverLife>(level->Modules);
    if (module) {
        CopyDistribution(uber->ColorOverLife, module->ColorOverLife, uber);
        CopyDistribution(uber->AlphaOverLife, module->AlphaOverLife, uber);
    }
    return module;
}
template<class Uber>
static void TakeCylinderFlags(Uber* uber, const UParticleModuleLocationPrimitiveCylinder* module)
{
    uber->bIsUsingCylinder = 1;
    uber->bPositive_X = module->Positive_X;
    uber->bPositive_Y = module->Positive_Y;
    uber->bPositive_Z = module->Positive_Z;
    uber->bNegative_X = module->Negative_X;
    uber->bNegative_Y = module->Negative_Y;
    uber->bNegative_Z = module->Negative_Z;
    uber->bSurfaceOnly = module->SurfaceOnly;
    uber->bVelocity = module->Velocity;
    uber->bRadialVelocity = module->RadialVelocity;
    uber->PC_HeightAxis = module->HeightAxis;
}

// 824e07e0
UBOOL UParticleModuleUberRainSplashA::IsCompatible(UParticleEmitter* emitter)
{
    return emitter && HasModules<UParticleModuleLifetime, UParticleModuleSize, UParticleModuleMeshRotation, UParticleModuleSizeMultiplyLife,
                                 UParticleModuleColorOverLife>(emitter->LODLevels(0)->Modules);
}
// 824e0968
UBOOL UParticleModuleUberRainSplashA::ConvertToUberModule(UParticleEmitter* emitter)
{
    UParticleLODLevel* level = GetConvertibleLevel(emitter);
    if (!level)
        return 0;
    UParticleModule* lifetime = TakeLifetime(this, level);
    UParticleModule* size = TakeSize(this, level);
    UParticleModule* rotation = TakeMeshRotation(this, level);
    UParticleModule* multiply = TakeSizeMultiplyLife(this, level);
    UParticleModule* color = TakeColorOverLife(this, level);
    if (!lifetime || !size || !rotation || !multiply || !color)
        return 0;
    ReplaceModules(level, {lifetime, size, rotation, multiply, color}, this);
    return 1;
}

// 824e16f0
UBOOL UParticleModuleUberRainSplashB::IsCompatible(UParticleEmitter* emitter)
{
    return emitter && HasModules<UParticleModuleLifetime, UParticleModuleSize, UParticleModuleColorOverLife, UParticleModuleSizeMultiplyLife,
                                 UParticleModuleRotationRate>(emitter->LODLevels(0)->Modules);
}
// 824e1878
UBOOL UParticleModuleUberRainSplashB::ConvertToUberModule(UParticleEmitter* emitter)
{
    UParticleLODLevel* level = GetConvertibleLevel(emitter);
    if (!level)
        return 0;
    UParticleModule* lifetime = TakeLifetime(this, level);
    UParticleModule* size = TakeSize(this, level);
    UParticleModule* color = TakeColorOverLife(this, level);
    UParticleModule* multiply = TakeSizeMultiplyLife(this, level);
    auto* rate = FindModule<UParticleModuleRotationRate>(level->Modules);
    if (rate)
        CopyDistribution(StartRotationRate, rate->StartRotationRate, this);
    if (!lifetime || !size || !color || !multiply || !rate)
        return 0;
    ReplaceModules(level, {lifetime, size, color, multiply, rate}, this);
    return 1;
}

// 824df420
UBOOL UParticleModuleUberRainImpacts::IsCompatible(UParticleEmitter* emitter)
{
    if (!emitter)
        return 0;
    const UParticleLODLevel* level = emitter->LODLevels(0);
    return level->TypeDataModule && level->TypeDataModule->IsA(UParticleModuleTypeDataMesh::StaticClass())
        && HasModules<UParticleModuleLifetime, UParticleModuleSize, UParticleModuleMeshRotation, UParticleModuleSizeMultiplyLife,
                      UParticleModuleLocationPrimitiveCylinder, UParticleModuleColorOverLife>(level->Modules);
}
// 824df620
UBOOL UParticleModuleUberRainImpacts::ConvertToUberModule(UParticleEmitter* emitter)
{
    UParticleLODLevel* level = GetConvertibleLevel(emitter);
    if (!level)
        return 0;
    bIsUsingCylinder = 1;
    UParticleModule* lifetime = TakeLifetime(this, level);
    UParticleModule* size = TakeSize(this, level);
    UParticleModule* rotation = TakeMeshRotation(this, level);
    UParticleModule* multiply = TakeSizeMultiplyLife(this, level);
    auto* cylinder = FindModule<UParticleModuleLocationPrimitiveCylinder>(level->Modules);
    if (cylinder) {
        TakeCylinderFlags(this, cylinder);
        CopyDistribution(PC_VelocityScale, cylinder->VelocityScale, this);
        CopyDistribution(PC_StartLocation, cylinder->StartLocation, this);
        CopyDistribution(PC_StartRadius, cylinder->StartRadius, this);
        CopyDistribution(PC_StartHeight, cylinder->StartHeight, this);
    }
    UParticleModule* color = TakeColorOverLife(this, level);
    if (!lifetime || !size || !rotation || !multiply || !cylinder || !color)
        return 0;
    ReplaceModules(level, {lifetime, size, rotation, multiply, cylinder, color}, this);
    return 1;
}

// 824dca28
UBOOL UParticleModuleUberRainDrops::IsCompatible(UParticleEmitter* emitter)
{
    if (!emitter)
        return 0;
    const TArray<UParticleModule*>& modules = emitter->LODLevels(0)->Modules;
    return HasModules<UParticleModuleLifetime, UParticleModuleSize, UParticleModuleVelocity, UParticleModuleColorOverLife,
                      UParticleModuleLocation>(modules)
        || HasModules<UParticleModuleLifetime, UParticleModuleSize, UParticleModuleVelocity, UParticleModuleColorOverLife,
                      UParticleModuleLocationPrimitiveCylinder, UParticleModuleLocation>(modules);
}
// 824dcd10: this one has plain ranges. where it has room for one value only the larger end of the range stays.
UBOOL UParticleModuleUberRainDrops::ConvertToUberModule(UParticleEmitter* emitter)
{
    UParticleLODLevel* level = GetConvertibleLevel(emitter);
    if (!level)
        return 0;
    const TArray<UParticleModule*>& modules = level->Modules;
    bIsUsingCylinder = 0;
    auto* lifetime = FindModule<UParticleModuleLifetime>(modules);
    if (lifetime)
        lifetime->Lifetime.Distribution->GetOutRange(LifetimeMin, LifetimeMax);
    auto* size = FindModule<UParticleModuleSize>(modules);
    if (size)
        size->StartSize.Distribution->GetRange(StartSizeMin, StartSizeMax);
    auto* velocity = FindModule<UParticleModuleVelocity>(modules);
    if (velocity) {
        velocity->StartVelocity.Distribution->GetRange(StartVelocityMin, StartVelocityMax);
        velocity->StartVelocityRadial.Distribution->GetOutRange(StartVelocityRadialMin, StartVelocityRadialMax);
    }
    auto* color = FindModule<UParticleModuleColorOverLife>(modules);
    if (color) {
        color->ColorOverLife.Distribution->GetRange(ColorOverLife, ColorOverLife);
        color->AlphaOverLife.Distribution->GetOutRange(AlphaOverLife, AlphaOverLife);
    }
    auto* cylinder = FindModule<UParticleModuleLocationPrimitiveCylinder>(modules);
    if (cylinder) {
        TakeCylinderFlags(this, cylinder);
        cylinder->VelocityScale.Distribution->GetOutRange(PC_VelocityScale, PC_VelocityScale);
        cylinder->StartLocation.Distribution->GetRange(PC_StartLocation, PC_StartLocation);
        cylinder->StartRadius.Distribution->GetOutRange(PC_StartRadius, PC_StartRadius);
        cylinder->StartHeight.Distribution->GetOutRange(PC_StartHeight, PC_StartHeight);
    }
    auto* location = FindModule<UParticleModuleLocation>(modules);
    if (location)
        location->StartLocation.Distribution->GetRange(StartLocationMin, StartLocationMax);

    // with any other number of modules it goes on without all of them, as the original does
    const UBOOL bBase = lifetime && size && velocity && color && location;
    if (modules.Num() == 5 && !bBase)
        return 0;
    if (modules.Num() == 6 && !(bBase && cylinder))
        return 0;
    ReplaceModules(level, {lifetime, size, velocity, color, cylinder, location}, this);
    return 1;
}
