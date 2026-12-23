// particle modules: attractors, that pull particles to a point, a line or the particles of another emitter.
#include "UnParticle.h"
#include "EngineEnums.h"
#include <cmath>

static FLOAT Length(const FVector& v) { return std::sqrt(Dot(v, v)); }

// the place of position on the way of an attractor line, from 0 to 1, and the point there. false when it is before or behind the line.
static UBOOL ProjectOnLine(const FVector& start, const FVector& line, const FVector& position, FVector& projected, FLOAT& place)
{
    projected = line * Dot(position - start, line) * (1.f / Dot(line, line));
    const FLOAT x = line.X != 0.f ? (projected.X - start.X) / line.X : 0.f;
    const FLOAT y = line.Y != 0.f ? (projected.Y - start.Y) / line.Y : 0.f;
    const FLOAT z = line.Z != 0.f ? (projected.Z - start.Z) / line.Z : 0.f;
    place = x != 0.f ? x : y != 0.f ? y : z != 0.f ? z : 0.f;
    return !(place < 0.f) && !(place > 1.f);
}

// 824e45c0
void UParticleModuleAttractorLine::Update(FEmitterInstance* owner, INT, FLOAT deltaTime)
{
    const FVector line = EndPoint1 - EndPoint0;
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FVector position = particle.Location - GetOrigin(owner->Component);
        FVector projected;
        FLOAT place;
        if (!ProjectOnLine(EndPoint0, line, position, projected, place))
            return;
        const FLOAT range = GetValue(Range, place, owner->Component);
        const FVector away = position - projected;
        const FLOAT distance = Length(away);
        if (distance > range)
            return;
        const FLOAT strength = GetValue(Strength, (range - distance) / range, owner->Component);
        particle.Velocity = particle.Velocity + Cross(away, line) * strength * deltaTime;
    });
}
// 824e4868
void UParticleModuleAttractorLine::UpdateLOD(FEmitterInstance* owner, INT, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleAttractorLine* low = Cast<UParticleModuleAttractorLine>(lower);
    const FVector line = EndPoint1 - EndPoint0;
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FVector position = particle.Location - GetOrigin(owner->Component);
        FVector projected;
        FLOAT place;
        if (!ProjectOnLine(EndPoint0, line, position, projected, place))
            return;
        const FLOAT range = BlendedValue(Range, low->Range, place, owner->Component, multiplier);
        const FVector away = position - projected;
        const FLOAT distance = Length(away);
        if (distance > range)
            return;
        const FLOAT strength = BlendedValue(Strength, low->Strength, 1.f / range * (range - distance), owner->Component, multiplier);
        particle.Velocity = particle.Velocity + Cross(away, line) * strength * deltaTime;
    });
}
// 824e4bd0: the line, and the range at the place that fits the emitter's time
void UParticleModuleAttractorLine::Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi)
{
    pdi->DrawLine(EndPoint0, EndPoint1, MakeLinearColor(ModuleEditorColor), 1);
    const UParticleEmitter* emitter = owner->SpriteTemplate;
    const UParticleLODLevel* level = emitter->LODLevels.Num() > 0 ? emitter->LODLevels(0) : nullptr;
    const FLOAT place = owner->EmitterTime / level->RequiredModule->EmitterDuration;
    const FLOAT range = GetValue(Range, place, owner->Component);
    const FVector position = EndPoint0 + (EndPoint1 - EndPoint0) * place;
    DrawWireStar(pdi, position, 10.f, ModuleEditorColor, 1);
    DrawWireCircle(pdi, position, MakeVector(1.f, 0.f, 0.f), MakeVector(0.f, 1.f, 0.f), ModuleEditorColor, range, 32, 1);
}

// what a particle keeps of the particle it is drawn to
struct FAttractorParticlePayload {
    INT SourceIndex; // -1 once the source is gone
    DWORD SourceId;  // the source's address, cut to 32 bits, tells when its place is taken by another particle
    FVector SourceVelocity;
};
static DWORD GetParticleId(const FBaseParticle* particle) { return static_cast<DWORD>(reinterpret_cast<uintptr_t>(particle)); }
static FAttractorParticlePayload& GetAttractorPayload(FBaseParticle& particle, INT offset)
{
    return *reinterpret_cast<FAttractorParticlePayload*>(reinterpret_cast<BYTE*>(&particle) + offset);
}

// 824e5958
DWORD UParticleModuleAttractorParticle::RequiredBytes(FEmitterInstance*) { return sizeof(FAttractorParticlePayload); }

