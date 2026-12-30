// which shadows a frame has: each moving thing gets one from every light that projects shadows on it.
#include "UnScenePrivate.h"
#include "UnDrawingPolicy.h"
#include "UnAnim.h"
#include "UnMatrix.h"
#include "UnWorld.h"

#include <cstdlib>
#include <algorithm>
#include <cmath>

void GetViewFrustumBounds(FConvexVolume& volume, const FMatrix& viewProjection, UBOOL useNearPlane); // 825a59b8

// 825bba60
FProjectedShadowInfo::FProjectedShadowInfo(const FLightSceneInfo* light, const FPrimitiveSceneInfo* subject, const FProjectedShadowInitializer& initializer,
                                           UBOOL preShadow, DWORD resolution, FLOAT fadeAlpha)
    : LightSceneInfo(light), SubjectSceneInfo(subject), SubjectMatrix(preShadow ? initializer.PreSubjectMatrix : initializer.SubjectMatrix),
      SubjectAndReceiverMatrix(initializer.SubjectMatrix), ReceiverMatrix(preShadow ? initializer.SubjectMatrix : initializer.PostSubjectMatrix),
      InvReceiverMatrix(MatrixInverse(ReceiverMatrix)), MaxSubjectDepth(initializer.MaxSubjectDepth), X(0), Y(0), Resolution(resolution), FadeAlpha(fadeAlpha),
      bAllocated(0), bRendered(0), bDirectionalLight(initializer.bDirectionalLight), bPreShadow(preShadow != 0), bAhead(0), bCut(0)
{
    GetViewFrustumBounds(SubjectFrustum, SubjectMatrix, 1);
    GetViewFrustumBounds(ReceiverFrustum, ReceiverMatrix, 1);
}

static UBOOL IsVisibleInAnyView(const TArray<FViewInfo>& views, const FPrimitiveSceneInfo* primitive)
{
    for (INT i = 0; i < views.Num(); i++)
        if (views(i).PrimitiveVisibilityMap.IsSet(primitive->Id))
            return 1;
    return 0;
}

// twice as many texels as the sphere has pixels, between the two limits of the light
static DWORD GetShadowResolution(const FViewInfo& view, const FBoxSphereBounds& bounds, DWORD minResolution, DWORD maxResolution, FLOAT pixelScale = 1.f)
{
    constexpr DWORD largest = FProjectedShadowInfo::DepthTextureSize - 2 * FProjectedShadowInfo::Border;
    const FLOAT scaleX = view.SizeX * view.ProjectionMatrix.XPlane.X * 0.5f, scaleY = view.SizeY * view.ProjectionMatrix.YPlane.Y * 0.5f;
    const FMatrix& m = view.ViewProjectionMatrix;
    const FLOAT w = bounds.Origin.Z * m.ZPlane.W + m.YPlane.W * bounds.Origin.Y + m.XPlane.W * bounds.Origin.X + m.WPlane.W;
    const FLOAT radius = (scaleX - scaleY >= 0.f ? scaleX : scaleY) / (w - 1.f >= 0.f ? w : 1.f) * bounds.SphereRadius;
    const DWORD wanted = static_cast<DWORD>(static_cast<INT>(radius * 2.f * pixelScale));
    const DWORD low = std::min(minResolution, largest), high = std::min(maxResolution - 2 * FProjectedShadowInfo::Border, largest);
    return wanted < low ? low : std::min(wanted, high);
}

