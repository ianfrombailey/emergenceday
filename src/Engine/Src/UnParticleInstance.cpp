// the instances of emitters: one for every emitter of a running particle system.
#include "UnParticle.h"
#include "UnClass.h"
#include <cstring>

// the highest level of detail
static UParticleLODLevel* GetFirstLevel(const UParticleEmitter* emitter)
{
    return emitter->LODLevels.Num() > 0 ? emitter->LODLevels(0) : nullptr;
}

// 82461db0
void FEmitterInstance::InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL)
{
    SpriteTemplate = emitter;
    Component = component;
    SetupEmitterDuration();
}

// 824623d0: room for more particles, it is never made smaller. setPeak notes the size in the emitter for the next instance.
void FEmitterInstance::Resize(INT newMaxActiveParticles, UBOOL setPeak)
{
    if (newMaxActiveParticles > MaxActiveParticles) {
        ParticleData = static_cast<BYTE*>(appRealloc(ParticleData, newMaxActiveParticles * ParticleStride));
        std::memset(ParticleData + MaxActiveParticles * ParticleStride, 0, (newMaxActiveParticles - MaxActiveParticles) * ParticleStride);
        if (!ParticleIndices)
            MaxActiveParticles = 0;
        ParticleIndices = static_cast<WORD*>(appRealloc(ParticleIndices, newMaxActiveParticles * sizeof(WORD)));
        for (INT i = MaxActiveParticles; i < newMaxActiveParticles; i++)
            ParticleIndices[i] = static_cast<WORD>(i);
        MaxActiveParticles = newMaxActiveParticles;
    }
    if (setPeak) {
        UParticleLODLevel* level = GetFirstLevel(SpriteTemplate);
        if (MaxActiveParticles > level->PeakActiveParticles)
            level->PeakActiveParticles = MaxActiveParticles;
    }
}

// 82462f00
void FEmitterInstance::Rewind()
{
    SecondsSinceCreation = 0.f;
    EmitterTime = 0.f;
    LoopCount = 0;
    ResetBurstList();
}

// 82463338: the payload of the sub image modules, that is the first one of all
DWORD FEmitterInstance::RequiredBytes()
{
    const UParticleLODLevel* level = GetFirstLevel(SpriteTemplate);
    const BYTE method = level->RequiredModule->InterpolationMethod;
    if (method == PSUVIM_None)
        return 0;
    SubUVDataOffset = PayloadOffset;
    DWORD bytes = 5 * sizeof(FLOAT);
    if (method == PSUVIM_Random)
        bytes += sizeof(FLOAT);
    if (Cast<UParticleModuleTypeDataMesh>(level->TypeDataModule))
        bytes += sizeof(FLOAT);
    return bytes;
}

// 82463410
BYTE* FEmitterInstance::GetModuleInstanceData(UParticleModule* module)
{
    if (!InstanceData)
        return nullptr;
    const DWORD* offset = ModuleInstanceOffsets.Find(module);
    return offset && *offset < InstancePayloadSize ? InstanceData + *offset : nullptr;
}

// 82463480
void FEmitterInstance::ResetBurstList()
{
    if (!SpriteTemplate)
        return;
    for (INT i = 0; i < SpriteTemplate->LODLevels.Num(); i++)
        if (const UParticleLODLevel* level = SpriteTemplate->LODLevels(i))
            for (INT burst = 0; burst < level->RequiredModule->BurstList.Num(); burst++)
                BurstFired(level->Level)(burst) = 0;
}

// 82463528
FLOAT FEmitterInstance::GetCurrentBurstRateOffset(FLOAT& deltaTime, INT& burst)
{
    FLOAT rate = 0.f;
    const UParticleLODLevel* level = SpriteTemplate->GetCurrentLODLevel(this);
    for (INT i = 0; i < level->RequiredModule->BurstList.Num(); i++) {
        const FParticleBurst& entry = level->RequiredModule->BurstList(i);
        UBOOL& fired = BurstFired(level->Level)(i);
        if (fired || !(EmitterTime >= entry.Time))
            continue;
        if (deltaTime < 0.00001f)
            deltaTime = 0.00001f;
        rate += entry.Count / deltaTime;
        burst += entry.Count;
        fired = 1;
    }
    return rate;
}

// 82463ef0
void FEmitterInstance::PreSpawn(FBaseParticle& particle)
{
    std::memset(static_cast<void*>(&particle), 0, ParticleSize);
    if (!SpriteTemplate->GetCurrentLODLevel(this)->RequiredModule->bUseLocalSpace)
        particle.Location = Location;
}

// 82463f78
UBOOL FEmitterInstance::HasCompleted()
{
    if (!SpriteTemplate)
        return 1;
    const INT loops = SpriteTemplate->GetCurrentLODLevel(this)->RequiredModule->EmitterLoops;
    if (loops == 0 || SecondsSinceCreation < EmitterDuration * loops)
        return 0;
    return ActiveParticles <= 0;
}

// 82464018: spreads new particles over the way of the instance, and over the time of the frame
void FEmitterInstance::PostSpawn(FBaseParticle& particle, FLOAT interpolation, FLOAT spawnTime)
{
    if (!SpriteTemplate->GetCurrentLODLevel(this)->RequiredModule->bUseLocalSpace) {
        const FVector way = OldLocation - Location;
        if (Dot(way, way) > 1.f)
            particle.Location = particle.Location + way * interpolation;
    }
    particle.OldLocation = particle.Location;
    particle.Location = particle.Velocity * spawnTime + particle.Location;
}

// 82464178: swaps every particle behind the end of the list
void FEmitterInstance::KillAllParticles()
{
    for (INT i = ActiveParticles - 1; i >= 0; i--) {
        const WORD index = ParticleIndices[i];
        ParticleIndices[i] = ParticleIndices[ActiveParticles - 1];
        ParticleIndices[ActiveParticles - 1] = index;
        ActiveParticles--;
    }
}
