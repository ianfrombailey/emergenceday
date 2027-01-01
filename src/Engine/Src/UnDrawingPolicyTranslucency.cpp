#include <algorithm>
#include <cfloat>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <string>
#include <unordered_map>

#include "EngineXdk.h"
#include "PortCensus.h"
#include "UnScenePostProcess.h"
#include "UnScenePrivate.h"

// port (vita): sprites that together cover the screen several times are drawn into a picture of a quarter of the pixels, which
// is laid over the scene once. its colour is what the sprites give, its alpha how much of the scene is left behind them.
// EDAY_SMALL_SMOKE=0: always into the scene itself, n: from n screens on
static UBOOL GDrawsSmall;
#if defined(__vita__)
namespace port::gfx {
void ViewScaleSize(int32_t width, int32_t height, int32_t* drawnWidth, int32_t* drawnHeight); // PortGfx.h
}
namespace {
struct FCovers {
    FLOAT Now = 0.f, Last = 0.f; // screens in this frame and the one before
    DWORD Frame = 0;
    DWORD Breaks = 0;     // in this frame: its draws that multiply the scene and came in the middle of the small picture
    UBOOL bModulates = 0; // it has too many of those: all of it goes into the scene
    UBOOL bTold = 0;
};
struct FSmallTargets {
    FTexture2DRHIRef Texture, DepthTexture;
    FSurfaceRHIRef Surface, Depth;
    DWORD SizeX = 0, SizeY = 0;
};
struct FSmallPicture {
    // half the screen's sides, and a quarter for a view that is drawn at about half its size (dynamic resolution)
    FSmallTargets Sizes[2];
    FSmallTargets* To = &Sizes[0];
    FRHIPixelShader* Shader = nullptr;
    DWORD Frame = 1;
    UBOOL bWasUsed = 0;
    UBOOL bBroken = 0; // laid over the scene for a draw that multiplies it, goes on with the next one that does not
    std::unordered_map<const FPrimitiveSceneInfo*, FCovers> Covers;
    const FPrimitiveSceneInfo* Drawing = nullptr;
    DWORD Group = SDPG_World;
    // for the log
    DWORD Frames = 0, Used = 0, Broken = 0;
    FLOAT Sum = 0.f, Most = 0.f;
} GSmall;

FCovers& GetCovers(const FPrimitiveSceneInfo* primitive)
{
    FCovers& covers = GSmall.Covers[primitive];
    if (covers.Frame != GSmall.Frame) {
        covers.Last = covers.Frame + 1 == GSmall.Frame ? covers.Now : 0.f;
        covers.Now = 0.f;
        covers.Breaks = 0;
        covers.Frame = GSmall.Frame;
    }
    return covers;
}
FLOAT GetLeastScreens()
{
    static const FLOAT least = std::getenv("EDAY_SMALL_SMOKE") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_SMALL_SMOKE"))) : 1.5f;
    return least;
}
// the shader and the targets, 0 where one cannot be had
UBOOL HasSmallPicture()
{
    static const char* const text =
        "uniform float4 tv0;\n"
        "uniform sampler2D t0 : TEXUNIT0;\n"
        "void main(\n"
        "    float4 v0 : TEXCOORD0,\n"
        "    float4 out outColor : COLOR)\n"
        "{\n"
        "    float4 smoke = tex2D(t0, min(v0.xy * tv0.xy, tv0.zw));\n"
        // (a resolve divides all four by 8. the colours were written that much larger, what is left of the scene was not)
        "    outColor = float4(smoke.xyz, saturate(smoke.w * 8.0));\n"
        "}\n";
    if (!GSmall.Shader && !(GSmall.Shader = Xdk::GetOwnPixelShader(text, 0, 1, 1)))
        return 0;
    const INT wholeX = static_cast<INT>(GSceneRenderTargets.BufferSizeX), wholeY = static_cast<INT>(GSceneRenderTargets.BufferSizeY);
    int32_t drawnX = wholeX, drawnY = wholeY;
    port::gfx::ViewScaleSize(wholeX, wholeY, &drawnX, &drawnY);
    const INT place = drawnX * 10 < wholeX * 7 ? 1 : 0;
    const DWORD sizeX = static_cast<DWORD>(wholeX) >> (place + 1), sizeY = static_cast<DWORD>(wholeY) >> (place + 1);
    FSmallTargets& to = GSmall.Sizes[place];
    GSmall.To = &to;
    if (!to.Surface.Surface || to.SizeX != sizeX || to.SizeY != sizeY) {
        to.Texture = RHICreateTexture2D(sizeX, sizeY, PF_FloatRGB, 1, 2);
        to.Surface = RHICreateTargetableSurface(sizeX, sizeY, PF_FloatRGB, to.Texture, 1, TEXT("SmallColor"));
        to.DepthTexture = RHICreateTexture2D(sizeX, sizeY, PF_DepthStencil, 1, 2);
        to.Depth = RHICreateTargetableSurface(sizeX, sizeY, PF_DepthStencil, to.DepthTexture, 0, TEXT("SmallDepth"));
        to.SizeX = sizeX;
        to.SizeY = sizeY;
    }
    return to.Surface.Surface && to.Depth.Surface;
}
// (the depth picture is the world's. what is drawn in front of the world had the depth cleared for it: with nothing solid of its own
// there, nothing hides its sprites)
void BeginSmallPicture(FCommandContextRHI* context, DWORD depthPriorityGroup)
{
    if (depthPriorityGroup == SDPG_World)
        Xdk::WriteDepth(GSmall.To->Depth.Surface, GSceneDepthTexture, -0.000001f);
    RHISetRenderTargets(context, GSmall.To->Surface, GSmall.To->Depth);
    RHISetViewport(0, 0, GSmall.To->SizeX, GSmall.To->SizeY);
    RHIClear(context, 1, {0.f, 0.f, 0.f, 1.f}, depthPriorityGroup != SDPG_World, 1.f, depthPriorityGroup != SDPG_World, 0);
    RHISetDepthState(context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
    GSmall.Group = depthPriorityGroup;
    GDrawsSmall = 1;
    GSmall.bBroken = 0;
}
void EndSmallPicture(FCommandContextRHI* context, const FViewInfo& view)
{
    GDrawsSmall = 0;
    RHICopyToResolveTarget(GSmall.To->Surface, 0, FResolveParams());
    RHISetRenderTargets(context, GSceneColorSurface, GSceneDepthSurface);
    SetViewport(view);
    RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    // dev aid: EDAY_SMALL_SHOW=1 the small picture alone, 2 the scene with what it leaves of it and nothing added
    static const INT show = std::getenv("EDAY_SMALL_SHOW") ? std::atoi(std::getenv("EDAY_SMALL_SHOW")) : 0;
    if (show == 1)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_One, BF_Zero, BO_Add, BF_Zero, BF_One>::GetRHI());
    else if (show == 2)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_Zero, BF_SourceAlpha, BO_Add, BF_Zero, BF_One>::GetRHI());
    else
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_One, BF_SourceAlpha, BO_Add, BF_Zero, BF_One>::GetRHI());
    static FBoundShaderStateRHIRef state;
    if (!state) {
        const DWORD strides[MaxVertexElementCount] = {FilterVertexStride};
        state = RHICreateBoundShaderState(GetFilterVertexDeclaration(), strides, GetPostProcessShader<FDOFAndBloomBlendVertexShader>()->GetVertexShader(), GSmall.Shader);
    }
    RHISetBoundShaderState(context, state);
    RHISetSamplerState(context, GSmall.Shader, 0, TStaticSamplerState<SF_Bilinear>::GetRHI(), GSmall.To->Texture);
    DrawDenormalizedQuad(context, static_cast<FLOAT>(view.RenderTargetX), static_cast<FLOAT>(view.RenderTargetY), view.SizeX, view.SizeY, 0.f, 0.f,
                         static_cast<FLOAT>(GSmall.To->SizeX), static_cast<FLOAT>(GSmall.To->SizeY), GSceneRenderTargets.BufferSizeX, GSceneRenderTargets.BufferSizeY, GSmall.To->SizeX, GSmall.To->SizeY);
    RHISetDepthState(context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
}
void EndSmallFrame()
{
    GSmall.Frame++;
    if (++GSmall.Frames < 600)
        return;
    std::fprintf(stderr, "smoke in the small picture in %u of 600 frames; sprites cover %.1f screens a frame, %.1f at most; %u times laid down early for a sprite that multiplies the scene\n", static_cast<unsigned>(GSmall.Used),
                 static_cast<double>(GSmall.Sum / 600.f), static_cast<double>(GSmall.Most), static_cast<unsigned>(GSmall.Broken));
    GSmall.Frames = GSmall.Used = GSmall.Broken = 0;
    GSmall.Sum = GSmall.Most = 0.f;
    for (auto it = GSmall.Covers.begin(); it != GSmall.Covers.end();)
        it = it->second.Frame + 2 < GSmall.Frame ? GSmall.Covers.erase(it) : std::next(it);
}
}
void NoteSpriteCoverage(const FPrimitiveSceneInfo* primitive, FLOAT screens)
{
    // (the distortion pass draws the same sprites, only this pass counts)
    if (GSmall.Drawing == primitive)
        GetCovers(primitive).Now += screens;
}
void ForgetSpriteCoverage(const FPrimitiveSceneInfo* primitive) { GSmall.Covers.erase(primitive); }
#endif

