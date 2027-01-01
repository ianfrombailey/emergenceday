// the scene as the renderer sees it: what each depth group has to draw, and the shadows that are cast into a depth picture.
#pragma once

#include "UnDrawingPolicy.h"
#include "UnBatchedElements.h"
#include "UnParticle.h"
#include "UnScene.h"
#include "UnBitArray.h"
#include "UnHitProxies.h"

#include <mutex>

class FSceneRenderer;
struct FFirstLights;
struct FViewInfo;
// how a light sees the sphere of a shadow, 0xc8 bytes
struct FProjectedShadowInitializer {
    FMatrix PreSubjectMatrix;  // 0x00, from the light to the subject
    FMatrix SubjectMatrix;     // 0x40
    FMatrix PostSubjectMatrix; // 0x80, from the subject to the end of the light
    FLOAT MaxSubjectDepth;     // 0xc0
    BITFIELD bDirectionalLight : 1; // 0xc4
};
// a shadow that is drawn into the depth picture of a light and then over the scene
struct FProjectedShadowInfo {
    static constexpr INT Border = 5; // free pixels around the shadow in the depth picture
    static constexpr INT DepthTextureSize = 864;

    const FLightSceneInfo* LightSceneInfo; // 0x00
    const FPrimitiveSceneInfo* SubjectSceneInfo; // 0x04
    FMatrix SubjectMatrix;                 // 0x10, from the world to the depth picture while it is drawn
    FMatrix SubjectAndReceiverMatrix;      // 0x50, from the world to the depth picture
    FMatrix ReceiverMatrix;                // 0x90, from the world to the box that takes the shadow
    FMatrix InvReceiverMatrix;             // 0xd0, from the space of its box to the world
    FLOAT MaxSubjectDepth;                 // 0x110
    DWORD X;                               // 0x144, place in the depth picture
    DWORD Y;                               // 0x148
    DWORD Resolution;                      // 0x14c
    FLOAT FadeAlpha;                       // 0x150
    // 0x154, in this order from the top bit
    BITFIELD bAllocated : 1; // it has a place in the depth picture of this pass
    BITFIELD bRendered : 1;  // it was drawn in this depth group
    BITFIELD bDirectionalLight : 1;
    BITFIELD bPreShadow : 1; // 0x10000000, only the primitives in ReceiverPrimitives get it
    BITFIELD bAhead : 1;     // its depth was drawn before the frame's passes and waits in its place of the depth picture
    BITFIELD bCut : 1;       // left out of this frame: more shadows were seen than the frame draws

    FProjectedShadowInfo(const FLightSceneInfo* light, const FPrimitiveSceneInfo* subject, const FProjectedShadowInitializer& initializer, UBOOL preShadow,
                         DWORD resolution, FLOAT fadeAlpha); // 825bba60

    // from the position on the screen with the depth of the scene to the depth picture
    FMatrix GetScreenToShadowMatrix(const FSceneView& view) const;
    // the primitive casts this shadow
    void AddSubjectPrimitive(const FPrimitiveSceneInfo* primitive); // 825bc8a0
    // draws what casts it into its place of the depth picture
    void RenderDepth(FCommandContextRHI* context, const FSceneRenderer& renderer, DWORD depthPriorityGroup) const; // 825bbc40
    // darkens what lies behind it in the view
    void RenderProjection(FCommandContextRHI* context, const FViewInfo& view) const; // 825bbfd8
    // something casts it
    const FPrimitiveSceneInfo* GetFirstDynamicSubject() const { return DynamicSubjectPrimitives.Num() ? DynamicSubjectPrimitives(0) : nullptr; }
    UBOOL HasSubjectPrimitives() const { return DynamicSubjectPrimitives.Num() > 0 || SubjectStaticMeshes.NumMeshes() > 0; } // 825bc990

    TArray<const FPrimitiveSceneInfo*> ReceiverPrimitives;                 // 0x164
    FConvexVolume SubjectFrustum;                                          // 0x114, what can cast it
    FConvexVolume ReceiverFrustum;                                         // 0x12c, the space of its box

private:
    TArray<const FPrimitiveSceneInfo*> DynamicSubjectPrimitives;           // 0x158, they draw themselves
    TStaticMeshDrawList<FShadowDepthDrawingPolicy> SubjectStaticMeshes;    // 0x170
};

// the pixel shader for what casts this shadow, null for the disc's (UnSceneShadowProjection.cpp)
FRHIPixelShader* GetShadowDepthPixelShader(const FProjectedShadowInfo& shadow);

// finds places for rectangles in a texture. each node is split in two until a part has the size that was asked for.
class FTextureLayout {
public:
    FTextureLayout(DWORD minSizeX, DWORD minSizeY, DWORD maxSizeX, DWORD maxSizeY, UBOOL bPowerOfTwo);

