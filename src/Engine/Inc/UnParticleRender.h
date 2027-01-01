// how the particles reach the device: their vertices, vertex factories and the calls that draw them.
#pragma once

#include "UnHitProxies.h"
#include "UnRHI.h"
#include "UnMaterial.h"
#include "UnMatrix.h"
#include "UnParticle.h"
#include "UnParticleShader.h"
#include "UnVertexFactory.h"

struct FParticleSpriteVertex {
    FVector Position;
    FVector OldPosition;
    FVector Size;
    FLOAT Tex_U;
    FLOAT Tex_V;
    FLOAT Rotation;
    FLinearColor Color;
};
static_assert(sizeof(FParticleSpriteVertex) == 0x40);

struct FParticleSpriteSubUVVertex : FParticleSpriteVertex {
    FLOAT Tex_U2;
    FLOAT Tex_V2;
    FLOAT Interp; // from the first image to the second
    FLOAT Padding;
    FLOAT SizeU; // which corner it is, 0 or 1
    FLOAT SizeV;
};
static_assert(sizeof(FParticleSpriteSubUVVertex) == 0x58);

// where the shader finds the parts of the vertices above, and how the sprites are turned. 0xc4 bytes.
class FParticleVertexFactory : public FVertexFactory {
public:
    static FVertexFactoryType StaticType;
    FVertexFactoryType* GetType() const override { return &StaticType; } // 0x1c, 82590f40
    void InitRHI() override;                                            // 825df5b8

    BYTE ScreenAlignment = 0; // 0xa4
    UBOOL bLockAxis = 0;      // 0xa8
    FVector LockUp{};         // 0xac, only set for a locked axis
    FVector LockRight{};      // 0xb8
};
class FParticleSubUVVertexFactory : public FParticleVertexFactory {
public:
    static FVertexFactoryType StaticType;
    FVertexFactoryType* GetType() const override { return &StaticType; } // 82590f30
    void InitRHI() override;                                             // 825dfd28
};
class FParticleBeamTrailVertexFactory : public FParticleVertexFactory {
public:
    static FVertexFactoryType StaticType;
    FVertexFactoryType* GetType() const override { return &StaticType; } // 82590f20
    void InitRHI() override;                                             // 825e0040
};

constexpr QWORD SHOW_Decals = QWORD(1) << 1;
constexpr QWORD SHOW_DynamicShadows = QWORD(1) << 5;
constexpr QWORD SHOW_PostProcess = QWORD(1) << 6;
constexpr QWORD SHOW_Wireframe = QWORD(1) << 11;
constexpr QWORD SHOW_Lit = QWORD(1) << 12; // without it the materials show their plain color
constexpr QWORD SHOW_Lighting = QWORD(1) << 13;
constexpr QWORD SHOW_Editor = QWORD(1) << 32;
constexpr QWORD SHOW_Bounds = QWORD(1) << 37;
constexpr QWORD SHOW_SkeletalMeshes = QWORD(1) << 41;
constexpr QWORD SHOW_Fog = QWORD(1) << 43;
constexpr QWORD SHOW_Translucency = QWORD(1) << 49;
constexpr QWORD SHOW_HitProxies = QWORD(1) << 51;
constexpr QWORD SHOW_ShadowFrustums = QWORD(1) << 52;
constexpr QWORD SHOW_NavigationNodes = QWORD(1) << 57;
constexpr QWORD SHOW_Particles = QWORD(1) << 58;

