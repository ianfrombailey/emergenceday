// the parts every material expression has: outputs, box size, errors and the inputs that go away.
#include "UnMaterialCompiler.h"

#include <algorithm>

// 824b4c20
void UMaterialExpression::GetOutputs(TArray<FExpressionOutput>& outputs) const
{
    outputs.AddItem(FExpressionOutput(0));
}

// 824b4c98
INT UMaterialExpression::GetHeight() const
{
    TArray<FExpressionOutput> outputs;
    GetOutputs(outputs);
    return std::max(outputs.Num() * 21 + 18, 130);
}

// 824b4d58
INT UMaterialExpression::CompilerError(FMaterialCompiler* compiler, const TCHAR* message)
{
    const FString name = Desc.Len() > 0 ? Desc : GetCaption();
    return compiler->Errorf(TEXT("%s> %s"), *name, message);
}

namespace {
// the whole color, then each channel alone
void AddColorOutputs(TArray<FExpressionOutput>& outputs)
{
    outputs.AddItem(FExpressionOutput(1, 1, 1, 1, 0));
    outputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));
    outputs.AddItem(FExpressionOutput(1, 0, 1, 0, 0));
    outputs.AddItem(FExpressionOutput(1, 0, 0, 1, 0));
}
}

// 824b7600
void UMaterialExpressionDepthBiasBlend::GetOutputs(TArray<FExpressionOutput>& outputs) const
{
    AddColorOutputs(outputs);
}

// 824b89e0
#define COLOR_AND_ALPHA_OUTPUTS(Class)                                         \
    void Class::GetOutputs(TArray<FExpressionOutput>& outputs) const           \
    {                                                                          \
        AddColorOutputs(outputs);                                              \
        outputs.AddItem(FExpressionOutput(1, 0, 0, 0, 1));                     \
    }
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionDepthBiasedBlend)
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionDestColor)
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionMeshEmitterVertexColor)
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionSceneTexture)
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionTextureSample)
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionVectorParameter)
COLOR_AND_ALPHA_OUTPUTS(UMaterialExpressionVertexColor)

// 824b8c10
#define DEPTH_OUTPUT(Class)                                                    \
    void Class::GetOutputs(TArray<FExpressionOutput>& outputs) const           \
    {                                                                          \
        outputs.AddItem(FExpressionOutput(1, 1, 0, 0, 0));                     \
    }
DEPTH_OUTPUT(UMaterialExpressionDestDepth)
DEPTH_OUTPUT(UMaterialExpressionPixelDepth)
DEPTH_OUTPUT(UMaterialExpressionSceneDepth)

// 824b8db0
FString UMaterialExpressionCompound::GetCaption() const
{
    return Caption.Len() > 0 ? *Caption : TEXT("Compound Expression");
}

// 824b8e28
void UMaterialExpressionCompound::RemoveReference(UMaterialExpression* expression)
{
    for (INT i = 0; i < MaterialExpressions.Num(); i++)
        if (MaterialExpressions(i) == expression)
            MaterialExpressions.Remove(i--);
}

namespace {
template <class... Inputs>
void RemoveFrom(UMaterialExpression* expression, Inputs&... inputs)
{
    ((inputs.Expression == expression ? void(inputs.Expression = nullptr) : void()), ...);
}
}

#define REMOVE_REFERENCE(Class, ...)                                           \
    void Class::RemoveReference(UMaterialExpression* expression) { RemoveFrom(expression, __VA_ARGS__); }

// 824b6400
REMOVE_REFERENCE(UMaterialExpressionAbs, Input)
REMOVE_REFERENCE(UMaterialExpressionCeil, Input)
REMOVE_REFERENCE(UMaterialExpressionComponentMask, Input)
REMOVE_REFERENCE(UMaterialExpressionCosine, Input)
REMOVE_REFERENCE(UMaterialExpressionFloor, Input)
REMOVE_REFERENCE(UMaterialExpressionFrac, Input)
REMOVE_REFERENCE(UMaterialExpressionNormalize, VectorInput)
REMOVE_REFERENCE(UMaterialExpressionOneMinus, Input)
REMOVE_REFERENCE(UMaterialExpressionSceneDepth, Coordinates)
REMOVE_REFERENCE(UMaterialExpressionSceneTexture, Coordinates)
REMOVE_REFERENCE(UMaterialExpressionSine, Input)
REMOVE_REFERENCE(UMaterialExpressionSquareRoot, Input)
REMOVE_REFERENCE(UMaterialExpressionTransform, Input)
// 824b4ff8
REMOVE_REFERENCE(UMaterialExpressionFresnel, Normal)
REMOVE_REFERENCE(UMaterialExpressionTextureSample, Coordinates)
// 824b5048
REMOVE_REFERENCE(UMaterialExpressionAdd, A, B)
REMOVE_REFERENCE(UMaterialExpressionAppendVector, A, B)
REMOVE_REFERENCE(UMaterialExpressionCrossProduct, A, B)
REMOVE_REFERENCE(UMaterialExpressionDesaturation, Input, Percent)
REMOVE_REFERENCE(UMaterialExpressionDivide, A, B)
REMOVE_REFERENCE(UMaterialExpressionDotProduct, A, B)
REMOVE_REFERENCE(UMaterialExpressionMultiply, A, B)
REMOVE_REFERENCE(UMaterialExpressionPanner, Coordinate, Time)
REMOVE_REFERENCE(UMaterialExpressionPower, Base, Exponent)
REMOVE_REFERENCE(UMaterialExpressionRotator, Coordinate, Time)
REMOVE_REFERENCE(UMaterialExpressionSubtract, A, B)
// 824b5dc0
REMOVE_REFERENCE(UMaterialExpressionClamp, Input, Min, Max)
REMOVE_REFERENCE(UMaterialExpressionLinearInterpolate, A, B, Alpha)

REMOVE_REFERENCE(UMaterialExpressionBumpOffset, Height, Coordinate)          // 824b6ef0
REMOVE_REFERENCE(UMaterialExpressionDepthBiasBlend, Coordinates, Bias)       // 824b7778
REMOVE_REFERENCE(UMaterialExpressionDepthBiasedAlpha, Bias, Alpha)           // 824b7908
REMOVE_REFERENCE(UMaterialExpressionDepthBiasedBlend, Bias, Alpha, RGB)      // 824b7af0
REMOVE_REFERENCE(UMaterialExpressionIf, A, B, AGreaterThanB, AEqualsB, ALessThanB) // 824b8790

// 824b4bc0: the material is compiled again
void UMaterialExpression::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    Outer->PreEditChange(nullptr);
    Outer->PostEditChange(nullptr);
}
// 824b5378
void UMaterialExpressionTextureSampleParameter2D::SetDefaultTexture()
{
    Texture = static_cast<UTexture*>(StaticFindObject(UTexture2D::StaticClass(), nullptr, TEXT("EngineResources.DefaultTexture")));
}
// 824b5540
void UMaterialExpressionTextureSampleParameterCube::SetDefaultTexture()
{
    Texture = static_cast<UTexture*>(StaticFindObject(UTextureCube::StaticClass(), nullptr, TEXT("EngineResources.DefaultTextureCube")));
}
