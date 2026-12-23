// particle modules: type data, that says which kind of instance an emitter gets.
#include "UnInterpCurve.h"
#include "UnParticle.h"
#include "UnStaticMesh.h"

// 824d9dc0
FEmitterInstance* UParticleModuleTypeDataMesh::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FParticleMeshEmitterInstance>(emitter, component);
}
// 824d9e58: a cube when no mesh was picked. it is only found when its package is loaded, as for all objects on the console.
void UParticleModuleTypeDataMesh::SetToSensibleDefaults()
{
    if (!Mesh)
        Mesh = static_cast<UStaticMesh*>(
            UObject::StaticFindObject(UStaticMesh::StaticClass(), nullptr, TEXT("EditorMeshes.TexPropCube")));
}
// 824d9ce8
FEmitterInstance* UParticleModuleTypeDataSubUV::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    return MakeInstance<FParticleSubUVEmitterInstance>(emitter, component);
}

// 8246c8d0
void FParticleSpriteNxFluidEmitterInstance::InitParameters(UParticleEmitter* emitter, UParticleSystemComponent* component, UBOOL)
{
    SpriteTemplate = emitter;
    Component = component;
    SetupEmitterDuration();
    Fluid = nullptr;
    FluidEmitter = nullptr;
    for (INT& value : FluidData)
        value = 0;
}
// 824e7300
FEmitterInstance* UParticleModuleTypeDataNxFluid::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FParticleSpriteNxFluidEmitterInstance>(emitter, component);
}

// the old beams keep the end point that they started with, when it comes from the distribution
static FVector& GetEndPoint(FEmitterInstance* owner, INT offset)
{
    return *reinterpret_cast<FVector*>(reinterpret_cast<BYTE*>(owner->GetNewParticle()) + offset);
}
// 824da160
DWORD UParticleModuleTypeDataBeam::RequiredBytes(FEmitterInstance*)
{
    return EndPointMethod == PEBEPM_Distribution_Constant ? sizeof(FVector) : 0;
}
// 824d9fa0
void UParticleModuleTypeDataBeam::Spawn(FEmitterInstance* owner, INT offset, FLOAT)
{
    if (EndPointMethod == PEBEPM_Distribution_Constant)
        GetEndPoint(owner, offset) = GetValue(EndPointDirection, owner->EmitterTime, owner->Component);
}
// 824da028: both values come from this module, that of the lower level is not looked at
void UParticleModuleTypeDataBeam::SpawnLOD(FEmitterInstance* owner, INT offset, FLOAT, UParticleModule*, FLOAT multiplier)
{
    if (EndPointMethod == PEBEPM_Distribution_Constant)
        GetEndPoint(owner, offset) = BlendedValue(EndPointDirection, EndPointDirection, owner->EmitterTime, owner->Component, multiplier);
}

// 824ea198
FEmitterInstance* UParticleModuleTypeDataBeam2::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FParticleBeam2EmitterInstance>(emitter, component);
}
// 824ea210
void UParticleModuleTypeDataBeam2::AddModuleCurvesToEditor(UInterpCurveEdSetup* setup)
{
    setup->AddCurveToCurrentTab(Distance.Distribution, TEXT("Distance"), ModuleEditorColor, 0, 0, 0, 0.f, 0.f);
    setup->AddCurveToCurrentTab(TaperFactor.Distribution, TEXT("TaperFactor"), ModuleEditorColor, 0, 0, 0, 0.f, 0.f);
}

static UBOOL HasLowFrequencyNoise(const UParticleModuleBeamNoise* noise) { return noise && noise->bLowFreq_Enabled; }
static INT GetTessellation(const UParticleModuleBeamNoise* noise) { return noise->NoiseTessellation != 0 ? noise->NoiseTessellation : 1; }