    // 0 when there is no free place
    UBOOL AddElement(DWORD& outX, DWORD& outY, DWORD sizeX, DWORD sizeY); // 82538598

    DWORD SizeX;             // 0x00, what is used of it
    DWORD SizeY;             // 0x04
    BITFIELD bPowerOfTwoSize : 1; // 0x08

private:
    struct FNode {
        INT ChildA = -1; // 0x00
        INT ChildB = -1; // 0x04
        WORD MinX;       // 0x08
        WORD MinY;       // 0x0a
        WORD SizeX;      // 0x0c
        WORD SizeY;      // 0x0e
        UBOOL bUsed = 0; // 0x10
    };
    TArray<FNode> Nodes; // 0x0c

    INT AddNode(DWORD minX, DWORD minY, DWORD sizeX, DWORD sizeY);
    // the first pass stays inside the part that is used already
    INT AddSurface(INT node, DWORD sizeX, DWORD sizeY, UBOOL bAllowGrowth); // 825386f8
};

// what the scene has to draw in one depth group, 0xa8 bytes
struct FSceneDepthPriorityGroup {
    TStaticMeshDrawList<FDepthDrawingPolicy> DepthDrawList;       // 0x00
    TStaticMeshDrawList<TEmissiveDrawingPolicy<FNoLightMapPolicy>> EmissiveDrawList;                   // 0x1c
    TStaticMeshDrawList<TEmissiveDrawingPolicy<FVertexLightMapPolicy>> EmissiveVertexLightMapDrawList; // 0x38
    TStaticMeshDrawList<TEmissiveDrawingPolicy<FLightMapTexturePolicy>> EmissiveLightMapTextureDrawList; // 0x54
    TStaticMeshDrawList<FVelocityDrawingPolicy> VelocityDrawList; // 0x8c
};

// the lights and primitives that only light each other
struct FLightEnvironmentSceneInfo {
    TArray<FPrimitiveSceneInfo*> Primitives; // 0x00
    TArray<FLightSceneInfo*> Lights;         // 0x0c
};
// a capture of the scene and what draws it
struct FCaptureSceneInfo {
    class FSceneCaptureProbe* Probe;         // 0x00
    const USceneCaptureComponent* Component; // 0x04
    INT Id = -1;                             // 0x08, in the scene
    class FScene* Scene = nullptr;           // 0x0c

    void RemoveFromScene(); // 825c3be0
};
// the actors a view has seen in its last frame, vtable 8212f39c. the game thread asks for it.
class FActorVisibilityHistory {
public:
    virtual ~FActorVisibilityHistory() = default; // 0x00, 82554f30
#if defined(__vita__)
    // a list, filled once for each primitive seen and asked a few times a frame at most
    explicit FActorVisibilityHistory(INT room = 0) { Actors.Empty(room); }
    virtual UBOOL WasActorVisible(const AActor* actor) const
    {
        for (INT i = 0; i < Actors.Num(); i++)
            if (Actors(i) == actor)
                return 1;
        return 0;
    }
    void AddActor(const AActor* actor)
    {
        // the parts of an actor mostly stand behind one another
        if (!Actors.Num() || Actors(Actors.Num() - 1) != actor)
            Actors.AddItem(actor);
    }

private:
    TArray<const AActor*> Actors;
#else
    virtual UBOOL WasActorVisible(const AActor* actor) const { return Actors.Find(actor) != nullptr; } // 0x04, 82554ec8
    void AddActor(const AActor* actor) { Actors.Set(actor, 1); }

private:
    TMap<const AActor*, INT> Actors; // 0x04, only the keys count
#endif
};
extern std::mutex GActorVisibilityMutex; // held while a history is changed or asked

// a layer of fog, 0x24 bytes
struct FHeightFogSceneInfo {
    const UHeightFogComponent* Component; // 0x00
    FLOAT Height;                         // 0x04
    FLOAT Density;                        // 0x08
    FLinearColor LightColor;              // 0x0c
    FLOAT ExtinctionDistance;             // 0x1c
    FLOAT StartDistance;                  // 0x20

    explicit FHeightFogSceneInfo(const UHeightFogComponent* component);
};
class FScene final : public FSceneInterface {
public:
    explicit FScene(UWorld* world) : World(world) {} // 82547570
    virtual ~FScene() = default;                     // 0x2c, 825479e8

    void AddPrimitive(UPrimitiveComponent* primitive) override;         // 82546318
    void RemovePrimitive(UPrimitiveComponent* primitive) override;      // 82546600
    void AddLight(ULightComponent* light) override;                     // 82546930
    void RemoveLight(ULightComponent* light) override;                  // 82546b90
    void AddSceneCapture(USceneCaptureComponent* capture) override;     // 82547130
    void RemoveSceneCapture(USceneCaptureComponent* capture) override;  // 82547310
    void AddHeightFog(UHeightFogComponent* fog) override;               // 0x18
    void RemoveHeightFog(UHeightFogComponent* fog) override;            // 0x1c
    void Release() override;                                            // 0x20
    // waits for the rendering thread
    void GetRelevantLights(UPrimitiveComponent* primitive, TArray<const ULightComponent*>* relevantLights) override; // 0x24
    UWorld* GetWorld() override { return World; }                       // 0x28

