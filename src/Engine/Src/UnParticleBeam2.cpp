// the life of an instance of the second kind of beam emitters: every particle is a beam from a source to a target.
#include "UnParticle.h"
#include "UnClass.h"
#include <cstring>

// 82466b18
void FParticleBeam2EmitterInstance::InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL)
{
    Component = component;
    SpriteTemplate = emitter;
    SetupEmitterDuration();
    const UParticleLODLevel* first = emitter->LODLevels.Num() > 0 ? emitter->LODLevels(0) : nullptr;
    BeamTypeData = static_cast<UParticleModuleTypeDataBeam2*>(first->TypeDataModule);
    // beams are always in the world
    if (first->RequiredModule->bUseLocalSpace)
        first->RequiredModule->bUseLocalSpace = 0;
    SourceModule = nullptr;
    TargetModule = nullptr;
    NoiseModule = nullptr;
    if (BeamTypeData->MaxBeamCount == 0)
        BeamTypeData->MaxBeamCount = 1;
    FirstEmission = 1;
    LastEmittedParticleIndex = -1;
    TickCount = 0;
    ForceSpawnCount = 0;
    BeamCount = BeamTypeData->MaxBeamCount;
    BeamMethod = BeamTypeData->BeamMethod;
    TextureTiles.Empty();
    TextureTiles.AddItem(BeamTypeData->TextureTile);
    UserSetSourceArray.Empty();
    UserSetSourceTangentArray.Empty();
    UserSetSourceStrengthArray.Empty();
    UserSetTargetArray.Empty();
    UserSetTargetTangentArray.Empty();
    UserSetTargetStrengthArray.Empty();
    ResolveSource();
    ResolveTarget();
}

// 82466d60
void FParticleBeam2EmitterInstance::Init()
{
    SetupBeamModules();
    FEmitterInstance::Init();
}

// 82468620: takes the modules of beams out of the lists of the level
void FParticleBeam2EmitterInstance::SetupBeamModules()
{
    UParticleLODLevel* first = SpriteTemplate->LODLevels.Num() > 0 ? SpriteTemplate->LODLevels(0) : nullptr;
    for (INT i = 0; i < first->Modules.Num(); i++) {
        UParticleModule* module = first->Modules(i);
        if (module->GetModuleType() != EPMT_Beam)
            continue;
        if (module->IsA(UParticleModuleBeamSource::StaticClass()))
            SourceModule = Cast<UParticleModuleBeamSource>(module);
        else if (module->IsA(UParticleModuleBeamTarget::StaticClass()))
            TargetModule = Cast<UParticleModuleBeamTarget>(module);
        else if (module->IsA(UParticleModuleBeamNoise::StaticClass()))
            NoiseModule = Cast<UParticleModuleBeamNoise>(module);
        else
            continue;
        RemoveFirst(first->UpdateModules, module);
        RemoveFirst(first->SpawnModules, module);
    }
}

AActor* FindActorParameter(const UParticleSystemComponent* component, FName name)
{
    for (INT i = 0; i < component->InstanceParameters.Num(); i++)
        if (component->InstanceParameters(i).Name == name)
            return component->InstanceParameters(i).Actor;
    return nullptr;
}
// 824688b0: the emitter or the actor that the source module names, it is only looked for until there is one
void FParticleBeam2EmitterInstance::ResolveSource()
{
    if (!SourceModule || SourceModule->SourceName == FName(NAME_None))
        return;
    const BYTE method = SourceModule->SourceMethod;
    if (method == PEB2STM_Emitter || method == PEB2STM_Particle) {
        if (!SourceEmitter)
            SourceEmitter = FindEmitterInstance(Component, SourceModule->SourceName);
    } else if (method == PEB2STM_Actor && !SourceActor)
        SourceActor = FindActorParameter(Component, SourceModule->SourceName);
}
// 824689d8
void FParticleBeam2EmitterInstance::ResolveTarget()
{
    if (!TargetModule || TargetModule->TargetName == FName(NAME_None))
        return;
    const BYTE method = TargetModule->TargetMethod;
    if (method == PEB2STM_Emitter) {
        if (!TargetEmitter)
            TargetEmitter = FindEmitterInstance(Component, TargetModule->TargetName);
    } else if (method == PEB2STM_Actor && !TargetActor)
        TargetActor = FindActorParameter(Component, TargetModule->TargetName);
}

