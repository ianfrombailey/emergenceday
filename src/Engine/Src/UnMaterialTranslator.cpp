#include "UnMaterialTranslator.h"
#include "UnClass.h"
#include "UnFile.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnPaths.h"
#include "UnShader.h"
#include <algorithm>

// 82505670
static const TCHAR* DescribeType(DWORD type)
{
    switch (type) {
    case MCT_Float1:
        return TEXT("float1");
    case MCT_Float2:
        return TEXT("float2");
    case MCT_Float3:
        return TEXT("float3");
    case MCT_Float4:
        return TEXT("float4");
    case MCT_Float:
        return TEXT("float");
    case MCT_Texture2D:
        return TEXT("texture2D");
    case MCT_TextureCube:
        return TEXT("textureCube");
    default:
        return TEXT("unknown");
    }
}

// 82502738
static INT GetNumComponents(DWORD type)
{
    switch (type) {
    case MCT_Float:
    case MCT_Float1:
        return 1;
    case MCT_Float2:
        return 2;
    case MCT_Float3:
        return 3;
    case MCT_Float4:
        return 4;
    default:
        return 0;
    }
}

static UBOOL IsNumeric(DWORD type) { return (type & MCT_Float) != 0; }

// 82505580: what the material had from the last time is thrown away
FHLSLMaterialTranslator::FHLSLMaterialTranslator(FMaterial* material) : Material(material)
{
    material->CompileErrors.Empty();
    material->TextureDependencyLengthMap.Empty();
    material->MaxTextureDependencyLength = 0;
    material->NumUserTexCoords = 0;
    material->UniformScalarExpressions.Empty();
    material->UniformVectorExpressions.Empty();
    material->Uniform2DTextureExpressions.Empty();
    material->UniformCubeTextureExpressions.Empty();
    material->Field78 = 0;
}

const TCHAR* FHLSLMaterialTranslator::GetDefinition(INT code) const { return code == -1 ? TEXT("0") : *CodeChunks(code).Definition; }

INT FHLSLMaterialTranslator::AddChunk(const FString& definition, FMaterialUniformExpression* uniform, EMaterialValueType type, INT dependency)
{
    FCodeChunk* const chunk = new FCodeChunk;
    chunk->Definition = definition;
    chunk->UniformExpression = uniform;
    chunk->Type = type;
    chunk->Flags = 0;
    chunk->TextureDependencyDepth = dependency;
    return CodeChunks.Items.AddItem(chunk);
}

// in 82505858: gives the number of an equal one and frees the new one
INT FHLSLMaterialTranslator::FindUniformExpression(FMaterialUniformExpression* uniform)
{
    for (INT i = 0; i < CodeChunks.Num(); i++) {
        const FMaterialUniformExpression* const other = GetUniform(i);
        if (other && other->GetType() == uniform->GetType() && other->IsIdentical(uniform)) {
            delete uniform;
            return i;
        }
    }
    return -1;
}

// 8250a200
static INT AddUnique(FMaterial::FExpressions& expressions, const TRefCountPtr<FMaterialUniformExpression>& expression)
{
    for (INT i = 0; i < expressions.Num(); i++)
        if (expressions(i).Reference == expression.Reference)
            return i;
    return expressions.AddItem(expression);
}

// 82505ab0: the name of the shader constant or of the texture that has the value
INT FHLSLMaterialTranslator::AccessUniformExpression(INT code)
{
    const FCodeChunk& chunk = CodeChunks(code);
    const EMaterialValueType type = chunk.Type;
    FString name;
    if (type == MCT_Float)
        name = Printf(TEXT("UniformScalar_%u"), AddUnique(Material->UniformScalarExpressions, chunk.UniformExpression));
    else if (IsNumeric(type)) {
        const TCHAR* mask = TEXT("");
        if (type == MCT_Float1)
            mask = TEXT(".r");
        else if (type == MCT_Float2)
            mask = TEXT(".rg");
        else if (type == MCT_Float3)
            mask = TEXT(".rgb");
        name = Printf(TEXT("UniformVector_%u%s"), AddUnique(Material->UniformVectorExpressions, chunk.UniformExpression), mask);
    } else if (type == MCT_Texture2D)
        name = Printf(TEXT("%s_%u"), TEXT("Texture2D"), AddUnique(Material->Uniform2DTextureExpressions, chunk.UniformExpression));
    else if (type == MCT_TextureCube)
        name = Printf(TEXT("%s_%u"), TEXT("TextureCube"), AddUnique(Material->UniformCubeTextureExpressions, chunk.UniformExpression));
    return AddChunk(name, nullptr, type, 0);
}