const FSceneViewFog GNoFog = {{}, {}, {}, {FLT_MAX, FLT_MAX, FLT_MAX, FLT_MAX}, {{0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}, {0.f, 0.f, 0.f, 1.f}}, {}};

// 825d56b0, 825d5ab0
template <class BlendPolicy>
void TTranslucencyVertexShader<BlendPolicy>::SetParameters(FCommandContextRHI* context, const FVertexFactory* factory, const FMaterialInstance* materialInstance,
                                                           const FSceneView& view)
{
    SetView(context, factory, view, ViewProjectionMatrix, CameraPosition);
    // a decal has no fog of its own
    const FSceneViewFog& fog = materialInstance->GetMaterial()->IsDecalMaterial() ? GNoFog : static_cast<const FViewInfo&>(view).Fog;
    SetVertexShaderValue(context, this, FogMinHeight, fog.MinHeight);
    SetVertexShaderValue(context, this, FogMaxHeight, fog.MaxHeight);
    SetVertexShaderValue(context, this, FogInScattering, &fog.InScattering[0].R, 4);
    SetVertexShaderValue(context, this, FogDistanceScale, fog.DistanceScale);
    SetVertexShaderValue(context, this, FogExtinctionDistance, fog.ExtinctionDistance);
    SetVertexShaderValue(context, this, FogStartDistance, fog.StartDistance);
}

