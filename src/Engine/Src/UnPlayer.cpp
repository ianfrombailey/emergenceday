// the player at this machine: what they see, how the picture is colored and their console commands.
#include <algorithm>
#include <cmath>
#include "Crt.h"

#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnFactory.h"
#include "UnAnim.h"
#include "UnMatrix.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnParticleRender.h"
#include "UnSceneCapture.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnSystem.h"
#include "UnViewport.h"
#include "UnWorld.h"

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0
FColor MakeColor(const FLinearColor& color);       // 8232a960
void ListAnimSequences(FOutputDevice& ar);         // 823e5f70
UBOOL ParseLine(const TCHAR*& stream, TCHAR* line, INT size); // 8232e550

FLOAT GNearClippingPlane = 10.f; // 82bb8440

// the view that PUSHVIEW holds on to
static UBOOL IsViewPushed;       // 82bfa0c4
static FVector PushedLocation;   // 82c0c958
static FRotator PushedRotation;  // 82c0c964

// 8237e450: the defaults of the class see nothing
ULocalPlayer::ULocalPlayer()
{
    if (IsTemplate(this, RF_ArchetypeObject | RF_ClassDefaultObject))
        return;
    ViewState = static_cast<FSceneViewStateInterface*>(new FSceneRenderViewState);
    if (!PlayerPostProcess)
        PlayerPostProcess = GEngine->DefaultPostProcess;
}

// 8237e730
void ULocalPlayer::FinishDestroy()
{
    if (!IsTemplate(this, RF_ArchetypeObject | RF_ClassDefaultObject)) {
        delete static_cast<FSceneViewStateInterface*>(ViewState);
        ViewState = nullptr;
    }
    // 82545378, on the console in the destructor
    delete static_cast<FActorVisibilityHistory*>(ActorVisibilityHistory.State);
    ActorVisibilityHistory.State = nullptr;
    Super::FinishDestroy();
}

// 8237e538
UBOOL ULocalPlayer::SpawnPlayActor(const FString& URL, FString& outError)
{
    if (!GWorld->NetDriver || !GWorld->NetDriver->ServerConnection) {
        const FURL url = ParseURL(nullptr, *URL, TRAVEL_Absolute);
        Actor = GWorld->SpawnPlayActor(this, ROLE_SimulatedProxy, url, outError);
    } else {
        // stands in until the server's controller arrives
        Actor = static_cast<APlayerController*>(
            GWorld->SpawnActor(APlayerController::StaticClass(), NAME_None, MakeVector(0.f, 0.f, 0.f), FRotator{0, 0, 0}));
    }
    return Actor != nullptr;
}

// 8237e658
void ULocalPlayer::SendSplitJoin()
{
    constexpr INT Open = 3;
    UNetConnection* const server = GWorld && GWorld->NetDriver ? GWorld->NetDriver->ServerConnection : nullptr;
    if (!server || server->State != Open || bSentSplitJoin)
        return;
    if (Actor) {
        // the first player joins with the connection itself
        if (server->Actor == Actor)
            return;
        for (INT i = 0; i < server->Children.Num(); i++)
            if (server->Children(i)->Actor == Actor)
                return;
    }
    server->FOutputDevice::Logf(TEXT("JOINSPLIT"));
    bSentSplitJoin = 1;
}

static FLOAT Blend(FLOAT from, FLOAT to, FLOAT alpha) { return (to - from) * alpha + from; }
static FVector Blend(const FVector& from, const FVector& to, FLOAT alpha) { return from + (to - from) * alpha; }
static UBOOL IsNear(const FVector& v, FLOAT value)
{
    constexpr FLOAT tolerance = 1.e-4f;
    return std::fabs(v.X - value) < tolerance && std::fabs(v.Y - value) < tolerance && std::fabs(v.Z - value) < tolerance;
}