const TCHAR* FHLSLMaterialTranslator::GetParameterCode(INT code)
{
    const FMaterialUniformExpression* const uniform = GetUniform(code);
    if (uniform && !uniform->IsConstant())
        code = AccessUniformExpression(code);
    return *CodeChunks(code).Definition;
}

// 82505d58: a single value goes into every component
FString FHLSLMaterialTranslator::CoerceParameter(INT code, DWORD type)
{
    const DWORD from = CodeChunks(code).Type;
    if (from == type)
        return FString(GetParameterCode(code));
    if (!(from & type) || !IsNumeric(from)) {
        Errorf(TEXT("Coercion failed: %s: %s -> %s"), *CodeChunks(code).Definition, DescribeType(from), DescribeType(type));
        return FString(TEXT(""));
    }
    const TCHAR* const text = GetParameterCode(code);
    switch (type) {
    case MCT_Float1:
        return Printf(TEXT("float(%s)"), text);
    case MCT_Float2:
        return Printf(TEXT("float2(%s,%s)"), text, text);
    case MCT_Float3:
        return Printf(TEXT("float3(%s,%s,%s)"), text, text, text);
    case MCT_Float4:
        return Printf(TEXT("float4(%s,%s,%s,%s)"), text, text, text, text);
    default:
        return Printf(TEXT("%s"), text);
    }
}

INT FHLSLMaterialTranslator::GetDependency(INT a, INT b, INT c) const
{
    const auto depth = [this](INT code) { return code == -1 ? 0 : CodeChunks(code).TextureDependencyDepth; };
    return std::max(std::max(depth(a), depth(b)), depth(c));
}

// 82506060
EMaterialValueType FHLSLMaterialTranslator::GetArithmeticResultType(EMaterialValueType a, EMaterialValueType b)
{
    if (!IsNumeric(a) || !IsNumeric(b))
        Errorf(TEXT("Attempting to perform arithmetic on non-numeric types: %s %s"), DescribeType(a), DescribeType(b));
    if (a == b)
        return a;
    if (!(a & b)) {
        Errorf(TEXT("Arithmetic between types %s and %s are undefined"), DescribeType(a), DescribeType(b));
        return MCT_Unknown;
    }
    return a == MCT_Float ? b : a;
}

INT FHLSLMaterialTranslator::Error(const TCHAR* text)
{
    UMaterialExpression* const expression = ExpressionStack.Num() ? ExpressionStack(ExpressionStack.Num() - 1) : nullptr;
    Material->CompileErrors.Set(expression, FString(text));
    bSuccess = 0;
    return -1;
}

INT FHLSLMaterialTranslator::CallExpression(UMaterialExpression* expression, FMaterialCompiler* compiler)
{
    if (const INT* const code = ExpressionCodeMap.Find(expression))
        return *code;
    if (ExpressionStack.FindItem(expression) != -1)
        return Error(TEXT("Reentrant expression"));
    ExpressionStack.AddItem(expression);
    const INT code = expression->Compile(compiler);
    if (!Material->IsTerrainMaterial()) {
        const INT depth = GetDependency(code);
        Material->TextureDependencyLengthMap.Set(expression, depth);
        Material->MaxTextureDependencyLength = std::max(Material->MaxTextureDependencyLength, depth);
    }
    ExpressionCodeMap.Set(expression, code);
    return code;
}

EMaterialValueType FHLSLMaterialTranslator::GetType(INT code) { return code == -1 ? MCT_Unknown : CodeChunks(code).Type; }

INT FHLSLMaterialTranslator::ForceCast(INT code, EMaterialValueType type)
{
    if (code == -1)
        return -1;
    const FMaterialUniformExpression* const uniform = GetUniform(code);
    if (uniform && !uniform->IsConstant())
        return ForceCast(AccessUniformExpression(code), type);
    const DWORD from = CodeChunks(code).Type;
    if (from & type)
        return code;
    if (!IsNumeric(from) || !IsNumeric(type))
        return Errorf(TEXT("Cannot force a cast between non-numeric types."));
    const INT count = GetNumComponents(from);
    const INT wanted = GetNumComponents(type);
    const INT dependency = CodeChunks(code).TextureDependencyDepth;
    if (count == wanted)
        return code;
    if (count > wanted) {
        const TCHAR* const masks[] = {TEXT(".r"), TEXT(".rg"), TEXT(".rgb")};
        return AddCodeChunk(type, dependency, TEXT("%s%s"), GetParameterCode(code), masks[wanted - 1]);
    }
    const auto padding = [missing = wanted - count](INT index) { return missing > index ? TEXT(",0") : TEXT(""); };
    return AddCodeChunk(type, dependency, TEXT("%s(%s%s%s%s)"), DescribeType(type), GetParameterCode(code), padding(0), padding(1), padding(2));
}