// 824e4d40: takes the next particle of the source emitter, or one by the selection method when that is not alive. the source's id and
// velocity are only stored in the second case.
void UParticleModuleAttractorParticle::Spawn(FEmitterInstance* owner, INT offset, FLOAT)
{
    if (EmitterName == NAME_None)
        return;
    FEmitterInstance* const source = FindEmitterInstance(owner->Component, EmitterName);
    if (!source)
        return;
    FAttractorParticlePayload& payload = GetAttractorPayload(*owner->GetNewParticle(), offset);
    FBaseParticle* particle = source->GetLiveParticle(LastSelIndex);
    if (particle) {
        payload.SourceIndex = LastSelIndex++;
        return;
    }
    if (SelectionMethod == EAPSM_Random) {
        LastSelIndex = static_cast<INT>(DistributionRand() * static_cast<FLOAT>(source->ActiveParticles));
        payload.SourceIndex = LastSelIndex;
    } else if (SelectionMethod == EAPSM_Sequential) {
        for (INT i = 0; i < source->ActiveParticles; i++) {
            particle = source->GetLiveParticle(i);
            if (particle) {
                LastSelIndex = i;
                payload.SourceIndex = i;
                break;
            }
        }
    }
    payload.SourceId = GetParticleId(particle);
    if (particle)
        payload.SourceVelocity = particle->Velocity;
}

// the way from a particle to its source. when only one of the emitters is in local space its particle is turned, but not moved.
static FVector GetWayToSource(const FEmitterInstance& owner, UBOOL localSpace, const FBaseParticle& particle, UBOOL sourceLocalSpace,
                              const FBaseParticle& source)
{
    FVector from = particle.Location;
    FVector to = source.Location;
    if (localSpace != sourceLocalSpace) {
        if (sourceLocalSpace)
            to = TransformNormal(owner.Component->LocalToWorld, to);
        if (localSpace)
            from = TransformNormal(owner.Component->LocalToWorld, from);
    }
    return to - from;
}

// calls pull(particle, payload, source, way) for every particle whose source is alive, and lets go of sources that were replaced
template<class F>
static void ForEachAttracted(const UParticleModuleAttractorParticle& module, FEmitterInstance* owner, INT offset, F pull)
{
    if (module.EmitterName == NAME_None)
        return;
    FEmitterInstance* const source = FindEmitterInstance(owner->Component, module.EmitterName);
    if (!source)
        return;
    const UBOOL localSpace = owner->SpriteTemplate->GetCurrentLODLevel(owner)->RequiredModule->bUseLocalSpace;
    const UBOOL sourceLocalSpace = owner->SpriteTemplate->GetCurrentLODLevel(source)->RequiredModule->bUseLocalSpace;
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        FAttractorParticlePayload& payload = GetAttractorPayload(particle, offset);
        if (payload.SourceIndex == -1) {
            if (module.bInheritSourceVel)
                particle.Velocity = particle.Velocity + payload.SourceVelocity;
            return;
        }
        const FBaseParticle* from = source->GetLiveParticle(payload.SourceIndex);
        if (!from)
            return;
        if (payload.SourceId != 0 && payload.SourceId != GetParticleId(from) && !module.bRenewSource) {
            payload.SourceIndex = -1;
            payload.SourceId = 0;
            return;
        }
        pull(particle, payload, *from, GetWayToSource(*owner, localSpace, particle, sourceLocalSpace, *from));
    });
}

// adds speed in the direction of way, the base velocity takes it too when the module says so
static void Pull(FBaseParticle& particle, FVector way, FLOAT strength, FLOAT deltaTime, UBOOL affectBaseVelocity)
{
    NormalizeInPlace(way);
    const FVector change = way * strength * deltaTime;
    particle.Velocity = particle.Velocity + change;
    if (affectBaseVelocity)
        particle.BaseVelocity = particle.BaseVelocity + change;
}

