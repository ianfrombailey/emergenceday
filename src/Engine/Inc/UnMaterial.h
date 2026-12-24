// materials: the values a shader gets that do not change over a draw call, and what the compiler found out.
#pragma once

#include "EngineClasses.h"
#include "UnShader.h"

class FMaterialInstance {
public:
    virtual ~FMaterialInstance() = default;
    virtual const FMaterial* GetMaterial() const = 0;                                // 0x00
    virtual UBOOL GetVectorValue(const FName& name, FLinearColor& value) const = 0;  // 0x04
    virtual UBOOL GetScalarValue(const FName& name, FLOAT& value) const = 0;         // 0x08
    virtual UBOOL GetTextureValue(const FName& name, const void*& value) const = 0;  // 0x0c
};

struct FMaterialRenderContext {
    const FMaterialInstance* MaterialInstance; // 0x00
    FLOAT CurrentTime;                         // 0x04
    FLOAT CurrentRealTime;                     // 0x08
};

class FMaterialUniformExpression;
// the kinds by name, so that a file can make them
class FMaterialUniformExpressionType {
public:
    FMaterialUniformExpressionType(const TCHAR* name, FMaterialUniformExpression* (*construct)()); // 82501f3c
    static FMaterialUniformExpressionType* Find(const FString& name);

    const TCHAR* Name;
    FMaterialUniformExpression* (*SerializationConstructor)();

private:
    FMaterialUniformExpressionType* Next;
    static FMaterialUniformExpressionType* List; // 82c0ebb4
};

class FMaterialUniformExpression {
public:
    INT NumRefs = 0; // 0x04

    virtual ~FMaterialUniformExpression() = default;
    virtual FMaterialUniformExpressionType* GetType() const = 0;                                         // 0x04
    virtual void Serialize(FArchive& ar) {}                                                              // 0x08
    virtual void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const {}      // 0x0c
    virtual void GetTextureValue(const FMaterialRenderContext& context, const void*& value) const {}      // 0x10
    virtual void GetGameThreadTextureValue(UMaterialInstance* instance, UTexture*& value) const {}        // 0x14
    // whether the value is known when the shader is written
    virtual UBOOL IsConstant() const { return 0; }                                                        // 0x18
    // for another one of the same kind: whether both give the same value
    virtual UBOOL IsIdentical(const FMaterialUniformExpression* other) const { return 0; }                // 0x1c

    void AddRef() { NumRefs++; }
    void Release()
    {
        if (--NumRefs == 0)
            delete this;
    }
};
FArchive& operator<<(FArchive& ar, FMaterialUniformExpression*& expression);              // 82501f98
FArchive& operator<<(FArchive& ar, TRefCountPtr<FMaterialUniformExpression>& expression); // 8250a2d0

#define DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(Name)                                                                   \
public:                                                                                                                \
    static FMaterialUniformExpressionType StaticType;                                                                  \
    static FMaterialUniformExpression* SerializationConstructor() { return new Name; }                                 \
    FMaterialUniformExpressionType* GetType() const override { return &StaticType; }
#define IMPLEMENT_MATERIALUNIFORMEXPRESSION_TYPE(Name)                                                                 \
    FMaterialUniformExpressionType Name::StaticType(TEXT(#Name), Name::SerializationConstructor);

class FMaterialUniformExpressionConstant : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionConstant)
public:
    FLinearColor Value{}; // 0x08
    BYTE ValueType = 0;   // 0x18

    void Serialize(FArchive& ar) override; // 82502828
    void GetNumberValue(const FMaterialRenderContext&, FLinearColor& value) const override { value = Value; } // 82502878
    UBOOL IsConstant() const override { return 1; } // 823e2388
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 825028a0
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionConstant*>(other);
        return ValueType == o->ValueType && Value.R == o->Value.R && Value.G == o->Value.G && Value.B == o->Value.B && Value.A == o->Value.A;
    }
};

class FMaterialUniformExpressionTexture : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionTexture)
public:
    UTexture* Value = nullptr; // 0x08

    void Serialize(FArchive& ar) override { SerializeObject(ar, Value); }                                       // 82502968
    void GetTextureValue(const FMaterialRenderContext&, const void*& value) const override { value = Value ? Value->Resource : nullptr; } // 82502988
    void GetGameThreadTextureValue(UMaterialInstance*, UTexture*& value) const override { value = Value; }      // 825029b0
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionTexture*>(other);
        return Value == o->Value;
    }
};

class FMaterialUniformExpressionTime : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionTime)
public:
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override { value.R = context.CurrentTime; } // 82502a28
    UBOOL IsIdentical(const FMaterialUniformExpression*) const override { return 1; } // 823e2388
};
class FMaterialUniformExpressionRealTime : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionRealTime)
public:
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override { value.R = context.CurrentRealTime; } // 82502aa0
    UBOOL IsIdentical(const FMaterialUniformExpression*) const override { return 1; } // 823e2388
};