INT FHLSLMaterialTranslator::VectorParameter(FName name, const FLinearColor& defaultValue)
{
    auto* const uniform = new FMaterialUniformExpressionVectorParameter;
    uniform->ParameterName = name;
    uniform->DefaultValue = defaultValue;
    return AddUniformExpression(uniform, MCT_Float4, TEXT(""));
}
INT FHLSLMaterialTranslator::ScalarParameter(FName name, FLOAT defaultValue)
{
    auto* const uniform = new FMaterialUniformExpressionScalarParameter;
    uniform->ParameterName = name;
    uniform->DefaultValue = defaultValue;
    return AddUniformExpression(uniform, MCT_Float, TEXT(""));
}

static FMaterialUniformExpression* MakeConstant(const FLinearColor& value, BYTE type)
{
    auto* const uniform = new FMaterialUniformExpressionConstant;
    uniform->Value = value;
    uniform->ValueType = type;
    return uniform;
}
INT FHLSLMaterialTranslator::Constant(FLOAT x)
{
    return AddUniformExpression(MakeConstant({x, 0.f, 0.f, 0.f}, MCT_Float), MCT_Float, TEXT("(%0.8f)"), x);
}
INT FHLSLMaterialTranslator::Constant2(FLOAT x, FLOAT y)
{
    return AddUniformExpression(MakeConstant({x, y, 0.f, 0.f}, MCT_Float2), MCT_Float2, TEXT("float2(%0.8f,%0.8f)"), x, y);
}
INT FHLSLMaterialTranslator::Constant3(FLOAT x, FLOAT y, FLOAT z)
{
    return AddUniformExpression(MakeConstant({x, y, z, 0.f}, MCT_Float3), MCT_Float3, TEXT("float3(%0.8f,%0.8f,%0.8f)"), x, y, z);
}
INT FHLSLMaterialTranslator::Constant4(FLOAT x, FLOAT y, FLOAT z, FLOAT w)
{
    return AddUniformExpression(MakeConstant({x, y, z, w}, MCT_Float4), MCT_Float4, TEXT("float4(%0.8f,%0.8f,%0.8f,%0.8f)"), x, y, z, w);
}

INT FHLSLMaterialTranslator::GameTime() { return AddUniformExpression(new FMaterialUniformExpressionTime, MCT_Float, TEXT("")); }
INT FHLSLMaterialTranslator::RealTime() { return AddUniformExpression(new FMaterialUniformExpressionRealTime, MCT_Float, TEXT("")); }

template <class T>
static T* MakeUnary(FMaterialUniformExpression* x)
{
    T* const uniform = new T;
    uniform->X = x;
    return uniform;
}
template <class T>
INT FHLSLMaterialTranslator::Unary(INT x, const TCHAR* format)
{
    if (x == -1)
        return -1;
    const EMaterialValueType type = CodeChunks(x).Type;
    if (FMaterialUniformExpression* const uniform = GetUniform(x))
        return AddUniformExpression(MakeUnary<T>(uniform), type, format, GetParameterCode(x));
    return AddCodeChunk(type, CodeChunks(x).TextureDependencyDepth, format, GetParameterCode(x));
}

INT FHLSLMaterialTranslator::PeriodicHint(INT code)
{
    if (code == -1 || !GetUniform(code))
        return code;
    return Unary<FMaterialUniformExpressionPeriodic>(code, TEXT("%s"));
}