    UWorld* World; // 0x04
    FSceneDepthPriorityGroup DepthPriorityGroups[SDPG_UnrealEdForeground + 1]; // 0x08

    TSparseArray<FPrimitiveSceneInfo*> Primitives; // 0x2a8
    TSparseArray<FCaptureSceneInfo*> SceneCaptures; // 0x2cc
    TSparseArray<FLightSceneInfo*> Lights;         // 0x2f0
    TSparseArray<FStaticMesh*> StaticMeshes;       // 0x314
    TMap<const ULightEnvironmentComponent*, FLightEnvironmentSceneInfo> LightEnvironments; // 0x344
    TArray<FHeightFogSceneInfo> HeightFogs;        // 0x338, the highest first

#if defined(__vita__)
    // where each primitive is, by its id, close together: a frame asks thousands of them whether they are in the view, and the
    // primitives themselves lie all over the memory. a primitive never moves, a moved one is added anew
    struct FPlace {
        FVector Origin;
        FLOAT Radius;
        FVector Extent;
        DWORD bStatic;
    };
    TArray<FPlace> Places;
#endif
    void AddPrimitive_RenderThread(FPrimitiveSceneInfo* primitive); // 82545e38
    void RemovePrimitive_RenderThread(FPrimitiveSceneInfo* primitive);
    void AddLight_RenderThread(FLightSceneInfo* light);
    void RemoveLight_RenderThread(FLightSceneInfo* light);
    void AddSceneCapture_RenderThread(FCaptureSceneInfo* capture);
    void RemoveSceneCapture_RenderThread(FCaptureSceneInfo* capture);
    void AddHeightFog_RenderThread(FHeightFogSceneInfo fog);
    void RemoveHeightFog_RenderThread(const UHeightFogComponent* fog);
    FLightEnvironmentSceneInfo& GetLightEnvironmentSceneInfo(const ULightEnvironmentComponent* lightEnvironment); // 82545d08
    void AddStaticMeshToEmissiveLists(FStaticMesh* mesh); // 825d1068
    // a mesh that can move on the screen by itself
    void AddStaticMeshToVelocityList(FStaticMesh* mesh); // 825cfa68
};

// the height fog in up to four layers
struct FSceneViewFog {
    FLOAT MinHeight[4];           // 0x474
    FLOAT MaxHeight[4];           // 0x484
    FLOAT DistanceScale[4];       // 0x494
    FLOAT ExtinctionDistance[4];  // 0x4a4
    FLinearColor InScattering[4]; // 0x4b4
    FLOAT StartDistance[4];       // 0x4f4
};
extern const FSceneViewFog GNoFog; // 821339ac

// a rectangle over all of the viewport, a corner is two floats
constexpr INT ViewportVertexStride = 2 * sizeof(FLOAT);
struct FRHIVertexDeclaration* GetViewportVertexDeclaration();
void DrawViewportQuad(FCommandContextRHI* context);

// a mesh that belongs to the view, not to a primitive
struct FViewMeshElement : FMeshElement {
    INT HitProxyId; // 0x100
};
struct FSortedPrimitive {
    const FPrimitiveSceneInfo* Primitive; // 0x00
    FLOAT SortKey;                        // 0x04
};
struct FViewInfo;
// what one light reaches in one view and one depth group, 0x14 bytes
struct FVisibleLightDPGInfo {
    TArray<const FPrimitiveSceneInfo*> VisibleDynamicPrimitives; // 0x00
    INT NumVisiblePrimitives = 0;                                // 0x0c, those with static meshes too
    UBOOL bHasVisibleModulatedPrimitives = 0;                    // 0x10, they only take its shadows
};
struct FVisibleLightInfo {
    FVisibleLightDPGInfo DPGInfo[4];
};
// what one view draws of the translucent primitives in one depth group, sorted
struct FTranslucentPrimitiveSet {
    TArray<FSortedPrimitive> Primitives;           // 0x00
    TArray<FSortedPrimitive> SceneColorPrimitives; // 0x0c, they read the picture so far

    UBOOL Draw(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup) const; // 825d4458
};
// a view with what the renderer found out about it, 0x580 bytes
// when an object or the camera has moved so far that its blur starts again
struct FMotionBlurParameters {
    FLOAT Amount;               // 0x00
    FLOAT MaxVelocity;          // 0x04
    FLOAT RotationThreshold;    // 0x08
    FLOAT TranslationThreshold; // 0x0c
};
// an effect of the post process chain as the rendering thread draws it
struct FViewInfo;
struct FPostProcessSceneProxy {
    explicit FPostProcessSceneProxy(const class UPostProcessEffect& effect);
    virtual ~FPostProcessSceneProxy() = default; // 0x00
    // 1 when it reads the velocities. it can set how they are made.
    virtual UBOOL RequiresVelocities(FMotionBlurParameters& parameters) const { return 0; } // 0x08