// parameters have the value of the material when the instance does not change them
class FMaterialUniformExpressionVectorParameter : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionVectorParameter)
public:
    FName ParameterName;         // 0x08
    FLinearColor DefaultValue{}; // 0x10

    void Serialize(FArchive& ar) override; // 82502b18
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82502b60
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82502bf0
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionVectorParameter*>(other);
        return ParameterName == o->ParameterName && DefaultValue.R == o->DefaultValue.R && DefaultValue.G == o->DefaultValue.G && DefaultValue.B == o->DefaultValue.B && DefaultValue.A == o->DefaultValue.A;
    }
};
class FMaterialUniformExpressionScalarParameter : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionScalarParameter)
public:
    FName ParameterName;    // 0x08
    FLOAT DefaultValue = 0; // 0x10

    void Serialize(FArchive& ar) override; // 82502cc8
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82502d20
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82502d98
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionScalarParameter*>(other);
        return ParameterName == o->ParameterName && DefaultValue == o->DefaultValue;
    }
};
class FMaterialUniformExpressionTextureParameter : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionTextureParameter)
public:
    FName ParameterName;              // 0x08
    UTexture* DefaultValue = nullptr; // 0x10

    void Serialize(FArchive& ar) override; // 82502e88
    void GetTextureValue(const FMaterialRenderContext& context, const void*& value) const override; // 82502ee0
    void GetGameThreadTextureValue(UMaterialInstance* instance, UTexture*& value) const override; // 82502f58
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82502fc0
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionTextureParameter*>(other);
        return ParameterName == o->ParameterName && DefaultValue == o->DefaultValue;
    }
};

class FMaterialUniformExpressionSine : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionSine)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08
    UBOOL bIsCosine = 0;                        // 0x0c

    void Serialize(FArchive& ar) override; // 82503070
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 825030c0
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82503148
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionSine*>(other);
        return X.Reference == o->X.Reference && bIsCosine == o->bIsCosine;
    }
};

class FMaterialUniformExpressionSquareRoot : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionSquareRoot)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08

    void Serialize(FArchive& ar) override { ar << X; } // 825045e0
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 825031e8
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionSquareRoot*>(other);
        return X.Reference == o->X.Reference;
    }
};

class FMaterialUniformExpressionPeriodic : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionPeriodic)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08

    void Serialize(FArchive& ar) override { ar << X; } // 825045e0
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82503670
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionPeriodic*>(other);
        return X.Reference == o->X.Reference;
    }
};

class FMaterialUniformExpressionFloor : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionFloor)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08

    void Serialize(FArchive& ar) override { ar << X; } // 825045e0
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 825040b8
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionFloor*>(other);
        return X.Reference == o->X.Reference;
    }
};

class FMaterialUniformExpressionCeil : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionCeil)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08

    void Serialize(FArchive& ar) override { ar << X; } // 825045e0
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82504238
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionCeil*>(other);
        return X.Reference == o->X.Reference;
    }
};

class FMaterialUniformExpressionFrac : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionFrac)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08

    void Serialize(FArchive& ar) override { ar << X; } // 825045e0
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 825043b8
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionFrac*>(other);
        return X.Reference == o->X.Reference;
    }
};

class FMaterialUniformExpressionAbs : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionAbs)
public:
    TRefCountPtr<FMaterialUniformExpression> X; // 0x08

    void Serialize(FArchive& ar) override { ar << X; } // 825045e0
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 825045f0
    UBOOL IsConstant() const override { return X.Reference->IsConstant(); } // 82503130
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82504660
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionAbs*>(other);
        return X.Reference == o->X.Reference;
    }
};

class FMaterialUniformExpressionMin : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionMin)
public:
    TRefCountPtr<FMaterialUniformExpression> A; // 0x08
    TRefCountPtr<FMaterialUniformExpression> B; // 0x0c

    void Serialize(FArchive& ar) override; // 82503b40
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82503a28
    UBOOL IsConstant() const override { return A.Reference->IsConstant() && B.Reference->IsConstant(); } // 82503558
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82503c28
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionMin*>(other);
        return A.Reference == o->A.Reference && B.Reference == o->B.Reference;
    }
};

class FMaterialUniformExpressionMax : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionMax)
public:
    TRefCountPtr<FMaterialUniformExpression> A; // 0x08
    TRefCountPtr<FMaterialUniformExpression> B; // 0x0c

    void Serialize(FArchive& ar) override; // 82503b40, the same function
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82503b80
    UBOOL IsConstant() const override { return A.Reference->IsConstant() && B.Reference->IsConstant(); } // 82503558
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82503c28
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionMax*>(other);
        return A.Reference == o->A.Reference && B.Reference == o->B.Reference;
    }
};

