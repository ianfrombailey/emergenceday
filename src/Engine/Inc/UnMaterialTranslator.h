// writes the shader code of a material from its expressions.
#pragma once

#include "UnMap.h"
#include "UnMaterial.h"
#include "UnMaterialCompiler.h"

// vtable 821253b0, 0x38 bytes
class FHLSLMaterialTranslator final : public FMaterialCompiler {
public:
    explicit FHLSLMaterialTranslator(FMaterial* material); // 82505580

    UBOOL Succeeded() const { return bSuccess; }
    // the code with that number, "0" when there is none
    const TCHAR* GetDefinition(INT code) const;

    INT Error(const TCHAR* text) override;                                                         // 82506168
    INT CallExpression(UMaterialExpression* expression, FMaterialCompiler* compiler) override;     // 825061d8
    EMaterialValueType GetType(INT code) override;                                                 // 825063a0
    INT ForceCast(INT code, EMaterialValueType type) override;                                     // 825063c8
    INT VectorParameter(FName name, const FLinearColor& defaultValue) override;                    // 825065e8
    INT ScalarParameter(FName name, FLOAT defaultValue) override;                                  // 82506680
    INT Constant(FLOAT x) override;                                                                // 82506710
    INT Constant2(FLOAT x, FLOAT y) override;                                                      // 825067e8
    INT Constant3(FLOAT x, FLOAT y, FLOAT z) override;                                             // 825068d8
    INT Constant4(FLOAT x, FLOAT y, FLOAT z, FLOAT w) override;                                    // 825069e0
    INT GameTime() override;                                                                       // 82506ae8
    INT RealTime() override;                                                                       // 82506b58
    INT PeriodicHint(INT code) override;                                                           // 82506bc8
    INT Sine(INT x) override;                                                                      // 82506ca0
    INT Cosine(INT x) override;                                                                    // 82506de0
    INT Floor(INT x) override;                                                                     // 82506f28
    INT Ceil(INT x) override;                                                                      // 82507028
    INT Frac(INT x) override;                                                                      // 82507128
    INT Abs(INT x) override;                                                                       // 82507228
    INT ReflectionVector() override;                                                               // 82507320
    INT CameraVector() override;                                                                   // 82507358
    INT LightVector() override;                                                                    // 82507390
    INT ScreenPosition(UBOOL bScreenAlign) override;                                               // 825073c8
    INT If(INT a, INT b, INT aGreaterThanB, INT aEqualsB, INT aLessThanB) override;                // 82507420
    INT TextureCoordinate(DWORD index) override;                                                   // 82507618
    INT TextureSample(INT texture, INT coordinate) override;                                       // 82507670
    INT Texture(UTexture* texture) override;                                                       // 825081a8
    INT TextureParameter(FName name, UTexture* defaultTexture) override;                           // 82508228
    INT SceneTextureSample(BYTE textureType, INT coordinate) override;                             // 82507988
    INT SceneTextureDepth(UBOOL bNormalize, INT coordinate) override;                              // 82507b20
    INT PixelDepth(UBOOL bNormalize) override;                                                     // 82507cb0
    INT DestColor() override;                                                                      // 82507ce8
    INT DestDepth(UBOOL bNormalize) override;                                                      // 82507df0
    INT DepthBiasedAlpha(INT alpha, INT bias, INT biasScale) override;                             // 82507ef8
    INT DepthBiasedBlend(INT rgb, INT bias, INT biasScale) override;                               // 82508050
    INT VertexColor() override;                                                                    // 825082b0
    INT Add(INT a, INT b) override;                                                                // 825082e8
    INT Sub(INT a, INT b) override;                                                                // 825084c0
    INT Mul(INT a, INT b) override;                                                                // 825086a0
    INT Div(INT a, INT b) override;                                                                // 82508880
    INT Dot(INT a, INT b) override;                                                                // 82508a60
    INT Cross(INT a, INT b) override;                                                              // 82508c30
    INT Power(INT base, INT exponent) override;                                                    // 82508d38
    INT SquareRoot(INT x) override;                                                                // 82508e18
    INT Lerp(INT x, INT y, INT alpha) override;                                                    // 82508f58
    INT Min(INT a, INT b) override;                                                                // 825090a8
    INT Max(INT a, INT b) override;                                                                // 825092b0
    INT Clamp(INT x, INT min, INT max) override;                                                   // 825094b8
    INT ComponentMask(INT vector, UBOOL r, UBOOL g, UBOOL b, UBOOL a) override;                    // 82509768
    INT AppendVector(INT a, INT b) override;                                                       // 825099b0
    INT TransformVector(BYTE transformType, INT vector) override;                                  // 82509bc8

private:
    using FUniform = TRefCountPtr<FMaterialUniformExpression>;
    struct FCodeChunk {
        FString Definition;
        FUniform UniformExpression;          // 0x0c, what the cpu works out once for a draw
        EMaterialValueType Type;             // 0x10
        DWORD Flags;                         // 0x14, how the values of a texture are stored
        INT TextureDependencyDepth;          // 0x18, samples that wait for other samples
    };

    INT AddChunk(const FString& definition, FMaterialUniformExpression* uniform, EMaterialValueType type, INT dependency);
    template <class... Args>
    INT AddCodeChunk(EMaterialValueType type, INT dependency, const TCHAR* format, Args... args) // 82505768
    {
        return AddChunk(Printf(format, args...), nullptr, type, dependency);
    }
    template <class... Args>
    INT AddUniformExpression(FMaterialUniformExpression* uniform, EMaterialValueType type, const TCHAR* format, Args... args) // 82505858
    {
        const INT known = FindUniformExpression(uniform);
        return known != -1 ? known : AddChunk(Printf(format, args...), uniform, type, 0);
    }
    INT FindUniformExpression(FMaterialUniformExpression* uniform);
    INT AccessUniformExpression(INT code);         // 82505ab0
    const TCHAR* GetParameterCode(INT code);       // 82505cb0
    FString CoerceParameter(INT code, DWORD type); // 82505d58
    EMaterialValueType GetArithmeticResultType(EMaterialValueType a, EMaterialValueType b); // 82506060
    INT GetDependency(INT a, INT b = -1, INT c = -1) const; // 82505fe0
    FMaterialUniformExpression* GetUniform(INT code) const { return CodeChunks(code).UniformExpression.Reference; }
    template <class T>
    INT Unary(INT x, const TCHAR* format);
    INT Wave(INT x, UBOOL bIsCosine, const TCHAR* format);
    INT Arithmetic(INT a, INT b, BYTE op, const TCHAR* format);
    template <class T>
    INT Limit(INT a, INT b, const TCHAR* format);

    TIndirectArray<FCodeChunk> CodeChunks;               // 0x04
    TArray<UMaterialExpression*> ExpressionStack;        // 0x10, nothing is taken from it again
    TMap<UMaterialExpression*, INT> ExpressionCodeMap;   // 0x1c
    UBOOL bSuccess = 1;                                  // 0x30
    FMaterial* Material;                                 // 0x34
};