    virtual UBOOL Render(FCommandContextRHI* context, DWORD depthPriorityGroup, FViewInfo& view, const FMatrix& canvasTransform) = 0; // 0x04

    // 0x04, in this order from the top bit
    BITFIELD DepthPriorityGroup : 3;
    BITFIELD bTerminatesPostProcessChain : 1; // it is the last one and draws to the target of the family
};
// counts the pixels of what is drawn while it is open
using FOcclusionQueryRHIRef = TRefCountPtr<FRHIResource>;
DWORD RHIGetOcclusionQueryResult(FRHIResource* query); // 825a4300, waits for it
FOcclusionQueryRHIRef RHICreateOcclusionQuery();       // 822301f8
void RHIBeginOcclusionQuery(FCommandContextRHI* context, FRHIResource* query); // 822304a0
void RHIEndOcclusionQuery(FCommandContextRHI* context, FRHIResource* query);
// a shadow in a frame, to find its query in the next one
struct FShadowQueryKey {
    const UPrimitiveComponent* Primitive; // 0x00
    const ULightComponent* Light;         // 0x04
    UBOOL bPreShadow;                     // 0x08

    bool operator==(const FShadowQueryKey& other) const { return Primitive == other.Primitive && Light == other.Light && bPreShadow == other.bPreShadow; }
};
// the original mixes the bits more (82491410)
inline DWORD GetTypeHash(const FShadowQueryKey& key) { return HashCombine(key.bPreShadow, HashCombine(GetTypeHash(key.Primitive), GetTypeHash(key.Light))); } // 82491410
class FViewOcclusionQueries final : public FRenderResource {
public:
    TMap<FShadowQueryKey, FOcclusionQueryRHIRef> Shadows;                // 0x14
    TMap<const UPrimitiveComponent*, FOcclusionQueryRHIRef> Primitives;  // 0x28

    FViewOcclusionQueries() { Init(); } // 82544ed8
    ~FViewOcclusionQueries() override { Release(); }
    // 82544f58: a lost device takes the queries with it
    void ReleaseDynamicRHI() override
    {
        Shadows.Empty();
        Primitives.Empty();
    }
};
// what the renderer keeps of a view from one frame to the next
struct FSceneRenderViewState final : FSceneViewState {
    FViewOcclusionQueries QuerySets[2];                       // 0x04, only the first is used
    FViewOcclusionQueries* OcclusionQueries = &QuerySets[0];  // 0x7c, those of the last frame
    TMap<const UPrimitiveComponent*, INT> OccludedPrimitives; // 0x84, only the keys count

    // for the motion blur. those of the last frame move on only when the time does.
    FMatrix PendingPrevProjectionMatrix = MatrixIdentity; // 0xa0
    FMatrix PrevProjectionMatrix = MatrixIdentity;        // 0xe0
    FMatrix PendingPrevViewMatrix = MatrixIdentity;       // 0x120
    FMatrix PrevViewMatrix = MatrixIdentity;              // 0x160
    FLOAT LastRenderTime = 0.f;                           // 0x1a0

    FSceneRenderViewState() { MotionBlurTimeScale = 1.f; } // 82544fe8

    // the last frame was the same as this one
    void ResetPreviousMatrices(const FSceneView& view);

    UBOOL IsOccluded(const UPrimitiveComponent* component) const { return OccludedPrimitives.Find(component) != nullptr; } // 824934a0
};
struct FViewInfo : FSceneView {
    // a view of the game thread for the renderer
    explicit FViewInfo(const FSceneView& view); // 82550968
    // takes what FSceneView takes. nothing is visible, there is no fog and nothing has moved since the last frame.
    FViewInfo(const FSceneViewFamily* family, FSceneViewStateInterface* state, FSynchronizedActorVisibilityHistory* visibility, AActor* viewActor,
              const UPostProcessChain* chain, const FPostProcessSettings* settings, FViewElementDrawer* drawer, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY,
              const FMatrix& view, const FMatrix& projection, const FLinearColor& background, const FLinearColor& overlay, const FLinearColor& colorScale,
              const TArray<const FPrimitiveSceneInfo*>& hidden); // 82550460

