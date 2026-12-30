// the life of an emitter instance: setting it up, spawning, moving and killing its particles.
#include "UnParticle.h"
#include "UnClass.h"
#include <cstring>

// 82461d08
FEmitterInstance::~FEmitterInstance()
{
    appFree(ParticleData);
    appFree(ParticleIndices);
    appFree(InstanceData);
}

// 82464220: how long a loop of every level lasts, the delay is a part of it
void FEmitterInstance::SetupEmitterDuration()
{
    if (!SpriteTemplate)
        return;
    const INT count = SpriteTemplate->LODLevels.Num();
    if (EmitterDurations.Num() != count) {
        EmitterDurations.Empty();
        EmitterDurations.AddZeroed(count);
    }
    for (INT i = 0; i < SpriteTemplate->LODLevels.Num(); i++) {
        const UParticleLODLevel* level = SpriteTemplate->LODLevels(i);
        const UParticleModuleRequired& required = *level->RequiredModule;
        FLOAT& duration = EmitterDurations(level->Level);
        if (required.bEmitterDurationUseRange) {
            const FLOAT share = appRand() * (1.f / 32767.f);
            duration = (required.EmitterDuration - required.EmitterDurationLow) * share + required.EmitterDurationLow + required.EmitterDelay;
        } else
            duration = required.EmitterDelay + required.EmitterDuration;
        if (LoopCount == 1 && required.bDelayFirstLoopOnly && (required.EmitterLoops == 0 || required.EmitterLoops > 1))
            duration -= required.EmitterDelay;
    }
    EmitterDuration = EmitterDurations(CurrentLODLevelIndex);
}

// 82461dc0
void FEmitterInstance::Init()
{
    const UParticleLODLevel* first = SpriteTemplate->LODLevels.Num() > 0 ? SpriteTemplate->LODLevels(0) : nullptr;
    UParticleModuleRequired& required = *first->RequiredModule;

    // the payloads follow the particle: type data, modules, sub images
    ParticleSize = sizeof(FBaseParticle);
    DWORD instanceSize = 0;
    if (UParticleModule* typeData = first->TypeDataModule) {
        if (const DWORD bytes = typeData->RequiredBytes(this)) {
            TypeDataOffset = ParticleSize;
            ParticleSize += bytes;
        }
        instanceSize = typeData->RequiredBytesPerInstance(this);
    }
    for (INT i = 0; i < first->Modules.Num(); i++) {
        UParticleModule* module = first->Modules(i);
        if (!module->IsA(UParticleModuleTypeDataBase::StaticClass())) {
            if (const DWORD bytes = module->RequiredBytes(this)) {
                ModuleOffsets.Set(module, ParticleSize);
                ParticleSize += bytes;
            }
            if (const DWORD bytes = module->RequiredBytesPerInstance(this)) {
                ModuleInstanceOffsets.Set(module, instanceSize);
                instanceSize += bytes;
            }
        }
        if (UParticleModuleOrientationAxisLock* lock = Cast<UParticleModuleOrientationAxisLock>(module))
            ModuleAxisLock = lock;
    }
    if (!InstanceData || static_cast<INT>(instanceSize) > static_cast<INT>(InstancePayloadSize))
        InstanceData = static_cast<BYTE*>(appRealloc(InstanceData, instanceSize));
    InstancePayloadSize = instanceSize;
    if (InstancePayloadSize)
        std::memset(InstanceData, 0, InstancePayloadSize);

    PayloadOffset = ParticleSize;
    ParticleSize = (ParticleSize + RequiredBytes() + 15) & ~15;
    ParticleStride = CalculateParticleStride(ParticleSize);

    SpawnFraction = 0.f;
    SecondsSinceCreation = 0.f;
    TrianglesToRender = 0;
    MaxVertexIndex = 0;
    Location = OldLocation = GetOrigin(Component);
    if (!ParticleData) {
        MaxActiveParticles = 0;
        ActiveParticles = 0;
    }
    ParticleBoundingBox = FBox{};
    // the part of a life between two changes of a random image, a little less than whole
    required.RandomImageTime = required.RandomImageChanges == 0 ? 1.f : 0.99f / (required.RandomImageChanges + 1);

    if (GIsGame == 1) {
        const INT peak = first->PeakActiveParticles, initial = SpriteTemplate->InitialAllocationCount;
        if (peak < 1 && initial < 1)
            Resize(10);
        else {
            const INT wanted = initial < 1 ? peak : initial;
            Resize(wanted > 100 ? 100 : wanted);
        }
    }

    LoopCount = 0;
    const INT levels = SpriteTemplate->LODLevels.Num();
    if (BurstFired.Num() < levels)
        BurstFired.AddZeroed(levels - BurstFired.Num());
    for (INT i = 0; i < SpriteTemplate->LODLevels.Num(); i++) {
        const INT bursts = SpriteTemplate->LODLevels(i)->RequiredModule->BurstList.Num();
        if (BurstFired(i).Num() < bursts)
            BurstFired(i).AddZeroed(bursts - BurstFired(i).Num());
    }
    ResetBurstList();
    IsRenderDataDirty = 1;
    SetKillOnDeactivate(required.bKillOnDeactivate);
    SetKillOnCompleted(required.bKillOnCompleted);
}