// 8237e7c0: moves the settings of the last frame to those of the volume the view is in
void ULocalPlayer::UpdatePostProcessSettings(const FVector& viewLocation)
{
    FPostProcessSettings wanted;
    APostProcessVolume* volume = nullptr;
    NoteMomentOverride(bOverridePostProcessSettings);
    if (bOverridePostProcessSettings) {
        wanted = PostProcessSettingsOverride;
        CurrentPPInfo.BlendStartTime = PPSettingsOverrideStartBlend;
    } else {
        const ACamera* const camera = Actor ? Actor->PlayerCamera : nullptr;
        if (camera && camera->bCamOverridePostProcess) {
            CurrentPPInfo.LastSettings = camera->CamPostProcessSettings;
            return;
        }
        volume = GWorld->GetWorldInfo()->GetPostProcessSettings(viewLocation, wanted);
    }

    const FLOAT now = GWorld->GetWorldInfo()->RealTimeSeconds;
    if (CurrentPPInfo.LastVolumeUsed != volume) {
        CurrentPPInfo.BlendStartTime = now;
        CurrentPPInfo.LastVolumeUsed = volume;
    }
    const FLOAT elapsed = std::max(CurrentPPInfo.LastBlendTime - CurrentPPInfo.BlendStartTime, 0.f);
    const FLOAT step = std::max(now - CurrentPPInfo.LastBlendTime, 0.f);
    // the part of the way that is left which this frame covers
    const auto alphaFor = [&](FLOAT duration) {
        const FLOAT left = std::max(duration - elapsed, 0.f);
        return step < left ? std::clamp(step / left, 0.f, 1.f) : 1.f;
    };

    const FPostProcessSettings& last = CurrentPPInfo.LastSettings;
    FPostProcessSettings now_ = wanted;
    now_.Bloom_Scale = Blend(last.Bloom_Scale, wanted.Bloom_Scale, alphaFor(wanted.Bloom_InterpolationDuration));

    FLOAT alpha = alphaFor(wanted.DOF_InterpolationDuration);
    now_.DOF_FalloffExponent = Blend(last.DOF_FalloffExponent, wanted.DOF_FalloffExponent, alpha);
    now_.DOF_BlurKernelSize = Blend(last.DOF_BlurKernelSize, wanted.DOF_BlurKernelSize, alpha);
    now_.DOF_MaxNearBlurAmount = Blend(last.DOF_MaxNearBlurAmount, wanted.DOF_MaxNearBlurAmount, alpha);
    now_.DOF_MaxFarBlurAmount = Blend(last.DOF_MaxFarBlurAmount, wanted.DOF_MaxFarBlurAmount, alpha);
    const FLinearColor from = MakeLinearColor(last.DOF_ModulateBlurColor), to = MakeLinearColor(wanted.DOF_ModulateBlurColor);
    FLinearColor modulate;
    modulate.R = Blend(from.R, to.R, alpha);
    modulate.G = Blend(from.G, to.G, alpha);
    modulate.B = Blend(from.B, to.B, alpha);
    modulate.A = Blend(from.A, to.A, alpha);
    now_.DOF_ModulateBlurColor = MakeColor(modulate);
    now_.DOF_FocusInnerRadius = Blend(last.DOF_FocusInnerRadius, wanted.DOF_FocusInnerRadius, alpha);
    now_.DOF_FocusDistance = Blend(last.DOF_FocusDistance, wanted.DOF_FocusDistance, alpha);
    now_.DOF_FocusPosition = Blend(last.DOF_FocusPosition, wanted.DOF_FocusPosition, alpha);

    alpha = alphaFor(wanted.MotionBlur_InterpolationDuration);
    now_.MotionBlur_MaxVelocity = Blend(last.MotionBlur_MaxVelocity, wanted.MotionBlur_MaxVelocity, alpha);
    now_.MotionBlur_Amount = Blend(last.MotionBlur_Amount, wanted.MotionBlur_Amount, alpha);
    now_.MotionBlur_CameraRotationThreshold =
        Blend(last.MotionBlur_CameraRotationThreshold, wanted.MotionBlur_CameraRotationThreshold, alpha);
    now_.MotionBlur_CameraTranslationThreshold =
        Blend(last.MotionBlur_CameraTranslationThreshold, wanted.MotionBlur_CameraTranslationThreshold, alpha);

    // the player's own settings scale the colors
    alpha = alphaFor(wanted.Scene_InterpolationDuration);
    now_.Scene_Desaturation =
        std::clamp(Blend(last.Scene_Desaturation, wanted.Scene_Desaturation * PP_DesaturationMultiplier, alpha), 0.f, 1.f);
    now_.Scene_HighLights = Blend(last.Scene_HighLights, wanted.Scene_HighLights * PP_HighlightsMultiplier, alpha);
    now_.Scene_MidTones = Blend(last.Scene_MidTones, wanted.Scene_MidTones * PP_MidTonesMultiplier, alpha);
    now_.Scene_Shadows = Blend(last.Scene_Shadows, wanted.Scene_Shadows * PP_ShadowsMultiplier, alpha);
    // colors that change nothing need no pass
    if (now_.bEnableSceneEffect && now_.Scene_Desaturation == 0.f && IsNear(now_.Scene_HighLights, 1.f)
        && IsNear(now_.Scene_MidTones, 1.f) && IsNear(now_.Scene_Shadows, 0.f))
        now_.bEnableSceneEffect = 0;

    CurrentPPInfo.LastSettings = now_;
    CurrentPPInfo.LastBlendTime = now;
}