    FBitArray PrimitiveVisibilityMap;                          // 0x1dc
    FBitArray PrimitiveFrustumMap;                             // 0x1e8, before the queries of the last frame hide some
    TArray<FPrimitiveViewRelevance> PrimitiveViewRelevanceMap; // 0x1f4
    FBitArray StaticMeshVisibilityMap;                         // 0x200
    FBitArray StaticMeshOccluderMap;                           // 0x20c, those that are drawn into the depth first
    FBitArray StaticMeshVelocityMap;                           // 0x218
    TArray<const FPrimitiveSceneInfo*> VisibleDynamicPrimitives; // 0x224
    TArray<const FPrimitiveSceneInfo*> VisibleDecalPrimitives[4]; // 0x248, by depth group
    TArray<const FPrimitiveSceneInfo*> DistortionPrimitives[4];   // 0x2d8
    FBitArray ProjectedShadowVisibilityMap;                    // 0x1d0, by place in the list of the renderer
    TArray<FVisibleLightInfo> VisibleLightInfos;               // 0x308, by number of the light
    FTranslucentPrimitiveSet TranslucentPrimitives[4];         // 0x278, by depth group
    TArray<FViewMeshElement*> MeshElements[4];                 // 0x434
    FBatchedElements BatchedElements[4];                       // 0x314, the lines and sprites of the view itself
    BITFIELD TranslucentMeshGroups : 4;                        // 0x464, a bit for each group that has some in MeshElements
    BITFIELD DistortionMeshGroups : 4;
    TArray<FDynamicPrimitiveResource*> DynamicResources;       // 0x468
    FSceneViewFog Fog;                                         // 0x474
    UBOOL bNeedsVelocities = 0;                                    // 0x504
    UBOOL bIgnoreLastFrameOcclusion = 0;                           // 0x508, the view has jumped
    TArray<FOcclusionQueryRHIRef> ShadowQueries;                   // 0x230, like the list of the renderer
    TArray<FOcclusionQueryRHIRef> PrimitiveQueries;                // 0x23c, by number in the scene
    INT NumVisibleStaticMeshes = 0;                                // 0x56c
    INT NumVisibleDynamicPrimitives = 0;                           // 0x570
    UBOOL bGammaCorrected = 0;                                     // 0x50c, an effect has made the picture for the display, in the light attenuation or in the target
    UBOOL IsOccluded(const FPrimitiveSceneInfo* primitive) const
    {
        return State && static_cast<const FSceneRenderViewState*>(State)->IsOccluded(primitive->Component);
    }
    FLOAT MotionBlurRotationThreshold = 45.f;                      // 0x558
    FLOAT MotionBlurTranslationThreshold = 10000.f;                // 0x55c
    TArray<FPostProcessSceneProxy*> PostProcessSceneProxies;       // 0x560

    ~FViewInfo(); // 825511d8, with what was made for the view
    FViewInfo(const FViewInfo&) = delete;
    FViewInfo& operator=(const FViewInfo&) = delete;
};
// the meshes of the view itself. they return 1 when something was drawn.
UBOOL DrawViewElementsEmissive(FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup); // 82557338
UBOOL DrawViewElementsTranslucent(FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup); // 825d65b8

// draws the meshes a primitive makes for the frame at once, the lines and sprites together at the end
template <class DrawingPolicyFactory>
class TDynamicPrimitiveDrawer final : public FPrimitiveDrawInterface {
public:
    using ContextType = typename DrawingPolicyFactory::ContextType;

    // 825d5290
    TDynamicPrimitiveDrawer(FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup, const ContextType& drawingContext, UBOOL preFog)
        : ViewInfo(&view), Context(context), DepthPriorityGroup(depthPriorityGroup), DrawingContext(drawingContext), bPreFog(preFog), bDrawn(0)
    {
        View = &view;
    }
    // 825d5330
    ~TDynamicPrimitiveDrawer()
    {
        BatchedElements.Draw(Context, ViewInfo->ViewProjectionMatrix, static_cast<INT>(ViewInfo->SizeX), static_cast<INT>(ViewInfo->SizeY),
                             (ViewInfo->Family->ShowFlags & SHOW_HitProxies) != 0, 1.f);
        for (INT i = 0; i < DynamicResources.Num(); i++)
            delete DynamicResources(i);
    }
    TDynamicPrimitiveDrawer(const TDynamicPrimitiveDrawer&) = delete;
    TDynamicPrimitiveDrawer& operator=(const TDynamicPrimitiveDrawer&) = delete;

    void SetPrimitive(const FPrimitiveSceneInfo* primitive)
    {
        Primitive = primitive;
        HitProxyId = primitive->HitProxyId;
#if defined(__vita__)
        NoteDrawnPrimitive(primitive);
#endif
    }
    UBOOL HasDrawn() const { return bDrawn; }

