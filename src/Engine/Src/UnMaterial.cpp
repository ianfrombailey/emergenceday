#include "UnMaterial.h"
#include "EngineEnums.h"
#include <cmath>
#include "UnClass.h"
#include "UnComponentReattach.h"
#include "UnLinker.h"
#include "UnMisc.h"
#include "UnScript.h"
#include "UnWorld.h"

FMaterialUniformExpressionType* FMaterialUniformExpressionType::List;

FMaterialUniformExpressionType::FMaterialUniformExpressionType(const TCHAR* name, FMaterialUniformExpression* (*construct)())
    : Name(name), SerializationConstructor(construct), Next(List)
{
    List = this;
}
FMaterialUniformExpressionType* FMaterialUniformExpressionType::Find(const FString& name)
{
    FMaterialUniformExpressionType* type = List;
    while (type && appStrcmp(type->Name, *name))
        type = type->Next;
    return type;
}

IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionConstant)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionTexture)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionTime)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionRealTime)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionVectorParameter)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionScalarParameter)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionTextureParameter)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionSine)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionSquareRoot)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionFoldedMath)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionPeriodic)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionAppendVector)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionMin)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionMax)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionClamp)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionFloor)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionCeil)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionFrac)
IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionAbs)

FArchive& operator<<(FArchive& ar, FMaterialUniformExpression*& expression)
{
    if (ar.ArIsSaving) {
        FName name(expression->GetType()->Name);
        ar << name;
    } else if (ar.ArIsLoading) {
        FName name;
        ar << name;
        expression = FMaterialUniformExpressionType::Find(name.ToString())->SerializationConstructor();
    }
    expression->Serialize(ar);
    return ar;
}
FArchive& operator<<(FArchive& ar, TRefCountPtr<FMaterialUniformExpression>& expression)
{
    FMaterialUniformExpression* pointer = expression.Reference;
    ar << pointer;
    if (ar.ArIsLoading)
        expression = pointer;
    return ar;
}

static FArchive& operator<<(FArchive& ar, FLinearColor& c) { return ar << c.R << c.G << c.B << c.A; }

template <class F>
static void EachComponent(FLinearColor& value, F f)
{
    value.R = f(value.R);
    value.G = f(value.G);
    value.B = f(value.B);
    value.A = f(value.A);
}
template <class F>
static void EachComponent(FLinearColor& value, const FLinearColor& a, const FLinearColor& b, F f)
{
    value = { f(a.R, b.R), f(a.G, b.G), f(a.B, b.B), f(a.A, b.A) };
}
// both go through an integer
static FLOAT RoundDown(FLOAT x) { return static_cast<FLOAT>(static_cast<INT>(std::floor(x))); }
static FLOAT RoundUp(FLOAT x) { return static_cast<FLOAT>(static_cast<INT>(std::ceil(x))); }

void FMaterialUniformExpressionConstant::Serialize(FArchive& ar) { ar << Value << ValueType; }

void FMaterialUniformExpressionVectorParameter::Serialize(FArchive& ar) { ar << ParameterName << DefaultValue; }
void FMaterialUniformExpressionVectorParameter::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    value = {};
    if (!context.MaterialInstance->GetVectorValue(ParameterName, value))
        value = DefaultValue;
}

void FMaterialUniformExpressionScalarParameter::Serialize(FArchive& ar) { ar << ParameterName << DefaultValue; }
void FMaterialUniformExpressionScalarParameter::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    value = {};
    if (!context.MaterialInstance->GetScalarValue(ParameterName, value.R))
        value.R = DefaultValue;
}

void FMaterialUniformExpressionTextureParameter::Serialize(FArchive& ar)
{
    ar << ParameterName;
    SerializeObject(ar, DefaultValue);
}
void FMaterialUniformExpressionTextureParameter::GetTextureValue(const FMaterialRenderContext& context, const void*& value) const
{
    value = nullptr;
    if (!context.MaterialInstance->GetTextureValue(ParameterName, value) && DefaultValue)
        value = DefaultValue->Resource;
}

void FMaterialUniformExpressionSine::Serialize(FArchive& ar) { ar << X << bIsCosine; }
void FMaterialUniformExpressionSine::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor x{};
    X.Reference->GetNumberValue(context, x);
    value.R = bIsCosine ? std::cos(x.R) : std::sin(x.R);
}