// 824a44b0: makes the smaller of the two sides fit a fixed aspect ratio, and centers it
void CalculateViewExtents(const FViewport* viewport, FLOAT aspectRatio, INT& x, INT& y, DWORD& sizeX, DWORD& sizeY)
{
    const FLOAT pixelRatio = static_cast<FLOAT>(viewport->GetSizeX()) / static_cast<FLOAT>(viewport->GetSizeY());
    const FLOAT wanted = aspectRatio / (viewport->GetDesiredAspectRatio() / pixelRatio);
    const FLOAT difference = wanted - static_cast<FLOAT>(sizeX) / static_cast<FLOAT>(sizeY);
    if (std::fabs(difference) <= 0.01f)
        return;
    const auto round = [](FLOAT value) { return static_cast<INT>(std::floor(value + 0.5f)); };
    if (difference > 0.f) {
        const INT height = round(static_cast<FLOAT>(sizeX) / wanted);
        y = round(static_cast<FLOAT>(sizeY - height) * 0.5f);
        sizeY = height;
    } else {
        const INT width = round(static_cast<FLOAT>(sizeY) * wanted);
        x = round(static_cast<FLOAT>(sizeX - width) * 0.5f);
        sizeX = width;
    }
}

// 8237edf8: what this player sees, added to the views of the frame. null for a player without a picture.
FSceneView* ULocalPlayer::CalcSceneView(FSceneViewFamily* family, FVector& viewLocation, FRotator& viewRotation, FViewport* viewport)
{
    if (!Actor || Size.X <= 0.f || Size.Y <= 0.f)
        return nullptr;

    INT x = static_cast<INT>(Origin.X * viewport->GetSizeX()), y = static_cast<INT>(Origin.Y * viewport->GetSizeY());
    DWORD sizeX = static_cast<DWORD>(Size.X * viewport->GetSizeX()), sizeY = static_cast<DWORD>(Size.Y * viewport->GetSizeY());

    if (IsViewPushed) {
        viewLocation = PushedLocation;
        viewRotation = PushedRotation;
    } else {
        Actor->eventGetPlayerViewPoint(viewLocation, viewRotation);
    }
    FLOAT fov = 0.f;
    Actor->ProcessEvent(Actor->FindFunctionChecked(ENGINE_GetFOVAngle), &fov);
    const ACamera* const camera = Actor->PlayerCamera;
    Actor->LODDistanceFactor = fov / std::max(0.01f, camera ? camera->DefaultFOV : Actor->DefaultFOV);

    // the world looks along x with z up, a view along z with y up
    FMatrix axes{};
    axes.XPlane.Z = axes.YPlane.X = axes.ZPlane.Y = axes.WPlane.W = 1.f;
    const FMatrix view = MatrixInverse(MakeRotationTranslationMatrix(viewRotation, viewLocation)) * axes;

    UGameUISceneClient* sceneClient = nullptr;
    if (GEngine && GEngine->GameViewport && GEngine->GameViewport->UIController)
        sceneClient = GEngine->GameViewport->UIController->SceneClient;
    constexpr DWORD NeedsWholeScreen = 1;
    const UBOOL isUIActive = sceneClient && sceneClient->IsUIActive(NeedsWholeScreen);

    constexpr FLOAT HalfDegreesToRadians = 3.14159265f / 360.f;
    FMatrix projection;
    if (camera && camera->bConstrainAspectRatio && !isUIActive) {
        projection = MakePerspectiveMatrix(fov * HalfDegreesToRadians, camera->ConstrainedAspectRatio, 1.f, GNearClippingPlane);
        CalculateViewExtents(viewport, camera->ConstrainedAspectRatio, x, y, sizeX, sizeY);
    } else {
        // the pixels of a television are not square
        const FLOAT pixelRatio = static_cast<FLOAT>(viewport->GetSizeX()) / static_cast<FLOAT>(viewport->GetSizeY());
        projection = MakePerspectiveMatrix(fov * HalfDegreesToRadians, static_cast<FLOAT>(sizeX) / pixelRatio * viewport->GetDesiredAspectRatio(),
            static_cast<FLOAT>(sizeY), GNearClippingPlane);
    }

    FLinearColor overlay{0.f, 0.f, 0.f, 0.f}, colorScale{1.f, 1.f, 1.f, 1.f};
    if (camera && !isUIActive) {
        if (camera->bEnableFading) {
            overlay.R = camera->FadeColor.R / 255.f;
            overlay.G = camera->FadeColor.G / 255.f;
            overlay.B = camera->FadeColor.B / 255.f;
            overlay.A = std::clamp(camera->FadeAmount, 0.f, 1.f);
        }
        if (camera->bEnableColorScaling) {
            colorScale.R = camera->ColorScale.X;
            colorScale.G = camera->ColorScale.Y;
            colorScale.B = camera->ColorScale.Z;
        }
    }
    UpdatePostProcessSettings(viewLocation);

    TArray<const FPrimitiveSceneInfo*> hidden;
    if (camera)
        for (INT i = 0; i < camera->HiddenActors.Num(); i++) {
            const AActor* const actor = camera->HiddenActors(i);
            for (INT c = 0; actor && c < actor->Components.Num(); c++) {
                const UPrimitiveComponent* const primitive = Cast<UPrimitiveComponent>(actor->Components(c));
                if (primitive && primitive->SceneInfo && !primitive->bIgnoreHiddenActorsMembership)
                    hidden.AddItem(static_cast<const FPrimitiveSceneInfo*>(primitive->SceneInfo));
            }
        }

    constexpr FLinearColor Black{0.f, 0.f, 0.f, 1.f};
    FSceneView* const result = new FSceneView(family, static_cast<FSceneViewStateInterface*>(ViewState), &ActorVisibilityHistory,
        Actor->GetViewTarget(), PlayerPostProcess, &CurrentPPInfo.LastSettings, nullptr, static_cast<FLOAT>(x), static_cast<FLOAT>(y),
        static_cast<FLOAT>(sizeX), static_cast<FLOAT>(sizeY), view, projection, Black, overlay, colorScale, hidden);
    family->Views.AddItem(result);
    return result;
}

