// turns the expressions of a material into shader code. each method adds one piece of code and gives
// its number, or -1 after an error.
#pragma once

#include "EngineClasses.h"

enum EMaterialValueType {
    MCT_Float1 = 1,
    MCT_Float2 = 2,
    MCT_Float3 = 4,
    MCT_Float4 = 8,
    MCT_Float = MCT_Float1 | MCT_Float2 | MCT_Float3 | MCT_Float4, // any number of components, one value for all
    MCT_Texture2D = 0x10,
    MCT_TextureCube = 0x20,
    MCT_Unknown = 0x40,
};

// what a material is asked for, one piece of code each
enum EMaterialProperty {
    MP_EmissiveColor,
    MP_Opacity,
    MP_OpacityMask,
    MP_Distortion,
    MP_TwoSidedLightingMask, // the color times the mask
    MP_DiffuseColor,
    MP_SpecularColor,
    MP_SpecularPower,
    MP_Normal,
    MP_CustomLighting,
};

class FMaterialCompiler {
public:
    virtual INT Error(const TCHAR* text) = 0; // 0x00
    virtual INT CallExpression(UMaterialExpression* expression, FMaterialCompiler* compiler) = 0; // 0x04
    virtual EMaterialValueType GetType(INT code) = 0; // 0x08
    virtual INT ForceCast(INT code, EMaterialValueType type) = 0; // 0x0c
    virtual INT VectorParameter(FName name, const FLinearColor& defaultValue) = 0; // 0x10
    virtual INT ScalarParameter(FName name, FLOAT defaultValue) = 0; // 0x14
    virtual INT Constant(FLOAT x) = 0; // 0x18
    virtual INT Constant2(FLOAT x, FLOAT y) = 0; // 0x1c
    virtual INT Constant3(FLOAT x, FLOAT y, FLOAT z) = 0; // 0x20
    virtual INT Constant4(FLOAT x, FLOAT y, FLOAT z, FLOAT w) = 0; // 0x24
    virtual INT GameTime() = 0; // 0x28
    virtual INT RealTime() = 0; // 0x2c
    virtual INT PeriodicHint(INT code) = 0; // 0x30
    virtual INT Sine(INT x) = 0; // 0x34
    virtual INT Cosine(INT x) = 0; // 0x38
    virtual INT Floor(INT x) = 0; // 0x3c
    virtual INT Ceil(INT x) = 0; // 0x40
    virtual INT Frac(INT x) = 0; // 0x44
    virtual INT Abs(INT x) = 0; // 0x48
    virtual INT ReflectionVector() = 0; // 0x4c
    virtual INT CameraVector() = 0; // 0x50
    virtual INT LightVector() = 0; // 0x54
    virtual INT ScreenPosition(UBOOL bScreenAlign) = 0; // 0x58
    virtual INT If(INT a, INT b, INT aGreaterThanB, INT aEqualsB, INT aLessThanB) = 0; // 0x5c
    virtual INT TextureCoordinate(DWORD index) = 0; // 0x60
    virtual INT TextureSample(INT texture, INT coordinate) = 0; // 0x64
    virtual INT Texture(UTexture* texture) = 0; // 0x68
    virtual INT TextureParameter(FName name, UTexture* defaultTexture) = 0; // 0x6c
    virtual INT SceneTextureSample(BYTE textureType, INT coordinate) = 0; // 0x70
    virtual INT SceneTextureDepth(UBOOL bNormalize, INT coordinate) = 0; // 0x74
    virtual INT PixelDepth(UBOOL bNormalize) = 0; // 0x78
    virtual INT DestColor() = 0; // 0x7c
    virtual INT DestDepth(UBOOL bNormalize) = 0; // 0x80
    virtual INT DepthBiasedAlpha(INT alpha, INT bias, INT biasScale) = 0; // 0x84
    virtual INT DepthBiasedBlend(INT rgb, INT bias, INT biasScale) = 0; // 0x88
    virtual INT VertexColor() = 0; // 0x8c
    virtual INT Add(INT a, INT b) = 0; // 0x90
    virtual INT Sub(INT a, INT b) = 0; // 0x94
    virtual INT Mul(INT a, INT b) = 0; // 0x98
    virtual INT Div(INT a, INT b) = 0; // 0x9c
    virtual INT Dot(INT a, INT b) = 0; // 0xa0
    virtual INT Cross(INT a, INT b) = 0; // 0xa4
    virtual INT Power(INT base, INT exponent) = 0; // 0xa8
    virtual INT SquareRoot(INT x) = 0; // 0xac
    virtual INT Lerp(INT x, INT y, INT alpha) = 0; // 0xb0
    virtual INT Min(INT a, INT b) = 0; // 0xb4
    virtual INT Max(INT a, INT b) = 0; // 0xb8
    virtual INT Clamp(INT x, INT min, INT max) = 0; // 0xbc
    virtual INT ComponentMask(INT vector, UBOOL r, UBOOL g, UBOOL b, UBOOL a) = 0; // 0xc0
    virtual INT AppendVector(INT a, INT b) = 0; // 0xc4
    virtual INT TransformVector(BYTE transformType, INT vector) = 0; // 0xc8