void FMaterialUniformExpressionSquareRoot::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor x{};
    X.Reference->GetNumberValue(context, x);
    value.R = std::sqrt(x.R);
}
void FMaterialUniformExpressionPeriodic::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor x{};
    X.Reference->GetNumberValue(context, x);
    value = x;
    EachComponent(value, [](FLOAT c) { return c - RoundDown(c); });
}
void FMaterialUniformExpressionFloor::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    X.Reference->GetNumberValue(context, value);
    EachComponent(value, RoundDown);
}
void FMaterialUniformExpressionCeil::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    X.Reference->GetNumberValue(context, value);
    EachComponent(value, RoundUp);
}
void FMaterialUniformExpressionFrac::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    X.Reference->GetNumberValue(context, value);
    EachComponent(value, [](FLOAT c) { return c - RoundDown(c); });
}
void FMaterialUniformExpressionAbs::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    X.Reference->GetNumberValue(context, value);
    EachComponent(value, [](FLOAT c) { return std::fabs(c); });
}

void FMaterialUniformExpressionMin::Serialize(FArchive& ar) { ar << A << B; }
void FMaterialUniformExpressionMin::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor a{}, b{};
    A.Reference->GetNumberValue(context, a);
    B.Reference->GetNumberValue(context, b);
    EachComponent(value, a, b, [](FLOAT x, FLOAT y) { return x - y >= 0.f ? y : x; });
}
void FMaterialUniformExpressionMax::Serialize(FArchive& ar) { ar << A << B; }
void FMaterialUniformExpressionMax::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor a{}, b{};
    A.Reference->GetNumberValue(context, a);
    B.Reference->GetNumberValue(context, b);
    EachComponent(value, a, b, [](FLOAT x, FLOAT y) { return x - y >= 0.f ? x : y; });
}

void FMaterialUniformExpressionAppendVector::Serialize(FArchive& ar) { ar << A << B << NumComponentsA; }
void FMaterialUniformExpressionAppendVector::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor a{}, b{};
    A.Reference->GetNumberValue(context, a);
    B.Reference->GetNumberValue(context, b);
    const FLOAT from[2][4] = { { a.R, a.G, a.B, a.A }, { b.R, b.G, b.B, b.A } };
    const auto component = [&](DWORD i) { return i < NumComponentsA ? from[0][i] : from[1][i - NumComponentsA]; };
    value = { component(0), component(1), component(2), component(3) };
}

void FMaterialUniformExpressionFoldedMath::Serialize(FArchive& ar) { ar << A << B << Op; }
void FMaterialUniformExpressionFoldedMath::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor a{}, b{};
    A.Reference->GetNumberValue(context, a);
    B.Reference->GetNumberValue(context, b);
    switch (Op) {
    case FMO_Add: EachComponent(value, a, b, [](FLOAT x, FLOAT y) { return x + y; }); break;
    case FMO_Sub: EachComponent(value, a, b, [](FLOAT x, FLOAT y) { return x - y; }); break;
    case FMO_Mul: EachComponent(value, a, b, [](FLOAT x, FLOAT y) { return x * y; }); break;
    case FMO_Div: EachComponent(value, a, b, [](FLOAT x, FLOAT y) { return x / y; }); break;
    case FMO_Dot: {
        const FLOAT dot = a.R * b.R + a.G * b.G + a.B * b.B + a.A * b.A;
        value = { dot, dot, dot, dot };
        break;
    }
    }
}

void FMaterialUniformExpressionClamp::Serialize(FArchive& ar) { ar << Input << Min << Max; }
void FMaterialUniformExpressionClamp::GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const
{
    FLinearColor low{}, high{}, x{};
    Min.Reference->GetNumberValue(context, low);
    Max.Reference->GetNumberValue(context, high);
    Input.Reference->GetNumberValue(context, x);
    const auto clamp = [](FLOAT c, FLOAT from, FLOAT to) { return c < from ? from : c < to ? c : to; };
    value = { clamp(x.R, low.R, high.R), clamp(x.G, low.G, high.G), clamp(x.B, low.B, high.B), clamp(x.A, low.A, high.A) };
}

void FMaterial::Serialize(FArchive& ar)
{
    if (ar.ArVer > 0x131)
        ar << CompileErrors; // 8250a448
    if (ar.ArVer > 0x145)
        ar << TextureDependencyLengthMap << MaxTextureDependencyLength;
    ar << Id << NumUserTexCoords;
    ar << UniformVectorExpressions << UniformScalarExpressions << Uniform2DTextureExpressions << UniformCubeTextureExpressions; // 8250a0d0
    if (ar.ArVer > 0x129)
        ar << Field7C << Field80 << Field78;
    if (ar.ArVer > 0x12c)
        bValuesAreValid = 1;
}

FMaterialResource* UMaterial::AllocateResource() { return new FMaterialResource(this); }

