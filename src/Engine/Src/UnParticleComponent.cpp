// particle system components: the emitter instances of one effect in the world, and its parameters.
#include "UnParticle.h"
#include "EngineEnums.h"
#include "UnWorld.h"
#include "UnAnimUnwritten.h"

static const FParticleSysParam* FindParameter(const UParticleSystemComponent& component, FName name, BYTE type)
{
    if (name == FName(NAME_None))
        return nullptr;
    for (INT i = 0; i < component.InstanceParameters.Num(); i++) {
        const FParticleSysParam& parameter = component.InstanceParameters(i);
        if (parameter.Name == name && parameter.ParamType == type)
            return &parameter;
    }
    return nullptr;
}
// 8244f1f8
UBOOL UParticleSystemComponent::GetFloatParameter(FName name, FLOAT& value)
{
    const FParticleSysParam* parameter = FindParameter(*this, name, PSPT_Scalar);
    if (parameter)
        value = parameter->Scalar;
    return parameter != nullptr;
}
UBOOL UParticleSystemComponent::GetVectorParameter(FName name, FVector& value)
{
    const FParticleSysParam* parameter = FindParameter(*this, name, PSPT_Vector);
    if (parameter)
        value = parameter->Vector;
    return parameter != nullptr;
}

// 8244c7e8
UBOOL UParticleSystemComponent::SingleLineCheck(FCheckResult& hit, AActor* source, const FVector& end, const FVector& start,
                                                DWORD traceFlags, const FVector& extent)
{
    return GWorld->SingleLineCheck(hit, source, end, start, traceFlags, extent);
}

static FParticleSysParam& FindOrAddParameter(UParticleSystemComponent& component, FName name, BYTE type)
{
    if (const FParticleSysParam* found = FindParameter(component, name, type))
        return const_cast<FParticleSysParam&>(*found);
    FParticleSysParam& parameter = component.InstanceParameters(component.InstanceParameters.AddZeroed(1));
    parameter.Name = name;
    parameter.ParamType = type;
    return parameter;
}
// 8244ed70
void UParticleSystemComponent::SetFloatParameter(FName parameterName, FLOAT param)
{
    if (parameterName != FName(NAME_None))
        FindOrAddParameter(*this, parameterName, PSPT_Scalar).Scalar = param;
}
// 8244ee88
void UParticleSystemComponent::SetVectorParameter(FName parameterName, FVector param)
{
    if (parameterName != FName(NAME_None))
        FindOrAddParameter(*this, parameterName, PSPT_Vector).Vector = param;
}
// 8244efd8
void UParticleSystemComponent::SetColorParameter(FName parameterName, FColor param)
{
    if (parameterName != FName(NAME_None))
        FindOrAddParameter(*this, parameterName, PSPT_Color).Color = param;
}
// 8244f0e8
void UParticleSystemComponent::SetActorParameter(FName parameterName, AActor* param)
{
    if (parameterName != FName(NAME_None))
        FindOrAddParameter(*this, parameterName, PSPT_Actor).Actor = param;
}

// 8244e5a0
void UParticleSystemComponent::SetKillOnDeactivate(INT emitterIndex, UBOOL bKill)
{
    if (FEmitterInstance* instance = GetEmitterInstance(this, emitterIndex))
        instance->SetKillOnDeactivate(bKill);
}
// 8244e5f0
void UParticleSystemComponent::SetKillOnCompleted(INT emitterIndex, UBOOL bKill)
{
    if (FEmitterInstance* instance = GetEmitterInstance(this, emitterIndex))
        instance->SetKillOnCompleted(bKill);
}
// 8244e640
void UParticleSystemComponent::RewindEmitterInstance(INT emitterIndex)
{
    if (FEmitterInstance* instance = GetEmitterInstance(this, emitterIndex))
        instance->Rewind();
}
// 8244e688
void UParticleSystemComponent::RewindEmitterInstances()
{
    for (INT i = 0; i < EmitterInstances.Num(); i++)
        RewindEmitterInstance(i);
}
// 8244f278
void UParticleSystemComponent::KillParticlesForced()
{
    for (INT i = 0; i < EmitterInstances.Num(); i++)
        if (FEmitterInstance* instance = GetEmitterInstance(this, i))
            instance->KillAllParticles();
}
// 8244e200: no new particles. those that are there live on, except in instances that are killed at once.
void UParticleSystemComponent::DeactivateSystem()
{
    bSuppressSpawning = 1;
    bWasDeactivated = 1;
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = GetEmitterInstance(this, i);
        if (instance && instance->bKillOnDeactivate) {
            instance->RemovedFromScene();
            delete instance;
            EmitterInstances(i) = nullptr;
        }
    }
    LastRenderTime = GetWorldInfo()->TimeSeconds;
}

// ---- levels of detail

// 8244ed60
INT UParticleSystemComponent::GetLODLevel() { return LODLevel; }
// 8244ed68
INT UParticleSystemComponent::GetEditorLODLevel() { return EditorLODLevel; }
// 8244ed38: a percentage
void UParticleSystemComponent::SetEditorLODLevel(INT inLODLevel) { EditorLODLevel = inLODLevel < 0 ? 0 : inLODLevel > 99 ? 100 : inLODLevel; }
// 8244ec48: an emitter that does not have the level uses its first one
void UParticleSystemComponent::SetLODLevel(INT inLODLevel)
{
    if (!Template)
        return;
    if (inLODLevel < 0)
        inLODLevel = 0;
    const INT count = Template->GetLODLevelCount();
    LODLevel = inLODLevel < count ? inLODLevel : count - 1;
    for (INT i = 0; i < EmitterInstances.Num(); i++) {
        FEmitterInstance* instance = GetEmitterInstance(this, i);
        if (!instance || !instance->SpriteTemplate)
            continue;
        const TArray<UParticleLODLevel*>& levels = instance->SpriteTemplate->LODLevels;
        instance->CurrentLODLevelIndex = LODLevel < levels.Num() ? LODLevel : 0;
        instance->CurrentLODLevel = levels(instance->CurrentLODLevelIndex);
    }
}
// 8244bed8
BYTE UParticleSystem::GetCurrentLODMethod() { return LODMethod; }
// 8244bf10
void UParticleSystem::SetCurrentLODMethod(BYTE inMethod) { LODMethod = inMethod; }
// 8244bee0
INT UParticleSystem::GetLODLevelCount() { return LODDistances.Num(); }
// 8244bee8
FLOAT UParticleSystem::GetLODDistance(INT LODLevelIndex) { return LODLevelIndex < LODDistances.Num() ? LODDistances(LODLevelIndex) : -1.f; }
// 8244bf18
UBOOL UParticleSystem::SetLODDistance(INT LODLevelIndex, FLOAT inDistance)
{
    if (LODLevelIndex >= LODDistances.Num())
        return 0;
    LODDistances(LODLevelIndex) = inDistance;
    return 1;
}

// 823fe148
void UPrimitiveComponent::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("bAcceptsLights")))
        InvalidateLightingCache();
    // the channels of static geometry are only for what does not move
    if (!HasStaticShadowing()) {
        LightingChannels.BSP = 0;
        LightingChannels.Static = 0;
        LightingChannels.CompositeDynamic = 0;
    }
    UActorComponent::PostEditChange(property);
}