    // 82502120
    template <class... Args>
    INT Errorf(const TCHAR* format, Args... args) { return Error(*Printf(format, args...)); }

protected:
    ~FMaterialCompiler() = default;
};

// gives every call to another compiler. a child changes the ones it cares about.
class FProxyMaterialCompiler : public FMaterialCompiler {
public:
    explicit FProxyMaterialCompiler(FMaterialCompiler* compiler) : Compiler(compiler) {}

    INT Error(const TCHAR* text) override { return Compiler->Error(text); } // 825b0bc8
    INT CallExpression(UMaterialExpression* expression, FMaterialCompiler* compiler) override { return Compiler->CallExpression(expression, compiler); } // 825b0bb0
    EMaterialValueType GetType(INT code) override { return Compiler->GetType(code); } // 825b0b98
    INT ForceCast(INT code, EMaterialValueType type) override { return Compiler->ForceCast(code, type); } // 825b0b80
    INT VectorParameter(FName name, const FLinearColor& defaultValue) override { return Compiler->VectorParameter(name, defaultValue); } // 825b0b68
    INT ScalarParameter(FName name, FLOAT defaultValue) override { return Compiler->ScalarParameter(name, defaultValue); } // 825b0b50
    INT Constant(FLOAT x) override { return Compiler->Constant(x); } // 825b0b38
    INT Constant2(FLOAT x, FLOAT y) override { return Compiler->Constant2(x, y); } // 825b0b20
    INT Constant3(FLOAT x, FLOAT y, FLOAT z) override { return Compiler->Constant3(x, y, z); } // 825b0b08
    INT Constant4(FLOAT x, FLOAT y, FLOAT z, FLOAT w) override { return Compiler->Constant4(x, y, z, w); } // 825b0af0
    INT GameTime() override { return Compiler->GameTime(); } // 825b0ad8
    INT RealTime() override { return Compiler->RealTime(); } // 825b0ac0
    INT PeriodicHint(INT code) override { return Compiler->PeriodicHint(code); } // 825b0aa8
    INT Sine(INT x) override { return Compiler->Sine(x); } // 825b0a90
    INT Cosine(INT x) override { return Compiler->Cosine(x); } // 825b0a78
    INT Floor(INT x) override { return Compiler->Floor(x); } // 825b0a60
    INT Ceil(INT x) override { return Compiler->Ceil(x); } // 825b0a48
    INT Frac(INT x) override { return Compiler->Frac(x); } // 825b0a30
    INT Abs(INT x) override { return Compiler->Abs(x); } // 825b0a18
    INT ReflectionVector() override { return Compiler->ReflectionVector(); } // 825b0a00
    INT CameraVector() override { return Compiler->CameraVector(); } // 825b09e8
    INT LightVector() override { return Compiler->LightVector(); } // 825b09d0
    INT ScreenPosition(UBOOL bScreenAlign) override { return Compiler->ScreenPosition(bScreenAlign); } // 825b09b8
    INT If(INT a, INT b, INT aGreaterThanB, INT aEqualsB, INT aLessThanB) override { return Compiler->If(a, b, aGreaterThanB, aEqualsB, aLessThanB); } // 825b09a0
    INT TextureCoordinate(DWORD index) override { return Compiler->TextureCoordinate(index); }
    INT TextureSample(INT texture, INT coordinate) override { return Compiler->TextureSample(texture, coordinate); } // 825b0988
    INT Texture(UTexture* texture) override { return Compiler->Texture(texture); } // 825b0970
    INT TextureParameter(FName name, UTexture* defaultTexture) override { return Compiler->TextureParameter(name, defaultTexture); } // 825b0958
    INT SceneTextureSample(BYTE textureType, INT coordinate) override { return Compiler->SceneTextureSample(textureType, coordinate); } // 825b0940
    INT SceneTextureDepth(UBOOL bNormalize, INT coordinate) override { return Compiler->SceneTextureDepth(bNormalize, coordinate); } // 825b0928
    INT PixelDepth(UBOOL bNormalize) override { return Compiler->PixelDepth(bNormalize); } // 825b0910
    INT DestColor() override { return Compiler->DestColor(); } // 825b08f8
    INT DestDepth(UBOOL bNormalize) override { return Compiler->DestDepth(bNormalize); } // 825b08e0
    INT DepthBiasedAlpha(INT alpha, INT bias, INT biasScale) override { return Compiler->DepthBiasedAlpha(alpha, bias, biasScale); } // 825b08c8
    INT DepthBiasedBlend(INT rgb, INT bias, INT biasScale) override { return Compiler->DepthBiasedBlend(rgb, bias, biasScale); } // 825b08b0
    INT VertexColor() override { return Compiler->VertexColor(); } // 825b0898
    INT Add(INT a, INT b) override { return Compiler->Add(a, b); } // 825b0880
    INT Sub(INT a, INT b) override { return Compiler->Sub(a, b); } // 825b0868
    INT Mul(INT a, INT b) override { return Compiler->Mul(a, b); } // 825b0850
    INT Div(INT a, INT b) override { return Compiler->Div(a, b); } // 825b0838
    INT Dot(INT a, INT b) override { return Compiler->Dot(a, b); } // 825b0820
    INT Cross(INT a, INT b) override { return Compiler->Cross(a, b); } // 825b0808
    INT Power(INT base, INT exponent) override { return Compiler->Power(base, exponent); } // 825b07f0
    INT SquareRoot(INT x) override { return Compiler->SquareRoot(x); } // 825b07d8
    INT Lerp(INT x, INT y, INT alpha) override { return Compiler->Lerp(x, y, alpha); } // 825b07c0
    INT Min(INT a, INT b) override { return Compiler->Min(a, b); } // 825b07a8
    INT Max(INT a, INT b) override { return Compiler->Max(a, b); } // 825b0790
    INT Clamp(INT x, INT min, INT max) override { return Compiler->Clamp(x, min, max); } // 825b0778
    INT ComponentMask(INT vector, UBOOL r, UBOOL g, UBOOL b, UBOOL a) override { return Compiler->ComponentMask(vector, r, g, b, a); } // 825b0760
    INT AppendVector(INT a, INT b) override { return Compiler->AppendVector(a, b); } // 825b0748
    INT TransformVector(BYTE transformType, INT vector) override { return Compiler->TransformVector(transformType, vector); } // 825b0730

protected:
    ~FProxyMaterialCompiler() = default;
    FMaterialCompiler* Compiler; // 0x04
};

struct FExpressionOutput {
    FString Name;
    INT Mask;  // 0x0c, the four below are used
    INT MaskR; // 0x10
    INT MaskG;
    INT MaskB;
    INT MaskA;

    FExpressionOutput(INT mask, INT r = 0, INT g = 0, INT b = 0, INT a = 0) : Mask(mask), MaskR(r), MaskG(g), MaskB(b), MaskA(a) {}
};

// 825021a0: FExpressionInput and FMaterialInput have the same members
template <class Input>
INT CompileInput(const Input& input, FMaterialCompiler* compiler)
{
    if (!input.Expression)
        return -1;
    const INT code = compiler->CallExpression(input.Expression, compiler);
    if (!input.Mask || code == -1)
        return code;
    return compiler->ComponentMask(code, input.MaskR, input.MaskG, input.MaskB, input.MaskA);
}