class FMaterialUniformExpressionAppendVector : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionAppendVector)
public:
    TRefCountPtr<FMaterialUniformExpression> A; // 0x08
    TRefCountPtr<FMaterialUniformExpression> B; // 0x0c
    DWORD NumComponentsA = 0;                   // 0x10

    void Serialize(FArchive& ar) override; // 82503820
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82503878
    UBOOL IsConstant() const override { return A.Reference->IsConstant() && B.Reference->IsConstant(); } // 82503558
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82503978
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionAppendVector*>(other);
        return A.Reference == o->A.Reference && B.Reference == o->B.Reference && NumComponentsA == o->NumComponentsA;
    }
};

enum EFoldedMathOperation {
    FMO_Add,
    FMO_Sub,
    FMO_Mul,
    FMO_Div,
    FMO_Dot,
};
class FMaterialUniformExpressionFoldedMath : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionFoldedMath)
public:
    TRefCountPtr<FMaterialUniformExpression> A; // 0x08
    TRefCountPtr<FMaterialUniformExpression> B; // 0x0c
    BYTE Op = FMO_Add;                          // 0x10

    void Serialize(FArchive& ar) override; // 825032a8
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82503300
    UBOOL IsConstant() const override { return A.Reference->IsConstant() && B.Reference->IsConstant(); } // 82503558
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 825035c0
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionFoldedMath*>(other);
        return A.Reference == o->A.Reference && B.Reference == o->B.Reference && Op == o->Op;
    }
};

class FMaterialUniformExpressionClamp : public FMaterialUniformExpression {
    DECLARE_MATERIALUNIFORMEXPRESSION_TYPE(FMaterialUniformExpressionClamp)
public:
    TRefCountPtr<FMaterialUniformExpression> Input; // 0x08
    TRefCountPtr<FMaterialUniformExpression> Min;   // 0x0c
    TRefCountPtr<FMaterialUniformExpression> Max;   // 0x10

    void Serialize(FArchive& ar) override; // 82503d88
    void GetNumberValue(const FMaterialRenderContext& context, FLinearColor& value) const override; // 82503dd0
    UBOOL IsConstant() const override { return Input.Reference->IsConstant() && Min.Reference->IsConstant() && Max.Reference->IsConstant(); } // 82503ed8
    UBOOL IsIdentical(const FMaterialUniformExpression* other) const override // 82503978
    {
        const auto* const o = static_cast<const FMaterialUniformExpressionClamp*>(other);
        return Input.Reference == o->Input.Reference && Min.Reference == o->Min.Reference && Max.Reference == o->Max.Reference;
    }
};

// what the shaders of a material need
class FMaterial {
public:
    using FExpressions = TArray<TRefCountPtr<FMaterialUniformExpression>>;

    TMap<UMaterialExpression*, FString> CompileErrors;            // 0x04
    TMap<UMaterialExpression*, INT> TextureDependencyLengthMap;   // 0x18
    INT MaxTextureDependencyLength = 0;                           // 0x2c
    TRefCountPtr<FMaterialShaderMap> ShaderMap;                   // 0x30
    FGuid Id{};                                                   // 0x34
    FExpressions UniformVectorExpressions;                        // 0x44
    FExpressions UniformScalarExpressions;                        // 0x50
    FExpressions Uniform2DTextureExpressions;                     // 0x5c
    FExpressions UniformCubeTextureExpressions;                   // 0x68
    INT NumUserTexCoords = 0;                                     // 0x74
    INT Field78 = 0;                                              // 0x78, three flags of the compiler
    INT Field7C = 0;
    INT Field80 = 0;
    UBOOL bValuesAreValid = 0;                                    // 0x84

    virtual ~FMaterial() = default; // 0x48, 824c9230
    virtual UBOOL ShouldCache(DWORD platform, const FShaderType* shaderType, const FVertexFactoryType* vertexFactoryType) const { return 1; } // 0x00, 823e2388
    // adds the code of an input to the compiler and gives its number there
    virtual INT CompileProperty(BYTE property, class FMaterialCompiler* compiler) const = 0; // 0x08
    virtual UBOOL IsTwoSided() const = 0;                                 // 0x0c
    virtual UBOOL IsLightFunction() const = 0;                            // 0x10
    virtual UBOOL IsWireframe() const = 0;                                // 0x14
    virtual UBOOL IsDistorted() const = 0;                                // 0x18
    virtual UBOOL IsSpecialEngineMaterial() const = 0;                    // 0x1c
    virtual UBOOL IsTerrainMaterial() const { return 0; }                 // 0x20
    virtual UBOOL IsDecalMaterial() const { return 0; }                   // 0x24
    virtual UBOOL IsUsedWithSkeletalMesh() const { return 0; }            // 0x28
    virtual UBOOL IsUsedWithParticleSystem() const { return 0; }          // 0x2c
    virtual UBOOL IsMasked() const = 0;                                   // 0x30
    virtual BYTE GetBlendMode() const = 0;                                // 0x34
    virtual BYTE GetLightingModel() const = 0;                            // 0x38
    virtual FLOAT GetOpacityMaskClipValue() const = 0;                    // 0x3c
    virtual FString GetFriendlyName() const = 0;                          // 0x40

