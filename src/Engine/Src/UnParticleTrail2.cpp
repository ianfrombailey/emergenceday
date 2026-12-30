// the life of an instance of the second kind of trail emitters: the particles are the points of a trail behind a source.
#include "UnParticle.h"
#include "UnClass.h"
#include "EngineEnums.h"
#include <cstring>

const FParticleEmitterInstanceType FParticleTrail2EmitterInstance::StaticType = {TEXT("FParticleTrail2EmitterInstance"), &FEmitterInstance::StaticType};

static UParticleLODLevel* GetFirstLevel(const UParticleEmitter* emitter)
{
    return emitter->LODLevels.Num() > 0 ? emitter->LODLevels(0) : nullptr;
}
static INT AtLeastOne(INT count) { return count != 0 ? count : 1; }

FTrail2TypeDataPayload& FParticleTrail2EmitterInstance::GetTrailData(FBaseParticle& particle)
{
    INT offset = TypeDataOffset;
    return *TrailTypeData->GetDataPointers(this, particle, offset);
}
FTrail2TypeDataPayload& FParticleTrail2EmitterInstance::GetTrailData(INT slot)
{
    return GetTrailData(*reinterpret_cast<FBaseParticle*>(ParticleData + slot * ParticleStride));
}
INT FParticleTrail2EmitterInstance::GetMaxPoints() const { return MaxTrailCount * TrailTypeData->MaxParticleInTrailCount; }

// 82469820
void FParticleTrail2EmitterInstance::InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL)
{
    Component = component;
    SpriteTemplate = emitter;
    SetupEmitterDuration();
    TrailTypeData = static_cast<UParticleModuleTypeDataTrail2*>(GetFirstLevel(emitter)->TypeDataModule);
    SourceModule = nullptr;
    SourceOffset = 0;
    SpawnModule = nullptr;
    SpawnOffset = 0;
    TaperModule = nullptr;
    TaperOffset = 0;
    if (TrailTypeData->MaxTrailCount == 0)
        TrailTypeData->MaxTrailCount = 1;
    if (TrailTypeData->MaxParticleInTrailCount == 0)
        TrailTypeData->MaxParticleInTrailCount = 1;
    MaxTrailCount = TrailTypeData->MaxTrailCount;
    TrailSpawnTimes.AddZeroed(MaxTrailCount);
    // the original adds these twice, only the first half is used
    SourceDistanceTravelled.AddZeroed(MaxTrailCount);
    LastSourcePosition.AddZeroed(MaxTrailCount);
    LastSpawnPosition.AddZeroed(MaxTrailCount);
    CurrentSourcePosition.AddZeroed(MaxTrailCount);
    LastSpawnTangent.AddZeroed(MaxTrailCount);
    CurrentSourceTangent.AddZeroed(MaxTrailCount);
    SourceDistanceTravelled.AddZeroed(MaxTrailCount);
    TickCount = 0;
    ForceSpawnCount = 0;
    VertexCount = 0;
    TriangleCount = 0;
    FirstEmission = 1;
    LastEmittedParticleIndex = -1;
    LastSelectedParticleIndex = -1;
    TextureTiles.Empty();
    TextureTiles.AddItem(TrailTypeData->TextureTile);
    ResolveSource();
}

// 82469b18
void FParticleTrail2EmitterInstance::Init()
{
    FEmitterInstance::Init();
    SetupTrailModules();
}

// 8246b538: takes the modules of trails out of the lists of the level
void FParticleTrail2EmitterInstance::SetupTrailModules()
{
    UParticleLODLevel* first = GetFirstLevel(SpriteTemplate);
    for (INT i = 0; i < first->Modules.Num(); i++) {
        UParticleModule* module = first->Modules(i);
        if (module->GetModuleType() != EPMT_Trail)
            continue;
        const DWORD* offset = ModuleOffsets.Find(module);
        if (module->IsA(UParticleModuleTrailSource::StaticClass())) {
            SourceModule = Cast<UParticleModuleTrailSource>(module);
            if (offset)
                SourceOffset = *offset;
        } else if (module->IsA(UParticleModuleTrailSpawn::StaticClass())) {
            SpawnModule = Cast<UParticleModuleTrailSpawn>(module);
            if (offset)
                SpawnOffset = *offset;
        } else if (module->IsA(UParticleModuleTrailTaper::StaticClass())) {
            TaperModule = Cast<UParticleModuleTrailTaper>(module);
            if (offset)
                TaperOffset = *offset;
        } else
            continue;
        RemoveFirst(first->UpdateModules, module);
        RemoveFirst(first->SpawnModules, module);
    }
}

