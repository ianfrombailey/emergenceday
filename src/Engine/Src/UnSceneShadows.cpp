// shadows of a light: the depth pictures of projected shadows and the volumes that count in the stencil.
#include "PortCensus.h"
#include "UnScenePrivate.h"
#include "UnShadowVolume.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <cstdlib>

// 1 for 0
static DWORD RoundUpToPowerOfTwo(DWORD value)
{
    DWORD power = 1;
    while (power < value)
        power <<= 1;
    return power;
}

FTextureLayout::FTextureLayout(DWORD minSizeX, DWORD minSizeY, DWORD maxSizeX, DWORD maxSizeY, UBOOL bPowerOfTwo) : SizeX(minSizeX), SizeY(minSizeY), bPowerOfTwoSize(bPowerOfTwo)
{
    AddNode(0, 0, maxSizeX, maxSizeY);
}
INT FTextureLayout::AddNode(DWORD minX, DWORD minY, DWORD sizeX, DWORD sizeY)
{
    FNode node;
    node.MinX = static_cast<WORD>(minX);
    node.MinY = static_cast<WORD>(minY);
    node.SizeX = static_cast<WORD>(sizeX);
    node.SizeY = static_cast<WORD>(sizeY);
    return Nodes.AddItem(node);
}
// 825386f8
INT FTextureLayout::AddSurface(INT index, DWORD sizeX, DWORD sizeY, UBOOL bAllowGrowth)
{
    for (;;) {
        const FNode node = Nodes(index);
        if (node.ChildA != -1) {
            const INT found = AddSurface(node.ChildA, sizeX, sizeY, bAllowGrowth);
            if (found != -1)
                return found;
            index = node.ChildB;
            continue;
        }
        if (node.bUsed || node.SizeX < sizeX || node.SizeY < sizeY)
            return -1;
        if (!bAllowGrowth && (SizeX < node.MinX + sizeX || SizeY < node.MinY + sizeY))
            return -1;
        if (node.SizeX == sizeX && node.SizeY == sizeY)
            return index;

        // the cut goes across the side with more left over
        const DWORD excessX = node.SizeX - sizeX, excessY = node.SizeY - sizeY;
        INT childA, childB;
        if (excessX > excessY) {
            childA = AddNode(node.MinX, node.MinY, sizeX, node.SizeY);
            childB = AddNode(node.MinX + sizeX, node.MinY, excessX, node.SizeY);
        } else {
            childA = AddNode(node.MinX, node.MinY, node.SizeX, sizeY);
            childB = AddNode(node.MinX, node.MinY + sizeY, node.SizeX, excessY);
        }
        Nodes(index).ChildA = childA;
        Nodes(index).ChildB = childB;
        index = childA;
    }
}
// 82538598
UBOOL FTextureLayout::AddElement(DWORD& outX, DWORD& outY, DWORD sizeX, DWORD sizeY)
{
    INT index = AddSurface(0, sizeX, sizeY, 0);
    if (index == -1)
        index = AddSurface(0, sizeX, sizeY, 1);
    if (index == -1)
        return 0;
    FNode& node = Nodes(index);
    node.bUsed = 1;
    outX = node.MinX;
    outY = node.MinY;
    DWORD endX = node.MinX + sizeX, endY = node.MinY + sizeY;
    if (bPowerOfTwoSize) {
        endX = RoundUpToPowerOfTwo(endX);
        endY = RoundUpToPowerOfTwo(endY);
    }
    SizeX = std::max(SizeX, endX);
    SizeY = std::max(SizeY, endY);
    return 1;
}

// 825bbc40
void FProjectedShadowInfo::RenderDepth(FCommandContextRHI* context, const FSceneRenderer& renderer, DWORD depthPriorityGroup) const
{
    RHISetViewport(X, Y, X + Resolution + 2 * Border, Y + Resolution + 2 * Border);
    RHIClear(context, 0, FLinearColor{1.f, 1.f, 1.f, 1.f}, 1, 1.f, 0, 0);
    RHISetViewport(X + Border, Y + Border, X + Border + Resolution, Y + Border + Resolution);
    RHISetBlendState(context, TStaticBlendState<>::GetRHI());
    RHISetDepthState(context, TStaticDepthState<1, CF_LessEqual>::GetRHI());
    RHISetRasterizerState(context, TStaticRasterizerState<FM_Solid, CM_CW>::GetRHI());

    const FPrimitiveSceneProxy* subject = SubjectSceneInfo->Proxy;
    const FViewInfo* view = nullptr;
    for (INT i = 0; i < renderer.Views.Num() && !view; i++)
        if (subject->GetDepthPriorityGroup(&renderer.Views(i)) == depthPriorityGroup)
            view = &renderer.Views(i);
    if (!view)
        return; // the caller has made sure that there is one

    SubjectStaticMeshes.DrawAll(context, *view); // 825be308
    TDynamicPrimitiveDrawer<FShadowDepthDrawingPolicyFactory> drawer(context, *view, static_cast<BYTE>(depthPriorityGroup), this, 1); // ends in 825be610
    for (INT i = 0; i < DynamicSubjectPrimitives.Num(); i++) {
        const FPrimitiveSceneInfo* primitive = DynamicSubjectPrimitives(i);
        drawer.SetPrimitive(primitive);
        primitive->Proxy->DrawDynamicElements(&drawer, view, static_cast<BYTE>(depthPriorityGroup));
    }
}