// follows the component. one that was just attached has not moved.
void FEmitterInstance::StoreLocation()
{
    const FVector location = GetOrigin(Component);
    OldLocation = Component->bJustAttached ? location : Location;
    Location = location;
}

// returns the delay before the first particle, EmitterTime is negative until it is over
FLOAT FEmitterInstance::AdvanceEmitterTime(const UParticleModuleRequired& required, FLOAT deltaTime, FLOAT duration)
{
    SecondsSinceCreation += deltaTime;
    EmitterTime = SecondsSinceCreation;
    if (duration > 0.0001)
        EmitterTime = static_cast<FLOAT>(std::fmod(static_cast<DOUBLE>(SecondsSinceCreation), static_cast<DOUBLE>(duration)));
    FLOAT delay = required.EmitterDelay;
    if (!(SecondsSinceCreation - LoopCount * duration < duration)) {
        LoopCount++;
        ResetBurstList();
        if (required.bDurationRecalcEachLoop)
            SetupEmitterDuration();
    }
    if (required.bDelayFirstLoopOnly && LoopCount > 0)
        delay = 0.f;
    EmitterTime -= delay;
    return delay;
}

UBOOL FEmitterInstance::MaySpawn(const UParticleModuleRequired& required, FLOAT duration, UBOOL firstFrame) const
{
    const INT loops = required.EmitterLoops;
    return !(EmitterTime < 0.f) && (loops == 0 || LoopCount < loops || SecondsSinceCreation < loops * duration || firstFrame);
}

// takes back what the modules did in the last frame and makes the particles older
void FEmitterInstance::ResetParticles(FLOAT deltaTime)
{
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        particle.RotationRate = particle.BaseRotationRate;
        particle.Velocity = particle.BaseVelocity;
        particle.Size = particle.BaseSize;
        particle.Color = particle.BaseColor;
        particle.RelativeTime = particle.OneOverMaxLifetime * deltaTime + particle.RelativeTime;
    }
}