// 8252b5f0
void UMaterial::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!MaterialResource && !IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject))
        MaterialResource = AllocateResource();
    if (MaterialResource) {
        if (ar.ArVer < 0x129)
            MaterialResource->Id = PersistentIds[0];
        else if (!(ar.ArIsLoading && ar.ArVer < 0x138 && IsA(UDecalMaterial::StaticClass())))
            MaterialResource->Serialize(ar);
    }
    // finds out for older files what the material uses
    if (ar.ArIsLoading && ar.ArVer < 0x129)
        bUsesDistortion = HasDistortionInput();
    if (ar.ArIsLoading && ar.ArVer < 0x14a)
        bIsMasked = HasMaskInput();
    if (ar.ArIsLoading && ar.ArVer < 0x165)
        bUsesSceneColor = HasSceneColorExpression();
}

UBOOL UMaterial::HasDistortionInput() const
{
    if (BlendMode == BLEND_Opaque || BlendMode == BLEND_Masked)
        return 0;
    if (Distortion.Expression)
        return 1;
    return Distortion.UseConstant && !(std::fabs(Distortion.ConstantX) < 0.0001f && std::fabs(Distortion.ConstantY) < 0.0001f);
}
UBOOL UMaterial::HasMaskInput() const
{
    return BlendMode == BLEND_Masked && (OpacityMask.Expression || (OpacityMask.UseConstant && OpacityMask.Constant < 0.999f));
}
UBOOL UMaterial::HasSceneColorExpression() const
{
    for (INT i = 0; i < Expressions.Num(); i++)
        if (Cast<UMaterialExpressionSceneTexture>(Expressions(i)) || Cast<UMaterialExpressionDestColor>(Expressions(i)))
            return 1;
    return 0;
}

void FMaterialUniformExpressionTextureParameter::GetGameThreadTextureValue(UMaterialInstance* instance, UTexture*& value) const
{
    value = nullptr;
    if (!instance->GetTextureParameterValue(ParameterName, value))
        value = DefaultValue;
}

void FMaterial::InitShaderMap()
{
    if (!(Id.A | Id.B | Id.C | Id.D))
        Id = appCreateGuid();
    ShaderMap = FMaterialShaderMap::FindId(Id, 2);
    if (bValuesAreValid && ShaderMap && ShaderMap->IsComplete(this))
        ShaderMap->BeginInit();
}
void FMaterial::CacheShaders()
{
    if (ShaderMap) {
        if (GShaderCache)
            GShaderCache->Flush(Id, NumShaderPlatforms);
        ShaderMap = nullptr;
    }
    Id = appCreateGuid();
    CompileErrors.Empty();
    Compile(2, ShaderMap, 0);
}
UBOOL FMaterial::Compile(DWORD platform, TRefCountPtr<FMaterialShaderMap>& shaderMap, UBOOL bForce) { NOT_DECOMPILED(0x82504678); }

FString FMaterialResource::GetFriendlyName() const { return Material ? Material->GetName() : FString(TEXT("None")); }

const FMaterialInstance* FDefaultMaterialInstance::GetFallback() const
{
    if (Material->MaterialResource && Material->MaterialResource->ShaderMap)
        return nullptr;
    return GEngine->DefaultMaterial->GetInstance(bSelected);
}
const FMaterial* FDefaultMaterialInstance::GetMaterial() const
{
    const FMaterialInstance* fallback = GetFallback();
    return fallback ? fallback->GetMaterial() : Material->MaterialResource;
}
UBOOL FDefaultMaterialInstance::GetVectorValue(const FName& name, FLinearColor& value) const
{
    if (const FMaterialInstance* fallback = GetFallback())
        return fallback->GetVectorValue(name, value);
    if (name != FName(NAME_SelectionColor))
        return 0;
    static const FLinearColor selected = { 10.f / 255.f, 5.f / 255.f, 60.f / 255.f, 1.f };
    value = bSelected ? selected : FLinearColor{ 0.f, 0.f, 0.f, 1.f };
    return 1;
}
UBOOL FDefaultMaterialInstance::GetScalarValue(const FName& name, FLOAT& value) const
{
    const FMaterialInstance* fallback = GetFallback();
    return fallback ? fallback->GetScalarValue(name, value) : 0;
}
UBOOL FDefaultMaterialInstance::GetTextureValue(const FName& name, const void*& value) const
{
    const FMaterialInstance* fallback = GetFallback();
    return fallback ? fallback->GetTextureValue(name, value) : 0;
}

void UMaterialInstance::GetTextures(TArray<UTexture*>& textures)
{
    UMaterial* material = GetMaterial();
    if (!material) {
        GEngine->DefaultMaterial->GetTextures(textures);
        return;
    }
    const FMaterialResource* resource = material->MaterialResource;
    for (const FMaterial::FExpressions* expressions : { &resource->Uniform2DTextureExpressions, &resource->UniformCubeTextureExpressions })
        for (INT i = 0; i < expressions->Num(); i++) {
            UTexture* texture = nullptr;
            (*expressions)(i)->GetGameThreadTextureValue(this, texture);
            textures.AddUniqueItem(texture);
        }
}

