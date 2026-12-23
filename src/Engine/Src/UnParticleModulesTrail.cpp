// particle modules: the source of the second kind of trails.
#include "UnParticle.h"
#include "EngineEnums.h"

// 824ec4f8, 8244f358
void UParticleModuleTrailSource::AutoPopulateInstanceProperties(UParticleSystemComponent* component)
{
    if (SourceMethod == PET2SRCM_Actor)
        AddActorParameter(component, SourceName);
}

// 824ec358
DWORD UParticleModuleTrailSource::RequiredBytes(FEmitterInstance*) { return SourceMethod == PET2SRCM_Particle ? sizeof(INT) : 0; }

static FParticleTrail2EmitterInstance* CastToTrail(FEmitterInstance* owner)
{
    return owner && owner->IsA(FParticleTrail2EmitterInstance::StaticType) ? static_cast<FParticleTrail2EmitterInstance*>(owner) : nullptr;
}
static INT& GetSourceParticle(const FParticleTrail2EmitterInstance* trail, FBaseParticle& particle)
{
    return *reinterpret_cast<INT*>(reinterpret_cast<BYTE*>(&particle) + trail->SourceOffset);
}

// 824ec228: the new particle starts at the source
void UParticleModuleTrailSource::Spawn(FEmitterInstance* owner, INT, FLOAT)
{
    FParticleTrail2EmitterInstance* trail = CastToTrail(owner);
    if (!trail)
        return;
    FBaseParticle& particle = *trail->GetNewParticle();
    FTrail2TypeDataPayload& data = trail->GetTrailData(particle);
    data.Velocity = data.Tangent = MakeVector(1.f, 0.f, 0.f);
    if (SourceMethod == PET2SRCM_Particle)
        GetSourceParticle(trail, particle) = -1;
    ResolveSourcePoint(trail, particle, data, particle.Location, data.Tangent);
}

// 824ec370
void UParticleModuleTrailSource::PostEditChange(UProperty* property)
{
    if (property && property->GetFName() == FName(TEXT("SourceOffsetCount"))) {
        const INT count = SourceOffsetDefaults.Num();
        if (count < 1) {
            if (SourceOffsetCount > 0)
                SourceOffsetDefaults.AddZeroed(SourceOffsetCount);
        } else if (SourceOffsetCount > count)
            SourceOffsetDefaults.AddZeroed(SourceOffsetCount - count);
        else if (SourceOffsetCount < count)
            // the original keeps the element after the first ones that stay and removes from the one before it
            SourceOffsetDefaults.Remove(SourceOffsetCount != 0 ? SourceOffsetCount - 1 : 0, count - SourceOffsetCount);
    }
    UObject::PostEditChange(property);
}

// 824ecbe0: a single offset is for all trails
FVector UParticleModuleTrailSource::ResolveSourceOffset(const FParticleTrail2EmitterInstance* trail, const FTrail2TypeDataPayload& data) const
{
    const INT index = data.TrailIndex;
    if (index < trail->SourceOffsets.Num())
        return trail->SourceOffsets(index);
    if (index < SourceOffsetDefaults.Num())
        return SourceOffsetDefaults(index);
    if (trail->SourceOffsets.Num() == 1)
        return trail->SourceOffsets(0);
    return SourceOffsetDefaults.Num() == 1 ? SourceOffsetDefaults(0) : FVector{};
}

static FVector GetXAxis(const FMatrix& matrix) { return MakeVector(matrix.XPlane.X, matrix.XPlane.Y, matrix.XPlane.Z); }

// 824ec5d0
UBOOL UParticleModuleTrailSource::ResolveSourcePoint(FParticleTrail2EmitterInstance* trail, FBaseParticle& particle,
                                                     FTrail2TypeDataPayload& data, FVector& position, FVector& tangent)
{
    if (SourceMethod == PET2SRCM_Particle) {
        if (!trail->SourceEmitter)
            trail->ResolveSource();
        if (FEmitterInstance* source = trail->SourceEmitter) {
            INT& selected = GetSourceParticle(trail, particle);
            UBOOL bNewSource = 0;
            if (selected == -1) {
                INT index = 0;
                if (SelectionMethod == EPSSM_Random)
                    index = appTrunc(static_cast<FLOAT>(source->ActiveParticles) * static_cast<FLOAT>(appRand()) * (1.f / 32767.f));
                else if (SelectionMethod == EPSSM_Sequential) {
                    index = ++trail->LastSelectedParticleIndex;
                    if (index >= source->ActiveParticles)
                        index = 0;
                }
                selected = index;
                bNewSource = 1;
            }
            const FBaseParticle* followed = source->GetLiveParticle(selected);
            const FMatrix& matrix = source->Component->LocalToWorld;
            position = followed ? followed->Location : GetOrigin(source->Component);
            if (SourceOffsetCount > 0)
                position = position + TransformNormal(matrix, ResolveSourceOffset(trail, data));
            tangent = followed ? followed->Location - followed->OldLocation : GetXAxis(matrix);
            NormalizeInPlace(tangent);
            if (bNewSource)
                trail->LastSourcePosition(data.TrailIndex) = position;
        }
    } else if (SourceMethod == PET2SRCM_Actor) {
        if (SourceName != FName(NAME_None)) {
            if (!trail->SourceActor)
                trail->ResolveSource();
            if (const AActor* actor = trail->SourceActor) {
                const FMatrix matrix = actor->LocalToWorld();
                position = TransformNormal(matrix, ResolveSourceOffset(trail, data)) + MakeVector(matrix.WPlane.X, matrix.WPlane.Y, matrix.WPlane.Z);
                tangent = GetXAxis(matrix);
                NormalizeInPlace(tangent);
            }
        }
    } else {
        const FMatrix& matrix = trail->Component->LocalToWorld;
        position = GetOrigin(trail->Component);
        if (SourceOffsetCount > 0)
            position = position + TransformNormal(matrix, ResolveSourceOffset(trail, data));
        tangent = GetXAxis(matrix);
        NormalizeInPlace(tangent);
    }
    trail->LastSpawnPosition(data.TrailIndex) = position;
    return 1;
}

// 824ecc78
INT UParticleModuleTrailSpawn::GetSpawnCount(FParticleTrail2EmitterInstance* trail)
{
    const UDistributionFloatParticleParameter& map = *SpawnDistanceMap;
    FLOAT& travelled = trail->SourceDistanceTravelled(0);
    // whole lengths of the map first, then what the map has for the rest
    const INT lengths = appTrunc(static_cast<FLOAT>(std::floor(static_cast<DOUBLE>(travelled / map.MaxInput))));
    INT count = lengths * appTrunc(map.MaxOutput);
    const FLOAT rest = travelled - map.MaxInput * lengths;
    if (!(rest < map.MinInput)) {
        const INT more = appTrunc(SpawnDistanceMap->GetValue(rest));
        count += more;
        travelled = rest - map.MinInput * more;
    }
    return count;
}
// 824ecd78: a width for every step of the tessellation and one for the end
DWORD UParticleModuleTrailTaper::RequiredBytes(FEmitterInstance* owner)
{
    const FParticleTrail2EmitterInstance* trail = CastToTrail(owner);
    if (!trail)
        return 0;
    const INT tessellation = trail->TrailTypeData->TessellationFactor;
    return ((tessellation != 0 ? tessellation : 1) + 1) * sizeof(FLOAT);
}