// 824624d8
void FEmitterInstance::Tick(FLOAT deltaTime, UBOOL bSuppressSpawning)
{
    UParticleLODLevel* level = SpriteTemplate->GetCurrentLODLevel(this);
    const UParticleModuleRequired& required = *level->RequiredModule;
    StoreLocation();
    const UBOOL firstFrame = !(SecondsSinceCreation > 0.f);
    const FLOAT delay = AdvanceEmitterTime(required, deltaTime, EmitterDuration);
    KillParticles();

    if (!bSuppressSpawning && MaySpawn(required, EmitterDuration, firstFrame)) {
        const FLOAT rate = GetValue(required.SpawnRate, EmitterTime, Component);
        INT burst = 0;
        // a burst makes a very short frame longer, and it stays so
        const FLOAT burstRate = GetCurrentBurstRateOffset(deltaTime, burst);
        if (burstRate + rate > 0.f)
            SpawnFraction = Spawn(SpawnFraction, burstRate + rate, deltaTime, burst, burstRate);
    }
    ResetParticles(deltaTime);

    UParticleModuleTypeDataBase* typeData = Cast<UParticleModuleTypeDataBase>(level->TypeDataModule);
    if (typeData)
        typeData->PreUpdate(this, 0, deltaTime);
    const UParticleLODLevel* first = SpriteTemplate->LODLevels(0);
    for (INT i = 0; i < level->UpdateModules.Num(); i++) {
        UParticleModule* module = level->UpdateModules(i);
        if (module && module->bEnabled)
            module->Update(this, GetModuleDataOffset(first->UpdateModules(i)), deltaTime);
    }
    if (typeData) {
        typeData->Update(this, 0, deltaTime);
        typeData->PostUpdate(this, 0, deltaTime);
    }
    UpdateBoundingBox(deltaTime);
    EmitterTime += delay;
    IsRenderDataDirty = 1;
}

// 824629a0
void FEmitterInstance::TickLOD(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT deltaTime, UBOOL bSuppressSpawning)
{
    const UParticleModuleRequired& required = *level->RequiredModule;
    StoreLocation();
    const UBOOL firstFrame = !(SecondsSinceCreation > 0.f);
    const FLOAT duration = EmitterDurations(level->Level);
    const FLOAT delay = AdvanceEmitterTime(required, deltaTime, duration);
    KillParticles();

    if (!bSuppressSpawning && MaySpawn(required, duration, firstFrame)) {
        const FLOAT rate = BlendedValue(required.SpawnRate, lower->RequiredModule->SpawnRate, EmitterTime, Component, multiplier);
        INT burst = 0;
        const FLOAT burstRate = GetCurrentBurstRateOffset(level, lower, multiplier, deltaTime, burst);
        if (burstRate + rate > 0.f)
            SpawnFraction = SpawnLOD(level, lower, multiplier, SpawnFraction, burstRate + rate, deltaTime, burst, burstRate);
    }
    ResetParticles(deltaTime);

    UParticleModuleTypeDataBase* typeData = Cast<UParticleModuleTypeDataBase>(level->TypeDataModule);
    if (typeData)
        typeData->PreUpdate(this, 0, deltaTime);
    const UParticleLODLevel* first = SpriteTemplate->LODLevels(0);
    for (INT i = 0; i < level->UpdateModules.Num(); i++) {
        UParticleModule* module = level->UpdateModules(i);
        if (!module)
            continue;
        UParticleModule* lowerModule = lower->UpdateModules(i);
        const INT offset = GetModuleDataOffset(first->UpdateModules(i));
        if (module->bEnabled)
            module->UpdateLOD(this, offset, deltaTime, lowerModule, multiplier);
        else if (lowerModule->bEnabled)
            lowerModule->UpdateLOD(this, offset, deltaTime, module, 1.f - multiplier);
    }
    if (typeData) {
        typeData->Update(this, 0, deltaTime);
        typeData->PostUpdate(this, 0, deltaTime);
    }
    UpdateBoundingBox(deltaTime);
    EmitterTime += delay;
    IsRenderDataDirty = 1;
}

// 82463648
FLOAT FEmitterInstance::GetCurrentBurstRateOffset(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT& deltaTime,
                                                  INT& burst)
{
    FLOAT rates[2] = {0.f, 0.f};
    INT counts[2] = {0, 0};
    UParticleLODLevel* const levels[2] = {level, lower};
    for (INT side = 0; side < 2; side++) {
        const TArray<FParticleBurst>& list = levels[side]->RequiredModule->BurstList;
        for (INT i = 0; i < list.Num(); i++) {
            UBOOL& fired = BurstFired(levels[side]->Level)(i);
            if (fired || !(EmitterTime >= list(i).Time))
                continue;
            if (deltaTime < 0.00001f)
                deltaTime = 0.00001f;
            counts[side] += list(i).Count;
            fired = 1;
            rates[side] = list(i).Count / deltaTime + rates[side];
        }
    }
    burst += appTrunc(counts[1] * (1.f - multiplier) + counts[0] * multiplier);
    return (1.f - multiplier) * rates[1] + rates[0] * multiplier;
}