// 825b3b18
static void FinishRenderingShadowDepth(const FResolveParams& params)
{
    RHICopyToResolveTarget(GShadowDepthSurface, 0, params);
    RHISetColorWriteEnable(GDirect3DDevice, 1);
}

void FSceneRenderer::GetVisibleShadows(const FLightSceneInfo* light, DWORD depthPriorityGroup, TArray<FProjectedShadowInfo*>& shadows) const
{
    for (INT i = 0; i < ProjectedShadows.Num(); i++) {
        FProjectedShadowInfo* shadow = ProjectedShadows(i);
        if (shadow->LightSceneInfo != light || !shadow->HasSubjectPrimitives() || shadow->bCut)
            continue;
        UBOOL bVisible = 0;
        for (INT j = 0; j < Views.Num() && !bVisible; j++)
            bVisible = shadow->SubjectSceneInfo->Proxy->GetDepthPriorityGroup(&Views(j)) == depthPriorityGroup && Views(j).ProjectedShadowVisibilityMap.IsSet(i);
        if (bVisible)
            shadows.AddItem(shadow);
    }
}

// a shadow costs its casters drawn once more and a projection over the scene. the largest on screen stays, the rest are left out
// of the frame. EDAY_MAX_SHADOWS=n, 0 for all, -1 for none
static void CutShadows(const TArray<FProjectedShadowInfo*>& all)
{
#if defined(__vita__)
    static const INT most = std::getenv("EDAY_MAX_SHADOWS") ? std::atoi(std::getenv("EDAY_MAX_SHADOWS")) : 1;
#else
    constexpr INT most = 0;
#endif
    if (most < 0) {
        for (INT i = 0; i < all.Num(); i++)
            all(i)->bCut = 1;
        return;
    }
    if (most == 0 || all.Num() <= most)
        return;
    TArray<FProjectedShadowInfo*> sorted;
    for (INT i = 0; i < all.Num(); i++)
        if (all(i)->HasSubjectPrimitives())
            sorted.AddItem(all(i));
    if (sorted.Num() <= most)
        return;
    std::sort(&sorted(0), &sorted(0) + sorted.Num(), [](const FProjectedShadowInfo* a, const FProjectedShadowInfo* b) { return a->Resolution > b->Resolution; });
    for (INT i = most; i < sorted.Num(); i++)
        sorted(i)->bCut = 1;
}