// the settings of a frame and the point it is seen from
class FRenderTarget;
struct FSceneView;
struct FSceneViewFamily {
    TArray<FSceneView*> Views;        // 0x00
    const FRenderTarget* RenderTarget = nullptr; // 0x0c
    class FSceneInterface* Scene = nullptr;      // 0x10
    TArray<TArray<FString>>* DynamicShadowStats = nullptr; // 0x24, rows of a table, only when it was asked for
    UBOOL bResolveScene = 1;                               // 0x28
    FLOAT CurrentTime;     // 0x1c
    FLOAT CurrentRealTime; // 0x20
    QWORD ShowFlags; // 0x14
};
// deletes its views when it goes
struct FSceneViewFamilyContext : FSceneViewFamily {
    ~FSceneViewFamilyContext(); // 82545ba8
};
// what a view keeps from one frame to the next
class FSceneViewStateInterface {
public:
    virtual ~FSceneViewStateInterface() = default; // 0x00
};
struct FSceneViewState : FSceneViewStateInterface {
    FLOAT MotionBlurTimeScale; // 0x1a4
};
struct FSceneView {
    const FSceneViewFamily* Family; // 0x0
    AActor* ViewActor;              // 0xc
    FMatrix ViewMatrix;             // 0x40
    FMatrix ProjectionMatrix;       // 0x80
    FMatrix ViewProjectionMatrix;   // 0x100
    FMatrix InvViewProjectionMatrix; // 0x140
    FVector ViewOrigin;             // 0x180
    FLOAT NearClippingDistance;     // 0x1bc
    FLOAT InvDeviceZToWorldZ[4];    // 0x1c0, what makes a distance of the depth in the picture
    FLOAT SizeX, SizeY;             // 0x24
    INT RenderTargetX, RenderTargetY; // 0x2c
    FLOAT ViewOriginW;              // 0x18c, 0 for a view without perspective
    const FSceneViewState* State;   // 0x04
    FMatrix PrevViewProjectionMatrix; // 0x510
    FLOAT MotionBlurAmount;         // 0x550
    FLOAT MotionBlurMaxVelocity;    // 0x554
    FSynchronizedActorVisibilityHistory* ActorVisibilityHistory = nullptr; // 0x08
    const UPostProcessChain* PostProcessChain = nullptr;            // 0x10
    const FPostProcessSettings* PostProcessSettings = nullptr;      // 0x14
    class FViewElementDrawer* Drawer = nullptr;                     // 0x18
    FLOAT X = 0.f, Y = 0.f;                                         // 0x1c
    FLinearColor BackgroundColor{};                                 // 0xc0
    FLinearColor OverlayColor{};                                    // 0xd0
    FLinearColor ColorScale{};                                      // 0xe0
    TArray<const struct FPrimitiveSceneInfo*> HiddenPrimitives;     // 0xf0
    FConvexVolume ViewFrustum;                                      // 0x190
    UBOOL bHasNearClippingPlane = 0;                                // 0x1a8
    FPlane NearClippingPlane{};                                     // 0x1ac

    FSceneView() = default;
    FSceneView(const FSceneViewFamily* family, FSceneViewStateInterface* state, FSynchronizedActorVisibilityHistory* visibility,
        AActor* viewActor, const UPostProcessChain* chain, const FPostProcessSettings* settings, FViewElementDrawer* drawer, FLOAT x, FLOAT y,
        FLOAT sizeX, FLOAT sizeY, const FMatrix& view, const FMatrix& projection, const FLinearColor& background, const FLinearColor& overlay,
        const FLinearColor& colorScale, const TArray<const FPrimitiveSceneInfo*>& hidden); // 825453f0

    // 82545b08: before the division by w
    FPlane WorldToScreen(const FVector& point) const
    {
        const FMatrix& m = ViewProjectionMatrix;
        FPlane screen;
        static_cast<FVector&>(screen) = TransformPoint(m, point);
        screen.W = m.XPlane.W * point.X + m.YPlane.W * point.Y + m.ZPlane.W * point.Z + m.WPlane.W;
        return screen;
    }
};
// drawn as lines, asked for with the flags of the frame
inline UBOOL IsWireframe(const FSceneView* view)
{
    return (view->Family->ShowFlags & SHOW_Wireframe) && !(view->Family->ShowFlags & SHOW_Lighting);
}

// slot 0x80 of AActor, 821911b0
inline UBOOL IsSelectedActor(const AActor* actor) { return (actor->ObjectFlags & RF_EdSelected) != 0 && !actor->bDeleteMe; }

enum EParticleMeshType { PARTICLE_None = 0, PARTICLE_Sprite = 1, PARTICLE_SubUV = 2 };

