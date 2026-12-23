// particle modules: the source, the target and the noise of the second kind of beams.
#include "EngineEnums.h"
#include "UnMatrix.h"
#include "UnParticle.h"

void AddActorParameter(UParticleSystemComponent* component, FName name)
{
    TArray<FParticleSysParam>& parameters = component->InstanceParameters;
    for (INT i = 0; i < parameters.Num(); i++)
        if (parameters(i).Name == name)
            return;
    FParticleSysParam& parameter = parameters(parameters.AddZeroed());
    parameter.Name = name;
    parameter.ParamType = PSPT_Actor;
    parameter.Actor = nullptr;
}

static FBeam2TypeDataPayload* GetBeamData(FParticleBeam2EmitterInstance* beam, FBaseParticle& particle)
{
    INT offset = beam->TypeDataOffset;
    return beam->BeamTypeData->GetDataPointers(beam, particle, offset).Beam;
}

// calls f with every live beam that is not frozen and its place in the list, the newest first
template<class F>
static void ForEachBeam(FParticleBeam2EmitterInstance* beam, F f)
{
    for (INT i = beam->ActiveParticles - 1; i >= 0; i--) {
        FBaseParticle& particle = *beam->GetParticle(i);
        if (!(particle.Flags & PARTICLE_Frozen))
            f(particle, i);
    }
}

// what game code has set for a beam, the first one when it has nothing for this beam
template<class T>
static UBOOL GetUserValue(const TArray<T>& values, INT index, T& value)
{
    if (values.Num() <= 0)
        return 0;
    value = values(index < values.Num() ? index : 0);
    return 1;
}

// both ends have the same choices for the tangent
static void GetTangent(BYTE method, const TArray<FVector>& userValues, const FRawDistributionVector& distribution, UBOOL absolute,
                       UParticleSystemComponent* component, FLOAT time, INT index, FVector& tangent)
{
    switch (method) {
    case PEB2STTM_Direct:
    case PEB2STTM_Emitter:
        tangent = component->LocalToWorld.XPlane;
        return;
    case PEB2STTM_UserSet:
        if (GetUserValue(userValues, index, tangent))
            return;
        break;
    case PEB2STTM_Distribution:
        tangent = GetValue(distribution, time, component);
        return;
    }
    tangent = GetValue(distribution, time, component);
    if (!absolute)
        tangent = TransformNormal(component->LocalToWorld, tangent);
}
static FLOAT GetStrength(BYTE tangentMethod, const TArray<FLOAT>& userValues, const FRawDistributionFloat& distribution,
                         UParticleSystemComponent* component, FLOAT time, INT index)
{
    FLOAT strength;
    if (tangentMethod == PEB2STTM_UserSet && GetUserValue(userValues, index, strength))
        return strength;
    return GetValue(distribution, time, component);
}

// 824eae90: room for the particle and for the branch that a beam starts from
DWORD UParticleModuleBeamSource::RequiredBytes(FEmitterInstance* owner)
{
    const FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    if (!beam || !beam->BeamTypeData)
        return 0;
    return (SourceMethod == PEB2STM_Particle ? sizeof(INT) : 0) + (beam->BeamTypeData->BeamMethod == PEB2M_Branch ? sizeof(INT) : 0);
}

// 824eac18
void UParticleModuleBeamSource::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    if (!beam)
        return;
    FBaseParticle& particle = *owner->GetNewParticle();
    FBeam2TypeDataPayload* data = GetBeamData(beam, particle);
    ResolveSourceData(beam, data, particle, beam->ActiveParticles, 1);
    particle.Location = data->SourcePoint;
    data->LockAndNoisePoints = 0;
    data->StepSize = 0.f;
    data->Steps = 0;
    data->TravelRatio = 0.f;
    data->TriangleCount = 0;
}
// 824ead50
void UParticleModuleBeamSource::Update(FEmitterInstance* owner, INT, FLOAT)
{
    if (bLockSource && bLockSourceTangent && bLockSourceStength)
        return;
    if (FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner))
        ForEachBeam(beam, [&](FBaseParticle& particle, INT i) { ResolveSourceData(beam, GetBeamData(beam, particle), particle, i, 0); });
}
// 824eb738
void UParticleModuleBeamSource::AutoPopulateInstanceProperties(UParticleSystemComponent* component) { AddActorParameter(component, SourceName); }