// how many particles a frame spawns and when. what is left over is kept for the next frame, a burst takes its share of it away.
struct FSpawnCount {
    FSpawnCount(FLOAT oldLeftover, FLOAT rate, FLOAT deltaTime, INT burst, FLOAT burstTime)
    {
        const FLOAT sum = rate * deltaTime + oldLeftover;
        Number = appTrunc(static_cast<FLOAT>(std::floor(static_cast<DOUBLE>(sum))));
        Step = 1.f / rate;
        StartTime = Step * oldLeftover + deltaTime - Step;
        Leftover = sum - Number;
        if (Number < burst)
            Number = burst;
        if (burstTime > 0.f) {
            Leftover -= burstTime / burst;
            if (Leftover < 0.f)
                Leftover = 0.f;
        }
    }
    INT Number;
    FLOAT Step, StartTime, Leftover;
};

// room for the new particles and some more. the peak of a long frame is not noted.
void FEmitterInstance::MakeRoom(INT number, FLOAT deltaTime)
{
    const INT wanted = ActiveParticles + number;
    if (wanted >= MaxActiveParticles)
        Resize(wanted + appTrunc(std::sqrt(static_cast<FLOAT>(wanted))) + 1, deltaTime < 0.25f);
}

// 82463868
FLOAT FEmitterInstance::Spawn(FLOAT oldLeftover, FLOAT rate, FLOAT deltaTime, INT burst, FLOAT burstTime)
{
    const FSpawnCount count(oldLeftover, rate, deltaTime, burst, burstTime);
    MakeRoom(count.Number, deltaTime);
    UParticleLODLevel* level = SpriteTemplate->GetCurrentLODLevel(this);
    for (INT i = 0; i < count.Number; i++) {
        FBaseParticle& particle = *GetNewParticle();
        const FLOAT spawnTime = count.StartTime - i * count.Step;
        PreSpawn(particle);
        if (level->TypeDataModule)
            Cast<UParticleModuleTypeDataBase>(level->TypeDataModule)->Spawn(this, TypeDataOffset, spawnTime);
        for (INT m = 0; m < level->SpawnModules.Num(); m++) {
            UParticleModule* module = level->SpawnModules(m);
            const INT offset = GetModuleDataOffset(SpriteTemplate->LODLevels(0)->SpawnModules(m));
            if (module->bEnabled)
                module->Spawn(this, offset, spawnTime);
        }
        PostSpawn(particle, 1.f - static_cast<FLOAT>(i + 1) / count.Number, spawnTime);
        ActiveParticles++;
    }
    return count.Leftover;
}

// 82463b78
FLOAT FEmitterInstance::SpawnLOD(UParticleLODLevel* level, UParticleLODLevel* lower, FLOAT multiplier, FLOAT oldLeftover, FLOAT rate,
                                 FLOAT deltaTime, INT burst, FLOAT burstTime)
{
    const FSpawnCount count(oldLeftover, rate, deltaTime, burst, burstTime);
    MakeRoom(count.Number, deltaTime);
    for (INT i = 0; i < count.Number; i++) {
        FBaseParticle& particle = *GetNewParticle();
        const FLOAT spawnTime = count.StartTime - i * count.Step;
        PreSpawn(particle);
        if (level->TypeDataModule)
            Cast<UParticleModuleTypeDataBase>(level->TypeDataModule)
                ->SpawnLOD(this, TypeDataOffset, spawnTime, Cast<UParticleModuleTypeDataBase>(lower->TypeDataModule), multiplier);
        for (INT m = 0; m < level->SpawnModules.Num(); m++) {
            UParticleModule* module = level->SpawnModules(m);
            UParticleModule* lowerModule = lower->SpawnModules(m);
            const INT offset = GetModuleDataOffset(SpriteTemplate->LODLevels(0)->SpawnModules(m));
            if (module->bEnabled)
                module->SpawnLOD(this, offset, spawnTime, lowerModule, multiplier);
            else if (lowerModule->bEnabled)
                lowerModule->SpawnLOD(this, offset, spawnTime, module, 1.f - multiplier);
        }
        PostSpawn(particle, 1.f - static_cast<FLOAT>(i + 1) / count.Number, spawnTime);
        ActiveParticles++;
    }
    return count.Leftover;
}

