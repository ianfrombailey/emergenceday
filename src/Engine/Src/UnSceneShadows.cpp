// shadows of a light: the depth pictures of projected shadows and the volumes that count in the stencil.
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "PortCensus.h"
#include "EngineXdk.h"
#include "UnScenePostProcess.h"
#include "UnScenePrivate.h"
#include "UnShadowVolume.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>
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

// port: the depth picture of all shadows was cleared whole for this frame. each shadow cleared its own square, and a clear of a
// part makes the gpu load the old picture for the rest
static UBOOL GIsShadowPictureClear;

// 825bbc40
void FProjectedShadowInfo::RenderDepth(FCommandContextRHI* context, const FSceneRenderer& renderer, DWORD depthPriorityGroup) const
{
    RHISetViewport(X, Y, X + Resolution + 2 * Border, Y + Resolution + 2 * Border);
    if (!GIsShadowPictureClear)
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

// the one real shadow lies on its owner's body too, so a change of owner from one frame to the next shows as black that comes and
// goes on the characters. the old owner's fades out before the new one's fades in. a camera cut changes it at once.
// EDAY_SHADOW_SNAP=1: at once always
static void FadeShadowOwner(TArray<FProjectedShadowInfo*>& sorted, const TArray<FViewInfo>& views)
{
    static const bool snap = std::getenv("EDAY_SHADOW_SNAP") != nullptr;
    constexpr FLOAT FadeTime = 0.3f, CutDistance = 300.f;
    // (light and thing: a thing can have a shadow from each light. compared only, never read through. by component: a light that
    // moves or flickers is a new light of the scene every frame)
    static const ULightComponent* light;
    static const UPrimitiveComponent* owner;
    static FLOAT strength;
    static DOUBLE lastTime;
    static FVector lastEye;
    if (snap || !views.Num())
        return;
    const DOUBLE now = appSeconds();
    const FLOAT step = std::clamp(static_cast<FLOAT>(now - lastTime), 0.f, 1.f) / FadeTime;
    const FVector eye = views(0).ViewOrigin;
    const FLOAT x = eye.X - lastEye.X, y = eye.Y - lastEye.Y, z = eye.Z - lastEye.Z;
    const bool cut = x * x + y * y + z * z > CutDistance * CutDistance || now - lastTime > 1.;
    lastTime = now;
    lastEye = eye;
    INT held = -1;
    for (INT i = 0; i < sorted.Num() && held < 0; i++)
        if (sorted(i)->LightSceneInfo->LightComponent == light && sorted(i)->SubjectSceneInfo->Component == owner)
            held = i;
    if (cut) {
        strength = 1.f;
        held = 0;
    } else if (held > 0) {
        strength -= step;
        if (strength <= 0.f) {
            strength = 0.f;
            held = 0;
        }
    } else if (held == 0) {
        strength = std::min(strength + step, 1.f);
    } else {
        strength = std::min(step, 1.f);
        held = 0;
    }
    std::swap(sorted(0), sorted(held));
    light = sorted(0)->LightSceneInfo->LightComponent;
    owner = sorted(0)->SubjectSceneInfo->Component;
    // (a strength of nothing at all is no shadow to the projection's shader)
    // held faint: a fault in its depth picture that only the console shows ("shadow picture" in the log) lies on the whole body.
    // EDAY_SHADOW_STRENGTH=100: the disc's
    static const FLOAT most = std::getenv("EDAY_SHADOW_STRENGTH") ? static_cast<FLOAT>(std::atoi(std::getenv("EDAY_SHADOW_STRENGTH"))) * 0.01f : 0.2f;
    sorted(0)->FadeAlpha *= std::max(strength * most, 0.01f);
}

// a shadow costs its casters drawn once more and a projection over the scene. the largest on screen stays, the rest are left out
// of the frame. EDAY_MAX_SHADOWS=n, 0 for all, -1 for none
static void CutShadows(const TArray<FProjectedShadowInfo*>& all, const TArray<FViewInfo>& views)
{
    // (what darkens the ground in a view comes before a shadow that no view shows and before what the world throws on a thing)
    const auto isSeen = [&](INT index) {
        for (INT i = 0; i < views.Num(); i++)
            if (views(i).ProjectedShadowVisibilityMap.IsSet(index))
                return true;
        return false;
    };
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
    if (most == 0)
        return;
    TArray<FProjectedShadowInfo*> sorted;
    for (INT i = 0; i < all.Num(); i++) {
        if (!all(i)->HasSubjectPrimitives())
            continue;
        if (isSeen(i) && !all(i)->bPreShadow)
            sorted.AddItem(all(i));
        else
            all(i)->bCut = 1;
    }
    if (!sorted.Num() || (sorted.Num() <= most && most > 1))
        return;
    // (the player's squad before anyone else: the shadow a player looks at most is their own)
    const auto isSquad = [](const FProjectedShadowInfo* shadow) {
        const AActor* const owner = shadow->SubjectSceneInfo ? shadow->SubjectSceneInfo->Owner : nullptr;
        if (!owner || !owner->Class)
            return false;
        const FString name = owner->Class->GetName();
        const TCHAR* const text = *name;
        return text[0] == 'P' && text[1] == 'a' && text[2] == 'w' && text[3] == 'n' && text[4] == '_' && text[5] == 'C' && text[6] == 'O' && text[7] == 'G';
    };
    // (the one that had it keeps it until another is a third larger: two of a size took it from each other from frame to frame)
    static const UPrimitiveComponent* last;
    const auto weight = [&](const FProjectedShadowInfo* shadow) {
        return static_cast<FLOAT>(shadow->Resolution) * (shadow->SubjectSceneInfo && shadow->SubjectSceneInfo->Component == last ? 1.33f : 1.f);
    };
    // (asked once each: the answer makes a string)
    std::vector<const FProjectedShadowInfo*> squad;
    for (INT i = 0; i < sorted.Num(); i++)
        if (isSquad(sorted(i)))
            squad.push_back(sorted(i));
    const auto inSquad = [&](const FProjectedShadowInfo* shadow) { return std::find(squad.begin(), squad.end(), shadow) != squad.end(); };
    std::sort(&sorted(0), &sorted(0) + sorted.Num(), [&](const FProjectedShadowInfo* a, const FProjectedShadowInfo* b) {
        const bool squadA = inSquad(a), squadB = inSquad(b);
        return squadA != squadB ? squadA : weight(a) > weight(b);
    });
    last = sorted(0)->SubjectSceneInfo ? sorted(0)->SubjectSceneInfo->Component : nullptr;
    if (most == 1)
        FadeShadowOwner(sorted, views);
    for (INT i = most; i < sorted.Num(); i++)
        sorted(i)->bCut = 1;
}

#if defined(__vita__)
// each change of the thing that has the real shadow, with the box it may darken: a black box on the ground is one of these, or
// none of them and then the discs or the stencil
static void TellShadowDrawn(const TArray<FProjectedShadowInfo*>& all, const TArray<FViewInfo>& views)
{
    static const UPrimitiveComponent* last;
    static INT told, changes;
    const FProjectedShadowInfo* drawn = nullptr;
    for (INT i = 0; i < all.Num() && !drawn; i++)
        for (INT v = 0; v < views.Num() && !drawn; v++)
            if (!all(i)->bCut && all(i)->HasSubjectPrimitives() && views(v).ProjectedShadowVisibilityMap.IsSet(i))
                drawn = all(i);
    const FPrimitiveSceneInfo* const subject = drawn ? drawn->SubjectSceneInfo : nullptr;
    const UPrimitiveComponent* const now = subject ? subject->Component : nullptr;
    if (now == last)
        return;
    last = now;
    changes++;
    if (!GLog || told >= 300)
        return;
    told++;
    if (!subject) {
        GLog->Logf(TEXT("real shadow: change %d, now nobody"), changes);
        return;
    }
    const FBoxSphereBounds& b = subject->Bounds;
    GLog->Logf(TEXT("real shadow: change %d, now %s, size %d, strength %d%%, at %d %d %d, extent %d %d %d, light mode %d, from the world %d, leaves %d %d %d%% of the light"), changes,
               subject->Owner ? *subject->Owner->GetName() : TEXT("nobody"), static_cast<INT>(drawn->Resolution), static_cast<INT>(drawn->FadeAlpha * 100.f),
               static_cast<INT>(b.Origin.X), static_cast<INT>(b.Origin.Y), static_cast<INT>(b.Origin.Z), static_cast<INT>(b.BoxExtent.X), static_cast<INT>(b.BoxExtent.Y),
               static_cast<INT>(b.BoxExtent.Z), static_cast<INT>(drawn->LightSceneInfo->LightShadowMode), static_cast<INT>(drawn->bPreShadow),
               static_cast<INT>(drawn->LightSceneInfo->ModShadowColor.R * 100.f), static_cast<INT>(drawn->LightSceneInfo->ModShadowColor.G * 100.f),
               static_cast<INT>(drawn->LightSceneInfo->ModShadowColor.B * 100.f));
}

// a thing whose shadow is left out of the frame, and a character too small on screen to be given one, gets a dark soft disc on
// the ground under it, drawn into the scene's own pass: two triangles and a pixel shader of four lines where a shadow costs its casters drawn again and a projection.
// EDAY_BLOB_SHADOWS=0: none
UBOOL FSceneRenderer::RenderBlobShadows(DWORD depthPriorityGroup)
{
    static const bool on = !std::getenv("EDAY_BLOB_SHADOWS") || std::atoi(std::getenv("EDAY_BLOB_SHADOWS")) != 0;
    // dev aid: EDAY_BLOB_SHADOWS=2 draws the discs black and through everything
    static const bool plain = std::getenv("EDAY_BLOB_SHADOWS") && std::atoi(std::getenv("EDAY_BLOB_SHADOWS")) == 2;
    if (!on || depthPriorityGroup != SDPG_World || !(ViewFamily.ShowFlags & SHOW_DynamicShadows))
        return 0;
    static const char* const text =
        "#define c pixelConstants\n"
        "uniform float4 c[1];\n"
        "void main(\n"
        "    float4 v0 : TEXCOORD0,\n"
        "    float4 out outColor : COLOR)\n"
        "{\n"
        "    float2 d = v0.xy * 2.0 - 1.0;\n"
        "    float a = saturate(1.0 - dot(d, d));\n"
        "    float k = 1.0 - c[0].x * a * a;\n"
        "    outColor = float4(k, k, k, 1.0);\n"
        "}\n";
    // (the filter vertex shader hands the corner's own coordinate on in the first interpolator; its second one is worked out
    // from the position for a picture of the screen)
    FRHIPixelShader* const own = Xdk::GetOwnPixelShader(text, 1, 0, 1);
    if (!own)
        return 0;
    UBOOL bDrawn = 0;
    // (each light that reaches a thing has a shadow record of its own: a thing gets one disc, and none beside a real shadow)
    static std::vector<INT> done;
    static DWORD frames, discs, reached;
    for (INT v = 0; v < Views.Num(); v++) {
        const FViewInfo& view = Views(v);
        done.clear();
        for (INT i = 0; i < ProjectedShadows.Num(); i++)
            if (const FProjectedShadowInfo* const shadow = ProjectedShadows(i); !shadow->bCut && !shadow->bPreShadow && shadow->SubjectSceneInfo && shadow->HasSubjectPrimitives()
                && view.ProjectedShadowVisibilityMap.IsSet(i))
                done.push_back(shadow->SubjectSceneInfo->Id);
        // (every shadow of one frame in 1800: whose, and what became of it)
        for (INT i = 0; frames % 1800 == 900 && GLog && i < ProjectedShadows.Num(); i++) {
            const FProjectedShadowInfo* const shadow = ProjectedShadows(i);
            const AActor* const owner = shadow->SubjectSceneInfo ? shadow->SubjectSceneInfo->Owner : nullptr;
            GLog->Logf(TEXT("blob shadow: record of %s: %s, seen %d, from the world %d, casters %d, size %d, strength %d%%"), owner ? *owner->GetName() : TEXT("nobody"),
                       shadow->bCut ? TEXT("left out") : TEXT("drawn"), static_cast<INT>(view.ProjectedShadowVisibilityMap.IsSet(i)), static_cast<INT>(shadow->bPreShadow),
                       static_cast<INT>(shadow->HasSubjectPrimitives()), static_cast<INT>(shadow->Resolution), static_cast<INT>(shadow->FadeAlpha * 100.f));
        }
        UBOOL bSet = 0;
        // (the things of the shadows left out, then the characters in view: one at the smallest shadow size has no record)
        for (INT i = 0; i < ProjectedShadows.Num() + view.VisibleDynamicPrimitives.Num(); i++) {
            const FPrimitiveSceneInfo* subject = nullptr;
            if (i < ProjectedShadows.Num()) {
                const FProjectedShadowInfo* const shadow = ProjectedShadows(i);
                subject = shadow->SubjectSceneInfo;
                // (only what moves: a placed thing's shadow is in the baked light)
                if (!shadow->bCut || shadow->bPreShadow || !subject || subject->bStatic || !view.PrimitiveVisibilityMap.IsSet(subject->Id))
                    continue;
            } else {
                subject = view.VisibleDynamicPrimitives(i - ProjectedShadows.Num());
                if (subject->ShadowParent || !subject->bCastDynamicShadow || !subject->Owner || !subject->Owner->IsA(APawn::StaticClass()))
                    continue;
            }
            reached++;
            if (std::find(done.begin(), done.end(), subject->Id) != done.end())
                continue;
            done.push_back(subject->Id);
            const FBoxSphereBounds& bounds = subject->Bounds;
            FLOAT radius = std::clamp(std::max(bounds.BoxExtent.X, bounds.BoxExtent.Y) * 1.1f, 30.f, 160.f);
            // the disc lies at the bottom of the thing's bounds, a little above the ground it stands on. an animated thing's
            // bounds reach well below its feet (the disc lay under the street): where its owner has a cylinder, that stands
            // on the ground
            FLOAT ground = bounds.Origin.Z - bounds.BoxExtent.Z + 3.f;
            if (subject->Owner && subject->Owner->CollisionComponent && subject->Owner->CollisionComponent->IsA(UCylinderComponent::StaticClass())) {
                const UCylinderComponent* const cylinder = static_cast<const UCylinderComponent*>(subject->Owner->CollisionComponent);
                ground = subject->Owner->Location.Z - cylinder->CollisionHeight + 4.f;
                radius = std::clamp(cylinder->CollisionRadius * 1.8f, 30.f, 160.f);
            }
            const FLOAT x = bounds.Origin.X - view.ViewOrigin.X, y = bounds.Origin.Y - view.ViewOrigin.Y, z = bounds.Origin.Z - view.ViewOrigin.Z;
            if (x * x + y * y + z * z > 3500.f * 3500.f)
                continue;
            struct FQuadVertex {
                FLOAT Position[4];
                FLOAT TextureCoordinate[2];
                FLOAT Padding[2];
            } vertices[4];
            UBOOL bInFront = 1;
            const FMatrix& m = view.ViewProjectionMatrix;
            for (INT k = 0; k < 4; k++) {
                const FLOAT px = bounds.Origin.X + (k & 1 ? radius : -radius), py = bounds.Origin.Y + (k & 2 ? radius : -radius);
                FQuadVertex& vertex = vertices[k];
                vertex.Position[0] = px * m.XPlane.X + py * m.YPlane.X + ground * m.ZPlane.X + m.WPlane.X;
                vertex.Position[1] = px * m.XPlane.Y + py * m.YPlane.Y + ground * m.ZPlane.Y + m.WPlane.Y;
                vertex.Position[2] = px * m.XPlane.Z + py * m.YPlane.Z + ground * m.ZPlane.Z + m.WPlane.Z;
                vertex.Position[3] = px * m.XPlane.W + py * m.YPlane.W + ground * m.ZPlane.W + m.WPlane.W;
                vertex.TextureCoordinate[0] = k & 1 ? 1.f : 0.f;
                vertex.TextureCoordinate[1] = k & 2 ? 1.f : 0.f;
                vertex.Padding[0] = vertex.Padding[1] = 0.f;
                // (a corner behind the camera: the disc is left out, the camera stands on it)
                bInFront &= vertex.Position[3] > 20.f;
            }
            if (!bInFront)
                continue;
            if (!bSet) {
                bSet = 1;
                BeginRenderingSceneColor(0);
                SetViewport(view);
                RHISetBlendState(Context, TStaticBlendState<BO_Add, BF_DestColor, BF_Zero, BO_Add, BF_Zero, BF_One>::GetRHI());
                if (plain)
                    RHISetDepthState(Context, TStaticDepthState<0, CF_Always>::GetRHI());
                else
                    RHISetDepthState(Context, TStaticDepthState<0, CF_LessEqual>::GetRHI());
                RHISetRasterizerState(Context, TStaticRasterizerState<FM_Solid, CM_None>::GetRHI());
                RHISetStencilState(Context, TStaticStencilState<>::GetRHI());
                static FBoundShaderStateRHIRef state;
                if (!state) {
                    const DWORD strides[MaxVertexElementCount] = {FilterVertexStride};
                    state = RHICreateBoundShaderState(GetFilterVertexDeclaration(), strides, GetPostProcessShader<FDOFAndBloomBlendVertexShader>()->GetVertexShader(), own);
                }
                RHISetBoundShaderState(Context, state);
                // (how dark the middle gets)
                // (0.45 of the light is left. the one scene frame's picture holds it through the gamma, where that is 0.70)
                const FLOAT values[4] = {plain ? 1.f : IsOneSceneFrame() ? 0.30f : 0.55f, 0.f, 0.f, 0.f};
                FCommandContextRHI::WriteRegisters(Context->PixelShaderConstants, Context->ChangedPixelConstants, 0, values, 1);
            }
            static const WORD indices[6] = {0, 1, 3, 0, 3, 2};
            RHIDrawIndexedPrimitiveUP(Context, PT_TriangleList, 0, 4, 2, indices, sizeof(WORD), vertices, sizeof(FQuadVertex));
            bDrawn = 1;
            discs++;
            // (whose discs they are and where they lie, for one frame in 1800)
            if (frames % 1800 == 900 && GLog)
                GLog->Logf(TEXT("blob shadow: %s of %s, disc at %d %d %d radius %d, bounds %d up %d, owner at %d, camera at %d %d %d"), *subject->Component->GetName(),
                           subject->Owner ? *subject->Owner->GetName() : TEXT("nobody"), static_cast<INT>(bounds.Origin.X), static_cast<INT>(bounds.Origin.Y), static_cast<INT>(ground),
                           static_cast<INT>(radius), static_cast<INT>(bounds.Origin.Z), static_cast<INT>(bounds.BoxExtent.Z), subject->Owner ? static_cast<INT>(subject->Owner->Location.Z) : 0,
                           static_cast<INT>(view.ViewOrigin.X), static_cast<INT>(view.ViewOrigin.Y), static_cast<INT>(view.ViewOrigin.Z));
        }
    }
    if (++frames % 1800 == 0) {
        std::fprintf(stderr, "blob shadows in 1800 frames: %.1f discs a frame for %.1f shadows left out\n", discs / 1800., reached / 1800.);
        discs = reached = 0;
    }
    if (bDrawn)
        RHISetBlendState(Context, TStaticBlendState<>::GetRHI());
    return bDrawn;
}
#endif

// a pass of shadow depths costs a whole scene, and going back to the picture it darkens another. so the shadows of all lights are
// laid out in the depth picture together and drawn in one pass before the frame's first. lights are taken whole and in the order
// the passes use them: from the first one that finds no room on, the lights draw theirs as before, when nothing drawn ahead is
// waiting any more.
void FSceneRenderer::RenderShadowDepthsAhead(DWORD depthPriorityGroup)
{
    if (depthPriorityGroup == SDPG_World)
        CutShadows(ProjectedShadows, Views);
#if defined(__vita__)
    if (depthPriorityGroup == SDPG_World)
        TellShadowDrawn(ProjectedShadows, Views);
#endif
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
    RHISetViewport(0, 0, GShadowDepthSurface.Surface->SizeX, GShadowDepthSurface.Surface->SizeY);
    RHIClear(Context, 0, FLinearColor{1.f, 1.f, 1.f, 1.f}, 1, 1.f, 1, 0);
    GIsShadowPictureClear = 1;
    for (INT i = 0; i < taken.Num(); i++)
        if (taken(i)->bAhead)
            taken(i)->RenderDepth(Context, *this, depthPriorityGroup);
    GIsShadowPictureClear = 0;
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