// a point of the source or the target that a distribution gives
static FVector GetPoint(const FRawDistributionVector& distribution, UBOOL absolute, const FParticleBeam2EmitterInstance* beam)
{
    const FVector point = GetValue(distribution, beam->EmitterTime, beam->Component);
    return absolute ? point : TransformPoint(beam->Component->LocalToWorld, point);
}

// the source without the distribution, 0 when the method has nothing to give
static UBOOL FindSource(const UParticleModuleBeamSource& module, FParticleBeam2EmitterInstance* beam, INT index, FVector& point)
{
    switch (module.SourceMethod) {
    case PEB2STM_UserSet:
        return GetUserValue(beam->UserSetSourceArray, index, point);
    case PEB2STM_Emitter:
        point = GetOrigin(beam->Component);
        return 1;
    case PEB2STM_Particle:
        if (beam->BeamTypeData->BeamMethod != PEB2M_Branch)
            return 0;
        if (!beam->SourceEmitter)
            beam->ResolveSource();
        if (!beam->SourceEmitter)
            return 0;
        point = GetOrigin(beam->SourceEmitter->Component);
        return 1;
    case PEB2STM_Actor:
        if (module.SourceName == FName(NAME_None))
            return 0;
        if (!beam->SourceActor)
            beam->ResolveSource();
        if (!beam->SourceActor)
            return 0;
        point = beam->SourceActor->LocalToWorld().WPlane;
        return 1;
    }
    return 0;
}

// 824eaf70: a value that is locked is only set when the beam is spawned
UBOOL UParticleModuleBeamSource::ResolveSourceData(FParticleBeam2EmitterInstance* beam, FBeam2TypeDataPayload* data,
                                                   const FBaseParticle& particle, INT index, UBOOL bSpawning)
{
    UParticleSystemComponent* component = beam->Component;
    if ((bSpawning == 1 || !bLockSource) && !FindSource(*this, beam, index, data->SourcePoint))
        data->SourcePoint = GetPoint(Source, bSourceAbsolute, beam);
    if (bSpawning == 1 || !bLockSourceTangent)
        GetTangent(SourceTangentMethod, beam->UserSetSourceTangentArray, SourceTangent, bSourceAbsolute, component, particle.RelativeTime,
                   index, data->SourceTangent);
    if (bSpawning == 1 || !bLockSourceStength)
        data->SourceStrength = GetStrength(SourceTangentMethod, beam->UserSetSourceStrengthArray, SourceStrength, component,
                                           particle.RelativeTime, index);
    return 1;
}

// 824eb510
void UParticleModuleBeamTarget::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    if (!beam)
        return;
    FBaseParticle& particle = *owner->GetNewParticle();
    ResolveTargetData(beam, GetBeamData(beam, particle), particle, beam->ActiveParticles, 1);
}
// 824eb5f8
void UParticleModuleBeamTarget::Update(FEmitterInstance* owner, INT, FLOAT)
{
    if (bLockTarget && bLockTargetTangent && bLockTargetStength)
        return;
    if (FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner))
        ForEachBeam(beam, [&](FBaseParticle& particle, INT i) { ResolveTargetData(beam, GetBeamData(beam, particle), particle, i, 0); });
}
// one function with that of the source in the original
void UParticleModuleBeamTarget::AutoPopulateInstanceProperties(UParticleSystemComponent* component) { AddActorParameter(component, TargetName); }

static UBOOL FindTarget(const UParticleModuleBeamTarget& module, FParticleBeam2EmitterInstance* beam, const FBaseParticle& particle, INT index,
                        const FVector& source, FVector& point)
{
    if (beam->BeamTypeData->BeamMethod == PEB2M_Distance) {
        // a beam always has a length
        FLOAT distance = GetValue(beam->BeamTypeData->Distance, particle.RelativeTime, beam->Component);
        if (std::fabs(distance) < 0.0001)
            distance = 0.001f;
        FVector direction = beam->Component->LocalToWorld.XPlane;
        NormalizeInPlace(direction);
        point = source + direction * distance;
        return 1;
    }
    if (module.TargetMethod == PEB2STM_UserSet)
        return GetUserValue(beam->UserSetTargetArray, index, point);
    if (module.TargetMethod != PEB2STM_Actor || module.TargetName == FName(NAME_None))
        return 0;
    if (!beam->TargetActor)
        beam->ResolveTarget();
    if (!beam->TargetActor)
        return 0;
    point = beam->TargetActor->LocalToWorld().WPlane;
    return 1;
}

