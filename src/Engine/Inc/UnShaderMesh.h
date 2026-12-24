// the shaders that are compiled for each material and layout of vertices: light, depth, velocity, emissive color, translucency, distortion.
#pragma once

#include "UnMaterial.h"
#include "UnShaderGlobal.h"
#include "UnVertexFactory.h"

class FTexture;
extern FTexture* GWhiteTextureCube; // 82c0ca60

// a shader of a mesh knows what it is compiled for
struct FMeshMaterialShaderInitializer : FCompiledShaderInitializer {
    const FMaterial* Material;             // 0x14
    FVertexFactoryType* VertexFactoryType; // 0x18
};

// the values and textures that the code of a material reads
struct FMaterialPixelShaderParameters {
    enum EType : BYTE { MPT_Vector = 8, MPT_Scalar = 15, MPT_Texture2D = 16, MPT_TextureCube = 32 };
    struct FUniform {
        BYTE Type;                  // 0x00
        INT Index;                  // 0x04, in the list of the material
        FShaderParameter Parameter; // 0x08
    };
    TArray<FUniform> Uniforms;                   // 0x00
    FShaderParameter LocalToWorldMatrix;         // 0x0c
    FShaderParameter WorldToViewMatrix;          // 0x10
    FSceneTextureShaderParameters SceneTextures; // 0x14
    FShaderParameter TwoSidedSign;               // 0x24

    void Bind(const FMaterial* material, const FShaderParameterMap& map); // 825b1d60
    void Set(FCommandContextRHI* context, FShader* shader, const FMaterialInstance* materialInstance, const FSceneView& view) const; // 825b2530
    // 825b29a0: what differs between the meshes of a material
    void SetLocalToWorld(FCommandContextRHI* context, FShader* shader, const FMaterialInstance* materialInstance, const FMatrix& localToWorld,
                         UBOOL bBackFace) const;
};
FArchive& operator<<(FArchive& ar, FMaterialPixelShaderParameters& parameters); // 825b2b08

// the values of the vertices' layout, made by its type
struct FVertexFactoryParameterRef {
    FVertexFactoryShaderParameters* Parameters = nullptr; // 0x00
    FVertexFactoryType* VertexFactoryType = nullptr;      // 0x04

    FVertexFactoryParameterRef() = default;
    FVertexFactoryParameterRef(FVertexFactoryType* type, const FShaderParameterMap& map); // 8251b028
    FVertexFactoryParameterRef(const FVertexFactoryParameterRef&) = delete;
    FVertexFactoryParameterRef& operator=(const FVertexFactoryParameterRef&) = delete;
    ~FVertexFactoryParameterRef() { delete Parameters; }
};
FArchive& operator<<(FArchive& ar, FVertexFactoryParameterRef& ref); // 8251b098

// the bases: the layout of the vertices for a vertex shader, the material for a pixel shader
class FMeshVertexShader : public FShader {
public:
    FMeshVertexShader() = default;
    explicit FMeshVertexShader(const FMeshMaterialShaderInitializer& initializer)
        : FShader(initializer), VertexFactoryParameters(initializer.VertexFactoryType, initializer.ParameterMap)
    {
    }
    FVertexFactoryParameterRef VertexFactoryParameters;

protected:
    // the vertices, the matrix to the screen and the point the view is seen from
    void SetView(FCommandContextRHI* context, const FVertexFactory* factory, const FSceneView& view, const FShaderParameter& viewProjectionMatrix,
                 const FShaderParameter& cameraPosition);
};
class FMeshPixelShader : public FShader {
public:
    FMeshPixelShader() = default;
    explicit FMeshPixelShader(const FMeshMaterialShaderInitializer& initializer) : FShader(initializer)
    {
        MaterialParameters.Bind(initializer.Material, initializer.ParameterMap);
    }
    FMaterialPixelShaderParameters MaterialParameters;
};

#define DECLARE_MESH_SHADER(Class)                                                                                      \
public:                                                                                                                       \
    static FMeshMaterialShaderType StaticType;                                                                                \
    static FShader* ConstructSerializedInstance() { return new Class; }                                                       \
    static FShader* ConstructCompiledInstance(const FCompiledShaderInitializer& initializer)                                  \
    {                                                                                                                         \
        return new Class(static_cast<const FMeshMaterialShaderInitializer&>(initializer));                                    \
    }                                                                                                                         \
    static UBOOL ShouldCache(DWORD platform, const FMaterial* material, const FVertexFactoryType* vertexFactoryType);         \
    Class() = default;                                                                                                        \
    explicit Class(const FMeshMaterialShaderInitializer& initializer);                                                        \
    void Serialize(FArchive& ar) override;

