// the scene of a world: the game thread hands its primitives, lights, captures and fog over to the rendering thread.
#include "UnScenePrivate.h"
#include "UnRenderingThread.h"
#include "UnSceneCapture.h"
#include "UnWorld.h"
#include <algorithm>
#include <cstring>

template <class T, class... A>
static void RunOnRenderThread(A... arguments)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<T>(arguments...);
    else
        T(arguments...).Execute();
}

template <class T>
static void RemoveItem(TArray<T>& items, T item)
{
    for (INT i = 0; i < items.Num(); i++)
        if (items(i) == item)
            items.Remove(i--);
}

// calls a function of the scene with one argument. the name is what the log shows of the command.
template <class T, void (FScene::*Call)(T), const TCHAR* const& Name>
struct TSceneCommand final : FRenderCommand {
    FScene* Scene; // 0x04
    T Argument;    // 0x08

    TSceneCommand(FScene* scene, T argument) : Scene(scene), Argument(argument) {}
    DWORD Execute() override
    {
        (Scene->*Call)(Argument);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return Name; }
};
#define DECLARE_SCENE_COMMAND(Name, Type, Function) \
    static const TCHAR* const Name##Text = TEXT(#Name); \
    using Name = TSceneCommand<Type, &FScene::Function, Name##Text>;
DECLARE_SCENE_COMMAND(FAddPrimitiveCommand, FPrimitiveSceneInfo*, AddPrimitive_RenderThread)       // 825464b8, 825464e8
DECLARE_SCENE_COMMAND(FRemovePrimitiveCommand, FPrimitiveSceneInfo*, RemovePrimitive_RenderThread) // 825466c8, 825466f8
DECLARE_SCENE_COMMAND(FAddLightCommand, FLightSceneInfo*, AddLight_RenderThread)                   // 82546a30, 82546a60
DECLARE_SCENE_COMMAND(FRemoveLightCommand, FLightSceneInfo*, RemoveLight_RenderThread)             // 82546c40, 82546c70
DECLARE_SCENE_COMMAND(FAddFogCommand, FHeightFogSceneInfo, AddHeightFog_RenderThread)              // 82546d90, 82546e30
DECLARE_SCENE_COMMAND(FRemoveFogCommand, const UHeightFogComponent*, RemoveHeightFog_RenderThread) // 82546f08
DECLARE_SCENE_COMMAND(FAddSceneCaptureCommand, FCaptureSceneInfo*, AddSceneCapture_RenderThread)   // 82547240, 82547300
DECLARE_SCENE_COMMAND(FRemoveCaptureCommand, FCaptureSceneInfo*, RemoveSceneCapture_RenderThread)  // 825473d0, 82547440
#undef DECLARE_SCENE_COMMAND

void FScene::AddPrimitive(UPrimitiveComponent* primitive)
{
    // a primitive that is put back in the same frame keeps its movement for the motion blur
    const FLOAT now = GWorld->GetTimeSeconds();
    const FLOAT elapsed = now - primitive->LastSubmitTime;
    if (elapsed < -1e-4f || primitive->LastSubmitTime < 1e-4f) {
        primitive->PreviousLocalToWorld = primitive->LocalToWorld;
        primitive->PendingPreviousLocalToWorld = primitive->LocalToWorld;
        primitive->LastSubmitTime = now;
    }
    else if (!(elapsed <= 1e-4f)) {
        primitive->PreviousLocalToWorld = primitive->PendingPreviousLocalToWorld;
        primitive->PendingPreviousLocalToWorld = primitive->LocalToWorld;
        primitive->LastSubmitTime = now;
    }

    if (FPrimitiveSceneProxy* proxy = primitive->CreateSceneProxy())
        RunOnRenderThread<FAddPrimitiveCommand>(this, new FPrimitiveSceneInfo(primitive, proxy, this));
}
void FScene::RemovePrimitive(UPrimitiveComponent* primitive)
{
    FPrimitiveSceneInfo* sceneInfo = static_cast<FPrimitiveSceneInfo*>(primitive->SceneInfo);
    if (!sceneInfo)
        return;
    primitive->SceneInfo = nullptr;
    RunOnRenderThread<FRemovePrimitiveCommand>(this, sceneInfo);
    BeginCleanup(sceneInfo);
}
// 825464f8
void FScene::RemovePrimitive_RenderThread(FPrimitiveSceneInfo* primitive)
{
    if (primitive->LightEnvironment) {
        FLightEnvironmentSceneInfo& environment = GetLightEnvironmentSceneInfo(primitive->LightEnvironment);
        RemoveItem(environment.Primitives, primitive);
        if (!environment.Lights.Num() && !environment.Primitives.Num())
            LightEnvironments.Remove(primitive->LightEnvironment);
    }
#if defined(__vita__)
    ForgetDrawnPrimitive(primitive);
    ForgetSpriteCoverage(primitive);
#endif
    Primitives.Remove(primitive->Id);
    primitive->ReleaseSceneResources();
}