INT FHLSLMaterialTranslator::Wave(INT x, UBOOL bIsCosine, const TCHAR* format)
{
    if (x == -1)
        return -1;
    const FString text = CoerceParameter(x, MCT_Float);
    FMaterialUniformExpression* const uniform = GetUniform(x);
    if (!uniform)
        return AddCodeChunk(MCT_Float, CodeChunks(x).TextureDependencyDepth, format, *text);
    auto* const wave = MakeUnary<FMaterialUniformExpressionSine>(uniform);
    wave->bIsCosine = bIsCosine;
    return AddUniformExpression(wave, MCT_Float, format, *text);
}
INT FHLSLMaterialTranslator::Sine(INT x) { return Wave(x, 0, TEXT("sin(%s)")); }
INT FHLSLMaterialTranslator::Cosine(INT x) { return Wave(x, 1, TEXT("cos(%s)")); }
INT FHLSLMaterialTranslator::Floor(INT x) { return Unary<FMaterialUniformExpressionFloor>(x, TEXT("floor(%s)")); }
INT FHLSLMaterialTranslator::Ceil(INT x) { return Unary<FMaterialUniformExpressionCeil>(x, TEXT("ceil(%s)")); }
INT FHLSLMaterialTranslator::Frac(INT x) { return Unary<FMaterialUniformExpressionFrac>(x, TEXT("frac(%s)")); }
INT FHLSLMaterialTranslator::Abs(INT x) { return Unary<FMaterialUniformExpressionAbs>(x, TEXT("abs(%s)")); }

INT FHLSLMaterialTranslator::ReflectionVector() { return AddCodeChunk(MCT_Float3, 0, TEXT("Parameters.TangentReflectionVector")); }
INT FHLSLMaterialTranslator::CameraVector() { return AddCodeChunk(MCT_Float3, 0, TEXT("Parameters.TangentCameraVector")); }
INT FHLSLMaterialTranslator::LightVector() { return AddCodeChunk(MCT_Float3, 0, TEXT("Parameters.TangentLightVector")); }

INT FHLSLMaterialTranslator::ScreenPosition(UBOOL bScreenAlign)
{
    return AddCodeChunk(MCT_Float4, 0, bScreenAlign ? TEXT("ScreenAlignedPosition(Parameters.ScreenPosition)") : TEXT("Parameters.ScreenPosition"));
}

INT FHLSLMaterialTranslator::If(INT a, INT b, INT aGreaterThanB, INT aEqualsB, INT aLessThanB)
{
    if (a == -1 || b == -1 || aGreaterThanB == -1 || aEqualsB == -1 || aLessThanB == -1)
        return -1;
    const EMaterialValueType type =
        GetArithmeticResultType(GetType(aGreaterThanB), GetArithmeticResultType(GetType(aEqualsB), GetType(aLessThanB)));
    const INT greater = ForceCast(aGreaterThanB, type);
    const INT equal = ForceCast(aEqualsB, type);
    const INT less = ForceCast(aLessThanB, type);
    const INT dependency = std::max(GetDependency(a, b), GetDependency(aGreaterThanB, aEqualsB, aLessThanB));
    const FString textA(GetParameterCode(a));
    const FString textB(GetParameterCode(b));
    return AddCodeChunk(type, dependency, TEXT("((%s >= %s) ? (%s > %s ? %s : %s) : %s)"), *textA, *textB, *textA, *textB, GetParameterCode(greater),
        GetParameterCode(equal), GetParameterCode(less));
}

INT FHLSLMaterialTranslator::TextureCoordinate(DWORD index)
{
    Material->NumUserTexCoords = static_cast<INT>(std::max(static_cast<DWORD>(Material->NumUserTexCoords), index + 1));
    return AddCodeChunk(MCT_Float2, 0, TEXT("Parameters.TexCoords[%u].xy"), index);
}

INT FHLSLMaterialTranslator::TextureSample(INT texture, INT coordinate)
{
    if (texture == -1 || coordinate == -1)
        return -1;
    const EMaterialValueType type = CodeChunks(texture).Type;
    const DWORD flags = CodeChunks(texture).Flags;
    FString sample;
    if (type == MCT_Texture2D)
        sample = TEXT("tex2D(%s,%s)");
    else if (type == MCT_TextureCube)
        sample = TEXT("texCUBE(%s,%s)");
    if (flags & 1)
        sample = Printf(TEXT("ExpandCompressedRGBE(%s)"), *sample);
    if (flags & 2)
        sample = Printf(TEXT("ExpandRGBE(%s)"), *sample);
    if (flags & 4)
        sample = Printf(TEXT("GammaCorrect(%s)"), *sample);
    if (type != MCT_Texture2D && type != MCT_TextureCube) {
        Errorf(TEXT("Sampling unknown texture type: %s"), DescribeType(type));
        return -1;
    }
    const FString at = CoerceParameter(coordinate, type == MCT_TextureCube ? MCT_Float3 : MCT_Float2);
    const FString name = CoerceParameter(texture, type);
    return AddCodeChunk(MCT_Float4, CodeChunks(coordinate).TextureDependencyDepth + 1, *sample, *name, *at);
}