template <class ShaderType>
static ShaderType* FindShader(const FShaderMap& shaders)
{
    return static_cast<ShaderType*>(shaders.FindRef(&ShaderType::StaticType).Reference);
}
template <class BlendPolicy>
TTranslucencyDrawingPolicy<BlendPolicy>::TTranslucencyDrawingPolicy(const FVertexFactory* factory, const FMaterialInstance* materialInstance)
    : FMeshDrawingPolicy(factory, materialInstance), VertexShader(FindShader<TTranslucencyVertexShader<BlendPolicy>>(GetShaders())),
      PixelShader(FindShader<TTranslucencyPixelShader<BlendPolicy>>(GetShaders()))
{
}
// 825d4a58, 825d4b30, 825d4c80. the alpha of the picture stays as it is.
template <class BlendPolicy>
void TTranslucencyDrawingPolicy<BlendPolicy>::DrawShared(FCommandContextRHI* context, const FSceneView& view, const FBoundShaderStateRHIRef& state) const
{
    VertexShader->SetParameters(context, VertexFactory, MaterialInstance, view);
    PixelShader->MaterialParameters.Set(context, PixelShader, MaterialInstance, view);
    if (GDrawsSmall && BlendPolicy::BlendMode == BLEND_Translucent)
        // (the alpha keeps what is left of the scene behind)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha, BO_Add, BF_Zero, BF_InverseSourceAlpha>::GetRHI());
    else if constexpr (BlendPolicy::BlendMode == BLEND_Translucent)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_InverseSourceAlpha, BO_Add, BF_Zero, BF_One>::GetRHI());
    else if constexpr (BlendPolicy::BlendMode == BLEND_Additive)
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_SourceAlpha, BF_One, BO_Add, BF_Zero, BF_One>::GetRHI()); // 825d63f8
    else
        RHISetBlendState(context, TStaticBlendState<BO_Add, BF_Zero, BF_SourceColor, BO_Add, BF_Zero, BF_One>::GetRHI()); // 825d64a8
    VertexFactory->Set(context);
    RHISetBoundShaderState(context, state);
}