// one draw call
struct FMeshElement {
    const class FIndexBuffer* IndexBuffer = nullptr;    // 0x00
    const FVertexFactory* VertexFactory = nullptr;      // 0x04
    // memory that is copied for the call. sprites pass their FDynamicEmitterDataBase, the device fills the vertices.
    const void* DynamicVertexData = nullptr;            // 0x08
    DWORD DynamicVertexStride = 0;                      // 0x0c
    const void* DynamicIndexData = nullptr;             // 0x10, for sprites the TArray<FParticleOrder> or null
    DWORD DynamicIndexStride = 0;                       // 0x14
    const FMaterialInstance* MaterialInstance = nullptr; // 0x18
    const struct FLightCacheInterface* LightCacheInterface = nullptr; // 0x1c
    FMatrix LocalToWorld;                               // 0x20
    FMatrix WorldToLocal;                               // 0x60
    FMatrix PreviousLocalToWorld;                       // 0xa0
    DWORD FirstIndex = 0;                               // 0xe0
    DWORD NumPrimitives = 0;                            // 0xe4
    DWORD MinVertexIndex = 0;                           // 0xe8
    DWORD MaxVertexIndex = 0;                           // 0xec
    FLOAT DepthBias = 0.f;                              // 0xf0
    FLOAT SlopeScaleDepthBias = 0.f;                    // 0xf4
    // 0xf8, in this order from the top bit
    BITFIELD UseDynamicData : 1;
    BITFIELD ReverseCulling : 1;
    BITFIELD CastShadow : 1;
    BITFIELD bWireframe : 1;
    BITFIELD Type : 3;         // EPrimitiveType
    BITFIELD ParticleType : 2; // EParticleMeshType
    BITFIELD DepthPriorityGroup : 3;
#if defined(__vita__)
    UBOOL bPastBake = 0; // drawn farther out than a bake knows it: it takes no baked triangle list
#endif

    FMeshElement()
        : UseDynamicData(0), ReverseCulling(0), CastShadow(1), bWireframe(0), Type(PT_TriangleList), ParticleType(PARTICLE_None),
          DepthPriorityGroup(SDPG_World)
    {
    }
};

// how a light reaches a mesh
enum ELightInteractionType {
    LIT_CachedIrrelevant = 0, LIT_CachedLightMap = 1, LIT_CachedShadowMap1D = 2, LIT_CachedShadowMap2D = 3, LIT_Uncached = 4
};
struct FLightInteraction {
    INT Type = LIT_Uncached;                // 0x00
    const UTexture2D* ShadowTexture = nullptr; // 0x04
    const class FVertexBuffer* ShadowVertexBuffer = nullptr; // 0x04 as well, for a shadow in the vertices
    FVector2D ShadowCoordinateScale{};      // 0x08
    FVector2D ShadowCoordinateBias{};       // 0x10
};
struct FLightSceneInfo;
// the light that is baked for a mesh
struct FLightCacheInterface {
    virtual FLightInteraction GetInteraction(const FLightSceneInfo* light) const = 0; // 0x00
    virtual class FLightMap* GetLightMap() const { return nullptr; }                  // 0x04
};
struct FLightPrimitiveInteraction;
struct FPrimitiveSceneInfo;
struct FStaticMesh;
struct FLightSceneDPGInfoInterface;
struct FProjectedShadowInitializer;
struct FLightSceneInfo {
    explicit FLightSceneInfo(const class ULightComponent* component); // 825c17f0
    virtual FLOAT GetRadius() const { return 0.f; } // 0x00, 0 when it has no end
    virtual ~FLightSceneInfo() = default;           // 0x04
    virtual UBOOL AffectsBounds(const FBoxSphereBounds& bounds) const { return 1; } // 0x08
    virtual void DetachPrimitive(FPrimitiveSceneInfo* primitive) {} // 0x0c
    virtual void AttachPrimitive(FPrimitiveSceneInfo* primitive) {} // 0x10
    // how the shadow of a sphere is drawn, w is its radius. 0 when this light can not cast one.
    virtual UBOOL GetProjectedShadowInitializer(const FPlane& subject, FProjectedShadowInitializer& initializer) const { return 0; } // 0x14
    // the part of the target that the light can reach
    virtual void SetScissorRect(FCommandContextRHI* context, const FSceneView& view) const {} // 0x18
    virtual FLightSceneDPGInfoInterface* GetDPGInfo(DWORD depthPriorityGroup) { return nullptr; } // 0x1c, each kind of light has its own
    const FLightSceneDPGInfoInterface* GetDPGInfo(DWORD depthPriorityGroup) const { return const_cast<FLightSceneInfo*>(this)->GetDPGInfo(depthPriorityGroup); } // 0x20
    // the shaders that multiply the scene with the shadow color of this kind of light, and the bound states they are used with
    virtual class FShadowProjectionPixelShader* GetModShadowProjectionPixelShader() const { return nullptr; }                   // 0x24
    virtual class FBranchingShadowProjectionPixelShader* GetBranchingModShadowProjectionPixelShader() const { return nullptr; } // 0x28
    virtual class FModShadowVolumePixelShader* GetModShadowVolumePixelShader() const { return nullptr; }                        // 0x2c
    virtual const FBoundShaderStateRHIRef& GetModShadowProjectionBoundShaderState() const = 0;                                  // 0x30
    // empty until it is used, there is one for each quality
    FBoundShaderStateRHIRef& GetBranchingModShadowProjectionBoundShaderState() const; // 0x34, 8253c150
    virtual const FBoundShaderStateRHIRef& GetModShadowVolumeBoundShaderState() const = 0; // 0x38

