// the material expressions that ask for something of the pixel, the vertex or the scene behind it.
#include "UnMaterialCompiler.h"

INT UMaterialExpressionCameraVector::Compile(FMaterialCompiler* compiler) { return compiler->CameraVector(); }         // 824b6480
INT UMaterialExpressionReflectionVector::Compile(FMaterialCompiler* compiler) { return compiler->ReflectionVector(); } // 824b64d0
INT UMaterialExpressionLightVector::Compile(FMaterialCompiler* compiler) { return compiler->LightVector(); }           // 824b8308
INT UMaterialExpressionVertexColor::Compile(FMaterialCompiler* compiler) { return compiler->VertexColor(); }           // 824b7cf0
INT UMaterialExpressionScreenPosition::Compile(FMaterialCompiler* compiler) { return compiler->ScreenPosition(ScreenAlign); } // 824b8358
INT UMaterialExpressionPixelDepth::Compile(FMaterialCompiler* compiler) { return compiler->PixelDepth(bNormalize); }   // 824b8468
INT UMaterialExpressionDestColor::Compile(FMaterialCompiler* compiler) { return compiler->DestColor(); }               // 824b5a50
INT UMaterialExpressionDestDepth::Compile(FMaterialCompiler* compiler) { return compiler->DestDepth(bNormalize); }     // 824b5aa0

// 824b58d8
INT UMaterialExpressionMeshEmitterVertexColor::Compile(FMaterialCompiler* compiler)
{
    return compiler->VectorParameter(FName(TEXT("MeshEmitterVertexColor")), FLinearColor{1.f, 1.f, 1.f, 1.f});
}

// 824b8970: without coordinates it reads at the pixel itself
INT UMaterialExpressionSceneTexture::Compile(FMaterialCompiler* compiler)
{
    return compiler->SceneTextureSample(SceneTextureType, CompileInput(Coordinates, compiler));
}

// 824b8ba0
INT UMaterialExpressionSceneDepth::Compile(FMaterialCompiler* compiler)
{
    return compiler->SceneTextureDepth(bNormalize, CompileInput(Coordinates, compiler));
}

// 824b77b0
INT UMaterialExpressionDepthBiasedAlpha::Compile(FMaterialCompiler* compiler)
{
    INT alpha = Alpha.Expression ? CompileInput(Alpha, compiler) : compiler->Constant(1.f);
    const INT bias = Bias.Expression ? CompileInput(Bias, compiler) : compiler->Constant(0.5f);
    const INT scale = compiler->Constant(BiasScale);
    if (!(compiler->GetType(alpha) & MCT_Float1))
        alpha = compiler->ComponentMask(alpha, 1, 0, 0, 0);
    return compiler->DepthBiasedAlpha(alpha, bias, scale);
}

// 824b7930
INT UMaterialExpressionDepthBiasedBlend::Compile(FMaterialCompiler* compiler)
{
    INT color = RGB.Expression ? CompileInput(RGB, compiler) : compiler->Constant3(0.f, 0.f, 0.f);
    const INT alpha = Alpha.Expression ? CompileInput(Alpha, compiler) : compiler->Constant(1.f);
    const INT bias = CompileInput(Bias, compiler);
    const INT scale = compiler->Constant(BiasScale);
    if (!(compiler->GetType(alpha) & MCT_Float1))
        return compiler->Errorf(TEXT("Alpha input must be float1"));
    if (compiler->GetType(color) == MCT_Float4)
        color = compiler->ComponentMask(color, 1, 1, 1, 0);
    const INT blended = compiler->DepthBiasedBlend(color, bias, scale);
    return compiler->AppendVector(blended, alpha);
}

// 824b8ea0
INT UMaterialExpressionFresnel::Compile(FMaterialCompiler* compiler)
{
    const INT normal = Normal.Expression ? CompileInput(Normal, compiler) : compiler->Constant3(0.f, 0.f, 1.f);
    const INT camera = compiler->CameraVector();
    const INT facing = compiler->Dot(normal, camera);
    const INT zero = compiler->Constant(0.f);
    const INT clamped = compiler->Max(zero, facing);
    const INT one = compiler->Constant(1.f);
    const INT edge = compiler->Sub(one, clamped);
    const INT exponent = compiler->Constant(Exponent);
    return compiler->Power(edge, exponent);
}
