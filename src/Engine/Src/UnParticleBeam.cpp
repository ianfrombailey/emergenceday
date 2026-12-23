// beam emitters: what game code sets on them, by the index of the emitter in the component.
#include "UnParticle.h"

const FParticleEmitterInstanceType FParticleBeam2EmitterInstance::StaticType = {TEXT("FParticleBeam2EmitterInstance"), &FEmitterInstance::StaticType};

// the array gets longer up to the index
template<class T>
static void SetItem(TArray<T>& items, INT index, const T& value)
{
    if (index < 0)
        return;
    if (items.Num() < index + 1)
        items.AddZeroed(index + 1 - items.Num());
    items(index) = value;
}

// 82466748: the target of the first beam
void FParticleBeam2EmitterInstance::SetEndPoint(const FVector& newEndPoint) { SetItem(UserSetTargetArray, 0, newEndPoint); }
// 824667b8
void FParticleBeam2EmitterInstance::SetSourcePoint(const FVector& newSourcePoint, INT sourceIndex)
{
    SetItem(UserSetSourceArray, sourceIndex, newSourcePoint);
}
// 82466850
void FParticleBeam2EmitterInstance::SetSourceTangent(const FVector& newTangentPoint, INT sourceIndex)
{
    SetItem(UserSetSourceTangentArray, sourceIndex, newTangentPoint);
}
// 824668e8
void FParticleBeam2EmitterInstance::SetSourceStrength(FLOAT newSourceStrength, INT sourceIndex)
{
    SetItem(UserSetSourceStrengthArray, sourceIndex, newSourceStrength);
}
// 82466968
void FParticleBeam2EmitterInstance::SetTargetPoint(const FVector& newTargetPoint, INT targetIndex)
{
    SetItem(UserSetTargetArray, targetIndex, newTargetPoint);
}
// 82466a00
void FParticleBeam2EmitterInstance::SetTargetTangent(const FVector& newTangentPoint, INT targetIndex)
{
    SetItem(UserSetTargetTangentArray, targetIndex, newTangentPoint);
}
// 82466a98
void FParticleBeam2EmitterInstance::SetTargetStrength(FLOAT newTargetStrength, INT targetIndex)
{
    SetItem(UserSetTargetStrengthArray, targetIndex, newTargetStrength);
}

static FParticleBeam2EmitterInstance* GetBeam(const UParticleSystemComponent* component, INT emitterIndex)
{
    return CastEmitterInstance<FParticleBeam2EmitterInstance>(GetEmitterInstance(component, emitterIndex));
}
// 8244e6e8
void UParticleSystemComponent::SetBeamType(INT emitterIndex, INT newMethod)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetBeamType(newMethod);
}
// 8244e760
void UParticleSystemComponent::SetBeamTessellationFactor(INT emitterIndex, FLOAT newFactor)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetTessellationFactor(newFactor);
}
// 8244e7d8
void UParticleSystemComponent::SetBeamEndPoint(INT emitterIndex, FVector newEndPoint)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetEndPoint(newEndPoint);
}
// 8244e860
void UParticleSystemComponent::SetBeamDistance(INT emitterIndex, FLOAT distance)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetDistance(distance);
}
// 8244e8d8
void UParticleSystemComponent::SetBeamSourcePoint(INT emitterIndex, FVector newSourcePoint, INT sourceIndex)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetSourcePoint(newSourcePoint, sourceIndex);
}
// 8244e970
void UParticleSystemComponent::SetBeamSourceTangent(INT emitterIndex, FVector newTangentPoint, INT sourceIndex)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetSourceTangent(newTangentPoint, sourceIndex);
}
// 8244ea08
void UParticleSystemComponent::SetBeamSourceStrength(INT emitterIndex, FLOAT newSourceStrength, INT sourceIndex)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetSourceStrength(newSourceStrength, sourceIndex);
}
// 8244ea90
void UParticleSystemComponent::SetBeamTargetPoint(INT emitterIndex, FVector newTargetPoint, INT targetIndex)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetTargetPoint(newTargetPoint, targetIndex);
}
// 8244eb28
void UParticleSystemComponent::SetBeamTargetTangent(INT emitterIndex, FVector newTangentPoint, INT targetIndex)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetTargetTangent(newTangentPoint, targetIndex);
}
// 8244ebc0
void UParticleSystemComponent::SetBeamTargetStrength(INT emitterIndex, FLOAT newTargetStrength, INT targetIndex)
{
    if (FParticleBeam2EmitterInstance* beam = GetBeam(this, emitterIndex))
        beam->SetTargetStrength(newTargetStrength, targetIndex);
}