    // 825c2f50
    void RegisterDynamicResource(FDynamicPrimitiveResource* resource) override
    {
        DynamicResources.AddItem(resource);
        resource->InitPrimitiveResource();
    }
    void SetHitProxy(HHitProxy* hitProxy) override { HitProxyId = hitProxy ? hitProxy->Id : -1; } // 82555ff0
    // 82556530
    void DrawSprite(const FVector& position, FLOAT sizeX, FLOAT sizeY, FTexture* texture, const FLinearColor& color, BYTE depthPriority) override
    {
        if (depthPriority != DepthPriorityGroup)
            return;
        BatchedElements.AddSprite(position, sizeX, sizeY, texture, color, HitProxyId);
        bDrawn = 1;
    }
    // 82556580
    void DrawLine(const FVector& start, const FVector& end, const FLinearColor& color, BYTE depthPriority) override
    {
        if (depthPriority != DepthPriorityGroup)
            return;
        BatchedElements.AddLine(start, end, color, HitProxyId);
        bDrawn = 1;
    }
    // 825565d0
    void DrawPoint(const FVector& position, const FLinearColor& color, FLOAT pointSize, BYTE depthPriority) override
    {
        if (depthPriority != DepthPriorityGroup)
            return;
        BatchedElements.AddPoint(position, pointSize, color, HitProxyId);
        bDrawn = 1;
    }
    // 825d55f8
    void DrawMesh(const FMeshElement& mesh) override
    {
        if (mesh.DepthPriorityGroup != DepthPriorityGroup)
            return;
        const INT sides = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 2 : 1;
        for (INT backFace = 0; backFace < sides; backFace++)
            bDrawn |= DrawingPolicyFactory::DrawDynamicMesh(Context, *ViewInfo, DrawingContext, mesh, backFace, bPreFog, Primitive, HitProxyId) != 0;
    }

private:
    const FViewInfo* ViewInfo;                    // 0x08
    FCommandContextRHI* Context;                  // 0x0c
    DWORD DepthPriorityGroup;                     // 0x10
    ContextType DrawingContext;                   // 0x14
    const FPrimitiveSceneInfo* Primitive = nullptr; // 0x18
    INT HitProxyId = -1;                          // 0x1c
    FBatchedElements BatchedElements;             // 0x20
    TArray<FDynamicPrimitiveResource*> DynamicResources; // 0x68
    BITFIELD bPreFog : 1;                         // 0x74
    BITFIELD bDrawn : 1;
};
struct FNoDrawingContext {};
struct FTranslucencyDrawingPolicyFactory {
    using ContextType = FNoDrawingContext;
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType&, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog,
                                 const FPrimitiveSceneInfo*, INT)
    {
        return DrawDynamicTranslucent(context, view, mesh, bBackFace, bPreFog);
    }
};
// only what covers the scene behind it
struct FEmissiveDrawingPolicyFactory {
    using ContextType = FNoDrawingContext;
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType&, const FMeshElement& mesh, UBOOL bBackFace, UBOOL,
                                 const FPrimitiveSceneInfo* primitive, INT)
    {
        const BYTE blendMode = mesh.MaterialInstance ? mesh.MaterialInstance->GetMaterial()->GetBlendMode() : BYTE(BLEND_Opaque);
        return (blendMode == BLEND_Opaque || blendMode == BLEND_Masked) && DrawDynamicEmissive(context, view, mesh, bBackFace, primitive);
    }
};
struct FDepthDrawingPolicyFactory {
    using ContextType = FNoDrawingContext;
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType&, const FMeshElement& mesh, UBOOL bBackFace, UBOOL,
                                 const FPrimitiveSceneInfo*, INT)
    {
        return DrawDynamicDepth(context, view, mesh, bBackFace);
    }
};
struct FVelocityDrawingPolicyFactory {
    using ContextType = FNoDrawingContext;
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType&, const FMeshElement& mesh, UBOOL bBackFace, UBOOL,
                                 const FPrimitiveSceneInfo* primitive, INT)
    {
        return DrawDynamicVelocity(context, view, mesh, bBackFace, primitive);
    }
};
struct FShadowDepthDrawingPolicyFactory {
    using ContextType = const FProjectedShadowInfo*;
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType& shadow, const FMeshElement& mesh, UBOOL bBackFace, UBOOL,
                                 const FPrimitiveSceneInfo*, INT)
    {
        return mesh.CastShadow && DrawDynamicShadowDepth(context, view, shadow, mesh, bBackFace);
    }
};

// adds the light of one light to a mesh. 0 when the light does not reach it or the material takes none.
UBOOL DrawDynamicLight(FCommandContextRHI* context, const FSceneView& view, const FLightSceneInfo* light, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog,
                       const FPrimitiveSceneInfo* primitive); // 825c1fe0
struct FMeshLightingDrawingPolicyFactory {
    using ContextType = const FLightSceneInfo*;
    static UBOOL DrawDynamicMesh(FCommandContextRHI* context, const FSceneView& view, const ContextType& light, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog,
                                 const FPrimitiveSceneInfo* primitive, INT)
    {
        return DrawDynamicLight(context, view, light, mesh, bBackFace, bPreFog, primitive);
    }
};