// a light either has no baked shadow, or one in a texture or in the vertices
struct FNoStaticShadowingPolicy {
    static constexpr bool bBaked = false, bTexture = false;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment&) {}
};
struct FShadowTexturePolicy {
    static constexpr bool bBaked = true, bTexture = true;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment) { environment.SetDefine(TEXT("STATICLIGHTING_TEXTUREMASK"), TEXT("1")); } // 82514890
};
struct FShadowVertexBufferPolicy {
    static constexpr bool bBaked = true, bTexture = false;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment) { environment.SetDefine(TEXT("STATICLIGHTING_VERTEXMASK"), TEXT("1")); } // 82514a10
};

template <class LightPolicy, class ShadowPolicy>
class TLightVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(TLightVertexShader)
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment) { ShadowPolicy::ModifyCompilationEnvironment(environment); }
    FShaderParameter Light; // 0x50, the direction, or the position with the inverse radius
    FShaderParameter ShadowCoordinateScaleBias; // only with a shadow texture
    FShaderParameter ViewProjectionMatrix;
    FShaderParameter CameraPosition;

    void SetParameters(FCommandContextRHI* context, const FVertexFactory* factory, const FSceneView& view) // 8253dcf0, 82519fc0
    {
        SetView(context, factory, view, ViewProjectionMatrix, CameraPosition);
    }
    void SetLight(FCommandContextRHI* context, const FLightSceneInfo* light);
};
template <class LightPolicy, class ShadowPolicy>
class TLightPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(TLightPixelShader)
    // 8253af78, 82515b58, shared by the vertex and the pixel shader
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment) { ShadowPolicy::ModifyCompilationEnvironment(environment); }
    FShaderParameter SpotAngles; // the first two only for a spot light
    FShaderParameter SpotDirection;
    FShaderParameter LightColor; // with the exponent of the falloff in w
    FShaderParameter ShadowTexture; // only with a shadow texture
    FShaderParameter LightAttenuationTexture;
    FShaderParameter ScreenPositionScaleBias;

    void SetParameters(FCommandContextRHI* context, const FMaterialInstance* materialInstance, const FSceneView& view);
    void SetLight(FCommandContextRHI* context, const FLightSceneInfo* light);
};

#define DECLARE_LIGHT_SHADERS(Light)                                                                      \
    template <> FMeshMaterialShaderType TLightVertexShader<Light, FNoStaticShadowingPolicy>::StaticType;  \
    template <> FMeshMaterialShaderType TLightVertexShader<Light, FShadowTexturePolicy>::StaticType;      \
    template <> FMeshMaterialShaderType TLightVertexShader<Light, FShadowVertexBufferPolicy>::StaticType; \
    template <> FMeshMaterialShaderType TLightPixelShader<Light, FNoStaticShadowingPolicy>::StaticType;   \
    template <> FMeshMaterialShaderType TLightPixelShader<Light, FShadowTexturePolicy>::StaticType;       \
    template <> FMeshMaterialShaderType TLightPixelShader<Light, FShadowVertexBufferPolicy>::StaticType;
DECLARE_LIGHT_SHADERS(FDirectionalLightPolicy)
DECLARE_LIGHT_SHADERS(FPointLightPolicy)
DECLARE_LIGHT_SHADERS(FSpotLightPolicy)

class FShadowDepthVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(FShadowDepthVertexShader)
    FShaderParameter ShadowMatrix;     // 0x58
    FShaderParameter ProjectionMatrix; // 0x5c
};
class FShadowDepthPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(FShadowDepthPixelShader)
    FShaderParameter InvMaxSubjectDepth; // 0x78
    FShaderParameter DepthBias;          // 0x7c
};
class FHitProxyVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(FHitProxyVertexShader)
    FShaderParameter ViewProjectionMatrix; // 0x58
};
class FHitProxyPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(FHitProxyPixelShader)
    FShaderParameter HitProxyId; // 0x78
};
class FDepthOnlyVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(FDepthOnlyVertexShader)
    FShaderParameter ViewProjectionMatrix; // 0x58
};
class FDepthOnlyPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(FDepthOnlyPixelShader)
};
class FVelocityVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(FVelocityVertexShader)
    FShaderParameter ViewProjectionMatrix;     // 0x58
    FShaderParameter PrevViewProjectionMatrix; // 0x5c
    FShaderParameter PreviousLocalToWorld;     // 0x60
};
class FVelocityPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(FVelocityPixelShader)
    FShaderParameter VelocityScaleOffset;     // 0x78
    FShaderParameter IndividualVelocityScale; // 0x7c
};

