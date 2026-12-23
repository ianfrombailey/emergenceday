// what all particle modules share: their distributions in the curve editor and as parameters of a component.
#include "UnParticle.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnProp.h"

const FParticleEmitterInstanceType FEmitterInstance::StaticType = {TEXT("FParticleEmitterInstance"), nullptr};
const FParticleEmitterInstanceType FParticleMeshEmitterInstance::StaticType = {TEXT("FParticleMeshEmitterInstance"), &FEmitterInstance::StaticType};
const FParticleEmitterInstanceType FParticleSpriteEmitterInstance::StaticType = {TEXT("FParticleSpriteEmitterInstance"), &FEmitterInstance::StaticType};
const FParticleEmitterInstanceType FParticleSpriteNxFluidEmitterInstance::StaticType = {TEXT("FParticleSpriteNxFluidEmitterInstance"),
                                                                                        &FParticleSpriteEmitterInstance::StaticType};
const FParticleEmitterInstanceType FParticleSubUVEmitterInstance::StaticType = {TEXT("FParticleSpriteSubUVEmitterInstance"), &FEmitterInstance::StaticType};

using FStructPropertyIterator = TFieldIterator<UStructProperty, 0>;

// 8254a448: the distribution object of a raw distribution member, null for other members
static UObject* GetRawDistribution(const UStructProperty* property, UObject* object)
{
    BYTE* const value = reinterpret_cast<BYTE*>(object) + property->Offset;
    const FName kind = property->Struct->GetFName();
    if (kind == FName(NAME_RawDistributionFloat))
        return reinterpret_cast<FRawDistributionFloat*>(value)->Distribution;
    if (kind == FName(NAME_RawDistributionVector))
        return reinterpret_cast<FRawDistributionVector*>(value)->Distribution;
    return nullptr;
}

// 824d1208
void UParticleModule::AddModuleCurvesToEditor(UInterpCurveEdSetup* setup)
{
    for (FStructPropertyIterator it(Class); it; ++it)
        if (UObject* distribution = GetRawDistribution(*it, this))
            setup->AddCurveToCurrentTab(distribution, it->GetName(), ModuleEditorColor, bCurvesAsColor, 0, 0, 0.f, 0.f);
}
// 824d13c0
void UParticleModule::RemoveModuleCurvesFromEditor(UInterpCurveEdSetup* setup)
{
    for (FStructPropertyIterator it(Class); it; ++it)
        if (UObject* distribution = GetRawDistribution(*it, this))
            setup->RemoveCurve(distribution);
}
// 824e2e18: a clamped alpha stays between 0 and 1
void UParticleModuleColor::AddModuleCurvesToEditor(UInterpCurveEdSetup* setup)
{
    for (FStructPropertyIterator it(Class); it; ++it)
        if (UObject* distribution = GetRawDistribution(*it, this)) {
            const UBOOL clamp = distribution->IsA(UDistributionFloat::StaticClass()) && bClampAlpha;
            setup->AddCurveToCurrentTab(distribution, it->GetName(), ModuleEditorColor, 1, 1, clamp, 0.f, clamp ? 1.f : 0.f);
        }
}
// 8244c588
void UParticleSystem::UpdateColorModuleClampAlpha(UParticleModule* module)
{
    if (module) {
        module->RemoveModuleCurvesFromEditor(CurveEdSetup);
        module->AddModuleCurvesToEditor(CurveEdSetup);
    }
}

// 824d1468: a parameter of the component for every distribution that is set by one
void UParticleModule::AutoPopulateInstanceProperties(UParticleSystemComponent* component)
{
    for (FStructPropertyIterator it(Class); it; ++it) {
        UObject* distribution = GetRawDistribution(*it, this);
        if (!distribution)
            continue;
        BYTE type = PSPT_None;
        if (distribution->IsA(UDistributionFloatParticleParameter::StaticClass()))
            type = PSPT_Scalar;
        else if (distribution->IsA(UDistributionVectorParticleParameter::StaticClass()))
            type = PSPT_Vector;
        if (type == PSPT_None)
            continue;
        const FName name = distribution->GetFName();
        TArray<FParticleSysParam>& parameters = component->InstanceParameters;
        INT i = 0;
        while (i < parameters.Num() && parameters(i).Name != name)
            i++;
        if (i < parameters.Num())
            continue;
        FParticleSysParam& parameter = parameters(parameters.AddZeroed());
        parameter.Name = name;
        parameter.ParamType = type;
        parameter.Actor = nullptr;
    }
}