void FScene::AddLight(ULightComponent* light)
{
    // the light maps hold all of a direct light that only reaches what does not move
    if (GIsGame && light->UseDirectLightMap) {
        FLightingChannelContainer channels = light->LightingChannels;
        channels.bInitialized = channels.BSP = channels.Static = channels.CompositeDynamic = 0;
        const FLightingChannelContainer none{};
        if (!memcmp(&channels, &none, sizeof(channels)))
            return;
    }
    FLightSceneInfo* sceneInfo = light->CreateSceneInfo();
    light->SceneInfo = sceneInfo;
    RunOnRenderThread<FAddLightCommand>(this, sceneInfo);
}
// 82546708
void FScene::AddLight_RenderThread(FLightSceneInfo* light)
{
    light->Id = Lights.Add(light);
    if (light->LightEnvironment) {
        FLightEnvironmentSceneInfo& environment = GetLightEnvironmentSceneInfo(light->LightEnvironment);
        for (INT i = 0; i < environment.Primitives.Num(); i++)
            if (light->AffectsPrimitive(environment.Primitives(i)))
                FLightPrimitiveInteraction::Create(light, environment.Primitives(i));
        environment.Lights.AddItem(light);
        return;
    }
    for (FSetBitIterator it = Primitives.Iterate(); it; ++it)
        if (light->AffectsPrimitive(Primitives(*it)))
            FLightPrimitiveInteraction::Create(light, Primitives(*it));
}
void FScene::RemoveLight(ULightComponent* light)
{
    FLightSceneInfo* sceneInfo = static_cast<FLightSceneInfo*>(light->SceneInfo);
    if (!sceneInfo)
        return;
    light->SceneInfo = nullptr;
    RunOnRenderThread<FRemoveLightCommand>(this, sceneInfo);
}
// 82546a70
void FScene::RemoveLight_RenderThread(FLightSceneInfo* light)
{
    if (light->LightEnvironment) {
        FLightEnvironmentSceneInfo& environment = GetLightEnvironmentSceneInfo(light->LightEnvironment);
        RemoveItem(environment.Lights, light);
        if (!environment.Lights.Num() && !environment.Primitives.Num())
            LightEnvironments.Remove(light->LightEnvironment);
    }
    Lights.Remove(light->Id);
    light->Detach();
    delete light;
}