struct FNoLightMapPolicy {
    static constexpr bool bVertex = false, bTexture = false;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment&) {}
};
struct FVertexLightMapPolicy {
    static constexpr bool bVertex = true, bTexture = false;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment) { environment.SetDefine(TEXT("VERTEX_LIGHTMAP"), TEXT("1")); } // 825d0fa8
};
struct FLightMapTexturePolicy {
    static constexpr bool bVertex = false, bTexture = true;
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment) { environment.SetDefine(TEXT("TEXTURE_LIGHTMAP"), TEXT("1")); } // 825d1008
};

// the color that is there without a light: emissive, sky and baked
template <class LightMapPolicy>
class TEmissiveVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(TEmissiveVertexShader)
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);
    FShaderParameter LightMap; // the scale, or where the light map is in its texture
    FShaderParameter ViewProjectionMatrix;
    FShaderParameter CameraPosition;

    void SetParameters(FCommandContextRHI* context, const FVertexFactory* factory, const FSceneView& view) // 825d8490, 8253dcf0
    {
        SetView(context, factory, view, ViewProjectionMatrix, CameraPosition);
    }
};
template <class LightMapPolicy>
class TEmissivePixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(TEmissivePixelShader)
    static void ModifyCompilationEnvironment(FShaderCompilerEnvironment& environment);
    FShaderParameter LightMapTextures; // the first two only with a light map texture
    FShaderParameter LightMapScale;
    FShaderParameter AmbientColorAndSkyFactor;
    FShaderParameter UpperSkyColor;
    FShaderParameter LowerSkyColor;
};

struct FBlendTranslucentPolicy { static constexpr BYTE BlendMode = BLEND_Translucent; };
struct FBlendAdditivePolicy { static constexpr BYTE BlendMode = BLEND_Additive; };
struct FBlendModulatePolicy { static constexpr BYTE BlendMode = BLEND_Modulate; };
template <class BlendPolicy>
class TTranslucencyVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(TTranslucencyVertexShader)
    FShaderParameter ViewProjectionMatrix;  // 0x58
    FShaderParameter CameraPosition;        // 0x5c
    FShaderParameter FogDistanceScale;      // 0x60
    FShaderParameter FogExtinctionDistance; // 0x64
    FShaderParameter FogMinHeight;          // 0x68
    FShaderParameter FogMaxHeight;          // 0x6c
    FShaderParameter FogInScattering;       // 0x70
    FShaderParameter FogStartDistance;      // 0x74

    void SetParameters(FCommandContextRHI* context, const FVertexFactory* factory, const FMaterialInstance* materialInstance, const FSceneView& view); // 825d56b0, 825d5ab0
};
template <class BlendPolicy>
class TTranslucencyPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(TTranslucencyPixelShader)
};

struct FDistortMeshAccumulatePolicy {
    static UBOOL ShouldCache(const FMaterial* material); // 825d6aa8
};
template <class DistortMeshPolicy>
class TDistortionMeshVertexShader final : public FMeshVertexShader {
    DECLARE_MESH_SHADER(TDistortionMeshVertexShader)
    FShaderParameter ViewProjectionMatrix; // 0x58
    FShaderParameter CameraPosition;       // 0x5c

    void SetParameters(FCommandContextRHI* context, const FVertexFactory* factory, const FSceneView& view) // 825d8490
    {
        SetView(context, factory, view, ViewProjectionMatrix, CameraPosition);
    }
};
template <class DistortMeshPolicy>
class TDistortionMeshPixelShader final : public FMeshPixelShader {
    DECLARE_MESH_SHADER(TDistortionMeshPixelShader)
};

// a material that a light shines through. it is drawn on the screen, not on a mesh.
class FLightFunctionVertexShader final : public FShader {
public:
    static FMaterialShaderType StaticType;
    static FShader* ConstructSerializedInstance() { return new FLightFunctionVertexShader; }
    static FShader* ConstructCompiledInstance(const FCompiledShaderInitializer& initializer) { return new FLightFunctionVertexShader(initializer); }
    static UBOOL ShouldCache(DWORD platform, const FMaterial* material); // 825e1900
    using FShader::FShader;
};
class FLightFunctionPixelShader final : public FMeshPixelShader {
public:
    static FMaterialShaderType StaticType;
    static FShader* ConstructSerializedInstance() { return new FLightFunctionPixelShader; }
    static FShader* ConstructCompiledInstance(const FCompiledShaderInitializer& initializer)
    {
        return new FLightFunctionPixelShader(static_cast<const FMeshMaterialShaderInitializer&>(initializer));
    }
    FLightFunctionPixelShader() = default;
    explicit FLightFunctionPixelShader(const FMeshMaterialShaderInitializer& initializer); // 825e1a58
    void Serialize(FArchive& ar) override; // 825e21c0
    void SetParameters(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light); // 825e1b60

    FSceneTextureShaderParameters SceneTextures; // 0x50
    FShaderParameter ScreenToLight;              // 0x60
};