// 82380ad8: runs the lines of a text file as commands
void ULocalPlayer::ExecMacro(const TCHAR* filename, FOutputDevice& ar)
{
    UTextBuffer* const text = static_cast<UTextBuffer*>(
        UFactory::StaticImportObject(UTextBuffer::StaticClass(), GObjTransientPkg, NAME_None, 0, filename, nullptr, nullptr));
    if (!text) {
        ar.Logf(NAME_ExecWarning, *LocalizeError(TEXT("FileNotFound"), TEXT("Core")), filename);
        return;
    }
    text->ObjectFlags |= RF_RootSet;
    const TCHAR* rest = *text->Text;
    constexpr INT MaxLine = 256;
    TCHAR line[MaxLine];
    while (ParseLine(rest, line, MaxLine))
        Exec(line, ar);
    text->ObjectFlags &= ~RF_RootSet;
}

static void ListHotKismet(FOutputDevice& ar)
{
    constexpr INT MaxShown = 10;
    TArray<USequenceOp*> ops;
    for (FObjectIterator it(USequenceOp::StaticClass()); it; ++it)
        ops.AddItem(static_cast<USequenceOp*>(*it));
    if (ops.Num())
        std::sort(&ops(0), &ops(0) + ops.Num(), [](const USequenceOp* a, const USequenceOp* b) { return a->ActivateCount > b->ActivateCount; });
    ar.Logf(TEXT("----- TOP 10 KISMET SEQUENCEOPS ------"));
    for (INT i = 0; i < std::min(ops.Num(), MaxShown); i++)
        ar.Logf(TEXT("%6d: %s (%d)"), i, *ops(i)->GetPathName(), ops(i)->ActivateCount);
}