#if defined(__vita__)
// null: it does not read the scene, or has to read it as it is now (the frame is told, and copies it first)
static FRHIPixelShader* GetSceneFreeShader(FMeshPixelShader* shader, UBOOL bTranslucent)
{
    static const UBOOL bOff = std::getenv("EDAY_SCENE_FREE") && !std::atoi(std::getenv("EDAY_SCENE_FREE"));
    const FSceneTextureShaderParameters& scene = shader->MaterialParameters.SceneTextures;
    if (bOff || !scene.SceneColorTexture.IsBound() || !Xdk::ReadsTexture(shader->GetPixelShader(), scene.SceneColorTexture.BaseIndex))
        return nullptr;
    FRHIPixelShader* const form = bTranslucent && !IsOneSceneFrame()
                                      ? Xdk::GetSceneFreePixelShader(shader->GetPixelShader(), scene.SceneColorTexture.BaseIndex,
                                                                     scene.SceneDepthTexture.IsBound() ? scene.SceneDepthTexture.BaseIndex : 16)
                                      : nullptr;
    if (!form)
        NoteTranslucentSceneRead(shader);
    return form;
}
#endif
template <class BlendPolicy>
static void DrawTranslucent(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh)
{
    const TTranslucencyDrawingPolicy<BlendPolicy> policy(mesh.VertexFactory, mesh.MaterialInstance);
#if defined(__vita__)
    // the scene's texture is a frame old here: a smoke that mixes it in would take its own dark of the last frame for the scene
    // and grow black. EDAY_SCENE_FREE=0: it reads the texture all the same
    if (FRHIPixelShader* const form = GetSceneFreeShader(policy.PixelShader, BlendPolicy::BlendMode == BLEND_Translucent)) {
        DWORD strides[MaxVertexElementCount];
        mesh.VertexFactory->GetStreamStrides(strides);
        if (const DWORD dynamicStride = GetDynamicStride(mesh))
            strides[0] = dynamicStride;
        policy.DrawShared(context, view, RHICreateBoundShaderState(mesh.VertexFactory->Declaration, strides, policy.VertexShader->GetVertexShader(), form));
    } else
#endif
        policy.DrawShared(context, view, policy.CreateBoundShaderState(GetDynamicStride(mesh)));
    policy.SetMeshRenderState(context, mesh, 0);
    policy.DrawMesh(context, mesh);
}
// 825d3f70: the back faces of a two sided mesh come with the front, a lit material is drawn by its lights
UBOOL DrawDynamicTranslucent(FCommandContextRHI* context, const FSceneView& view, const FMeshElement& mesh, UBOOL bBackFace, UBOOL bPreFog)
{
    if (!mesh.MaterialInstance || bBackFace)
        return 0;
    const FMaterial* material = mesh.MaterialInstance->GetMaterial();
    const BYTE blendMode = material->GetBlendMode();
    if (blendMode == BLEND_Opaque || blendMode == BLEND_Masked || material->GetLightingModel() != MLM_Unlit)
        return 0;
    const UBOOL decal = material->IsDecalMaterial();
    if (bPreFog && !decal)
        return 0;
#if defined(__vita__)
    if (GSmall.bBroken && blendMode != BLEND_Modulate)
        BeginSmallPicture(context, GSmall.Group);
#endif
    switch (blendMode) {
    case BLEND_Translucent: DrawTranslucent<FBlendTranslucentPolicy>(context, view, mesh); return 1;
    case BLEND_Additive: DrawTranslucent<FBlendAdditivePolicy>(context, view, mesh); return 1;
    case BLEND_Modulate:
        if (decal && !bPreFog)
            return 0;
#if defined(__vita__)
        // (what multiplies the scene has to have the scene: the smoke so far is laid over it first. EDAY_SMALL_WHOLE=1: a thing with
        // one such draw goes into the scene whole)
        if (GSmall.Drawing) {
            static const bool whole = std::getenv("EDAY_SMALL_WHOLE") != nullptr;
            constexpr DWORD MostBreaks = 2; // each costs a change of targets
            FCovers& covers = GetCovers(GSmall.Drawing);
            if (GDrawsSmall) {
                EndSmallPicture(context, static_cast<const FViewInfo&>(view));
                GSmall.bBroken = 1;
                GSmall.Broken++;
                covers.Breaks++;
            }
            if (whole || covers.Breaks > MostBreaks)
                covers.bModulates = 1;
        }
#endif
        DrawTranslucent<FBlendModulatePolicy>(context, view, mesh);
        return 1;
    default: return 0;
    }
}