    // the channels, the levels and the volumes of the light let it reach the primitive
    UBOOL AffectsPrimitive(const FPrimitiveSceneInfo* primitive) const; // 825c1d10
    // ends all its interactions
    void Detach(); // 825c1c40

    const class ULightComponent* LightComponent; // 0x10
    FGuid LightGuid;            // 0x14
    FGuid LightmapGuid;         // 0x24
    FMatrix WorldToLight;       // 0x40
    FMatrix LightToWorld;       // 0x80
    FVector Origin;             // 0xb0
    FPlane Position;            // 0xc0, w is 0 for a direction
    FLinearColor Color;         // 0xd0
    DWORD LightingChannels;     // 0xe0
    const class ULightEnvironmentComponent* LightEnvironment; // 0xe4
    FLightPrimitiveInteraction* StaticPrimitiveList = nullptr;  // 0xe8
    FLightPrimitiveInteraction* DynamicPrimitiveList = nullptr; // 0xec
    INT NumShadowVolumeInteractions = 0;                        // 0xf0
    INT Id = -1;                                                // 0xf4, in the scene
    FVector LightFunctionScale;                                 // 0xf8
    const FMaterialInstance* LightFunction = nullptr;           // 0x104
    mutable FBoundShaderStateRHIRef LightFunctionBoundShaderState; // 0x108
    // 0x110, in this order from the top bit
    BITFIELD bProjectedShadows : 1; // what moves gets a projected shadow
    BITFIELD bStaticLighting : 1;
    BITFIELD bStaticShadowing : 1;
    BITFIELD bCastDynamicShadow : 1;
    BITFIELD bCastStaticShadow : 1;
    BITFIELD bOnlyAffectSameAndSpecifiedLevels : 1;
    BITFIELD bUseVolumes : 1;
    BYTE LightType;             // 0x114
    BYTE LightShadowMode;       // 0x115
    BYTE ShadowTechnique;       // 0x116, see ShouldUseBranchingShadows
    INT MinShadowResolution;    // 0x118
    INT MaxShadowResolution;    // 0x11c
    FName LevelName;            // 0x120
    TArray<FName> OtherLevelsToAffect;            // 0x128
    TArray<FConvexVolume> ExclusionConvexVolumes; // 0x134
    TArray<FConvexVolume> InclusionConvexVolumes; // 0x140
    FLinearColor ModShadowColor; // 0x14c
    mutable FBoundShaderStateRHIRef ModShadowProjectionBoundShaderState;              // 0x15c
    mutable FBoundShaderStateRHIRef BranchingModShadowProjectionBoundShaderStates[3]; // 0x164, 0x16c, 0x174
    mutable FBoundShaderStateRHIRef ModShadowVolumeBoundShaderState;                  // 0x17c
};
// a light and a primitive that it reaches
struct FLightPrimitiveInteraction {
    FLightPrimitiveInteraction(FLightSceneInfo* light, FPrimitiveSceneInfo* primitive, UBOOL bDynamic, UBOOL bLightMapped); // 825c3310
    ~FLightPrimitiveInteraction(); // 825c3540
    FLightPrimitiveInteraction(const FLightPrimitiveInteraction&) = delete;
    FLightPrimitiveInteraction& operator=(const FLightPrimitiveInteraction&) = delete;
    static void Create(FLightSceneInfo* light, FPrimitiveSceneInfo* primitive); // 825c31d0