void FScene::AddSceneCapture(USceneCaptureComponent* capture)
{
    FSceneCaptureProbe* probe = capture->CreateSceneCaptureProbe();
    if (!probe)
        return;
    FCaptureSceneInfo* sceneInfo = new FCaptureSceneInfo{probe, capture};
    capture->CaptureInfo = sceneInfo;
    RunOnRenderThread<FAddSceneCaptureCommand>(this, sceneInfo);
}
void FScene::RemoveSceneCapture(USceneCaptureComponent* capture)
{
    FCaptureSceneInfo* sceneInfo = static_cast<FCaptureSceneInfo*>(capture->CaptureInfo);
    if (!sceneInfo)
        return;
    capture->CaptureInfo = nullptr;
    RunOnRenderThread<FRemoveCaptureCommand>(this, sceneInfo);
}
void FCaptureSceneInfo::RemoveFromScene()
{
    if (Id == -1)
        return;
    Scene->SceneCaptures.Remove(Id);
    Scene = nullptr;
}
void FScene::AddSceneCapture_RenderThread(FCaptureSceneInfo* capture)
{
    if (capture->Scene)
        capture->RemoveFromScene();
    capture->Scene = this;
    capture->Id = SceneCaptures.Add(capture);
}
void FScene::RemoveSceneCapture_RenderThread(FCaptureSceneInfo* capture)
{
    if (!capture)
        return;
    if (capture->Scene)
        capture->RemoveFromScene();
    delete capture->Probe;
    delete capture;
}

// 825c41f8
FHeightFogSceneInfo::FHeightFogSceneInfo(const UHeightFogComponent* component)
    : Component(component), Height(component->Height), Density(component->Density), ExtinctionDistance(component->ExtinctionDistance),
      StartDistance(component->StartDistance)
{
    const FLinearColor color = MakeLinearColor(component->LightColor);
    const FLOAT brightness = component->LightBrightness;
    LightColor = {color.R * brightness, color.G * brightness, color.B * brightness, color.A * brightness};
}
void FScene::AddHeightFog(UHeightFogComponent* fog) { RunOnRenderThread<FAddFogCommand>(this, FHeightFogSceneInfo(fog)); } // 82546c80
void FScene::RemoveHeightFog(UHeightFogComponent* fog) { RunOnRenderThread<FRemoveFogCommand>(this, static_cast<const UHeightFogComponent*>(fog)); } // 82546e40
void FScene::AddHeightFog_RenderThread(FHeightFogSceneInfo fog)
{
    // 82548610: the highest first
    HeightFogs.AddItem(fog);
    std::sort(&HeightFogs(0), &HeightFogs(0) + HeightFogs.Num(), [](const FHeightFogSceneInfo& a, const FHeightFogSceneInfo& b) { return a.Height > b.Height; });
}
void FScene::RemoveHeightFog_RenderThread(const UHeightFogComponent* fog)
{
    for (INT i = 0; i < HeightFogs.Num(); i++)
        if (HeightFogs(i).Component == fog) {
            HeightFogs.Remove(i);
            return;
        }
}

namespace {
struct FGetRelevantLightsCommand final : FRenderCommand {
    FScene* Scene;                                // 0x04
    UPrimitiveComponent* Primitive;               // 0x08
    TArray<const ULightComponent*>* RelevantLights; // 0x0c

    FGetRelevantLightsCommand(FScene* scene, UPrimitiveComponent* primitive, TArray<const ULightComponent*>* lights)
        : Scene(scene), Primitive(primitive), RelevantLights(lights) {}
    // 82547078
    DWORD Execute() override
    {
        if (const FPrimitiveSceneInfo* sceneInfo = static_cast<const FPrimitiveSceneInfo*>(Primitive->SceneInfo))
            for (const FLightPrimitiveInteraction* link = sceneInfo->LightList; link; link = link->NextLight)
                RelevantLights->AddItem(link->Light->LightComponent);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FGetRelevantLightsCommand"); } // 82547120
};
struct FReleaseCommand final : FRenderCommand {
    FScene* Scene; // 0x04

    explicit FReleaseCommand(FScene* scene) : Scene(scene) {}
    // 82547520
    DWORD Execute() override
    {
        delete Scene;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("FReleaseCommand"); } // 82547560
};
}
// 82546f90
void FScene::GetRelevantLights(UPrimitiveComponent* primitive, TArray<const ULightComponent*>* relevantLights)
{
    if (!primitive || !relevantLights)
        return;
    RunOnRenderThread<FGetRelevantLightsCommand>(this, primitive, relevantLights);
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
}
void FScene::Release() { RunOnRenderThread<FReleaseCommand>(this); } // 82547450

FSceneInterface* AllocateScene(UWorld* world) { return new FScene(world); }