// 825d65b8
UBOOL DrawViewElementsTranslucent(FCommandContextRHI* context, const FViewInfo& view, BYTE depthPriorityGroup)
{
    const TArray<FViewMeshElement*>& elements = view.MeshElements[depthPriorityGroup];
    for (INT i = 0; i < elements.Num(); i++) {
        const FViewMeshElement& mesh = *elements(i);
        const INT sides = mesh.MaterialInstance->GetMaterial()->IsTwoSided() ? 2 : 1;
        for (INT backFace = 0; backFace < sides; backFace++)
            DrawDynamicTranslucent(context, view, mesh, backFace, 0);
    }
    return elements.Num() != 0;
}

// the two loops of 825d4458
static UBOOL DrawSorted(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup, const TArray<FSortedPrimitive>& primitives)
{
    TDynamicPrimitiveDrawer<FTranslucencyDrawingPolicyFactory> drawer(context, view, depthPriorityGroup, {}, 0);
    UBOOL drawn = 0;
#if defined(__vita__)
    // from the first to the last thing that covers much all go into the small picture, in their order. what the last frame's
    // sprites covered decides
    INT first = 0, last = -1;
    if (GetLeastScreens() > 0.f && view.Family->Views.Num() == 1) {
        FLOAT screens = 0.f;
        for (INT i = 0; i < primitives.Num(); i++) {
            if (!view.PrimitiveVisibilityMap.IsSet(primitives(i).Primitive->Id))
                continue;
            const FLOAT covers = GetCovers(primitives(i).Primitive).Last;
            screens += covers;
            if (covers < 0.25f)
                continue;
            if (last < 0)
                first = i;
            last = i;
        }
        GSmall.Sum += screens;
        GSmall.Most = std::max(GSmall.Most, screens);
        const UBOOL bUses = screens >= GetLeastScreens() * (GSmall.bWasUsed ? 0.8f : 1.f) && HasSmallPicture();
        GSmall.bWasUsed = bUses;
        GSmall.Used += bUses != 0;
        if (!bUses)
            last = -1;
        // (a thing that covers much and is drawn at full size all the same: what it is and why)
        static DWORD told;
        for (INT i = 0; i < primitives.Num() && told < 60; i++) {
            const FPrimitiveSceneInfo* const primitive = primitives(i).Primitive;
            if (!view.PrimitiveVisibilityMap.IsSet(primitive->Id))
                continue;
            FCovers& covers = GetCovers(primitive);
            if (covers.bTold || covers.Last < 1.f || (bUses && !covers.bModulates))
                continue;
            covers.bTold = 1;
            told++;
            std::string name;
            const FString wide = primitive->Owner ? primitive->Owner->GetName() : primitive->Component->GetName();
            for (const TCHAR* c = *wide; *c; c++)
                name += static_cast<char>(*c);
            std::fprintf(stderr, "smoke at full size: %s covers %.1f screens, depth group %u%s\n", name.c_str(), static_cast<double>(covers.Last),
                         static_cast<unsigned>(depthPriorityGroup), covers.bModulates ? ", it multiplies the scene in too many places" : "");
        }
    }
#endif
    for (INT i = 0; i < primitives.Num(); i++) {
        const FPrimitiveSceneInfo* primitive = primitives(i).Primitive;
        if (!view.PrimitiveVisibilityMap.IsSet(primitive->Id))
            continue;
#if defined(__vita__)
        GSmall.bBroken = 0;
        const UBOOL bSmall = i >= first && i <= last && !GetCovers(primitive).bModulates;
        if (bSmall && !GDrawsSmall)
            BeginSmallPicture(context, depthPriorityGroup);
        else if (!bSmall && GDrawsSmall)
            EndSmallPicture(context, view);
        GSmall.Drawing = primitive;
#endif
        const FPrimitiveViewRelevance& relevance = view.PrimitiveViewRelevanceMap(primitive->Id);
        if (relevance.bDynamicRelevance) {
            drawer.SetPrimitive(primitive);
            primitive->Proxy->DrawDynamicElements(&drawer, &view, depthPriorityGroup);
        }
        if (relevance.bStaticRelevance)
            for (INT j = 0; j < primitive->StaticMeshes.Num(); j++)
                drawn |= DrawDynamicTranslucent(context, view, *primitive->StaticMeshes(j), 0, 0);
    }
#if defined(__vita__)
    GSmall.Drawing = nullptr;
    GSmall.bBroken = 0;
    if (GDrawsSmall)
        EndSmallPicture(context, view);
#endif
    return drawn | drawer.HasDrawn();
}
// 825d4458
UBOOL FTranslucentPrimitiveSet::Draw(FCommandContextRHI* context, const FViewInfo& view, DWORD depthPriorityGroup) const
{
    UBOOL drawn = DrawViewElementsTranslucent(context, view, depthPriorityGroup);
    if (Primitives.Num())
        drawn |= DrawSorted(context, view, depthPriorityGroup, Primitives);
    if (SceneColorPrimitives.Num()) {
        if (drawn)
            FinishRenderingSceneColor();
        drawn |= DrawSorted(context, view, depthPriorityGroup, SceneColorPrimitives);
    }
    return drawn;
}

#if defined(__vita__)
// (once a frame, whether or not a group had anything to draw: what a thing covered in the last frame is told by the frame's number)
void EndTranslucentFrame() { EndSmallFrame(); }
#endif

// 825d4868
UBOOL FSceneRenderer::RenderTranslucency(DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "translucency");
    UBOOL needed = 0;
    for (INT i = 0; i < Views.Num() && !needed; i++) {
        const FTranslucentPrimitiveSet& set = Views(i).TranslucentPrimitives[depthPriorityGroup];
        needed = set.Primitives.Num() + set.SceneColorPrimitives.Num() != 0 || (Views(i).TranslucentMeshGroups >> depthPriorityGroup & 1);
    }
    if (!needed)
        return 0;
    RHISetRenderTargets(GDirect3DDevice, GSceneColorSurface, GSceneDepthSurface);
    RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
    UBOOL drawn = 0;
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        SetViewport(view);
        drawn |= view.TranslucentPrimitives[depthPriorityGroup].Draw(Context, view, depthPriorityGroup);
    }
    return drawn;
}