// 824e9fb8: the ends, the points between them, the noise and the widths along the beam
DWORD UParticleModuleTypeDataBeam2::RequiredBytes(FEmitterInstance* owner)
{
    const UParticleModuleBeamNoise* noise = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner)->NoiseModule;
    INT taperCount = 2;
    DWORD size = sizeof(FBeam2TypeDataPayload);
    if (InterpolationPoints > 0) {
        size += InterpolationPoints * sizeof(FVector);
        taperCount = InterpolationPoints + 1;
    }
    if (HasLowFrequencyNoise(noise)) {
        const INT points = noise->Frequency + 1;
        size += 2 * sizeof(FLOAT) + points * sizeof(FVector);
        if (noise->bSmooth)
            size += points * sizeof(FVector);
        taperCount = (points + 1) * GetTessellation(noise);
    }
    if (TaperMethod != PEBTM_None)
        size += taperCount * sizeof(FLOAT);
    return size;
}

// 824ea310
FBeam2DataPointers UParticleModuleTypeDataBeam2::GetDataPointers(FEmitterInstance* owner, FBaseParticle& particle, INT& offset)
{
    const UParticleModuleBeamNoise* noise = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner)->NoiseModule;
    BYTE* const base = reinterpret_cast<BYTE*>(&particle);
    const auto take = [&](auto*& part, INT count) {
        part = reinterpret_cast<std::remove_reference_t<decltype(part)>>(base + offset);
        offset += count * static_cast<INT>(sizeof(*part));
    };
    FBeam2DataPointers data;
    INT taperCount = 2;
    take(data.Beam, 1);
    if (InterpolationPoints > 0) {
        take(data.InterpolatedPoints, InterpolationPoints);
        taperCount = InterpolationPoints + 1;
    }
    if (HasLowFrequencyNoise(noise)) {
        const INT points = noise->Frequency + 1;
        take(data.NoiseRate, 1);
        take(data.NoiseDeltaTime, 1);
        take(data.TargetNoisePoints, points);
        if (noise->bSmooth)
            take(data.NextNoisePoints, points);
        taperCount = (points + 1) * GetTessellation(noise);
    }
    if (TaperMethod != PEBTM_None)
        take(data.TaperValues, taperCount);
    return data;
}

// 824ea4c0: the noise points are counted in the type data as well
FBeam2DataOffsets UParticleModuleTypeDataBeam2::GetDataPointerOffsets(FEmitterInstance* owner, INT offset)
{
    const UParticleModuleBeamNoise* noise = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner)->NoiseModule;
    FBeam2DataOffsets offsets;
    Frequency = 0;
    offsets.Beam = offset;
    offset += sizeof(FBeam2TypeDataPayload);
    if (InterpolationPoints > 0) {
        offsets.InterpolatedPoints = offset;
        offset += InterpolationPoints * static_cast<INT>(sizeof(FVector));
        offsets.TaperCount = InterpolationPoints + 1;
    }
    if (HasLowFrequencyNoise(noise)) {
        Frequency = noise->Frequency + 1;
        offsets.NoiseRate = offset;
        offsets.NoiseDeltaTime = offset + sizeof(FLOAT);
        offset += 2 * sizeof(FLOAT);
        offsets.TargetNoisePoints = offset;
        offset += Frequency * static_cast<INT>(sizeof(FVector));
        if (noise->bSmooth) {
            offsets.NextNoisePoints = offset;
            offset += Frequency * static_cast<INT>(sizeof(FVector));
        }
        offsets.TaperCount = (Frequency + 1) * GetTessellation(noise);
    }
    if (TaperMethod != PEBTM_None)
        offsets.TaperValues = offset;
    return offsets;
}

// 824e9168
void UParticleModuleTypeDataBeam2::PreSpawn(FEmitterInstance* owner, FBaseParticle* particle)
{
    INT offset = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner)->TypeDataOffset;
    *GetDataPointers(owner, *particle, offset).Beam = FBeam2TypeDataPayload{};
}

// the ends that no module sets: the origin of the component, and the distance along its x axis
static void SetDefaultEnds(const FParticleBeam2EmitterInstance* beam, const FRawDistributionFloat& distance, const FBaseParticle& particle,
                           FBeam2TypeDataPayload& data)
{
    UParticleSystemComponent* component = beam->Component;
    if (!beam->SourceModule)
        data.SourcePoint = GetOrigin(component);
    if (!beam->TargetModule && beam->BeamMethod == PEB2M_Distance) {
        const FLOAT length = GetValue(distance, particle.RelativeTime, component);
        FVector direction = component->LocalToWorld.XPlane;
        NormalizeInPlace(direction);
        data.TargetPoint = data.SourcePoint + direction * length;
    }
}