// a pass of shadow depths costs a whole scene, and going back to the picture it darkens another. so the shadows of all lights are
// laid out in the depth picture together and drawn in one pass before the frame's first. lights are taken whole and in the order
// the passes use them: from the first one that finds no room on, the lights draw theirs as before, when nothing drawn ahead is
// waiting any more.
void FSceneRenderer::RenderShadowDepthsAhead(DWORD depthPriorityGroup)
{
    if (depthPriorityGroup == SDPG_World)
        CutShadows(ProjectedShadows);
    if (!DrawsInFewScenes() || depthPriorityGroup != SDPG_World || !(ViewFamily.ShowFlags & SHOW_Lit))
        return;
    CENSUS_SCOPE("render/pass", "shadow depths drawn ahead");
    TArray<FProjectedShadowInfo*> taken;
    UBOOL bFull = 0;
    for (INT pass = 0; pass < 2 && !bFull; pass++) {
        // the lights that are drawn first, then those that only darken
        const UBOOL bModulated = pass == 1;
        if (!bModulated && !(ViewFamily.ShowFlags & SHOW_DynamicShadows))
            continue;
        for (FSetBitIterator it = Scene->Lights.Iterate(); it && !bFull; ++it) {
            const FLightSceneInfo* light = Scene->Lights(*it);
            if ((light->LightShadowMode == LightShadow_Modulate) != bModulated)
                continue;
            UBOOL bReachesView = 0;
            for (INT i = 0; i < Views.Num(); i++) {
                const FVisibleLightDPGInfo& info = Views(i).VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup];
                bReachesView |= info.NumVisiblePrimitives > 0 || (bModulated && info.bHasVisibleModulatedPrimitives);
            }
            if (!bReachesView)
                continue;
            TArray<FProjectedShadowInfo*> candidates = taken;
            GetVisibleShadows(light, depthPriorityGroup, candidates);
            if (candidates.Num() == taken.Num())
                continue;
            std::sort(&candidates(0), &candidates(0) + candidates.Num(),
                      [](const FProjectedShadowInfo* a, const FProjectedShadowInfo* b) { return a->Resolution > b->Resolution; });
            FTextureLayout layout(1, 1, FProjectedShadowInfo::DepthTextureSize, FProjectedShadowInfo::DepthTextureSize, 0);
            for (INT i = 0; i < candidates.Num() && !bFull; i++) {
                const DWORD size = candidates(i)->Resolution + 2 * FProjectedShadowInfo::Border;
                DWORD x, y;
                bFull = !layout.AddElement(x, y, size, size);
            }
            if (!bFull)
                taken = candidates;
        }
    }
    if (!taken.Num())
        return;
    FTextureLayout layout(1, 1, FProjectedShadowInfo::DepthTextureSize, FProjectedShadowInfo::DepthTextureSize, 0);
    DWORD maxX = 0, maxY = 0;
    for (INT i = 0; i < taken.Num(); i++) {
        FProjectedShadowInfo* shadow = taken(i);
        const DWORD size = shadow->Resolution + 2 * FProjectedShadowInfo::Border;
        if (!layout.AddElement(shadow->X, shadow->Y, size, size))
            continue;
        shadow->bAhead = 1;
        maxX = std::max(maxX, shadow->X + size);
        maxY = std::max(maxY, shadow->Y + size);
    }
    RHISetRenderTargets(GDirect3DDevice, FSurfaceRHIRef(), GShadowDepthSurface);
    RHISetColorWriteEnable(GDirect3DDevice, 0);
    for (INT i = 0; i < taken.Num(); i++)
        if (taken(i)->bAhead)
            taken(i)->RenderDepth(Context, *this, depthPriorityGroup);
    FResolveParams params;
    params.X1 = params.Y1 = 0;
    params.X2 = static_cast<INT>(maxX);
    params.Y2 = static_cast<INT>(maxY);
    FinishRenderingShadowDepth(params);
}