// 824eb838
UBOOL UParticleModuleBeamTarget::ResolveTargetData(FParticleBeam2EmitterInstance* beam, FBeam2TypeDataPayload* data,
                                                   const FBaseParticle& particle, INT index, UBOOL bSpawning)
{
    UParticleSystemComponent* component = beam->Component;
    if ((bSpawning == 1 || !bLockTarget) && !FindTarget(*this, beam, particle, index, data->SourcePoint, data->TargetPoint))
        data->TargetPoint = GetPoint(Target, bTargetAbsolute, beam);
    if (bSpawning == 1 || !bLockTargetTangent)
        GetTangent(TargetTangentMethod, beam->UserSetTargetTangentArray, TargetTangent, bTargetAbsolute, component, particle.RelativeTime,
                   index, data->TargetTangent);
    if (bSpawning == 1 || !bLockTargetStength)
        data->TargetStrength = GetStrength(TargetTangentMethod, beam->UserSetTargetStrengthArray, TargetStrength, component,
                                           particle.RelativeTime, index);
    return 1;
}

// which end of the range a noise point takes. it only alternates when the range has two ends and the noise oscillates.
struct FNoiseExtreme {
    explicit FNoiseExtreme(const UParticleModuleBeamNoise& noise)
        : HasTwoEnds(noise.NoiseRange.LookupTableNumElements == 2), Oscillates(noise.bOscillate) {}
    void Next() { Value = HasTwoEnds && Oscillates ? -Value : 0; }
    UBOOL HasTwoEnds, Oscillates;
    INT Value = -1;
};

// new noise for the whole beam, the smooth one gets the points it moves to as well
static void FillNoise(const UParticleModuleBeamNoise& noise, UParticleSystemComponent* component, FNoiseExtreme& extreme,
                      const FBeam2DataPointers& data)
{
    const FLOAT step = 1.f / (noise.Frequency + 1);
    for (INT i = 0; i < noise.Frequency + 1; i++) {
        extreme.Next();
        data.TargetNoisePoints[i] = GetValue(noise.NoiseRange, i * step, component, extreme.Value);
        if (noise.bSmooth) {
            extreme.Value = -extreme.Value;
            data.NextNoisePoints[i] = GetValue(noise.NoiseRange, i * step, component, extreme.Value);
        }
    }
}

// 824ea688
void UParticleModuleBeamNoise::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    if (!beam || !bLowFreq_Enabled || Frequency == 0)
        return;
    INT offset = beam->TypeDataOffset;
    const FBeam2DataPointers data = beam->BeamTypeData->GetDataPointers(owner, *owner->GetNewParticle(), offset);
    FNoiseExtreme extreme(*this);
    FillNoise(*this, owner->Component, extreme, data);
}
// 824ea898: the noise stays for NoiseLockTime, for ever when that is negative. beams with points between their ends keep it too.
void UParticleModuleBeamNoise::Update(FEmitterInstance* owner, INT, FLOAT deltaTime)
{
    FParticleBeam2EmitterInstance* beam = CastEmitterInstance<FParticleBeam2EmitterInstance>(owner);
    if (!beam || !bLowFreq_Enabled || Frequency == 0)
        return;
    FNoiseExtreme extreme(*this);
    ForEachBeam(beam, [&](FBaseParticle& particle, INT) {
        INT offset = beam->TypeDataOffset;
        const FBeam2DataPointers data = beam->BeamTypeData->GetDataPointers(owner, particle, offset);
        if (beam->BeamTypeData->InterpolationPoints > 0)
            return;
        extreme.Next();
        if (NoiseLockTime < 0.f)
            return;
        if (NoiseLockTime > 0.0001) {
            *data.NoiseRate += deltaTime;
            if (*data.NoiseRate > NoiseLockTime) {
                FillNoise(*this, owner->Component, extreme, data);
                *data.NoiseRate = 0.f;
                *data.NoiseDeltaTime = deltaTime;
            }
            return;
        }
        const FLOAT step = 1.f / (Frequency + 1);
        for (INT i = 0; i < Frequency + 1; i++)
            data.TargetNoisePoints[i] = GetValue(NoiseRange, i * step, owner->Component, extreme.Value);
    });
}
// 824eabe8
void UParticleModuleBeamNoise::UpdateNoiseLock() { bNoiseLock = NoiseLockTime < 0.f; }