// no part differs by more than 0.0001
UBOOL IsSameMatrix(const FMatrix& a, const FMatrix& b); // 825574a0

// 0 when the sphere is outside of one plane
UBOOL IntersectSphere(const FConvexVolume& volume, const FVector& point, FLOAT radius); // 825a58b0

// makes the state when it is used for the first time. the vertices have only a position.
void SetGlobalBoundShaderState(FCommandContextRHI* context, FBoundShaderStateRHIRef& state, FRHIVertexDeclaration* declaration, FRHIVertexShader* vertexShader,
                               FRHIPixelShader* pixelShader); // 825b9bc0
FRHIVertexDeclaration* GetPositionVertexDeclaration(); // 82bc2940
FRHIVertexDeclaration* GetFilterVertexDeclaration(); // 82bc26bc, of the vertices below
constexpr INT FilterVertexStride = 8 * sizeof(FLOAT);
constexpr INT MaxFilterSamples = 16;
// adds up samples of a texture, each has its place around the pixel and its weight
void SetFilterShaders(FCommandContextRHI* context, const FRHISamplerState* state, const FRHITexture* texture, const FVector2D* offsets, const FLinearColor* weights,
                      INT numSamples); // 825b48b8
// a rectangle in pixels of the target with a part of a texture in texels
void DrawDenormalizedQuad(FCommandContextRHI* context, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, DWORD targetSizeX,
                          DWORD targetSizeY, DWORD textureSizeX, DWORD textureSizeY); // 825b6168

// the queries stay in the state of the view and are read a frame later. without it the frame waits for them.
extern INT GUseLastFrameOcclusion; // 82bfa51c
// queries that are used again in each frame
struct FOcclusionQueryPool {
    TArray<FOcclusionQueryRHIRef> Queries; // 0x14
    INT NumUsed = 0;                       // 0x20

    FRHIResource* Allocate(); // 824916c8
};
extern FOcclusionQueryPool GOcclusionQueryPool; // 82c0ce18
extern FOcclusionQueryPool GOcclusionQueryPool2; // 82c0ce3c

// the part of the target that a view is drawn to
// port (vita): how many screens the sprites of a thing cover this frame, for the small picture of the translucent things
// (UnDrawingPolicyTranslucency.cpp)
void NoteSpriteCoverage(const FPrimitiveSceneInfo* primitive, FLOAT screens);
void EndTranslucentFrame();
void ForgetSpriteCoverage(const FPrimitiveSceneInfo* primitive); // it is about to be freed, another can get its address

inline void SetViewport(const FViewInfo& view)
{
    RHISetViewport(view.RenderTargetX, view.RenderTargetY, static_cast<DWORD>(view.RenderTargetX + view.SizeX), static_cast<DWORD>(view.RenderTargetY + view.SizeY));
}
// one picture of the scene from all its views
class FSceneRenderer {
public:
    FSceneRenderer(const FSceneViewFamily* family, FHitProxyConsumer* hitProxyConsumer, const FMatrix& canvasTransform); // 82551948
    ~FSceneRenderer();
    FSceneRenderer(const FSceneRenderer&) = delete;
    FSceneRenderer& operator=(const FSceneRenderer&) = delete;

    void Render(); // 82553258

    FScene* Scene;               // 0x00
    FSceneViewFamily ViewFamily; // 0x04
    TArray<FViewInfo> Views;     // 0x30
    TArray<FProjectedShadowInfo*> ProjectedShadows; // 0x3c
    FMatrix CanvasTransform;     // 0x50
    DWORD FamilySizeX;           // 0x90, all views together
    DWORD FamilySizeY;           // 0x94
    FCommandContextRHI* Context = nullptr; // 0x98
    UBOOL bGatherDynamicShadowStats;       // 0xb0

    void RenderVelocities(DWORD depthPriorityGroup);    // 825cfd58
    UBOOL RenderTranslucency(DWORD depthPriorityGroup); // 825d4868

    // the passes of the lights. they return 1 when something was drawn to the scene color.
    UBOOL RenderLights(DWORD depthPriorityGroup);          // 825c2138
    // the depths of the group's shadows in one pass before anything else, as many as the depth picture holds in the order the
    // lights use them
    void RenderShadowDepthsAhead(DWORD depthPriorityGroup);
    // the lights with the attenuation of each drawn first, so that the scene colour is drawn into in one go. 0 when the frame
    // needs the console's order
    UBOOL RenderLightsInFewScenes(DWORD depthPriorityGroup, UBOOL& bDrawn);
    void GetVisibleShadows(const FLightSceneInfo* light, DWORD depthPriorityGroup, TArray<FProjectedShadowInfo*>& shadows) const;
    UBOOL RenderModulatedShadows(DWORD depthPriorityGroup); // 825c28b0
#if defined(__vita__)
    UBOOL RenderBlobShadows(DWORD depthPriorityGroup); // port: discs under the things whose shadows are left out
#endif