// 824e9218
void UParticleModuleTypeDataBeam2::Spawn(FEmitterInstance* owner, INT offset, FLOAT)
{
    const FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    if (!beam)
        return;
    FBaseParticle& particle = *owner->GetNewParticle();
    UParticleSystemComponent* component = owner->Component;
    const FBeam2DataPointers data = GetDataPointers(owner, particle, offset);
    SetDefaultEnds(beam, Distance, particle, *data.Beam);
    if (TaperMethod == PEBTM_None)
        return;
    INT count = InterpolationPoints != 0 ? InterpolationPoints + 1 : 2;
    if (HasLowFrequencyNoise(beam->NoiseModule))
        count = (beam->NoiseModule->Frequency + 1) * GetTessellation(beam->NoiseModule);
    const FLOAT step = 1.f / static_cast<FLOAT>(count - 1);
    for (INT i = 0; i < count; i++) {
        const FLOAT place = i * step;
        const FLOAT factor = GetValue(TaperFactor, place, component);
        data.TaperValues[i] = GetValue(TaperScale, place, component) * factor;
    }
}

static UBOOL IsShorterThan(const FVector& v, FLOAT limit)
{
    return std::fabs(v.X) < limit && std::fabs(v.Y) < limit && std::fabs(v.Z) < limit;
}

// the end of the beam goes towards the target until it is close enough
static void MoveToTarget(FBaseParticle& particle, FBeam2TypeDataPayload& data, FLOAT speed, FLOAT deltaTime, FLOAT lockRadius)
{
    if (speed == 0.f || (data.LockAndNoisePoints & BEAM_Locked)) {
        particle.Location = data.TargetPoint;
        return;
    }
    if (particle.Location == data.TargetPoint)
        return;
    FVector direction = data.TargetPoint - particle.Location;
    NormalizeInPlace(direction);
    const FVector location = direction * speed * deltaTime + particle.Location;
    if (IsShorterThan(location - data.TargetPoint, lockRadius)) {
        particle.Location = data.TargetPoint;
        data.LockAndNoisePoints |= BEAM_Locked;
    } else
        particle.Location = location;
}

// how many steps of the way are done, without noise
static void CountSteps(FBaseParticle& particle, FBeam2TypeDataPayload& data, FLOAT total, INT count)
{
    data.StepSize = total / count;
    data.Steps = count;
    data.TravelRatio = 0.f;
    if (data.LockAndNoisePoints & BEAM_Locked)
        return;
    const FVector way = particle.Location - data.SourcePoint;
    const FLOAT travelled = std::sqrt(way.Y * way.Y + (way.X * way.X + way.Z * way.Z));
    if (travelled > total) {
        particle.Location = data.TargetPoint;
        data.LockAndNoisePoints |= BEAM_Locked;
        return;
    }
    data.Steps = appTrunc(static_cast<FLOAT>(std::floor(static_cast<DOUBLE>(travelled / total * count))));
    data.TravelRatio = (travelled - data.Steps * data.StepSize) / data.StepSize;
}

// the same for the noise points, the last step ends at the target
static void CountNoiseSteps(const FBaseParticle& particle, FBeam2TypeDataPayload& data, FLOAT total, INT frequency, UBOOL interpolated)
{
    if (data.LockAndNoisePoints & BEAM_Locked) {
        data.StepSize = total / (frequency + 1);
        data.Steps = frequency;
        data.TravelRatio = 0.f;
    } else if (!interpolated) {
        const FVector way = particle.Location - data.SourcePoint;
        const FLOAT travelled = std::sqrt(way.X * way.X + (way.Z * way.Z + way.Y * way.Y));
        data.StepSize = total / (frequency + 1);
        data.Steps = appTrunc(static_cast<FLOAT>(std::floor(static_cast<DOUBLE>((frequency + 1) * (travelled / total)))));
        if (data.Steps > frequency)
            data.Steps = frequency;
        const FLOAT done = data.StepSize * data.Steps;
        data.TravelRatio = data.Steps == frequency ? (travelled - done) / (total - done) : (travelled - done) / data.StepSize;
    }
    data.LockAndNoisePoints = (data.LockAndNoisePoints & BEAM_FlagMask) | static_cast<DWORD>(data.Steps);
}

