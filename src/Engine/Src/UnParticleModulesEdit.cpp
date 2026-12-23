// particle modules: what the editor calls when a value of a module was changed, and the values of a lower level of detail.
#include "UnParticle.h"
#include "UnClass.h"

// the particle system of a module, its emitters are made again when it hears of a change
static UObject* GetModuleOwner(const UObject* module)
{
    UObject* outer = module->Outer;
    if (const UParticleLODLevel* level = Cast<UParticleLODLevel>(outer))
        outer = Cast<UParticleEmitter>(level->Outer)->Outer;
    return outer;
}
static UBOOL IsProperty(const UProperty* property, const TCHAR* name) { return property && property->GetFName() == FName(name); }

// 824d6288
void UParticleModuleOrientationAxisLock::PostEditChange(UProperty* property)
{
    if (IsProperty(property, TEXT("LockAxisFlags")))
        GetModuleOwner(this)->PostEditChange(property);
    UObject::PostEditChange(property);
}

// 824d6370
void UParticleModuleRequired::PostEditChange(UProperty* property)
{
    if (SubImages_Horizontal < 1)
        SubImages_Horizontal = 1;
    if (SubImages_Vertical < 1)
        SubImages_Vertical = 1;
    UObject::PostEditChange(property);
}
// 824d63e8: a burst with particles keeps at least one
UBOOL UParticleModuleRequired::GenerateLODModuleValues(UParticleModule* source, FLOAT percentage)
{
    const UParticleModuleRequired* required = Cast<UParticleModuleRequired>(source);
    if (!required)
        return 0;
    const UBOOL result = ConvertFloatDistribution(SpawnRate.Distribution, required->SpawnRate.Distribution, percentage) != 0;
    for (INT i = 0; i < required->BurstList.Num(); i++) {
        FParticleBurst& burst = BurstList(i);
        burst.Time = required->BurstList(i).Time;
        if (burst.Count > 0) {
            burst.Count = appTrunc(percentage * 0.01f * required->BurstList(i).Count);
            if (burst.Count == 0)
                burst.Count = 1;
        }
    }
    return result;
}

// 824d9d58
void UParticleModuleTypeDataSubUV::PostEditChange(UProperty* property)
{
    if (property)
        GetModuleOwner(this)->PostEditChange(property);
    UObject::PostEditChange(property);
}
// 824d9eb8
void UParticleModuleTypeDataMesh::PostEditChange(UProperty* property)
{
    if (IsProperty(property, TEXT("Mesh")))
        GetModuleOwner(this)->PostEditChange(property);
    UObject::PostEditChange(property);
}

// the beam modules tell the object that they are in, the level of detail
static void TellOuter(const UObject* module, UProperty* property)
{
    if (module->Outer && property)
        module->Outer->PostEditChange(property);
}
// 824ea0a0
void UParticleModuleTypeDataBeam2::PostEditChange(UProperty* property)
{
    TellOuter(this, property);
    if (IsProperty(property, TEXT("InterpolationPoints")) && InterpolationPoints < 0)
        InterpolationPoints = 0;
    UObject::PostEditChange(property);
}
// 824eaf08
void UParticleModuleBeamSource::PostEditChange(UProperty* property)
{
    TellOuter(this, property);
    UObject::PostEditChange(property);
}
void UParticleModuleBeamTarget::PostEditChange(UProperty* property)
{
    TellOuter(this, property);
    UObject::PostEditChange(property);
}
void UParticleModuleBeamNoise::PostEditChange(UProperty* property)
{
    TellOuter(this, property);
    UObject::PostEditChange(property);
}