    INT LightId;                    // 0x00
    FLightSceneInfo* Light;         // 0x04
    FPrimitiveSceneInfo* Primitive; // 0x08
    // 0x0c, in this order from the top bit
    BITFIELD bCastShadow : 1;
    BITFIELD bLightMapped : 1;
    BITFIELD bProjectedShadow : 1;
    BITFIELD bShadowVolume : 1;
    FLightPrimitiveInteraction** PrevPrimitiveLink; // 0x10, what points to this in the list of the light
    FLightPrimitiveInteraction* NextPrimitive;      // 0x14, of the same light
    FLightPrimitiveInteraction** PrevLightLink;     // 0x18, what points to this in the list of the primitive
    FLightPrimitiveInteraction* NextLight;          // 0x1c, of the same primitive

    UBOOL CountsAsShadowVolume() const { return bShadowVolume && !bProjectedShadow; }
};
struct FPrimitiveSceneProxy;
struct FPrimitiveSceneInfo final : FDeferredCleanupInterface {
    FPrimitiveSceneInfo(class UPrimitiveComponent* component, FPrimitiveSceneProxy* proxy, class FScene* scene); // 825c3618
    void FinishCleanup() override { delete this; } // 825c3b98
    // takes it from its lights and shadow group and frees the proxy and the static meshes
    void ReleaseSceneResources(); // 825c3a18

    FScene* Scene;                               // 0x04
    FPrimitiveSceneProxy* Proxy;                 // 0x08
    const class UPrimitiveComponent* Component;  // 0x0c
    const AActor* Owner;                         // 0x10
    TArray<FStaticMesh*> StaticMeshes;           // 0x14
    INT Id = -1;                                 // 0x20, in the scene
    // 0x24, in this order from the top bit
    BITFIELD bStatic : 1;                        // it never moves by itself
    BITFIELD bCastDynamicShadow : 1;
    BITFIELD bCastStaticShadow : 1;
    BITFIELD bAcceptsLights : 1;
    BITFIELD bAcceptsDynamicLights : 1;
    BITFIELD bSelfContainedLighting : 1;
    BITFIELD bUseAsOccluder : 1;
    BITFIELD bAllowApproximateOcclusion : 1;
    FBoxSphereBounds Bounds;                     // 0x28
    TArray<TRefCountPtr<class HHitProxy>> HitProxies; // 0x44
    INT HitProxyId = -1;                         // 0x50
    DWORD LightingChannels;                      // 0x54
    const class ULightEnvironmentComponent* LightEnvironment; // 0x58, null when it is off
    FName LevelName;                             // 0x5c
    FLightPrimitiveInteraction* LightList = nullptr; // 0x64
    FLinearColor UpperSkyColor{0.f, 0.f, 0.f, 1.f}; // 0x68, of all sky lights that reach it
    FLinearColor LowerSkyColor{0.f, 0.f, 0.f, 1.f}; // 0x78
    FPrimitiveSceneInfo* ShadowParent;               // 0x88
    FPrimitiveSceneInfo* FirstShadowChild = nullptr; // 0x8c
    FPrimitiveSceneInfo* NextShadowChild = nullptr;  // 0x90
#if defined(__vita__)
    mutable DWORD BakeSerial = 0; // the baked file BakeThing is a thing of (UnLevelBake.cpp)
    mutable INT BakeThing = -1;
#endif
};
// takes the meshes of a primitive that never change
struct FStaticPrimitiveDrawInterface {
    virtual void SetHitProxy(HHitProxy* hitProxy) = 0; // 0x00
    virtual void DrawMesh(const FMeshElement& mesh, FLOAT minDrawDistance, FLOAT maxDrawDistance) = 0; // 0x04
};