// 82466d98: only the first level of detail is used
void FParticleBeam2EmitterInstance::Tick(FLOAT deltaTime, UBOOL bSuppressSpawning)
{
    if (!Component)
        return;
    StoreLocation();
    SecondsSinceCreation += deltaTime;
    EmitterTime = SecondsSinceCreation;
    UParticleLODLevel* level = SpriteTemplate->LODLevels.Num() > 0 ? SpriteTemplate->LODLevels(0) : nullptr;
    const UParticleModuleRequired& required = *level->RequiredModule;
    if (EmitterDuration > 0.0001)
        EmitterTime = static_cast<FLOAT>(std::fmod(static_cast<DOUBLE>(SecondsSinceCreation), static_cast<DOUBLE>(EmitterDuration)));
    FLOAT delay = required.EmitterDelay;
    if (!(SecondsSinceCreation - LoopCount * EmitterDuration < EmitterDuration)) {
        LoopCount++;
        ResetBurstList();
        // the loops after the first one are shorter when only that one is delayed
        if (LoopCount == 1 && required.bDelayFirstLoopOnly && (required.EmitterLoops == 0 || required.EmitterLoops > 1)) {
            for (INT i = 0; i < SpriteTemplate->LODLevels.Num(); i++) {
                const UParticleLODLevel* other = SpriteTemplate->LODLevels(i);
                EmitterDurations(other->Level) -= other->RequiredModule->EmitterDelay;
            }
            EmitterDuration = EmitterDurations(CurrentLODLevelIndex);
        }
    }
    if (required.bDelayFirstLoopOnly && LoopCount > 0)
        delay = 0.f;
    EmitterTime -= delay;
    KillParticles();

    if (!bSuppressSpawning && MaySpawn(required, EmitterDuration, 0)) {
        const FLOAT rate = GetValue(required.SpawnRate, EmitterTime, Component);
        INT burst = 0;
        FLOAT burstRate = GetCurrentBurstRateOffset(deltaTime, burst);
        FLOAT sum = burstRate + rate;
        if (ActiveParticles < BeamCount) {
            if (!(sum > 0.f))
                sum = 1.f / deltaTime;
            if (BeamTypeData->bAlwaysOn) {
                burst = BeamCount;
                if (deltaTime > 0.0001) {
                    burstRate = BeamCount / deltaTime;
                    sum = burstRate + sum;
                }
            }
        }
        if (sum > 0.f)
            SpawnFraction = Spawn(SpawnFraction, sum, deltaTime, burst, burstRate);
    }
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        particle.RotationRate = particle.BaseRotationRate;
        particle.Velocity = particle.BaseVelocity;
        particle.Size = particle.BaseSize;
        particle.RelativeTime = particle.OneOverMaxLifetime * deltaTime + particle.RelativeTime;
    }

    UParticleModuleTypeDataBase* typeData = level->TypeDataModule ? Cast<UParticleModuleTypeDataBase>(level->TypeDataModule) : nullptr;
    if (typeData)
        typeData->PreUpdate(this, TypeDataOffset, deltaTime);
    const auto update = [&](UParticleModule* module) {
        if (module && module->bEnabled)
            module->Update(this, GetModuleDataOffset(module), deltaTime);
    };
    for (INT i = 0; i < level->UpdateModules.Num(); i++)
        update(level->UpdateModules(i));
    if (typeData) {
        update(SourceModule);
        update(TargetModule);
        update(NoiseModule);
        typeData->Update(this, TypeDataOffset, deltaTime);
        typeData->PostUpdate(this, TypeDataOffset, deltaTime);
    }
    UpdateBoundingBox(deltaTime);
    if (!bSuppressSpawning)
        FirstEmission = 0;
    EmitterTime += delay;
    IsRenderDataDirty = 1;
    TickCount++;
}
// 82467438
void FParticleBeam2EmitterInstance::TickLOD(UParticleLODLevel*, UParticleLODLevel*, FLOAT, FLOAT deltaTime, UBOOL bSuppressSpawning)
{
    Tick(deltaTime, bSuppressSpawning);
}