// 8246b820: the emitter or the actor that the source module names, and the offsets that the component has for it
void FParticleTrail2EmitterInstance::ResolveSource()
{
    if (!SourceModule || SourceModule->SourceName == FName(NAME_None))
        return;
    if (SourceModule->SourceMethod == PET2SRCM_Particle) {
        if (!SourceEmitter)
            SourceEmitter = FindEmitterInstance(Component, SourceModule->SourceName);
        return;
    }
    if (SourceModule->SourceMethod != PET2SRCM_Actor || SourceActor)
        return;
    SourceActor = FindActorParameter(Component, SourceModule->SourceName);
    if (SourceModule->SourceOffsetCount <= 0)
        return;
    for (INT i = 0; i < Component->InstanceParameters.Num(); i++) {
        const FParticleSysParam& parameter = Component->InstanceParameters(i);
        const FString name = parameter.Name.ToString();
        const TCHAR* found = appStrstr(*name, TEXT("TrailSourceOffset"));
        if (!found)
            continue;
        // the original reads the number from the start of the word, so it is always 0
        const INT index = appAtoi(found);
        if (index < 0)
            continue;
        if (parameter.ParamType == PSPT_Vector)
            SourceOffsets.InsertItem(parameter.Vector, index);
        else if (parameter.ParamType == PSPT_Scalar)
            SourceOffsets.InsertItem(MakeVector(parameter.Scalar, 0.f, 0.f), index);
    }
}