static const TCHAR* const ScreenCoordinate = TEXT("float2(ScreenAlignedPosition(Parameters.ScreenPosition).xy)");

INT FHLSLMaterialTranslator::SceneTextureSample(BYTE textureType, INT coordinate)
{
    Material->Field7C = 1;
    if (textureType != 0) {
        Errorf(TEXT("Scene texture type not supported."));
        return -1;
    }
    const FString at = coordinate == -1 ? FString(ScreenCoordinate) : CoerceParameter(coordinate, MCT_Float2);
    return AddCodeChunk(MCT_Float4, GetDependency(coordinate) + 1, TEXT("tex2D(%s,%s)"), TEXT("SceneColorTexture"), *at);
}
INT FHLSLMaterialTranslator::SceneTextureDepth(UBOOL, INT coordinate)
{
    Material->Field80 = 1;
    const FString at = coordinate == -1 ? FString(ScreenCoordinate) : CoerceParameter(coordinate, MCT_Float2);
    return AddCodeChunk(MCT_Float1, GetDependency(coordinate) + 1, TEXT("CalcSceneDepth(%s)"), *at);
}
INT FHLSLMaterialTranslator::PixelDepth(UBOOL) { return AddCodeChunk(MCT_Float1, 0, TEXT("Parameters.ScreenPosition.w")); }
INT FHLSLMaterialTranslator::DestColor()
{
    Material->Field7C = 1;
    return AddCodeChunk(MCT_Float4, 1, TEXT("PreviousLighting(%s)"), TEXT("Parameters.ScreenPosition"));
}
INT FHLSLMaterialTranslator::DestDepth(UBOOL)
{
    Material->Field80 = 1;
    return AddCodeChunk(MCT_Float1, 1, TEXT("PreviousDepth(%s)"), TEXT("Parameters.ScreenPosition"));
}
INT FHLSLMaterialTranslator::DepthBiasedAlpha(INT alpha, INT bias, INT biasScale)
{
    if (alpha == -1 || bias == -1 || biasScale == -1)
        return -1;
    const FString scale = CoerceParameter(biasScale, MCT_Float1);
    const FString offset = CoerceParameter(bias, MCT_Float1);
    const FString value = CoerceParameter(alpha, MCT_Float1);
    return AddCodeChunk(MCT_Float1, std::max(GetDependency(alpha, bias, biasScale), 1), TEXT("DepthBiasedAlpha(Parameters,%s,%s,%s)"), *value, *offset, *scale);
}
INT FHLSLMaterialTranslator::DepthBiasedBlend(INT rgb, INT bias, INT biasScale)
{
    if (rgb == -1 || bias == -1 || biasScale == -1)
        return -1;
    const FString scale = CoerceParameter(biasScale, MCT_Float1);
    const FString offset = CoerceParameter(bias, MCT_Float1);
    const FString value = CoerceParameter(rgb, MCT_Float3);
    return AddCodeChunk(MCT_Float3, std::max(GetDependency(rgb, bias, biasScale), 1), TEXT("DepthBiasedBlend(Parameters,%s,%s,%s)"), *value, *offset, *scale);
}

INT FHLSLMaterialTranslator::Texture(UTexture* texture)
{
    auto* const uniform = new FMaterialUniformExpressionTexture;
    uniform->Value = texture;
    return AddUniformExpression(uniform, static_cast<EMaterialValueType>(texture->GetMaterialType()), TEXT(""));
}
INT FHLSLMaterialTranslator::TextureParameter(FName name, UTexture* defaultTexture)
{
    auto* const uniform = new FMaterialUniformExpressionTextureParameter;
    uniform->ParameterName = name;
    uniform->DefaultValue = defaultTexture;
    return AddUniformExpression(uniform, static_cast<EMaterialValueType>(defaultTexture->GetMaterialType()), TEXT(""));
}
INT FHLSLMaterialTranslator::VertexColor() { return AddCodeChunk(MCT_Float4, 0, TEXT("Parameters.VertexColor")); }