// 82467450: both ends of every beam with the room for the noise around them
void FParticleBeam2EmitterInstance::UpdateBoundingBox(FLOAT deltaTime)
{
    if (!Component)
        return;
    FLOAT largest = 1.f;
    ParticleBoundingBox = FBox{};
    AddPoint(ParticleBoundingBox, GetOrigin(Component));

    FLOAT low = 0.f, high = 0.f;
    if (NoiseModule) {
        const FRawDistributionVector& range = NoiseModule->NoiseRange;
        if (range.LookupTable.Num() != 0) {
            low = range.LookupTable(0);
            high = range.LookupTable(1);
        } else
            range.Distribution->GetOutRange(low, high);
    }
    const FVector noiseLow = MakeVector(low, low, low), noiseHigh = MakeVector(high, high, high);
    const auto add = [&](const FVector& point) {
        AddPoint(ParticleBoundingBox, point);
        AddPoint(ParticleBoundingBox, point + noiseLow);
        AddPoint(ParticleBoundingBox, point + noiseHigh);
    };

    const FVector scale = GetParticleScale();
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        INT offset = TypeDataOffset;
        const FBeam2DataPointers data = BeamTypeData->GetDataPointers(this, particle, offset);
        particle.OldLocation = particle.Location;
        particle.Location = particle.Location + particle.Velocity * deltaTime;
        add(particle.Location);
        add(data.Beam->SourcePoint);
        add(data.Beam->TargetPoint);
        particle.Rotation = WrapAngle(particle.RotationRate * deltaTime + particle.Rotation);
        largest = Larger(largest, GetLargestSide(Multiply(particle.Size, scale)));
    }
    const FVector border = MakeVector(largest, largest, largest);
    ParticleBoundingBox = {ParticleBoundingBox.Min - border, ParticleBoundingBox.Max + border, 1};
}

// 82467f50
DWORD FParticleBeam2EmitterInstance::RequiredBytes() { return FEmitterInstance::RequiredBytes() + sizeof(FLOAT); }