// 825bd9e8: as many shadows as the depth picture has room for are drawn into it and put over the scene, then the next ones
UBOOL FSceneRenderer::RenderProjectedShadows(const FLightSceneInfo* light, DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "projected shadows");
    TArray<FProjectedShadowInfo*> shadows;
    GetVisibleShadows(light, depthPriorityGroup, shadows);
    if (!shadows.Num())
        return 0;
    // 825bf3c8: the biggest first
    std::sort(&shadows(0), &shadows(0) + shadows.Num(), [](const FProjectedShadowInfo* a, const FProjectedShadowInfo* b) { return a->Resolution > b->Resolution; });

    UBOOL drawn = 0;
    INT numDone = 0;
    // those whose depth was drawn ahead are only put over the scene
    INT numAhead = 0;
    for (INT i = 0; i < shadows.Num(); i++)
        numAhead += shadows(i)->bAhead && !shadows(i)->bRendered;
    if (numAhead) {
        if (light->LightShadowMode == LightShadow_Modulate)
            BeginRenderingSceneColor(0);
        else
            BeginRenderingLightAttenuation();
        for (INT i = 0; i < Views.Num(); i++) {
            const FViewInfo& view = Views(i);
            SetViewport(view);
            light->SetScissorRect(Context, view);
            for (INT j = 0; j < shadows.Num(); j++)
                if (shadows(j)->bAhead && !shadows(j)->bRendered && shadows(j)->SubjectSceneInfo->Proxy->GetDepthPriorityGroup(&view) == depthPriorityGroup)
                    shadows(j)->RenderProjection(Context, view);
            RHISetScissorRect(Context, 0, 0, 0, 0, 0);
        }
        for (INT i = 0; i < shadows.Num(); i++)
            if (shadows(i)->bAhead && !shadows(i)->bRendered) {
                shadows(i)->bAhead = 0;
                shadows(i)->bRendered = 1;
                numDone++;
            }
        drawn = 1;
    }
    while (numDone < shadows.Num()) {
        FTextureLayout layout(1, 1, FProjectedShadowInfo::DepthTextureSize, FProjectedShadowInfo::DepthTextureSize, 0);
        INT numAllocated = 0;
        for (INT i = 0; i < shadows.Num(); i++) {
            FProjectedShadowInfo* shadow = shadows(i);
            const DWORD size = shadow->Resolution + 2 * FProjectedShadowInfo::Border;
            if (!shadow->bRendered && layout.AddElement(shadow->X, shadow->Y, size, size)) {
                shadow->bAllocated = 1;
                numAllocated++;
            }
        }
        if (!numAllocated)
            break;

        RHISetRenderTargets(GDirect3DDevice, FSurfaceRHIRef(), GShadowDepthSurface);
        RHISetColorWriteEnable(GDirect3DDevice, 0);
        // for the foreground all of the picture is cleared and copied
        const UBOOL bForeground = depthPriorityGroup == SDPG_Foreground;
        if (bForeground)
            RHIClear(Context, 0, FLinearColor{1.f, 1.f, 1.f, 1.f}, 1, 1.f, 0, 0);
        DWORD maxX = 0, maxY = 0;
        for (INT i = 0; i < shadows.Num(); i++) {
            const FProjectedShadowInfo* shadow = shadows(i);
            if (!shadow->bAllocated)
                continue;
            shadow->RenderDepth(Context, *this, depthPriorityGroup);
            const DWORD size = shadow->Resolution + 2 * FProjectedShadowInfo::Border;
            maxX = std::max(maxX, shadow->X + size);
            maxY = std::max(maxY, shadow->Y + size);
        }
        FResolveParams params;
        if (!bForeground) {
            params.X1 = params.Y1 = 0;
            params.X2 = static_cast<INT>(maxX);
            params.Y2 = static_cast<INT>(maxY);
        }
        FinishRenderingShadowDepth(params);

        if (light->LightShadowMode == LightShadow_Modulate)
            BeginRenderingSceneColor(0);
        else
            BeginRenderingLightAttenuation();
        for (INT i = 0; i < Views.Num(); i++) {
            const FViewInfo& view = Views(i);
            SetViewport(view);
            light->SetScissorRect(Context, view);
            for (INT j = 0; j < shadows.Num(); j++)
                if (shadows(j)->bAllocated && shadows(j)->SubjectSceneInfo->Proxy->GetDepthPriorityGroup(&view) == depthPriorityGroup)
                    shadows(j)->RenderProjection(Context, view);
            RHISetScissorRect(Context, 0, 0, 0, 0, 0);
        }
        for (INT i = 0; i < shadows.Num(); i++)
            if (shadows(i)->bAllocated) {
                shadows(i)->bAllocated = 0;
                shadows(i)->bRendered = 1;
                numDone++;
            }
        drawn = 1;
    }
    return drawn;
}