template <class T>
static T* MakeBinary(FMaterialUniformExpression* a, FMaterialUniformExpression* b)
{
    T* const uniform = new T;
    uniform->A = a;
    uniform->B = b;
    return uniform;
}
static FMaterialUniformExpression* MakeFolded(FMaterialUniformExpression* a, FMaterialUniformExpression* b, BYTE op)
{
    auto* const uniform = MakeBinary<FMaterialUniformExpressionFoldedMath>(a, b);
    uniform->Op = op;
    return uniform;
}

INT FHLSLMaterialTranslator::Arithmetic(INT a, INT b, BYTE op, const TCHAR* format)
{
    if (a == -1 || b == -1)
        return -1;
    const FString textB(GetParameterCode(b));
    const FString textA(GetParameterCode(a));
    const EMaterialValueType type = GetArithmeticResultType(GetType(a), GetType(b));
    if (GetUniform(a) && GetUniform(b))
        return AddUniformExpression(MakeFolded(GetUniform(a), GetUniform(b), op), type, format, *textA, *textB);
    return AddCodeChunk(type, GetDependency(a, b), format, *textA, *textB);
}
INT FHLSLMaterialTranslator::Add(INT a, INT b) { return Arithmetic(a, b, FMO_Add, TEXT("(%s + %s)")); }
INT FHLSLMaterialTranslator::Sub(INT a, INT b) { return Arithmetic(a, b, FMO_Sub, TEXT("(%s - %s)")); }
INT FHLSLMaterialTranslator::Mul(INT a, INT b) { return Arithmetic(a, b, FMO_Mul, TEXT("(%s * %s)")); }
INT FHLSLMaterialTranslator::Div(INT a, INT b) { return Arithmetic(a, b, FMO_Div, TEXT("(%s / %s)")); }

INT FHLSLMaterialTranslator::Dot(INT a, INT b)
{
    if (a == -1 || b == -1)
        return -1;
    const TCHAR* const format = TEXT("dot(%s,%s)");
    if (GetUniform(a) && GetUniform(b)) {
        const FString textB(GetParameterCode(b));
        const FString textA(GetParameterCode(a));
        return AddUniformExpression(MakeFolded(GetUniform(a), GetUniform(b), FMO_Dot), MCT_Float, format, *textA, *textB);
    }
    const FString textB = CoerceParameter(b, GetType(a));
    return AddCodeChunk(MCT_Float, GetDependency(a, b), format, GetParameterCode(a), *textB);
}
INT FHLSLMaterialTranslator::Cross(INT a, INT b)
{
    if (a == -1 || b == -1)
        return -1;
    const FString textB = CoerceParameter(b, MCT_Float3);
    const FString textA = CoerceParameter(a, MCT_Float3);
    return AddCodeChunk(MCT_Float3, GetDependency(a, b), TEXT("cross(%s,%s)"), *textA, *textB);
}
INT FHLSLMaterialTranslator::Power(INT base, INT exponent)
{
    if (base == -1 || exponent == -1)
        return -1;
    const FString power = CoerceParameter(exponent, MCT_Float);
    return AddCodeChunk(GetType(base), GetDependency(base, exponent), TEXT("pow(%s,%s)"), GetParameterCode(base), *power);
}
INT FHLSLMaterialTranslator::SquareRoot(INT x)
{
    if (x == -1)
        return -1;
    const FString text = CoerceParameter(x, MCT_Float1);
    if (FMaterialUniformExpression* const uniform = GetUniform(x))
        return AddUniformExpression(MakeUnary<FMaterialUniformExpressionSquareRoot>(uniform), MCT_Float, TEXT("sqrt(%s)"), *text);
    return AddCodeChunk(MCT_Float, CodeChunks(x).TextureDependencyDepth, TEXT("sqrt(%s)"), *text);
}
INT FHLSLMaterialTranslator::Lerp(INT x, INT y, INT alpha)
{
    if (x == -1 || y == -1 || alpha == -1)
        return -1;
    const EMaterialValueType type = GetArithmeticResultType(GetType(x), GetType(y));
    const FString textAlpha = CoerceParameter(alpha, MCT_Float1);
    const FString textY = CoerceParameter(y, type);
    const FString textX = CoerceParameter(x, type);
    return AddCodeChunk(type, GetDependency(x, y, alpha), TEXT("lerp(%s,%s,%s)"), *textX, *textY, *textAlpha);
}

