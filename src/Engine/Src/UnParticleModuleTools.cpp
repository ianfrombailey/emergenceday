// particle modules: what cooking and the editor do to the distributions of a module.
#include "UnParticle.h"
#include "UnInterpCurve.h"
#include <cmath>

// 8238a2c0: bytes are stored with the gamma of the screen
FLinearColor MakeLinearColor(const FColor& color)
{
    constexpr FLOAT scale = 1.f / 255.f;
    FLinearColor out;
    out.R = std::pow(color.R * scale, 2.2f);
    out.G = std::pow(color.G * scale, 2.2f);
    out.B = std::pow(color.B * scale, 2.2f);
    out.A = color.A * scale;
    return out;
}

template<class Distribution>
static void ScaleKeys(Distribution& distribution, FLOAT scale)
{
    for (INT key = 0; key < distribution.GetNumKeys(); key++)
        for (INT sub = 0; sub < distribution.GetNumSubCurves(); sub++)
            distribution.SetKeyOut(sub, key, distribution.GetKeyOut(sub, key) * scale);
}

// 824d16a0: takes percentage of the values. constants and curves without range come from the source, all others scale their own values.
// a particle parameter is a constant too, only its constant is scaled.
UBOOL UParticleModule::ConvertFloatDistribution(UDistributionFloat* distribution, UDistributionFloat* source, FLOAT percentage)
{
    const FLOAT scale = percentage * 0.01f;
    if (UDistributionFloatConstant* constant = Cast<UDistributionFloatConstant>(distribution)) {
        constant->Constant = Cast<UDistributionFloatConstant>(source)->Constant * scale;
        return 1;
    }
    if (UDistributionFloatConstantCurve* curve = Cast<UDistributionFloatConstantCurve>(distribution)) {
        UDistributionFloatConstantCurve* from = Cast<UDistributionFloatConstantCurve>(source);
        for (INT key = 0; key < from->GetNumKeys(); key++) {
            curve->CreateNewKey(from->GetKeyIn(key));
            for (INT sub = 0; sub < from->GetNumSubCurves(); sub++)
                curve->SetKeyOut(sub, key, from->GetKeyOut(sub, key) * scale);
        }
        return 1;
    }
    if (UDistributionFloatUniform* uniform = Cast<UDistributionFloatUniform>(distribution)) {
        uniform->Min *= scale;
        uniform->Max *= scale;
        return 1;
    }
    if (UDistributionFloatUniformCurve* curve = Cast<UDistributionFloatUniformCurve>(distribution)) {
        ScaleKeys(*curve, scale);
        return 1;
    }
    return 0;
}
// 824d1980: the vectors all scale their own values
UBOOL UParticleModule::ConvertVectorDistribution(UDistributionVector* distribution, UDistributionVector*, FLOAT percentage)
{
    const FLOAT scale = percentage * 0.01f;
    if (UDistributionVectorConstant* constant = Cast<UDistributionVectorConstant>(distribution)) {
        constant->Constant = constant->Constant * scale;
        return 1;
    }
    if (UDistributionVectorConstantCurve* curve = Cast<UDistributionVectorConstantCurve>(distribution)) {
        ScaleKeys(*curve, scale);
        return 1;
    }
    if (UDistributionVectorUniform* uniform = Cast<UDistributionVectorUniform>(distribution)) {
        uniform->Min = uniform->Min * scale;
        uniform->Max = uniform->Max * scale;
        return 1;
    }
    if (UDistributionVectorUniformCurve* curve = Cast<UDistributionVectorUniformCurve>(distribution)) {
        ScaleKeys(*curve, scale);
        return 1;
    }
    return 0;
}

// old colors went up to 256
constexpr FLOAT OldColorScale = 0.00390778f;

template<class Distribution>
static void ScaleColorCurve(Distribution& distribution)
{
    for (INT key = 0; key < distribution.GetNumKeys(); key++)
        for (INT sub = 0; sub < distribution.GetNumSubCurves(); sub++) {
            distribution.SetKeyOut(sub, key, distribution.GetKeyOut(sub, key) * OldColorScale);
            FLOAT arrive = 0.f, leave = 0.f;
            distribution.GetTangents(sub, key, arrive, leave);
            distribution.SetTangents(sub, key, arrive * OldColorScale, leave * OldColorScale);
        }
    AutoSetTangents(distribution.ConstantCurve);
}

// 824d1c98
UBOOL UParticleModule::ScaleColorDistribution(UDistributionFloat* distribution)
{
    if (UDistributionFloatConstant* constant = Cast<UDistributionFloatConstant>(distribution)) {
        if (constant->Constant != 1.f)
            constant->Constant *= OldColorScale;
        return 1;
    }
    if (UDistributionFloatConstantCurve* curve = Cast<UDistributionFloatConstantCurve>(distribution)) {
        ScaleColorCurve(*curve);
        return 1;
    }
    if (UDistributionFloatUniform* uniform = Cast<UDistributionFloatUniform>(distribution)) {
        uniform->Min *= OldColorScale;
        uniform->Max *= OldColorScale;
        return 1;
    }
    if (UDistributionFloatUniformCurve* curve = Cast<UDistributionFloatUniformCurve>(distribution)) {
        ScaleColorCurve(*curve);
        return 1;
    }
    return 0;
}
// 824d2088
UBOOL UParticleModule::ScaleColorDistribution(UDistributionVector* distribution)
{
    if (UDistributionVectorConstant* constant = Cast<UDistributionVectorConstant>(distribution)) {
        constant->Constant = constant->Constant * OldColorScale;
        return 1;
    }
    if (UDistributionVectorConstantCurve* curve = Cast<UDistributionVectorConstantCurve>(distribution)) {
        ScaleColorCurve(*curve);
        return 1;
    }
    if (UDistributionVectorUniform* uniform = Cast<UDistributionVectorUniform>(distribution)) {
        uniform->Min = uniform->Min * OldColorScale;
        uniform->Max = uniform->Max * OldColorScale;
        return 1;
    }
    if (UDistributionVectorUniformCurve* curve = Cast<UDistributionVectorUniformCurve>(distribution)) {
        ScaleColorCurve(*curve);
        return 1;
    }
    return 0;
}

// 824d28c0: a star at the middle of the start locations and a box around them
void UParticleModuleLocation::Render3DPreview(FEmitterInstance*, FPrimitiveDrawInterface* pdi)
{
    FVector position{};
    if (UDistributionVector* distribution = StartLocation.Distribution) {
        if (UDistributionVectorUniform* uniform = Cast<UDistributionVectorUniform>(distribution)) {
            FBox box;
            box.Min = uniform->GetMinValue();
            box.Max = uniform->GetMaxValue();
            box.IsValid = 1;
            position = (box.Max + box.Min) * 0.5f;
            DrawWireBox(pdi, box, ModuleEditorColor, 1);
        } else if (Cast<UDistributionVectorConstantCurve>(distribution) || Cast<UDistributionVectorConstant>(distribution))
            position = GetValue(StartLocation, 0.f);
    }
    DrawWireStar(pdi, position, 10.f, ModuleEditorColor, 1);
}