    // clears the depth and fills it with what can hide a lot
    UBOOL RenderDepth(DWORD depthPriorityGroup, UBOOL bDrawOccluders); // 82553ea0
    // what is seen without a light, it also fills the depth
    UBOOL RenderEmissive(DWORD depthPriorityGroup); // 82554588

private:
    void InitViews();                                // 82551d40, finds what each view sees and what casts shadows
    void InitDynamicShadows();                       // 825bd3f8
    // gives the light and its subject a shadow, and a second one for what falls on the subject. that one goes to outPreShadows too.
    void CreateProjectedShadow(const FLightPrimitiveInteraction* interaction, TArray<FProjectedShadowInfo*>& outPreShadows); // 825bcb18
    void DrawShadowFrustum(FViewInfo& view, const FProjectedShadowInfo& shadow, const FPlane& bounds) const;                 // in 825bcb18
    void InitFog();                                  // 825d9230, the layers of fog as each view sees them
    void InitPreviousMatrices(FViewInfo& view) const; // the end of 82551d40
    // adds a primitive to all that one view draws, 1 when it is seen
    UBOOL AddVisiblePrimitive(FViewInfo& view, const FPrimitiveSceneInfo* primitive, UBOOL bFirstView);
    void RenderPostProcess(DWORD depthPriorityGroup); // 82554b68
    void ClearBorders();                             // the parts of the target that no view covers
    void FinishViews();                              // 82554c68, tells the components and actors when they were seen
    // the decals of a depth group, on opaque surfaces or on those that let the light through
    UBOOL RenderDecals(DWORD depthPriorityGroup, UBOOL bTranslucentReceiverPass, UBOOL bPreFog); // 825d9b50
    UBOOL RenderFog();                               // 825d94a0
    UBOOL RenderDistortion(DWORD depthPriorityGroup); // 825d7438
    // port (vita): the bending meshes drawn in the scene itself, each reading the scene's texture at its own offsets
    UBOOL BendsInScene(DWORD depthPriorityGroup) const;
    UBOOL RenderMomentDistortion(DWORD depthPriorityGroup);
    void FinishView(FViewInfo& view);                // 825d9f78, brings the picture to the target when no effect has
    void HidePrimitive(FViewInfo& view, INT primitiveId, UBOOL bSkipFirstLightType);
#if defined(__vita__)
    void HideOccluded(FViewInfo& view); // in place of the queries: found on the cpu in the same frame
    void HideOccludedShadows();         // the same for the shadows, once they are known
    UBOOL bHasOccluders = 0;
    // whether far still things may be asked about this frame, and whether no baked node around the camera saw this one
    UBOOL AsksBakedVisibility(const FViewInfo& view);
    UBOOL IsHiddenByBake(const FViewInfo& view, const FPrimitiveSceneInfo* primitive, const FScene::FPlace& place);
#endif
    void ReadOcclusionResults(FViewInfo& view); // 82492610, what the queries of the last frame counted
    void BeginOcclusionTests(FViewInfo& view);  // 82491dd8, a query for the box of each primitive and shadow
    UBOOL RenderLight(const FLightSceneInfo* light, DWORD depthPriorityGroup); // 825c2458
    UBOOL NeedsShadowVolumes(const FLightSceneInfo* light, DWORD depthPriorityGroup) const;    // 825c03a0
    UBOOL NeedsProjectedShadows(const FLightSceneInfo* light, DWORD depthPriorityGroup) const; // 825bd8a8
    UBOOL NeedsLightFunction(const FLightSceneInfo* light, DWORD depthPriorityGroup) const;    // 825e25b0
    // port (vita): for the lights in the first draws (UnSceneEmissive.cpp)
    void FindFirstLights(const FViewInfo& view, DWORD depthPriorityGroup, FFirstLights& lights) const;
    UBOOL FindUnshadowed(const FViewInfo& view, const FLightSceneInfo* light, FBitArray& meshes) const;
    UBOOL RenderProjectedShadows(const FLightSceneInfo* light, DWORD depthPriorityGroup); // 825bd9e8
    UBOOL RenderShadowVolumes(const FLightSceneInfo* light, DWORD depthPriorityGroup);    // 825c0468, 1 when the stencil was written
    UBOOL ModulateShadowVolumes(const FLightSceneInfo* light);                            // 825c0a68
    UBOOL RenderLightFunction(const FLightSceneInfo* light, DWORD depthPriorityGroup);    // 825e2680
};

#if defined(__vita__)
// the places of the path network's nodes, from the game thread whenever they change
void NoteVisibilityNodes(const FVector* places, INT count, DWORD mapId);
// the baked triangle lists, on the rendering thread once a frame's own visibility is settled
void LevelBakeStep(class FScene& scene, const FViewInfo& view);
#endif