// 82469b50: only the first level of detail is used
void FParticleTrail2EmitterInstance::Tick(FLOAT deltaTime, UBOOL bSuppressSpawning)
{
    if (!Component)
        return;
    StoreLocation();
    SecondsSinceCreation += deltaTime;
    EmitterTime = SecondsSinceCreation;
    UParticleLODLevel* level = GetFirstLevel(SpriteTemplate);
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
    UpdateSourcePositions();
    KillParticles();

    // the way of the sources since the last particle
    for (INT i = 0; i < ActiveParticles; i++) {
        const FTrail2TypeDataPayload& data = GetTrailData(*GetParticle(i));
        if (data.GetPlace() != TRAIL_Start)
            continue;
        const INT trail = data.TrailIndex;
        const FVector last = LastSourcePosition(trail);
        const FVector current = SourceModule ? CurrentSourcePosition(trail) : GetOrigin(Component);
        const FVector way = current - last;
        const FLOAT distance = std::sqrt(way.X * way.X + way.Z * way.Z + way.Y * way.Y);
        SourceDistanceTravelled(trail) += distance;
        if (distance > 0.0001)
            LastSourcePosition(trail) = current;
    }

    // unlike sprites and beams, a trail spawns during its delay too
    const INT loops = required.EmitterLoops;
    if (!bSuppressSpawning && (loops == 0 || LoopCount < loops || SecondsSinceCreation < loops * EmitterDuration)) {
        const FLOAT rate = GetValue(required.SpawnRate, EmitterTime, Component);
        INT burst = 0;
        const FLOAT burstRate = GetCurrentBurstRateOffset(deltaTime, burst);
        FLOAT sum = rate + burstRate;
        if (ActiveParticles < MaxTrailCount && !(sum > 0.0001))
            sum = 1.f / deltaTime;
        UBOOL spawn = 1;
        if (SpawnModule && SpawnModule->bEnabled) {
            const INT most = GetMaxPoints();
            INT count = SpawnModule->GetSpawnCount(this);
            if (ActiveParticles + count > most) {
                count = most - ActiveParticles - 1;
                if (count < 0)
                    count = 0;
            }
            if (ActiveParticles < most && count != 0) {
                SpawnFraction = 0.f;
                sum = count / deltaTime;
                burst = count;
            }
        } else if (ActiveParticles > 0 && SourceDistanceTravelled(0) == 0.f)
            spawn = 0; // a source that does not move leaves no trail
        if (spawn && sum > 0.f)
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
    const auto update = [&](UParticleModule* module, INT offset) {
        if (module && module->bEnabled)
            module->Update(this, offset, deltaTime);
    };
    for (INT i = 0; i < level->UpdateModules.Num(); i++)
        update(level->UpdateModules(i), GetModuleDataOffset(level->UpdateModules(i)));
    if (typeData) {
        update(SourceModule, SourceOffset);
        update(SpawnModule, SpawnOffset);
        update(TaperModule, TaperOffset);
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

// 8246bb58: where the source of every trail is now
void FParticleTrail2EmitterInstance::UpdateSourcePositions()
{
    const FMatrix& matrix = Component->LocalToWorld;
    FVector position = GetOrigin(Component);
    FVector tangent = MakeVector(matrix.XPlane.X, matrix.XPlane.Y, matrix.XPlane.Z);
    if (!SourceModule)
        NormalizeInPlace(tangent);
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        FTrail2TypeDataPayload& data = GetTrailData(particle);
        if (data.GetPlace() != TRAIL_Start)
            continue;
        if (SourceModule)
            SourceModule->ResolveSourcePoint(this, particle, data, position, tangent);
        CurrentSourcePosition(data.TrailIndex) = position;
    }
}

// 8246a3b8: the points with their size around them
void FParticleTrail2EmitterInstance::UpdateBoundingBox(FLOAT deltaTime)
{
    if (!Component)
        return;
    FLOAT largest = 1.f;
    ParticleBoundingBox = FBox{};
    const UBOOL bLocal = GetFirstLevel(SpriteTemplate)->RequiredModule->bUseLocalSpace;
    if (!bLocal)
        AddPoint(ParticleBoundingBox, GetOrigin(Component));
    const FVector scale = GetParticleScale();
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        particle.OldLocation = particle.Location;
        particle.Location = particle.Location + particle.Velocity * deltaTime;
        const FVector size = Multiply(particle.Size, scale);
        AddPoint(ParticleBoundingBox, particle.Location);
        AddPoint(ParticleBoundingBox, particle.Location + size);
        AddPoint(ParticleBoundingBox, particle.Location - size);
        particle.Rotation = WrapAngle(particle.RotationRate * deltaTime + particle.Rotation);
        largest = Larger(largest, GetLargestSide(size));
    }
    const FVector border = MakeVector(largest, largest, largest);
    ParticleBoundingBox = {ParticleBoundingBox.Min - border, ParticleBoundingBox.Max + border, 1};
    if (bLocal)
        ParticleBoundingBox = TransformBox(ParticleBoundingBox, Component->LocalToWorld);
}

// 8246a9b0: a new particle goes in front of the trail, the first one starts it
FLOAT FParticleTrail2EmitterInstance::Spawn(FLOAT oldLeftover, FLOAT rate, FLOAT deltaTime, INT burst, FLOAT burstTime)
{
    if (!TrailTypeData)
        return oldLeftover;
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
    UBOOL bStartTrail = ActiveParticles == 0;
    if (bStartTrail && number == 0)
        number = 1;
    if (number >= 1 && number < TrailCount)
        number = TrailCount;
    const INT most = GetMaxPoints();
    if (ActiveParticles + number > most) {
        number = most - ActiveParticles - 1;
        if (number < 0)
            number = 0;
    }
    MakeRoom(number, deltaTime);

    UParticleLODLevel* level = GetFirstLevel(SpriteTemplate);
    const auto spawn = [&](UParticleModule* module, INT offset, FLOAT spawnTime) {
        if (module && module->bEnabled)
            module->Spawn(this, offset, spawnTime);
    };
    for (INT i = 0; i < number && ActiveParticles + 1 < most; i++) {
        const INT slot = ParticleIndices[ActiveParticles];
        FBaseParticle& particle = *GetNewParticle();
        FTrail2TypeDataPayload& data = GetTrailData(particle);
        const FLOAT spawnTime = startTime - i * step;
        PreSpawn(particle);
        for (INT m = 0; m < level->SpawnModules.Num(); m++)
            spawn(level->SpawnModules(m), GetModuleDataOffset(level->SpawnModules(m)), spawnTime);
        // a trail needs particles that live for a while
        if (1.f / particle.OneOverMaxLifetime < 0.001f)
            particle.OneOverMaxLifetime = 999.99994f;
        spawn(SourceModule, SourceOffset, deltaTime);
        spawn(SpawnModule, SpawnOffset, deltaTime);
        spawn(TaperModule, TaperOffset, deltaTime);
        if (level->TypeDataModule)
            level->TypeDataModule->Spawn(this, TypeDataOffset, spawnTime);
        PostSpawn(particle, 1.f - static_cast<FLOAT>(i + 1) / number, spawnTime);

        SourceDistanceTravelled(data.TrailIndex) = 0.f;
        LastSpawnPosition(data.TrailIndex) = LastSourcePosition(data.TrailIndex);
        LastSourcePosition(data.TrailIndex) = particle.Location;
        data.SetNext(TRAIL_NoParticle);
        data.SetPrevious(TRAIL_NoParticle);
        UBOOL bAdded = bStartTrail;
        bStartTrail = 0;
        for (INT k = 0; k < ActiveParticles && !bAdded; k++) {
            const INT oldSlot = ParticleIndices[k];
            if (oldSlot == slot)
                continue;
            FTrail2TypeDataPayload& old = GetTrailData(oldSlot);
            if (old.GetPlace() != TRAIL_Start)
                continue;
            old.SetPlace(old.GetNext() == TRAIL_NoParticle ? TRAIL_End : TRAIL_Middle);
            old.SetPrevious(slot);
            data.SetNext(oldSlot);
            bAdded = 1;
        }
        if (bAdded) {
            data.SetPlace(TRAIL_Start);
            data.Tangent = FVector{};
            LastEmittedParticleIndex = slot;
            ActiveParticles++;
        }
    }
    if (ForceSpawnCount > 0)
        ForceSpawnCount = 0;
    return leftover;
}

void FParticleTrail2EmitterInstance::PreSpawn(FBaseParticle& particle)
{
    FEmitterInstance::PreSpawn(particle);
    if (TrailTypeData)
        TrailTypeData->PreSpawn(this, &particle);
}

// 8246b1f0: takes the dead particles out of their trails, the neighbour becomes the new start or end
void FParticleTrail2EmitterInstance::KillParticles()
{
    for (INT i = ActiveParticles - 1; i >= 0; i--) {
        const WORD slot = ParticleIndices[i];
        FBaseParticle& particle = *GetParticle(i);
        FTrail2TypeDataPayload& data = GetTrailData(particle);
        if (!(particle.RelativeTime > 1.f))
            continue;
        const DWORD place = data.GetPlace();
        if (place == TRAIL_Start) {
            if (data.GetNext() != TRAIL_NoParticle) {
                FTrail2TypeDataPayload& next = GetTrailData(data.GetNext());
                next.SetPlace(TRAIL_Start);
                next.SetPrevious(TRAIL_NoParticle);
            }
        } else if ((place == TRAIL_End || place == TRAIL_Middle) && data.GetPrevious() != TRAIL_NoParticle) {
            // what was behind a particle in the middle is not in a trail any more
            FTrail2TypeDataPayload& previous = GetTrailData(data.GetPrevious());
            if (previous.GetPlace() != TRAIL_Start)
                previous.SetPlace(TRAIL_End);
            previous.SetNext(TRAIL_NoParticle);
        }
        data.SetNext(TRAIL_NoParticle);
        data.SetPrevious(TRAIL_NoParticle);
        ParticleIndices[i] = ParticleIndices[ActiveParticles - 1];
        ParticleIndices[ActiveParticles - 1] = slot;
        ActiveParticles--;
    }
}

// 8246bcc8: the strips of all trails are one, triangles without a size join them
void FParticleTrail2EmitterInstance::CountVerticesAndTriangles()
{
    const INT tessellation = AtLeastOne(TrailTypeData->TessellationFactor);
    const INT sheets = AtLeastOne(TrailTypeData->Sheets);
    INT trails = 0, triangles = 0;
    VertexCount = 0;
    TriangleCount = 0;
    for (INT i = 0; i < ActiveParticles; i++) {
        FTrail2TypeDataPayload& start = GetTrailData(*GetParticle(i));
        if (start.GetPlace() != TRAIL_Start)
            continue;
        INT count = 0;
        for (FTrail2TypeDataPayload* data = &start;; data = &GetTrailData(data->GetNext())) {
            // the way from the source to the first particle is not divided
            count += data->GetPlace() == TRAIL_Start ? sheets * 2 : sheets * tessellation * 2;
            if (data->GetNext() == TRAIL_NoParticle)
                break;
        }
        start.TriangleCount = count;
        VertexCount += count + 2;
        triangles += sheets * 4 + count - 2;
        trails++;
    }
    if (trails > 0)
        TriangleCount = trails * 4 + triangles - 6;
}

// 8246be90
FDynamicEmitterDataBase* FParticleTrail2EmitterInstance::GetDynamicData(UBOOL bSelected)
{
    const UParticleLODLevel* first = SpriteTemplate ? GetFirstLevel(SpriteTemplate) : nullptr;
    if (!first || !first->RequiredModule->bEnabled)
        return nullptr;
    CountVerticesAndTriangles();
    if (TriangleCount < 1 || ActiveParticles < 1)
        return nullptr;
    auto* data = new FDynamicTrail2EmitterData(MaxActiveParticles, ParticleStride, GetSpriteMaterial(SpriteTemplate, bSelected));
    if (Component)
        data->Scale = GetParticleScale();
    data->ActiveParticles = ActiveParticles;
    data->ScreenAlignment = static_cast<UParticleSpriteEmitter*>(SpriteTemplate)->ScreenAlignment;
    data->TessellationFactor = AtLeastOne(TrailTypeData->TessellationFactor);
    data->TessellationStrength = appTrunc(TrailTypeData->TessellationStrength);
    data->TessellationFactorDistance = TrailTypeData->TessellationFactorDistance;
    data->Sheets = AtLeastOne(TrailTypeData->Sheets);
    data->VertexCount = VertexCount;
    data->IndexCount = TriangleCount + 2;
    data->PrimitiveCount = TriangleCount;
    data->IndexStride = sizeof(WORD);
    data->TrailCount = TrailCount;
    data->Offsets = TrailTypeData->GetDataPointerOffsets(this, TypeDataOffset);
    if (SourceModule && SourceModule->SourceMethod == PET2SRCM_Particle)
        data->SourceParticleOffset = SourceOffset;
    std::memcpy(data->ParticleData, ParticleData, MaxActiveParticles * ParticleStride);
    std::memcpy(data->ParticleIndices, ParticleIndices, MaxActiveParticles * sizeof(WORD));
    data->TrailSpawnTimes = TrailSpawnTimes;
    data->LastSourcePosition = LastSourcePosition;
    data->LastSpawnPosition = LastSpawnPosition;
    data->CurrentSourcePosition = CurrentSourcePosition;
    data->LastSpawnTangent = LastSpawnTangent;
    data->CurrentSourceTangent = CurrentSourceTangent;
    data->SourceDistanceTravelled = SourceDistanceTravelled;
    data->SourceOffsets = SourceOffsets;
    return data;
}

// 8246cc90: the copy for the renderer is counted at its largest
void FParticleTrail2EmitterInstance::GetAllocatedSize(INT& used, INT& allocated)
{
    constexpr INT VERTEX_BYTES = 0x40, INDEX_BYTES = sizeof(WORD);
    const INT capacity = MaxActiveParticles * (ParticleStride + INDEX_BYTES);
    const INT dynamicData = capacity + MaxActiveParticles * VERTEX_BYTES + static_cast<INT>(sizeof(FDynamicTrail2EmitterData));
    used = static_cast<INT>(sizeof(*this)) + ActiveParticles * (ParticleStride + INDEX_BYTES) + dynamicData;
    allocated = static_cast<INT>(sizeof(*this)) + capacity + dynamicData;
}
