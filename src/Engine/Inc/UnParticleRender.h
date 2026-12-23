// how the particles reach the device: their vertices, vertex factories and the calls that draw them.
#pragma once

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

constexpr QWORD SHOW_Wireframe = QWORD(1) << 11;
constexpr QWORD SHOW_Lighting = QWORD(1) << 13;
constexpr QWORD SHOW_Editor = QWORD(1) << 32;
constexpr QWORD SHOW_Bounds = QWORD(1) << 37;
constexpr QWORD SHOW_NavigationNodes = QWORD(1) << 57;
constexpr QWORD SHOW_Particles = QWORD(1) << 58;

// the settings of a frame and the point it is seen from
struct FSceneViewFamily {
    QWORD ShowFlags; // 0x14
};
struct FSceneView {
    const FSceneViewFamily* Family; // 0x0
    AActor* ViewActor;              // 0xc
    FMatrix ViewMatrix;             // 0x40
    FMatrix ProjectionMatrix;       // 0x80
    FMatrix ViewProjectionMatrix;   // 0x100
    FMatrix InvViewProjectionMatrix; // 0x140
    FVector ViewOrigin;             // 0x180
    FLOAT ViewOriginW;              // 0x18c, 0 for a view without perspective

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
    const void* LightCacheInterface = nullptr;          // 0x1c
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
    FVector2D ShadowCoordinateBias{};       // 0x08
    FVector2D ShadowCoordinateScale{};      // 0x10
};
struct FLightSceneInfo;
// the light that is baked for a mesh
struct FLightCacheInterface {
    virtual FLightInteraction GetInteraction(const FLightSceneInfo* light) const = 0; // 0x00
};
struct FLightSceneInfo {
    FGuid LightGuid;            // 0x14
    FGuid LightmapGuid;         // 0x24
    FVector Origin;             // 0xb0
    BYTE bShowsInteractions;    // 0x114
};
// a light and a primitive that it reaches
struct FLightPrimitiveInteraction {
    const FLightSceneInfo* Light;                  // 0x04
    const FLightPrimitiveInteraction* NextLight;   // 0x1c, of the same primitive
};
struct FPrimitiveSceneInfo {
    FBoxSphereBounds Bounds;                     // 0x28
    const FLightPrimitiveInteraction* LightList; // 0x64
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
    BITFIELD bUnused : 1;

    FPrimitiveViewRelevance()
        : bStaticRelevance(0), bDynamicRelevance(0), bDecalRelevance(0), bUnrealEdBackgroundDPG(0), bWorldDPG(0), bForegroundDPG(0),
          bUnrealEdForegroundDPG(0), bTranslucentRelevance(0), bDistortionRelevance(0), bUsesSceneColor(0), bUnused(0)
    {
    }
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
    DWORD Extent[6];                             // 0x4c
    TArray<FPlane> Planes;                       // 0x64
    FMatrix Matrices[3];                         // 0x70
    FLOAT DepthBias;                             // 0x130
    FLOAT SlopeScaleDepthBias;                   // 0x134
    TArray<INT> HitNodeIndices;                  // 0x138
    BYTE Modes[2];                               // 0x144
    BITFIELD Flags : 8;                          // 0x148, the top eight bits
};
struct FDecalInteraction {
    class UDecalComponent* Decal; // 0x00
    void* RenderData;             // 0x04
    FDecalState DecalState;       // 0x10, copied by 823fceb8
};

// what a primitive draws, owned by the rendering thread
struct FPrimitiveSceneProxy {
    explicit FPrimitiveSceneProxy(const UPrimitiveComponent* component); // 823fca80
    virtual ~FPrimitiveSceneProxy();                                      // 0x00, 823fd0b8
    virtual void DrawDynamicElements(struct FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) {} // 0x0c
    virtual void DrawDecalElements(FCommandContextRHI* context, struct FPrimitiveDrawInterface* opaquePDI,
                                   struct FPrimitiveDrawInterface* translucentPDI, const FSceneView* view, BYTE depthPriorityGroup,
                                   UBOOL bTranslucentReceiverPass) {} // 0x10
    virtual FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) { return {}; } // 0x18
    virtual void GetLightRelevance(const FLightSceneInfo* light, UBOOL& bDynamic, UBOOL& bRelevant, UBOOL& bLightMapped) // 0x20
    {
        bDynamic = 1;
        bRelevant = 1;
        bLightMapped = 0;
    }
    virtual UBOOL CreateRenderThreadResources() { return 1; }  // 0x24
    virtual DWORD GetMemoryFootprint() const = 0;              // 0x30
    virtual UBOOL ReleaseRenderThreadResources() { return 1; } // 0x38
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
