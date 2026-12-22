#include "UnMaterial.h"
#include <cmath>
#include "UnLinker.h"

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
    if (ar.ArIsLoading && ar.ArVer < 0x165)
        NOT_DECOMPILED(0x8252b5f0); // finds out for older files what the material uses
}