template <class T>
INT FHLSLMaterialTranslator::Limit(INT a, INT b, const TCHAR* format)
{
    if (a == -1 || b == -1)
        return -1;
    const EMaterialValueType type = GetType(a);
    const FString textB = CoerceParameter(b, type);
    const FString textA(GetParameterCode(a));
    if (GetUniform(a) && GetUniform(b))
        return AddUniformExpression(MakeBinary<T>(GetUniform(a), GetUniform(b)), type, format, *textA, *textB);
    return AddCodeChunk(type, GetDependency(a, b), format, *textA, *textB);
}
INT FHLSLMaterialTranslator::Min(INT a, INT b) { return Limit<FMaterialUniformExpressionMin>(a, b, TEXT("min(%s,%s)")); }
INT FHLSLMaterialTranslator::Max(INT a, INT b) { return Limit<FMaterialUniformExpressionMax>(a, b, TEXT("max(%s,%s)")); }
INT FHLSLMaterialTranslator::Clamp(INT x, INT min, INT max)
{
    if (x == -1 || min == -1 || max == -1)
        return -1;
    const EMaterialValueType type = GetType(x);
    const FString textMax = CoerceParameter(max, type);
    const FString textMin = CoerceParameter(min, type);
    const FString textX(GetParameterCode(x));
    const TCHAR* const format = TEXT("clamp(%s,%s,%s)");
    if (GetUniform(x) && GetUniform(min) && GetUniform(max)) {
        auto* const uniform = new FMaterialUniformExpressionClamp;
        uniform->Input = GetUniform(x);
        uniform->Min = GetUniform(min);
        uniform->Max = GetUniform(max);
        return AddUniformExpression(uniform, type, format, *textX, *textMin, *textMax);
    }
    return AddCodeChunk(type, GetDependency(x, min, max), format, *textX, *textMin, *textMax);
}

static EMaterialValueType GetVectorType(INT count)
{
    switch (count) {
    case 1:
        return MCT_Float;
    case 2:
        return MCT_Float2;
    case 3:
        return MCT_Float3;
    case 4:
        return MCT_Float4;
    default:
        return MCT_Unknown;
    }
}

INT FHLSLMaterialTranslator::ComponentMask(INT vector, UBOOL r, UBOOL g, UBOOL b, UBOOL a)
{
    if (vector == -1)
        return -1;
    const DWORD type = GetType(vector);
    const DWORD size = type & MCT_Float;
    if ((a && size < MCT_Float4) || (b && size < MCT_Float3) || (g && size < MCT_Float2) || (r && size < MCT_Float1))
        Errorf(TEXT("Not enough components in (%s: %s) for component mask %u%u%u%u"), GetParameterCode(vector), DescribeType(type), r, g, b, a);
    const EMaterialValueType result = GetVectorType((r != 0) + (g != 0) + (b != 0) + (a != 0));
    if (result == MCT_Unknown) {
        Errorf(TEXT("Couldn't determine result type of component mask %u%u%u%u"), r, g, b, a);
        return -1;
    }
    return AddCodeChunk(result, CodeChunks(vector).TextureDependencyDepth, TEXT("%s.%s%s%s%s"), GetParameterCode(vector), r ? TEXT("r") : TEXT(""),
        g ? TEXT("g") : TEXT(""), b ? TEXT("b") : TEXT(""), a ? TEXT("a") : TEXT(""));
}

INT FHLSLMaterialTranslator::AppendVector(INT a, INT b)
{
    if (a == -1 || b == -1)
        return -1;
    const INT countA = GetNumComponents(GetType(a));
    const INT count = countA + GetNumComponents(GetType(b));
    const EMaterialValueType type = GetVectorType(count);
    const FString textB(GetParameterCode(b));
    const FString textA(GetParameterCode(a));
    const TCHAR* const format = TEXT("float%u(%s,%s)");
    if (GetUniform(a) && GetUniform(b)) {
        auto* const uniform = MakeBinary<FMaterialUniformExpressionAppendVector>(GetUniform(a), GetUniform(b));
        uniform->NumComponentsA = countA;
        return AddUniformExpression(uniform, type, format, count, *textA, *textB);
    }
    return AddCodeChunk(type, GetDependency(a, b), format, count, *textA, *textB);
}