// 825bcb18
void FSceneRenderer::CreateProjectedShadow(const FLightPrimitiveInteraction* interaction, TArray<FProjectedShadowInfo*>& outPreShadows)
{
    const FLightSceneInfo* const light = interaction->Light;
    const FPrimitiveSceneInfo* const subject = interaction->Primitive;
    // one shadow for a whole group
    if (!interaction->bProjectedShadow || interaction->bShadowVolume || subject->ShadowParent)
        return;
    UBOOL bRelevant = 0;
    for (INT i = 0; i < Views.Num(); i++)
        bRelevant |= subject->Proxy->GetViewRelevance(&Views(i)).IsRelevant() != 0;
    if (!bRelevant)
        return;

#if defined(__vita__)
    // port: a moved piece of the level (a door, a gate) is large and won the frame's one shadow whenever no character was near: a
    // black box on the ground that came and went. EDAY_PROP_SHADOWS=1: they cast too
    static const bool props = std::getenv("EDAY_PROP_SHADOWS") && std::atoi(std::getenv("EDAY_PROP_SHADOWS"));
    if (!props && subject->Owner && subject->Owner->IsA(AInterpActor::StaticClass()))
        return;
    // what the level throws on a character is never drawn while the shadows of a frame are capped (CutShadows), and finding what
    // casts it goes through all still things of the light
    static const bool preShadows = std::getenv("EDAY_MAX_SHADOWS") && !std::atoi(std::getenv("EDAY_MAX_SHADOWS"));
#else
    constexpr bool preShadows = true;
#endif
    FBoxSphereBounds bounds = subject->Bounds;
    for (const FPrimitiveSceneInfo* child = subject->FirstShadowChild; child; child = child->NextShadowChild)
        bounds = UnionBounds(bounds, child->Bounds);
    FPlane sphere;
    static_cast<FVector&>(sphere) = bounds.Origin;
    sphere.W = bounds.SphereRadius;
    FProjectedShadowInitializer initializer;
    if (!light->GetProjectedShadowInitializer(sphere, initializer))
        return;

    const DWORD minResolution = static_cast<DWORD>(light->MinShadowResolution > 0 ? light->MinShadowResolution : GEngine->MinShadowResolution);
    const DWORD maxResolution = static_cast<DWORD>(light->MaxShadowResolution > 0 ? light->MaxShadowResolution : GEngine->MaxShadowResolution);
    DWORD resolution = 0;
    for (INT i = 0; i < Views.Num(); i++)
        resolution = std::max(resolution, GetShadowResolution(Views(i), bounds, minResolution, maxResolution));

    // it fades out before it gets too small
    const DWORD range = maxResolution == minResolution ? 1 : maxResolution - minResolution;
    // how large it is on the console's 720 lines: with fewer lines it would be gone at three quarters of the distance.
    // EDAY_SHADOW_FADE_BY_PIXELS=1: by the pixels there are
    static const bool byPixels = std::getenv("EDAY_SHADOW_FADE_BY_PIXELS") != nullptr;
    const FLOAT lines = Views.Num() ? static_cast<FLOAT>(Views(0).SizeY) : 720.f;
    const FLOAT consoleScale = byPixels || !(lines > 0.f && lines < 720.f) ? 1.f : 720.f / lines;
    DWORD consoleResolution = 0;
    for (INT i = 0; i < Views.Num(); i++)
        consoleResolution = std::max(consoleResolution, GetShadowResolution(Views(i), bounds, minResolution, maxResolution, consoleScale));
    const FLOAT fadeAlpha = static_cast<FLOAT>(std::pow(static_cast<FLOAT>(consoleResolution - minResolution) / static_cast<FLOAT>(range), 0.2f));
    if (!(fadeAlpha > 0.f))
        return;

    auto* const shadow = new FProjectedShadowInfo(light, subject, initializer, 0, resolution, fadeAlpha);
    ProjectedShadows.AddItem(shadow);
    if (ViewFamily.ShowFlags & SHOW_ShadowFrustums)
        for (INT i = 0; i < Views.Num(); i++)
            DrawShadowFrustum(Views(i), *shadow, sphere);

    // what falls on the group is only drawn when the group is seen
    UBOOL bVisible = IsVisibleInAnyView(Views, subject);
    for (const FPrimitiveSceneInfo* child = subject->FirstShadowChild; child && !bVisible; child = child->NextShadowChild)
        bVisible = IsVisibleInAnyView(Views, child);
    FProjectedShadowInfo* preShadow = nullptr;
    if (bVisible && preShadows) {
        preShadow = new FProjectedShadowInfo(light, subject, initializer, 1, resolution >> 1, fadeAlpha);
        ProjectedShadows.AddItem(preShadow);
        outPreShadows.AddItem(preShadow);
    }

    const auto addToShadows = [shadow, preShadow](const FPrimitiveSceneInfo* primitive) {
        shadow->AddSubjectPrimitive(primitive);
        if (preShadow)
            preShadow->ReceiverPrimitives.AddItem(primitive);
    };
    for (const FPrimitiveSceneInfo* child = subject->FirstShadowChild; child; child = child->NextShadowChild)
        addToShadows(child);
    addToShadows(subject);
}

// 825bd3f8
void FSceneRenderer::InitDynamicShadows()
{
    for (FSetBitIterator it = Scene->Lights.Iterate(); it; ++it) {
        const FLightSceneInfo* const light = Scene->Lights(*it);
        UBOOL bVisible = 0;
        for (INT i = 0; i < Views.Num(); i++)
            for (const FVisibleLightDPGInfo& info : Views(i).VisibleLightInfos(light->Id).DPGInfo)
                if (info.NumVisiblePrimitives > 0 || (light->LightShadowMode == LightShadow_Modulate && info.bHasVisibleModulatedPrimitives))
                    bVisible = 1;
        if (!bVisible || !light->bCastDynamicShadow || !light->bProjectedShadows)
            continue;

        TArray<FProjectedShadowInfo*> preShadows;
        for (const FLightPrimitiveInteraction* interaction = light->DynamicPrimitiveList; interaction; interaction = interaction->NextPrimitive)
            CreateProjectedShadow(interaction, preShadows);
        // what stands still throws its shadow on the things that move
        if (preShadows.Num())
            for (const FLightPrimitiveInteraction* interaction = light->StaticPrimitiveList; interaction; interaction = interaction->NextPrimitive) {
                const FPrimitiveSceneInfo* const primitive = interaction->Primitive;
                for (INT i = 0; i < preShadows.Num(); i++)
                    if (preShadows(i)->SubjectFrustum.IntersectBox(primitive->Bounds.Origin, primitive->Bounds.BoxExtent))
                        preShadows(i)->AddSubjectPrimitive(primitive);
            }
    }
    for (INT i = 0; i < Views.Num(); i++)
        Views(i).ProjectedShadowVisibilityMap.Init(1, ProjectedShadows.Num());
}