// in which passes a primitive takes part
struct FPrimitiveViewRelevance {
    BITFIELD bStaticRelevance : 1;
    BITFIELD bDynamicRelevance : 1;
    BITFIELD bDecalRelevance : 1;
    BITFIELD bUnrealEdBackgroundDPG : 1;
    BITFIELD bWorldDPG : 1;
    BITFIELD bForegroundDPG : 1;
    BITFIELD bUnrealEdForegroundDPG : 1;
    BITFIELD bTranslucentRelevance : 1;
    BITFIELD bDistortionRelevance : 1;
    BITFIELD bUsesSceneColor : 1;
    BITFIELD bForceDirectionalLight : 1; // lights without a position reach it even when they are in its light map

    FPrimitiveViewRelevance()
        : bStaticRelevance(0), bDynamicRelevance(0), bDecalRelevance(0), bUnrealEdBackgroundDPG(0), bWorldDPG(0), bForegroundDPG(0),
          bUnrealEdForegroundDPG(0), bTranslucentRelevance(0), bDistortionRelevance(0), bUsesSceneColor(0), bForceDirectionalLight(0)
    {
    }
    UBOOL GetDPG(DWORD group) const
    {
        switch (group) {
        case SDPG_UnrealEdBackground: return bUnrealEdBackgroundDPG;
        case SDPG_World: return bWorldDPG;
        case SDPG_Foreground: return bForegroundDPG;
        case SDPG_UnrealEdForeground: return bUnrealEdForegroundDPG;
        default: return 0;
        }
    }
    UBOOL IsRelevant() const { return bStaticRelevance || bDynamicRelevance; }
    void SetDPG(INT group, UBOOL relevant) // 821a71f8
    {
        switch (group) {
        case SDPG_UnrealEdBackground: bUnrealEdBackgroundDPG = relevant; break;
        case SDPG_World: bWorldDPG = relevant; break;
        case SDPG_Foreground: bForegroundDPG = relevant; break;
        case SDPG_UnrealEdForeground: bUnrealEdForegroundDPG = relevant; break;
        }
    }
};

// a decal as the rendering thread knows it. 0x14c bytes.
struct FDecalState {
    const class UDecalComponent* DecalComponent; // 0x00
    const UMaterialInstance* DecalMaterial;      // 0x04
    FVector OrientationVector;                   // 0x08, where the decal looks
    FVector HitLocation;                         // 0x14
    FVector HitNormal;                           // 0x20
    FVector HitTangent;                          // 0x2c
    FVector HitBinormal;                         // 0x38
    FVector2D Offset;                            // 0x44
    FLOAT Extent[3];                             // 0x4c
    FLOAT DepthBias;                             // 0x58
    FLOAT SlopeScaleDepthBias;                   // 0x5c
    INT SortOrder;                               // 0x60, those with a higher number are drawn later
    TArray<FPlane> Planes;                       // 0x64
    FMatrix Matrices[3];                         // 0x70
    FName HitBone;                               // 0x130
    TArray<AActor*> Filter;                      // 0x138
    BYTE Modes[2];                               // 0x144, the filter mode and the depth priority group
    BITFIELD Flags : 8;                          // 0x148, the top eight bits
};
struct FDecalInteraction {
    class UDecalComponent* Decal; // 0x00
    void* RenderData;             // 0x04
    FDecalState DecalState;       // 0x10, copied by 823fceb8
};