// 824e9540: moves the ends, places the points of the curve between them and counts the triangles
void UParticleModuleTypeDataBeam2::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    const FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    const UParticleModuleBeamNoise* noise = beam->NoiseModule;
    const FLOAT lockRadius = beam->TargetModule ? beam->TargetModule->LockRadius : 1.f;
    const UBOOL hasNoise = HasLowFrequencyNoise(noise);
    const INT count = InterpolationPoints != 0 ? InterpolationPoints : 1;
    const FVector xAxis = owner->Component->LocalToWorld.XPlane;

    ForEachParticle(owner, [&](FBaseParticle& particle) {
        INT partOffset = offset;
        const FBeam2DataPointers parts = GetDataPointers(owner, particle, partOffset);
        FBeam2TypeDataPayload& data = *parts.Beam;
        SetDefaultEnds(beam, Distance, particle, data);
        MoveToTarget(particle, data, Speed, deltaTime, lockRadius);

        data.Direction = data.TargetPoint - data.SourcePoint;
        const FVector& d = data.Direction;
        const FLOAT total = std::sqrt(d.Z * d.Z + (d.X * d.X + d.Y * d.Y));
        NormalizeInPlace(data.Direction);
        if (hasNoise)
            CountNoiseSteps(particle, data, total, noise->Frequency, InterpolationPoints != 0);
        else
            CountSteps(particle, data, total, count);

        if (hasNoise) {
            const INT tessellation = GetTessellation(noise);
            data.TriangleCount = 2 * (data.Steps * tessellation);
            if (data.LockAndNoisePoints & BEAM_Locked)
                data.TriangleCount += 2 * tessellation;
        } else if (InterpolationPoints <= 0)
            data.TriangleCount = 2;
        else {
            const FVector sourceTangent = (IsShorterThan(data.SourceTangent, 0.0001f) ? xAxis : data.SourceTangent) * data.SourceStrength;
            const FVector targetTangent = (IsShorterThan(data.TargetTangent, 0.0001f) ? xAxis : data.TargetTangent) * data.TargetStrength;
            const FLOAT step = 1.f / InterpolationPoints;
            // those behind the last step are placed too, the unfinished step ends at one of them
            const INT points = data.Steps > count ? data.Steps : count;
            for (INT i = 0; i < points; i++) {
                const FLOAT alpha = (i + 1) * step;
                for (INT axis = 0; axis < 3; axis++)
                    Components(parts.InterpolatedPoints[i])[axis] =
                        CubicInterp(Components(data.SourcePoint)[axis], Components(sourceTangent)[axis], Components(data.TargetPoint)[axis],
                                    Components(targetTangent)[axis], alpha);
            }
            data.TriangleCount = 2 * data.Steps;
            if (data.TravelRatio > 0.0001)
                data.TriangleCount += 2;
        }
    });
}

// 824da178: the first beams and trails have no instance of their own
FEmitterInstance* UParticleModuleTypeDataBeam::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FEmitterInstance>(emitter, component);
}
FEmitterInstance* UParticleModuleTypeDataTrail::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FEmitterInstance>(emitter, component);
}

// 824ecde8
DWORD UParticleModuleTypeDataTrail2::RequiredBytes(FEmitterInstance*) { return sizeof(FTrail2TypeDataPayload); }
// 824ecdf0
FEmitterInstance* UParticleModuleTypeDataTrail2::CreateInstance(UParticleEmitter* emitter, UParticleSystemComponent* component)
{
    SetToSensibleDefaults();
    return MakeInstance<FParticleTrail2EmitterInstance>(emitter, component);
}
// 824ece68
FTrail2TypeDataPayload* UParticleModuleTypeDataTrail2::GetDataPointers(FEmitterInstance*, FBaseParticle& particle, INT& offset)
{
    auto* data = reinterpret_cast<FTrail2TypeDataPayload*>(reinterpret_cast<BYTE*>(&particle) + offset);
    offset += sizeof(FTrail2TypeDataPayload);
    return data;
}
// 824ecea8
FTrail2DataOffsets UParticleModuleTypeDataTrail2::GetDataPointerOffsets(FEmitterInstance*, INT offset) { return {offset, -1}; }