// 824e4f48
void UParticleModuleAttractorParticle::Update(FEmitterInstance* owner, INT offset, FLOAT deltaTime)
{
    ForEachAttracted(*this, owner, offset,
                     [&](FBaseParticle& particle, FAttractorParticlePayload& payload, const FBaseParticle& source, const FVector& way) {
        const FLOAT range = GetValue(Range, source.RelativeTime, owner->Component);
        const FLOAT distance = Length(way);
        if (distance > range)
            return;
        const FLOAT strength = GetValue(Strength, bStrengthByDistance ? (range - distance) / range : source.RelativeTime, owner->Component);
        Pull(particle, way, strength, deltaTime, bAffectBaseVelocity);
        payload.SourceVelocity = source.Velocity;
    });
}
// 824e5400
void UParticleModuleAttractorParticle::UpdateLOD(FEmitterInstance* owner, INT offset, FLOAT deltaTime, UParticleModule* lower,
                                                 FLOAT multiplier)
{
    const UParticleModuleAttractorParticle* low = Cast<UParticleModuleAttractorParticle>(lower);
    ForEachAttracted(*this, owner, offset,
                     [&](FBaseParticle& particle, FAttractorParticlePayload& payload, const FBaseParticle& source, const FVector& way) {
        const FLOAT range = GetValue(Range, source.RelativeTime, owner->Component);
        const FLOAT lowRange = GetValue(low->Range, source.RelativeTime, owner->Component);
        const FLOAT distance = Length(way);
        if (distance > BlendLOD(range, lowRange, multiplier))
            return;
        UObject* const data = bStrengthByDistance ? nullptr : owner->Component;
        const FLOAT strength = GetValue(Strength, bStrengthByDistance ? (range - distance) / range : source.RelativeTime, data);
        const FLOAT lowStrength = GetValue(low->Strength, bStrengthByDistance ? (lowRange - distance) / lowRange : source.RelativeTime, data);
        Pull(particle, way, BlendLOD(strength, lowStrength, multiplier), deltaTime, bAffectBaseVelocity);
        payload.SourceVelocity = source.Velocity;
    });
}

// 824e59a0
void UParticleModuleAttractorPoint::Update(FEmitterInstance* owner, INT, FLOAT deltaTime)
{
    const FVector position = GetValue(Position, owner->EmitterTime, owner->Component);
    const FLOAT range = GetValue(Range, owner->EmitterTime, owner->Component);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FVector way = position - (particle.Location - owner->Location);
        const FLOAT distance = Length(way);
        if (distance > range)
            return;
        const FLOAT strength = GetValue(Strength, StrengthByDistance ? (range - distance) / range : owner->EmitterTime, owner->Component);
        Pull(particle, way, strength, deltaTime, bAffectBaseVelocity);
    });
}
// 824e5b88
void UParticleModuleAttractorPoint::UpdateLOD(FEmitterInstance* owner, INT, FLOAT deltaTime, UParticleModule* lower, FLOAT multiplier)
{
    owner->SpriteTemplate->GetCurrentLODLevel(owner);
    const UParticleModuleAttractorPoint* low = Cast<UParticleModuleAttractorPoint>(lower);
    const FVector position = BlendedValue(Position, low->Position, owner->EmitterTime, owner->Component, multiplier);
    const FLOAT range = GetValue(Range, owner->EmitterTime, owner->Component);
    const FLOAT lowRange = GetValue(low->Range, owner->EmitterTime, owner->Component);
    const FLOAT blendedRange = BlendLOD(range, lowRange, multiplier);
    ForEachParticle(owner, [&](FBaseParticle& particle) {
        const FVector way = position - (particle.Location - owner->Location);
        const FLOAT distance = Length(way);
        if (distance > blendedRange)
            return;
        UObject* const data = StrengthByDistance ? nullptr : owner->Component;
        const FLOAT strength = GetValue(Strength, StrengthByDistance ? (range - distance) / range : owner->EmitterTime, data);
        const FLOAT lowStrength = GetValue(low->Strength, StrengthByDistance ? (lowRange - distance) / lowRange : owner->EmitterTime, data);
        Pull(particle, way, BlendLOD(strength, lowStrength, multiplier), deltaTime, bAffectBaseVelocity);
    });
}
// 824e5e60: the sphere of the range as three circles, and the way of the point through its keys
void UParticleModuleAttractorPoint::Render3DPreview(FEmitterInstance* owner, FPrimitiveDrawInterface* pdi)
{
    const FVector position = GetValue(Position, owner->EmitterTime, owner->Component);
    const FLOAT range = GetValue(Range, owner->EmitterTime, owner->Component);
    const FVector x = MakeVector(1.f, 0.f, 0.f), y = MakeVector(0.f, 1.f, 0.f), z = MakeVector(0.f, 0.f, 1.f);
    DrawWireStar(pdi, position, 10.f, ModuleEditorColor, 1);
    DrawWireCircle(pdi, position, x, y, ModuleEditorColor, range, 32, 1);
    DrawWireCircle(pdi, position, x, z, ModuleEditorColor, range, 32, 1);
    DrawWireCircle(pdi, position, y, z, ModuleEditorColor, range, 32, 1);

    UDistributionVector* distribution = Position.Distribution;
    const INT keys = distribution->GetNumKeys();
    FVector last{};
    for (INT key = 0; key < keys; key++) {
        const FVector next = MakeVector(distribution->GetKeyOut(0, key), distribution->GetKeyOut(1, key), distribution->GetKeyOut(2, key));
        if (key != 0)
            pdi->DrawLine(last, next, MakeLinearColor(ModuleEditorColor), 1);
        last = next;
    }
}