// 82501de0
void UMaterialInstance::execGetMaterial(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UMaterial**>(Result) = GetMaterial();
}
// 82501e70
void UMaterialInstance::execGetPhysicalMaterial(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UPhysicalMaterial**>(Result) = GetPhysicalMaterial();
}
// 822a0bc0
void UMaterialInstance::execGetVectorParameterValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_STRUCT_REF(FLinearColor, value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetVectorParameterValue(parameterName, *value);
}
// 822a0cf0
void UMaterialInstance::execGetScalarParameterValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_FLOAT_REF(value);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetScalarParameterValue(parameterName, *value);
}
// 8229b100
void UMaterialInstance::execGetTextureParameterValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(parameterName);
    P_GET_REF(UTexture*, value, nullptr);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = GetTextureParameterValue(parameterName, *value);
}

UMaterial::UMaterial()
{
    if (!(ObjectFlags & RF_ClassDefaultObject))
        DefaultMaterialInstances[0] = new FDefaultMaterialInstance(this, 0);
}
UMaterial* UMaterial::GetMaterial()
{
    if (MaterialResource && MaterialResource->ShaderMap)
        return this;
    return GEngine ? GEngine->DefaultMaterial : nullptr;
}
UBOOL UMaterial::GetVectorParameterValue(FName parameterName, FLinearColor& value) { return DefaultMaterialInstances[0]->GetVectorValue(parameterName, value); }
UBOOL UMaterial::GetScalarParameterValue(FName parameterName, FLOAT& value) { return DefaultMaterialInstances[0]->GetScalarValue(parameterName, value); }
UBOOL UMaterial::GetTextureParameterValue(FName parameterName, UTexture*& value)
{
    for (INT i = 0; i < Expressions.Num(); i++) {
        const auto* expression = Cast<UMaterialExpressionTextureSampleParameter>(Expressions(i));
        if (expression && expression->ParameterName == parameterName) {
            value = expression->Texture;
            return 1;
        }
    }
    return 0;
}

void UMaterial::PreSave()
{
    if (IsTemplate(this, RF_ClassDefaultObject | RF_ArchetypeObject))
        return;
    ReferencedTextures.Empty();
    GetTextures(ReferencedTextures);
}
void UMaterial::PostLoad()
{
    Super::PostLoad();
    if (Unlit)
        LightingModel = MLM_Unlit;
    else if (NonDirectionalLighting)
        LightingModel = MLM_NonDirectional;
    Unlit = NonDirectionalLighting = 0;
    // older files do not have the list of expressions
    if (GetLinkerVersion() < 0x129 && !Expressions.Num())
        for (FObjectIterator it(UMaterialExpression::StaticClass()); it; ++it)
            if (it->Outer == this)
                Expressions.AddItem(static_cast<UMaterialExpression*>(*it));
    if (MaterialResource)
        MaterialResource->InitShaderMap();
}
void UMaterial::PreEditChange(UProperty* property)
{
    Super::PreEditChange(property);
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}
void UMaterial::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    bUsesDistortion = HasDistortionInput();
    bUsesSceneColor = HasSceneColorExpression();
    bIsMasked = HasMaskInput();
    if (!MaterialResource)
        MaterialResource = AllocateResource();
    if (MaterialResource) {
        MaterialResource->CacheShaders();
        FGlobalComponentReattachContext reattach; // everything that is drawn picks up the new shaders
    }
}
void UMaterial::BeginDestroy()
{
    Super::BeginDestroy();
    if (MaterialResource)
        BeginFence(MaterialResource->ReleaseFence);
}
UBOOL UMaterial::IsReadyForFinishDestroy() { return !MaterialResource || !MaterialResource->ReleaseFence; }
void UMaterial::FinishDestroy()
{
    delete MaterialResource;
    delete DefaultMaterialInstances[0];
    delete DefaultMaterialInstances[1];
    Super::FinishDestroy();
}
INT UMaterial::GetResourceSize()
{
    INT size = 0;
    TArray<UTexture*> counted;
    for (INT i = 0; i < Expressions.Num(); i++) {
        const auto* sample = Cast<UMaterialExpressionTextureSample>(Expressions(i));
        if (!sample || !sample->Texture || counted.FindItem(sample->Texture) != -1)
            continue;
        counted.AddItem(sample->Texture);
        size += sample->Texture->GetResourceSize();
    }
    return size;
}

FMaterialResource* UDecalMaterial::AllocateResource() { return new FDecalMaterialResource(this); }