FShadowVolumeDrawInterface::FShadowVolumeDrawInterface(FCommandContextRHI* context, const FLightSceneInfo* light, DWORD depthPriorityGroup)
    : VertexShader(static_cast<FShadowVolumeVertexShader*>(GetGlobalShaderMap(SP_XBOXD3D)->FindRef(&FShadowVolumeVertexShader::StaticType).Reference)), Light(light),
      DepthPriorityGroup(depthPriorityGroup), Context(context)
{
}
// 825bff00
FShadowVolumeDrawInterface::~FShadowVolumeDrawInterface()
{
    if (bDirty) {
        RHISetDepthState(Context, TStaticDepthState<1, CF_LessEqual>::GetRHI());
        RHISetColorWriteEnable(Context, 1);
        RHISetStencilState(Context, TStaticStencilState<>::GetRHI());
        RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
    }
    RHISetColorWriteEnable(GDirect3DDevice, 1);
}
void FShadowVolumeDrawInterface::DrawPrimitive(FPrimitiveSceneInfo* primitive)
{
    const FPrimitiveViewRelevance relevance = primitive->Proxy->GetViewRelevance(View);
    if (relevance.IsRelevant() && relevance.GetDPG(DepthPriorityGroup))
        primitive->Proxy->DrawShadowVolumes(this, View, Light, static_cast<BYTE>(DepthPriorityGroup));
}
const FShadowVolumeCache::FVolume& FShadowVolumeCache::Add(const FLightSceneInfo* light, const TArray<WORD>& indices)
{
    Init();
    FVolume volume;
    volume.NumTriangles = indices.Num() / 3;
    if (const DWORD size = indices.Num() * sizeof(WORD)) {
        volume.IndexBufferRHI = RHICreateIndexBuffer(sizeof(WORD), size);
        std::memcpy(RHILockIndexBuffer(volume.IndexBufferRHI, 0, size), indices.GetData(), size);
        RHIUnlockBuffer(volume.IndexBufferRHI);
    }
    return Volumes.Set(light, volume);
}
void FShadowVolumeCache::Draw(FShadowVolumeDrawInterface* svdi, const FVolume& volume, const FLocalShadowVertexFactory& vertexFactory,
                              const FMatrix& localToWorld)
{
    FIndexBuffer indices;
    SetBufferRHI(indices.IndexBufferRHI, volume.IndexBufferRHI);
    svdi->DrawShadowVolume(&indices, vertexFactory, localToWorld, 0, volume.NumTriangles);
    SetBufferRHI(indices.IndexBufferRHI, nullptr);
}
// 825c0010
void FShadowVolumeDrawInterface::DrawShadowVolume(const FIndexBuffer* indices, const FLocalShadowVertexFactory& vertexFactory, const FMatrix& localToWorld, INT firstIndex,
                                                  INT numTriangles)
{
    if (!bDirty) {
        RHISetDepthState(Context, TStaticDepthState<0, CF_Less>::GetRHI()); // 825c1168
        RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
        // 825bfb60
        const FMatrix viewProjection = View->ViewMatrix * View->ProjectionMatrix;
        SetVertexShaderValue(Context, VertexShader, VertexShader->ViewProjectionMatrix, &viewProjection.XPlane.X, 4);
        SetVertexShaderValue(Context, VertexShader, VertexShader->LightPosition, &Light->Position.X);
        bDirty = 1;
    }
    // the two sides of the volume count in opposite directions where the depth test fails. a mirrored mesh has them exchanged.
    using FNormalStencil = TStaticStencilState<1, CF_Always, SO_Keep, SO_Decrement, SO_Keep, 1, CF_Always, SO_Keep, SO_Increment>;   // 825c12b8
    using FMirroredStencil = TStaticStencilState<1, CF_Always, SO_Keep, SO_Increment, SO_Keep, 1, CF_Always, SO_Keep, SO_Decrement>; // 825c11f0
    if (std::signbit(MatrixDeterminant(localToWorld)))
        RHISetStencilState(Context, FMirroredStencil::GetRHI());
    else
        RHISetStencilState(Context, FNormalStencil::GetRHI());

    // 825bfd90
    const FLOAT extrusion[4] = {vertexFactory.BaseExtrusion, vertexFactory.BaseExtrusion, vertexFactory.BaseExtrusion, vertexFactory.BaseExtrusion};
    SetVertexShaderValue(Context, VertexShader, VertexShader->BaseExtrusion, extrusion);
    SetVertexShaderValue(Context, VertexShader, VertexShader->LocalToWorld, &localToWorld.XPlane.X, 4);
    vertexFactory.Set(Context);
    static FBoundShaderStateRHIRef boundShaderState; // 82c0e1b0, all these vertex factories have the same layout
    if (!boundShaderState) {
        DWORD strides[MaxVertexElementCount]{};
        vertexFactory.GetStreamStrides(strides);
        boundShaderState = RHICreateBoundShaderState(vertexFactory.Declaration, strides, VertexShader->GetVertexShader(), nullptr);
    }
    RHISetBoundShaderState(Context, boundShaderState);
    RHIDrawIndexedPrimitive(Context, indices, PT_TriangleList, firstIndex, numTriangles);
}

// 825c0468
UBOOL FSceneRenderer::RenderShadowVolumes(const FLightSceneInfo* light, DWORD depthPriorityGroup)
{
    CENSUS_SCOPE("render/pass", "shadow volumes");
    if (!::NeedsShadowVolumes())
        return 0;
    FShadowVolumeDrawInterface drawer(Context, light, depthPriorityGroup);
    for (INT i = 0; i < Views.Num(); i++) {
        const FViewInfo& view = Views(i);
        const FVisibleLightDPGInfo& info = view.VisibleLightInfos(light->Id).DPGInfo[depthPriorityGroup];
        if (info.NumVisiblePrimitives <= 0 && !(light->LightShadowMode == LightShadow_Modulate && info.bHasVisibleModulatedPrimitives))
            continue;
        drawer.SetView(&view);
        // 825b3a78
        BeginRenderingLightAttenuation();
        RHISetColorWriteEnable(GDirect3DDevice, 0);
        SetViewport(view);
        light->SetScissorRect(Context, view); // stays set after the last view
        for (const FLightPrimitiveInteraction* link = light->DynamicPrimitiveList; link; link = link->NextPrimitive)
            if (link->CountsAsShadowVolume())
                drawer.DrawPrimitive(link->Primitive);
    }
    return drawer.IsDirty();
}