// takes the six numbers of a view, or moves the player to the view that is held
static void PushView(APlayerController* controller, const TCHAR* cmd)
{
    if (ParseCommand(&cmd, TEXT("START"))) {
        IsViewPushed = 1;
    } else if (ParseCommand(&cmd, TEXT("STOP"))) {
        IsViewPushed = 0;
    } else if (!ParseCommand(&cmd, TEXT("SYNC"))) {
        for (FLOAT* const number : {&PushedLocation.X, &PushedLocation.Y, &PushedLocation.Z})
            *number = static_cast<FLOAT>(CrtWtof(*ParseToken(&cmd, 0)));
        for (INT* const number : {&PushedRotation.Pitch, &PushedRotation.Yaw, &PushedRotation.Roll})
            *number = appAtoi(*ParseToken(&cmd, 0));
    } else if (IsViewPushed) {
        AActor* const moved = controller->Pawn ? static_cast<AActor*>(controller->Pawn) : controller;
        GWorld->FarMoveActor(moved, PushedLocation, 0, 1);
        controller->SetRotation(PushedRotation);
    }
}

// lets the cutscenes this player is in jump to their end, when they have run for long enough
static void CancelMatinee(APlayerController* controller, FLOAT minPosition)
{
    constexpr FLOAT FromEnd = 0.1f;
    constexpr DWORD CALLBACK_MatineeCanceled = 0x2f;
    if (!controller->bCinematicMode)
        return;
    UBOOL isAnyCanceled = 0;
    for (FObjectIterator it(USeqAct_Interp::StaticClass()); it; ++it) {
        USeqAct_Interp* const matinee = static_cast<USeqAct_Interp*>(*it);
        const UBOOL isClient = GWorld->NetDriver && GWorld->NetDriver->ServerConnection;
        if (!matinee->bIsPlaying || !matinee->bIsSkippable || (isClient && !matinee->bClientSideOnly))
            continue;
        for (INT i = 0; i < matinee->GroupInst.Num(); i++) {
            const AActor* const actor = matinee->GroupInst(i)->GroupActor;
            const FLOAT end = matinee->InterpData->InterpLength - FromEnd;
            if (!actor || actor->bDeleteMe || actor != controller || matinee->Position >= end || matinee->Position < minPosition)
                continue;
            matinee->SetPosition(end, 1);
            GCallbackEvent->Send(CALLBACK_MatineeCanceled, matinee);
            isAnyCanceled = 1;
        }
    }
    AGameInfo* const game = GWorld->GetWorldInfo()->Game;
    if (isAnyCanceled && game)
        game->ProcessEvent(game->FindFunctionChecked(ENGINE_MatineeCancelled), nullptr);
}

// 8237f838
UBOOL ULocalPlayer::Exec(const TCHAR* cmd, FOutputDevice& ar)
{
    // these two gather a list that this build does not show
    if (ParseCommand(&cmd, TEXT("LISTTEXTURES")) || ParseCommand(&cmd, TEXT("LISTANIMSETS")))
        return 1;
    if (ParseCommand(&cmd, TEXT("ANIMSEQSTATS"))) {
        ListAnimSequences(ar);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("SHOWHOTKISMET"))) {
        ListHotKismet(ar);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("EXEC"))) {
        constexpr INT MaxName = 512;
        TCHAR filename[MaxName];
        if (ParseToken(&cmd, filename, MaxName, 0))
            ExecMacro(filename, ar);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("TOGGLESTREAMINGVOLUMES"))) {
        constexpr INT Never = -1;
        INT& delay = GWorld->StreamingVolumeUpdateDelay;
        if (ParseCommand(&cmd, TEXT("ON")))
            delay = 0;
        else if (ParseCommand(&cmd, TEXT("OFF")))
            delay = Never;
        else
            delay = delay == Never ? 0 : Never;
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("PUSHVIEW"))) {
        PushView(Actor, cmd);
        return 1;
    }
    if (ParseCommand(&cmd, TEXT("CANCELMATINEE"))) {
        CancelMatinee(Actor, static_cast<FLOAT>(CrtWtof(cmd)));
        return 1;
    }

    if (ViewportClient && ViewportClient->Exec(cmd, ar))
        return 1;
    if (!Actor)
        return 0;
    if ((!GEngine || !ViewportClient) && GWorld->Exec(cmd, ar))
        return 1;
    // the objects around the player may have a function of that name
    APawn* const pawn = Actor->Pawn;
    UObject* const targets[] = {GWorld->GetWorldInfo()->Game, Actor->myHUD, Actor->CheatManager, Actor, Actor->PlayerInput, pawn,
        pawn ? pawn->InvManager : nullptr, pawn ? pawn->Weapon : nullptr};
    for (UObject* const target : targets)
        if (target && target->ScriptConsoleExec(cmd, ar, pawn))
            return 1;
    return 0;
}