    void Serialize(FArchive& ar); // 825022e0
    void InitShaderMap();         // 825024f0, takes the shaders that were loaded
    void CacheShaders();          // 82509de8, compiles them again
    UBOOL Compile(DWORD platform, TRefCountPtr<FMaterialShaderMap>& shaderMap, UBOOL bForce); // 82504678
};
class FMaterialResource : public FMaterial {
public:
    INT ReleaseFence = 0; // 0x88
    UMaterial* Material;  // 0x8c

    explicit FMaterialResource(UMaterial* material) : Material(material) {}
    INT CompileProperty(BYTE property, FMaterialCompiler* compiler) const override; // 8252ab08
    UBOOL IsTwoSided() const override { return Material->TwoSided; }                           // 825025c0
    UBOOL IsLightFunction() const override { return Material->bUsedAsLightFunction; }          // 825025e0
    UBOOL IsWireframe() const override { return Material->Wireframe; }                         // 825025d0
    UBOOL IsDistorted() const override { return Material->bUsesDistortion; }                   // 82502650
    UBOOL IsSpecialEngineMaterial() const override { return Material->bUsedAsSpecialEngineMaterial; } // 825025f0
    UBOOL IsUsedWithSkeletalMesh() const override { return Material->bUsedWithSkeletalMesh; }  // 82502600
    UBOOL IsUsedWithParticleSystem() const override { return Material->bUsedWithParticleSystem; } // 82502610
    UBOOL IsMasked() const override { return Material->bIsMasked; }                            // 82502660
    BYTE GetBlendMode() const override { return Material->BlendMode; }                         // 82502620
    BYTE GetLightingModel() const override { return Material->LightingModel; }                 // 82502630
    FLOAT GetOpacityMaskClipValue() const override { return Material->OpacityMaskClipValue; }  // 82502640
    FString GetFriendlyName() const override;                                                  // 82502670
};
class FDecalMaterialResource final : public FMaterialResource {
public:
    using FMaterialResource::FMaterialResource;
    UBOOL IsDecalMaterial() const override { return 1; } // 823e2388
};

// what a material without parameters gives the shaders. a material that has no shaders shows the default one.
class FDefaultMaterialInstance final : public FMaterialInstance {
public:
    UMaterial* Material; // 0x04
    UBOOL bSelected;     // 0x08

    FDefaultMaterialInstance(UMaterial* material, UBOOL selected) : Material(material), bSelected(selected) {}
    const FMaterial* GetMaterial() const override;                                 // 8252aff8
    UBOOL GetVectorValue(const FName& name, FLinearColor& value) const override;   // 8252b068
    UBOOL GetScalarValue(const FName& name, FLOAT& value) const override;          // 8252b1a8
    UBOOL GetTextureValue(const FName& name, const void*& value) const override;   // 8252b240

private:
    const FMaterialInstance* GetFallback() const;
};

// the parameters of a constant instance on their way to the render thread
struct FMaterialInstanceData {
    UMaterialInstance* Parent = nullptr;     // 0x00
    TMap<FName, FLinearColor> VectorValues;  // 0x04
    TMap<FName, FLOAT> ScalarValues;         // 0x18
    TMap<FName, UTexture*> TextureValues;    // 0x2c
};
class FMaterialInstanceConstant final : public FMaterialInstance, public FDeferredCleanupInterface {
public:
    UMaterialInstanceConstant* Owner;              // 0x08
    UBOOL bSelected;                               // 0x0c
    FMaterialInstanceData Data;                    // 0x10
    UMaterialInstance* GameThreadParent = nullptr; // 0x50

    FMaterialInstanceConstant(UMaterialInstanceConstant* owner, UBOOL selected) : Owner(owner), bSelected(selected) {}
    const FMaterial* GetMaterial() const override;                                 // 8241b100
    UBOOL GetVectorValue(const FName& name, FLinearColor& value) const override;   // 8241b148
    UBOOL GetScalarValue(const FName& name, FLOAT& value) const override;          // 8241b278
    UBOOL GetTextureValue(const FName& name, const void*& value) const override;   // 8241b390
    void FinishCleanup() override { delete this; }                                 // 8241b0c0
    void SetData(const FMaterialInstanceData& data) { Data = data; }               // 8241b4a8
};