// 82467f78: never more than BeamCount beams, and at least one when there is none
FLOAT FParticleBeam2EmitterInstance::Spawn(FLOAT oldLeftover, FLOAT rate, FLOAT deltaTime, INT burst, FLOAT burstTime)
{
    const FLOAT sum = rate * deltaTime + oldLeftover;
    const FLOAT step = 1.f / rate;
    const FLOAT startTime = step * oldLeftover + deltaTime - step;
    INT number = appTrunc(static_cast<FLOAT>(std::floor(static_cast<DOUBLE>(sum))));
    FLOAT leftover = sum - number;
    if (number < burst)
        number = burst;
    if (burstTime > 0.0001) {
        leftover -= burstTime / burst;
        if (leftover < 0.f)
            leftover = 0.f;
    }
    if (ActiveParticles == 0 && number == 0)
        number = 1;
    if (ActiveParticles + number > BeamCount)
        number = BeamCount - ActiveParticles;
    MakeRoom(number, deltaTime);

    UParticleLODLevel* level = SpriteTemplate->LODLevels.Num() > 0 ? SpriteTemplate->LODLevels(0) : nullptr;
    const auto spawn = [&](UParticleModule* module, FLOAT spawnTime) {
        if (module && module->bEnabled)
            module->Spawn(this, GetModuleDataOffset(module), spawnTime);
    };
    for (INT i = 0; i < number; i++) {
        const INT index = ParticleIndices[ActiveParticles];
        FBaseParticle& particle = *GetNewParticle();
        const FLOAT spawnTime = startTime - i * step;
        PreSpawn(particle);
        for (INT m = 0; m < level->SpawnModules.Num(); m++)
            spawn(level->SpawnModules(m), spawnTime);
        spawn(SourceModule, deltaTime);
        spawn(TargetModule, deltaTime);
        spawn(NoiseModule, deltaTime);
        if (level->TypeDataModule)
            level->TypeDataModule->Spawn(this, TypeDataOffset, spawnTime);
        PostSpawn(particle, 1.f - static_cast<FLOAT>(i + 1) / number, spawnTime);
        ActiveParticles++;
        LastEmittedParticleIndex = index;
    }
    if (ForceSpawnCount > 0)
        ForceSpawnCount = 0;
    return leftover;
}
// 8246b168
FLOAT FParticleBeam2EmitterInstance::SpawnLOD(UParticleLODLevel*, UParticleLODLevel*, FLOAT, FLOAT oldLeftover, FLOAT rate, FLOAT deltaTime,
                                              INT burst, FLOAT burstTime)
{
    return Spawn(oldLeftover, rate, deltaTime, burst, burstTime);
}

// 8246b190
void FParticleBeam2EmitterInstance::PreSpawn(FBaseParticle& particle)
{
    FEmitterInstance::PreSpawn(particle);
    if (BeamTypeData)
        BeamTypeData->PreSpawn(this, &particle);
}

// 82468af8: the strips of all beams are one, four more triangles without a size join two of them
void FParticleBeam2EmitterInstance::CountVerticesAndTriangles()
{
    const INT sheets = BeamTypeData->Sheets != 0 ? BeamTypeData->Sheets : 1;
    INT vertices = 0, triangles = 0;
    TrianglesPerSheet.Empty(ActiveParticles);
    TrianglesPerSheet.AddZeroed(ActiveParticles);
    for (INT i = 0; i < ActiveParticles; i++) {
        INT offset = TypeDataOffset;
        const INT count = BeamTypeData->GetDataPointers(this, *GetParticle(i), offset).Beam->TriangleCount;
        TrianglesPerSheet(i) = count;
        if (count <= 0)
            continue;
        vertices += (count + 2) * sheets;
        triangles += (count + 4) * sheets - 4;
        if (i < ActiveParticles - 1)
            triangles += 4;
    }
    BeamVertexCount = vertices;
    BeamTriangleCount = triangles;
}

FDynamicBeam2EmitterData::FDynamicBeam2EmitterData(INT activeParticles, INT stride, FMaterialInstance* material)
    : FDynamicSpriteEmitterDataBase(DET_Beam2, 0, stride, material, -1)
{
    ActiveParticles = MaxParticles = activeParticles;
    if (activeParticles > 0)
        ParticleData = static_cast<BYTE*>(appRealloc(ParticleData, activeParticles * stride));
}