// what a primitive draws, owned by the rendering thread
#if defined(__vita__)
struct FOccluderTriangles {
    const BYTE* Vertices; // each starts with its position
    INT Stride, NumVertices;
    const void* Indices;
    INT NumIndices;
    UBOOL b32Bit;
    INT BaseVertex = 0; // what its indices count from
};
#endif
struct FPrimitiveSceneProxy {
    explicit FPrimitiveSceneProxy(const UPrimitiveComponent* component); // 823fca80
    virtual ~FPrimitiveSceneProxy();                                      // 0x00, 823fd0b8
    // makes what can be picked of the primitive, returns the one for all that has none of its own
    virtual HHitProxy* CreateHitProxies(const UPrimitiveComponent* component, TArray<TRefCountPtr<HHitProxy>>& hitProxies); // 0x04, 823fd2a8
    virtual void DrawStaticElements(FStaticPrimitiveDrawInterface* pdi) {} // 0x08
    virtual void DrawDynamicElements(struct FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) {} // 0x0c
    virtual void DrawDecalElements(FCommandContextRHI* context, struct FPrimitiveDrawInterface* opaquePDI,
                                   struct FPrimitiveDrawInterface* translucentPDI, const FSceneView* view, BYTE depthPriorityGroup,
                                   UBOOL bTranslucentReceiverPass) {} // 0x10
    // the volumes that the light throws behind the primitive
    virtual void DrawShadowVolumes(class FShadowVolumeDrawInterface* svdi, const FSceneView* view, const FLightSceneInfo* light, BYTE depthPriorityGroup) {} // 0x14
    virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) { return {}; } // 0x18
    // comes before the primitive is drawn in a view
    virtual void PreRenderView(const FSceneView* view, UBOOL bFirstView) {} // 0x1c
    virtual void GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped) // 0x20
    {
        bDynamic = 1;
        bRelevant = 1;
        bLightMapped = 0;
    }
    virtual UBOOL CreateRenderThreadResources() { return 1; }  // 0x24
    virtual void OnDetachLight(const FLightSceneInfo* light) {} // 0x28
    virtual DWORD GetMemoryStatType() const { return 0; }      // 0x2c
    virtual DWORD GetMemoryFootprint() const = 0;              // 0x30
    virtual void GetTransforms(const FSceneView* view, FMatrix& localToWorld, FMatrix& worldToLocal) const {} // 0x34
    virtual UBOOL ReleaseRenderThreadResources() { return 1; } // 0x38
#if defined(__vita__)
    // the triangles of one of its static meshes in memory the cpu can read. 0 when there are none
    virtual UBOOL GetOccluder(const FMeshElement& mesh, struct FOccluderTriangles& triangles) const { return 0; }
#endif
    BYTE GetDepthPriorityGroup(const FSceneView* view) const;  // 82402bf0
    UBOOL IsShown(const FSceneView* view) const;               // 823fd7a8

    struct FPrimitiveSceneInfo* PrimitiveSceneInfo = nullptr; // 0x04
    TArray<FDecalInteraction*> Decals;                        // 0x08, owned
    // 0x14, in this order from the top bit
    BITFIELD bHiddenGame : 1;
    BITFIELD bHiddenEditor : 1;
    BITFIELD bIsNavigationPoint : 1;
    BITFIELD bOnlyOwnerSee : 1;
    BITFIELD bOwnerNoSee : 1;
    BITFIELD bMovable : 1;
    BITFIELD bUseViewOwnerDepthPriorityGroup : 1;
    BITFIELD DepthPriorityGroup : 3;
    BITFIELD ViewOwnerDepthPriorityGroup : 3;
    TArray<const AActor*> Owners; // 0x18, the owner and its owners when only some of the players see it
    FLOAT CullDistance;           // 0x24

private:
    UBOOL IsOwnedByViewer(const FSceneView* view) const;
};

struct FParticleSystemSceneProxy : FPrimitiveSceneProxy {
    explicit FParticleSystemSceneProxy(const UParticleSystemComponent* component); // 82589d90
    ~FParticleSystemSceneProxy() override; // 8258a088
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override; // 8258a0f0
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override; // 82590e40
    // the vertex factories of the emitters
    UBOOL CreateRenderThreadResources() override;  // 8258a418
    UBOOL ReleaseRenderThreadResources() override; // 8258a658
    DWORD GetMemoryStatType() const override { return 0x3ee; } // 82590e38
    DWORD GetMemoryFootprint() const override;     // 82590e08
    // 0x3c to 0x4c, one for each type of emitter
    virtual void RenderSprite(FDynamicSpriteEmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg); // 8258a8c0
    virtual void RenderSubUV(FDynamicSubUVEmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg);   // 8258ac70
    virtual void RenderMesh(FDynamicMeshEmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg);     // 8258b020
    virtual void RenderBeam(FDynamicBeam2EmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg);    // 8258bf28
    virtual void RenderTrail(FDynamicTrail2EmitterData* data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg);  // 8258c250