// the index of the last live particle takes the place of this one
void FEmitterInstance::KillParticle(INT i)
{
    const WORD index = ParticleIndices[i];
    ParticleIndices[i] = ParticleIndices[ActiveParticles - 1];
    ParticleIndices[ActiveParticles - 1] = index;
    ActiveParticles--;
}

// 824683e0
void FEmitterInstance::KillParticles()
{
    for (INT i = ActiveParticles - 1; i >= 0; i--)
        if (GetParticle(i)->RelativeTime > 1.f)
            KillParticle(i);
}

// 82464738: clears the sub image payload of the dead as well
void FParticleSubUVEmitterInstance::KillParticles()
{
    for (INT i = ActiveParticles - 1; i >= 0; i--) {
        FBaseParticle* particle = GetParticle(i);
        if (particle->RelativeTime > 1.f) {
            std::memset(reinterpret_cast<BYTE*>(particle) + PayloadOffset, 0, 5 * sizeof(FLOAT));
            KillParticle(i);
        }
    }
}

FVector FEmitterInstance::GetParticleScale() const
{
    FVector scale = Component->Scale3D * Component->Scale;
    const AActor* owner = Component->Owner;
    if (owner && !Component->bRemoveParentScaling)
        scale = Multiply(owner->DrawScale3D * owner->DrawScale, scale);
    return scale;
}

void AddPoint(FBox& box, const FVector& point)
{
    if (!box.IsValid) {
        box.Min = box.Max = point;
        box.IsValid = 1;
        return;
    }
    box.Min = MakeVector(box.Min.X - point.X >= 0.f ? point.X : box.Min.X, box.Min.Y - point.Y >= 0.f ? point.Y : box.Min.Y,
                         box.Min.Z - point.Z >= 0.f ? point.Z : box.Min.Z);
    box.Max = MakeVector(Larger(box.Max.X, point.X), Larger(box.Max.Y, point.Y), Larger(box.Max.Z, point.Z));
}

// 8238abd8
FBox TransformBox(const FBox& box, const FMatrix& matrix)
{
    FBox result{};
    for (INT corner = 0; corner < 8; corner++) {
        const FVector point = MakeVector(corner & 1 ? box.Max.X : box.Min.X, corner & 2 ? box.Max.Y : box.Min.Y,
                                         corner & 4 ? box.Max.Z : box.Min.Z);
        AddPoint(result, TransformNormal(matrix, point) + MakeVector(matrix.WPlane.X, matrix.WPlane.Y, matrix.WPlane.Z));
    }
    return result;
}

// makes the box larger by the largest particle and puts it into the world
void FEmitterInstance::FinishBoundingBox(FLOAT border)
{
    const FVector size = MakeVector(border, border, border);
    ParticleBoundingBox = {ParticleBoundingBox.Min - size, ParticleBoundingBox.Max + size, 1};
    if (SpriteTemplate->GetCurrentLODLevel(this)->RequiredModule->bUseLocalSpace)
        ParticleBoundingBox = TransformBox(ParticleBoundingBox, Component->LocalToWorld);
}

// 82462f50
void FEmitterInstance::UpdateBoundingBox(FLOAT deltaTime)
{
    if (!Component)
        return;
    const FVector scale = GetParticleScale();
    FLOAT largest = 1.f;
    ParticleBoundingBox = FBox{};
    for (INT i = 0; i < ActiveParticles; i++) {
        FBaseParticle& particle = *GetParticle(i);
        MoveParticle(particle, deltaTime);
        particle.Rotation = WrapAngle(particle.Rotation);
        largest = Larger(largest, GetLargestSide(Multiply(particle.Size, scale)));
        AddPoint(ParticleBoundingBox, particle.Location);
    }
    FinishBoundingBox(largest);
}