// 82468ca0
FDynamicEmitterDataBase* FParticleBeam2EmitterInstance::GetDynamicData(UBOOL bSelected)
{
    const UParticleLODLevel* first = SpriteTemplate && SpriteTemplate->LODLevels.Num() > 0 ? SpriteTemplate->LODLevels(0) : nullptr;
    if (!first || !first->RequiredModule->bEnabled || ActiveParticles <= 0)
        return nullptr;
    auto* data = new FDynamicBeam2EmitterData(ActiveParticles, ParticleStride, GetSpriteMaterial(SpriteTemplate, bSelected));
    if (Component)
        data->Scale = GetParticleScale();
    CountVerticesAndTriangles();
    data->TrianglesPerSheet = TrianglesPerSheet;
    data->VertexCount = BeamVertexCount;
    data->TrianglesToRender = BeamTriangleCount;
    data->ScreenAlignment = static_cast<UParticleSpriteEmitter*>(SpriteTemplate)->ScreenAlignment;
    data->Offsets = BeamTypeData->GetDataPointerOffsets(this, TypeDataOffset);
    data->bUseSource = SourceModule != nullptr;
    data->bUseTarget = TargetModule != nullptr;
    data->TessellationFactor = BeamTypeData->TessellationFactor > 0 ? BeamTypeData->TessellationFactor : 1;
    data->Sheets = BeamTypeData->Sheets > 0 ? BeamTypeData->Sheets : 1;
    data->TextureTile = BeamTypeData->TextureTile;
    data->TextureTileDistance = BeamTypeData->TextureTileDistance;
    data->InterpolationPoints = BeamTypeData->InterpolationPoints;

    if (NoiseModule) {
        data->bLowFreqNoise_Enabled = NoiseModule->bLowFreq_Enabled;
        data->bSmoothNoise_Enabled = NoiseModule->bSmooth;
    }
    if (NoiseModule && NoiseModule->bLowFreq_Enabled) {
        // the original stops the game here: noise and points between the ends do not go together
        if (BeamTypeData->InterpolationPoints > 0)
            __builtin_trap();
        data->NoiseFrequency = NoiseModule->Frequency > 0 ? NoiseModule->Frequency : 1;
        data->NoiseTessellation = NoiseModule->NoiseTessellation > 0 ? NoiseModule->NoiseTessellation : 1;
        data->NoiseTangentStrength = GetValue(NoiseModule->NoiseTangentStrength, EmitterTime);
        data->NoiseRangeScale = GetValue(NoiseModule->NoiseRangeScale, EmitterTime, Component);
        data->NoiseSpeed = GetValue(NoiseModule->NoiseSpeed, EmitterTime);
        data->NoiseLockTime = NoiseModule->NoiseLockTime;
        data->NoiseLockRadius = NoiseModule->NoiseLockRadius;
        data->bTargetNoise = NoiseModule->bTargetNoise;
        data->NoiseTension = NoiseModule->NoiseTension;
    } else
        data->TessellationFactor = BeamTypeData->InterpolationPoints != 0 ? BeamTypeData->InterpolationPoints : 1;

    INT indices = 0;
    for (INT i = 0; i < ActiveParticles; i++) {
        INT offset = TypeDataOffset;
        const INT triangles = BeamTypeData->GetDataPointers(this, *GetParticle(i), offset).Beam->TriangleCount;
        if (triangles <= 0)
            continue;
        if (indices == 0)
            indices = 2;
        indices += data->Sheets * triangles + 4 * data->Sheets - 4;
        if (i > 0)
            indices += 4;
    }
    data->IndexCount = indices;
    data->IndexStride = indices > 15000 ? sizeof(DWORD) : sizeof(WORD);

    for (INT i = 0; i < ActiveParticles; i++)
        std::memcpy(data->ParticleData + i * ParticleStride, GetParticle(i), ParticleStride);
    return data;
}

// 8246cd08: the copy for the renderer is counted at its largest
void FParticleBeam2EmitterInstance::GetAllocatedSize(INT& used, INT& allocated)
{
    constexpr INT VERTEX_BYTES = 0x40;
    const INT capacity = MaxActiveParticles * ParticleStride;
    const INT dynamicData = capacity + MaxActiveParticles * VERTEX_BYTES + static_cast<INT>(sizeof(FDynamicBeam2EmitterData));
    used = static_cast<INT>(sizeof(*this)) + ActiveParticles * ParticleStride + dynamicData;
    allocated = static_cast<INT>(sizeof(*this)) + capacity + dynamicData;
}