INT FHLSLMaterialTranslator::TransformVector(BYTE transformType, INT vector)
{
    if (vector == -1)
        return -1;
    if (GetNumComponents(GetType(vector)) < 3)
        return Errorf(TEXT("input must be a vector (%s: %s)"), GetParameterCode(vector), DescribeType(GetType(vector)));
    const TCHAR* format = TEXT("");
    if (transformType == 0) {
        Material->Field78 |= 1;
        format = TEXT("MulMatrix(LocalToWorldMatrix, mul(Parameters.TangentBasisInverse,%s))");
    } else if (transformType == 1) {
        Material->Field78 |= 2;
        format = TEXT("MulMatrix(WorldToViewMatrix,MulMatrix(LocalToWorldMatrix,mul(Parameters.TangentBasisInverse,%s)))");
    } else if (transformType == 2) {
        Material->Field78 |= 2;
        format = TEXT("MulMatrix(Parameters.TangentBasisInverse,%s)");
    }
    const FString text = CoerceParameter(vector, MCT_Float3);
    return AddCodeChunk(MCT_Float3, CodeChunks(vector).TextureDependencyDepth, format, *text);
}

// 82535a28: empty when there is no such file
static FString LoadShaderSource(const TCHAR* name)
{
    FString path = FString(GBaseDir) + TEXT("\\Engine\\Shaders") + TEXT("\\") + name;
    if (ExtensionOf(path) != TEXT("usf"))
        path += TEXT(".usf");
    FString text;
    if (FArchive* const reader = GFileManager->CreateFileReader(*path, 0, GNull))
        appLoadFileToString(text, reader);
    return text;
}

// 82504678: the console has no shader compiler, so a material whose shaders are not in the cache fails
UBOOL FMaterial::Compile(DWORD, TRefCountPtr<FMaterialShaderMap>& shaderMap, UBOOL)
{
    FHLSLMaterialTranslator translator(this);
    const auto compile = [&](EMaterialProperty property, EMaterialValueType type) {
        return translator.ForceCast(CompileProperty(property, &translator), type);
    };
    const INT normal = compile(MP_Normal, MCT_Float3);
    const INT emissive = compile(MP_EmissiveColor, MCT_Float3);
    const INT diffuse = compile(MP_DiffuseColor, MCT_Float3);
    const INT specular = compile(MP_SpecularColor, MCT_Float3);
    const INT specularPower = compile(MP_SpecularPower, MCT_Float1);
    const INT opacity = compile(MP_Opacity, MCT_Float1);
    const INT mask = compile(MP_OpacityMask, MCT_Float1);
    const INT distortion = compile(MP_Distortion, MCT_Float2);
    const INT twoSided = compile(MP_TwoSidedLightingMask, MCT_Float3);
    const INT customLighting = compile(MP_CustomLighting, MCT_Float3);
    UBOOL bSuccess = translator.Succeeded();

    FString uniforms;
    for (INT i = 0; i < UniformVectorExpressions.Num(); i++)
        uniforms += *Printf(TEXT("float4 UniformVector_%i;\r\n"), i);
    for (INT i = 0; i < UniformScalarExpressions.Num(); i++)
        uniforms += *Printf(TEXT("float UniformScalar_%i;\r\n"), i);
    for (INT i = 0; i < Uniform2DTextureExpressions.Num(); i++)
        uniforms += *Printf(TEXT("sampler2D Texture2D_%i;\r\n"), i);
    for (INT i = 0; i < UniformCubeTextureExpressions.Num(); i++)
        uniforms += *Printf(TEXT("samplerCUBE TextureCube_%i;\r\n"), i);
    const FString clipValue = Printf(TEXT("%.5f"), GetOpacityMaskClipValue());
    // nothing reads the finished text here
    const FString source = Printf(*LoadShaderSource(TEXT("MaterialTemplate")), NumUserTexCoords, *uniforms, translator.GetDefinition(normal),
        translator.GetDefinition(emissive), translator.GetDefinition(diffuse), translator.GetDefinition(specular), translator.GetDefinition(specularPower),
        translator.GetDefinition(opacity), translator.GetDefinition(mask), *clipValue, translator.GetDefinition(distortion),
        translator.GetDefinition(twoSided), translator.GetDefinition(customLighting));

    if (bSuccess) {
        shaderMap = FMaterialShaderMap::FindId(Id, 2);
        if (!shaderMap)
            shaderMap = new FMaterialShaderMap;
        if (shaderMap->IsComplete(this))
            shaderMap->BeginInit();
        else {
            shaderMap = nullptr;
            bSuccess = 0;
        }
        bValuesAreValid = 1;
    }
    return bSuccess;
}