    void UpdateData(FParticleDynamicData* data);     // 8258a758
    void SetDynamicData(FParticleDynamicData* data); // 8258a820, on the rendering thread

    const AActor* Owner;                             // 0x28
    UBOOL bSelected;                                 // 0x2c
    FMatrix LocalToWorld;                            // 0x30
    FLOAT LocalToWorldDeterminant;                   // 0x70
    FMatrix WorldToLocal;                            // 0x80
    FMatrix PreviousLocalToWorld;                    // 0xc0
    FLOAT CullDistance;                              // 0x100
    FBoxSphereBounds Bounds;                         // 0x104
    BITFIELD bCastShadow : 1;                        // 0x120
    BITFIELD bHasTranslucency : 1;
    BITFIELD bHasDistortion : 1;
    BITFIELD bUsesSceneColor : 1;
    FParticleDynamicData* DynamicData = nullptr;     // 0x124
    FParticleDynamicData* LastDynamicData = nullptr; // 0x128
    const FMaterialInstance* SelectedWireframeMaterial;   // 0x12c
    const FMaterialInstance* DeselectedWireframeMaterial; // 0x144
    BYTE LODMethod;                                  // 0x15c
    FLOAT PendingLODDistance = 0.f;                  // 0x160, from the camera

private:
    void SetupVertexFactory(FParticleVertexFactory& factory, const FDynamicSpriteEmitterDataBase& data) const;
    void GetAxisLockVectors(const FDynamicSpriteEmitterDataBase& data, FVector& up, FVector& right) const; // 825904f8
    void SetupElement(FMeshElement& element, const FDynamicSpriteEmitterDataBase& data, BYTE dpg) const;
    template<class T, class VertexType>
    void RenderQuads(T& data, FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE dpg, BYTE particleType);

    INT FillBeamIndices(FDynamicBeam2EmitterData& data);                                       // 8258c538
    void FillBeamVertices(FDynamicBeam2EmitterData& data, const FSceneView* view);             // 8258c918
    void FillNoiseBeamVertices(FDynamicBeam2EmitterData& data, const FSceneView* view);        // 8258d5a0
    INT FillTrailIndices(FDynamicTrail2EmitterData& data, const FSceneView* view);             // 8258ef58
    void FillTrailVertices(FDynamicTrail2EmitterData& data, const FSceneView* view);           // 8258f4f8
};

// a material in one colour, for lines
struct FColoredMaterialInstance final : FMaterialInstance { // 820fb1e8
    FColoredMaterialInstance(const FMaterialInstance* parent, const FLinearColor& color) : Parent(parent), Color(color) {}
    const FMaterial* GetMaterial() const override { return Parent->GetMaterial(); }
    UBOOL GetVectorValue(const FName& name, FLinearColor& value) const override
    {
        if (name == FName(TEXT("Color"))) {
            value = Color;
            return 1;
        }
        return Parent->GetVectorValue(name, value);
    }
    UBOOL GetScalarValue(const FName& name, FLOAT& value) const override { return Parent->GetScalarValue(name, value); }
    UBOOL GetTextureValue(const FName& name, const void*& value) const override { return Parent->GetTextureValue(name, value); }
    const FMaterialInstance* Parent;
    FLinearColor Color;
};
// the colour in the editor, dimmed when the object is not selected
FLinearColor GetSelectionColor(const FLinearColor& color, UBOOL bSelected); // 823eb118
// draws an element in the mode of the frame: with its material, as lines, or coloured by level or property.
// lightingType is that of FDynamicMeshEmitterData::FElement
void DrawRichMesh(struct FPrimitiveDrawInterface* pdi, const FMeshElement& mesh, const FLinearColor& wireframeColor,
                  const FLinearColor& levelColor, const FLinearColor& propertyColor, DWORD lightingType,
                  FPrimitiveSceneInfo* sceneInfo, UBOOL bSelected); // 823eb210
