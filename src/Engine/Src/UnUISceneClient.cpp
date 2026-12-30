// the open scenes of the game: opening and closing them, their input, the mouse and the pause.
#include "CoreEnums.h"
#include "EngineNames.h"
#include "UnCanvas.h"
#include "UnKeyNames.h"
#include "UnMap.h"
#include "UnMisc.h"
#include "UnUI.h"
#include "UnViewport.h"
#include "UnWorld.h"

// 822f0450
INT UUIInteraction::GetPlayerIndex(INT controllerId)
{
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++)
        if (GEngine->GamePlayers(i) && GEngine->GamePlayers(i)->ControllerId == controllerId)
            return i;
    return -1;
}

// 822f0548
INT UUIInteraction::GetPlayerIndex(const ULocalPlayer* player)
{
    return player && GEngine ? GEngine->GamePlayers.FindItem(const_cast<ULocalPlayer*>(player)) : -1;
}

// 822f1cc8
UBOOL UUISceneClient::GetViewportOrigin(const UUIScene* scene, FVector2D& origin)
{
    origin = {};
    return 1;
}

// 822f2548
UBOOL UUISceneClient::GetViewportSize(const UUIScene* scene, FVector2D& size)
{
    if (!RenderViewport)
        return 0;
    size = GetLayoutSize(*RenderViewport);
    return 1;
}

// 822f2428
void UUISceneClient::Initialize(UUISkin* initialSkin)
{
    if (!OpacityParameter) {
        OpacityParameter = static_cast<UMaterialInstanceConstant*>(
            StaticConstructObject(UMaterialInstanceConstant::StaticClass(), GObjTransientPkg));
        TArray<FScalarParameterValue>& values = OpacityParameter->ScalarParameterValues;
        values.Empty();
        values.AddZeroed();
        values(0).ParameterName = OpacityParameterName;
        values(0).ParameterValue = 1.f;
    }
    if (initialSkin) {
        ActiveSkin = initialSkin;
        NotifyActiveSkinChanged();
    }
}

// 822f2540
void UUISceneClient::SetRenderViewport(FViewport* viewport) { RenderViewport = viewport; }

// 822f25f0: a scene of a package is not changed, the game runs a copy of it
UBOOL UUISceneClient::InitializeScene(UUIScene* scene, ULocalPlayer* sceneOwner, UUIScene** initializedScene)
{
    if (!scene)
        return 0;
    const UObject* outermost = scene;
    while (outermost->Outer)
        outermost = outermost->Outer;
    if (outermost != GObjTransientPkg) {
        const UUIScene* const source = scene;
        constexpr QWORD notCopied = RF_RootSet | RF_DisregardForGC | RF_Standalone;
        scene = Cast<UUIScene>(StaticDuplicateObject(scene, scene, GObjTransientPkg, nullptr,
            (scene->ObjectFlags & ~notCopied) | RF_Transient));
        scene->SceneTag = source->SceneTag;
    }
    scene->SceneClient = this;
    scene->PlayerOwner = sceneOwner;
    scene->InitializePlayerTracking();
    if (!scene->bInitialized)
        scene->Initialize(nullptr, nullptr);
    if (initializedScene)
        *initializedScene = scene;
    return 1;
}

// 822f2700
void UUISceneClient::execInitializeScene(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScene, scene);
    P_GET_OPTX(ULocalPlayer*, sceneOwner, nullptr);
    P_GET_OPTX_POINTER(UUIScene*, initializedScene);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = InitializeScene(scene, sceneOwner, initializedScene);
}

// 822f2868
void UUISceneClient::execOpenScene(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScene, scene);
    P_GET_OPTX(ULocalPlayer*, sceneOwner, nullptr);
    P_GET_OPTX_POINTER(UUIScene*, openedScene);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = OpenScene(scene, sceneOwner, openedScene);
}

// 822f2a10
void UGameUISceneClient::Initialize(UUISkin* initialSkin)
{
    Super::Initialize(initialSkin);
    CreateTransientScene();
}

// 822f2a48
void UGameUISceneClient::NotifyActiveSkinChanged()
{
    if (UUIDataStore* const styles = DataStoreManager->FindDataStore(FName(TEXT("Styles")), nullptr))
        DataStoreManager->UnregisterDataStore(styles);
    if (!DataStoreManager->RegisterDataStore(ActiveSkin, nullptr))
        return;
    ActiveSkin->Initialize();
    for (INT i = 0; i < ActiveScenes.Num(); i++)
        if (ActiveScenes(i) && ActiveScenes(i)->bInitialized)
            ActiveScenes(i)->NotifyActiveSkinChanged();
}

// 822f2b20
void UGameUISceneClient::SetRenderViewport(FViewport* viewport)
{
    const UBOOL changed = RenderViewport != viewport;
    RenderViewport = viewport;
    if (changed)
        for (INT i = 0; i < ActiveScenes.Num(); i++)
            ActiveScenes(i)->RequestSceneUpdate(0, 1, 0, 0);
}

// the part of the window that belongs to the player of the scene, null when the scene has the whole window
static const ULocalPlayer* GetViewOwner(const UUIScene* scene)
{
    return scene && scene->PlayerOwner && scene->SceneRenderMode == SPLITRENDER_PlayerOwner ? scene->PlayerOwner : nullptr;
}

// 822f2ba8
UBOOL UGameUISceneClient::GetViewportOrigin(const UUIScene* scene, FVector2D& origin)
{
    origin = {};
    if (const ULocalPlayer* const player = GetViewOwner(scene)) {
        FVector2D size = {};
        if (UUISceneClient::GetViewportSize(scene, size)) {
            origin.X += player->Origin.X * size.X;
            origin.Y += player->Origin.Y * size.Y;
        }
    }
    return 1;
}

// 822f2c70
UBOOL UGameUISceneClient::GetViewportSize(const UUIScene* scene, FVector2D& size)
{
    const UBOOL known = Super::GetViewportSize(scene, size);
    if (known == 1)
        if (const ULocalPlayer* const player = GetViewOwner(scene)) {
            size.X *= player->Size.X;
            size.Y *= player->Size.Y;
        }
    return known;
}

// 822f2cf0: the topmost widget under the mouse becomes the active one
void UGameUISceneClient::UpdateActiveControl()
{
    const FVector2D mouse = { static_cast<FLOAT>(MousePosition.X), static_cast<FLOAT>(MousePosition.Y) };
    for (INT i = ActiveScenes.Num() - 1; i >= 0; i--) {
        UUIScene* const scene = ActiveScenes(i);
        if (!scene->UUIScreenObject::ContainsPoint(mouse))
            continue;
        for (INT j = scene->RenderStack.Num() - 1; j >= 0; j--) {
            UUIObject* const widget = scene->RenderStack(j);
            if (!widget->UUIObject::ContainsPoint(mouse))
                continue;
            if (widget->HasActiveStateOfClass(UUIState_Active::StaticClass(), 0)) {
                ActiveControl = widget;
                return;
            }
            if (ActiveControl && !ActiveControl->DeactivateStateByClass(UUIState_Active::StaticClass(), 0))
                return;
            if (!widget->ActivateStateByClass(UUIState_Active::StaticClass(), 0))
                continue;
            if (UUIInteraction* const controller = GetUIController())
                controller->PlayUISound(widget->MouseEnterCue, 0);
            return;
        }
    }
    if (ActiveControl)
        ActiveControl->DeactivateStateByClass(UUIState_Active::StaticClass(), 0);
}

// 822f32b8
void UGameUISceneClient::SetMousePosition(INT newMouseX, INT newMouseY)
{
    if (RenderViewport)
        RenderViewport->SetMouse(newMouseX, newMouseY);
    UpdateMousePosition();
}

// 822f3318
void UGameUISceneClient::UpdateMousePosition()
{
    if (RenderViewport)
        RenderViewport->GetMousePos(MousePosition);
}

// 822f3348
UBOOL UGameUISceneClient::ChangeMouseCursor(FName cursorName)
{
    if (!ActiveSkin || cursorName == NAME_None)
        return 0;
    UUITexture* const cursor = ActiveSkin->GetCursorResource(cursorName);
    if (!cursor)
        return 0;
    CurrentMouseCursor = cursor;
    return 1;
}

// 822f33c8
UBOOL UGameUISceneClient::OpenScene(UUIScene* scene, ULocalPlayer* sceneOwner, UUIScene** openedScene)
{
    if (!scene)
        return 0;
    if (openedScene)
        *openedScene = nullptr;
    UUIScene* opened = FindSceneByTag(scene->SceneTag, sceneOwner);
    if (opened || !InitializeScene(scene, sceneOwner, &opened))
        return 0;
    ActivateScene(opened);
    if (openedScene)
        *openedScene = opened;
    return 1;
}

// 822f3478
UBOOL UGameUISceneClient::CloseScene(UUIScene* scene)
{
    UUIScene* const open = scene ? FindSceneByTag(scene->SceneTag, scene->PlayerOwner) : nullptr;
    if (!open)
        return 0;
    DeactivateScene(open);
    return 1;
}

// 822f34f0
void UGameUISceneClient::ActivateScene(UUIScene* scene)
{
    ActiveScenes.AddItem(scene);
    const INT playerIndex = scene->PlayerOwner ? UUIInteraction::GetPlayerIndex(scene->PlayerOwner) : 0;
    scene->LastPlayerIndex = playerIndex;
    scene->Activate();
    const INT players = scene->GetSupportedPlayerCount();
    if (players > 0) {
        for (INT i = 0; i < players; i++) {
            scene->LastPlayerIndex = i;
            if (scene->CanAcceptFocus(i))
                scene->SetFocus(nullptr, i);
        }
        scene->LastPlayerIndex = playerIndex;
    } else if (scene->CanAcceptFocus(playerIndex))
        scene->SetFocus(nullptr, playerIndex);
    SceneStackModified();
    scene->NotifySceneActivated(1);
}

// 822f3638: the scenes of the same player that are over it close too
UBOOL UGameUISceneClient::DeactivateScene(UUIScene* scene)
{
    static INT depth; // 82c0e8d0
    depth++;
    const INT index = ActiveScenes.FindItem(scene);
    if (index != -1) {
        for (INT i = ActiveScenes.Num() - 1; i >= index; i--) {
            if (i >= ActiveScenes.Num() || ActiveScenes(i)->PlayerOwner != scene->PlayerOwner)
                continue;
            UUIScene* const closing = ActiveScenes(i);
            ActiveScenes.Remove(i);
            UpdateActiveControl();
            closing->Deactivate();
        }
        if (depth == 1) {
            SceneStackModified();
            if (ActiveScenes.Num() > 0)
                ActiveScenes(ActiveScenes.Num() - 1)->NotifySceneActivated(0);
        }
    }
    depth--;
    return index != -1;
}

// 822f3788
void UGameUISceneClient::SceneStackModified()
{
    UpdateCursorRenderStatus();
    UpdateInputProcessingStatus();
    UpdatePausedState();
}

static UBOOL TakesInput(UUIScene* scene)
{
    BYTE mode = INPUTMODE_None;
    scene->ProcessDelegate(ENGINE_GetSceneInputMode, &scene->__GetSceneInputMode__Delegate, &mode);
    return mode != INPUTMODE_None;
}

// 822f37e0
void UGameUISceneClient::UpdateInputProcessingStatus()
{
    UBOOL takesInput = 0;
    UBOOL playerTakesInput[4] = {};
    for (INT i = 0; i < ActiveScenes.Num(); i++) {
        if (!TakesInput(ActiveScenes(i)))
            continue;
        takesInput = 1;
        for (INT player = 0; player < 4; player++)
            if (ActiveScenes(i)->PlayerInputMask & 1 << player)
                playerTakesInput[player] = 1;
    }

    UUIInteraction* const controller = static_cast<UUIInteraction*>(Outer);
    for (INT player = 0; player < 4; player++) {
        FUIAxisEmulationData& emulation = controller->AxisInputEmulation[player];
        if (emulation.bEnabled == static_cast<DWORD>(playerTakesInput[player]))
            continue;
        emulation.bEnabled = playerTakesInput[player];
        emulation.CurrentRepeatKey = NAME_None;
        emulation.NextRepeatTime = 0.f;
    }
    const UBOOL tookInput = controller->bProcessInput;
    controller->bProcessInput = takesInput;
    if (takesInput && !tookInput)
        SaveInitialPressedKeys();
}

// 822f3b30: a key that is down when the first scene opens is not for the scene
void UGameUISceneClient::SaveInitialPressedKeys()
{
    for (INT i = 0; i < GEngine->GamePlayers.Num(); i++) {
        const ULocalPlayer* const player = GEngine->GamePlayers(i);
        if (!player || !player->Actor || !player->Actor->PlayerInput)
            continue;
        UPlayerInput* const input = player->Actor->PlayerInput;
        TArray<FName>* keys = InitialPressedKeys.Find(player->ControllerId);
        if (!keys)
            keys = &InitialPressedKeys.Set(player->ControllerId, TArray<FName>());
        for (INT j = 0; j < input->PressedKeys.Num(); j++)
            keys->AddUniqueItem(input->PressedKeys(j));
        input->ResetInput();
    }
}

// 822f39c8
void UGameUISceneClient::UpdateCursorRenderStatus()
{
    UBOOL display = 0;
    for (INT i = 0; i < ActiveScenes.Num() && !display; i++)
        display = ActiveScenes(i)->bDisplayCursor;
    static_cast<UGameViewportClient*>(Outer->Outer)->bDisplayingUIMouseCursor = display;
    bRenderCursor = display;
    if (display && !CurrentMouseCursor)
        ChangeMouseCursor(FName(TEXT("Arrow")));
}

// 822f3ab0
void UGameUISceneClient::UpdatePausedState()
{
    struct {
        UBOOL bDesiredPauseState;
    } parms = { IsUIActive(SCENEFILTER_IncludeTransient | SCENEFILTER_PausersOnly) != 0 };
    ProcessEvent(FindFunctionChecked(ENGINE_ConditionalPause), &parms);
}

// 822f3c60: the class is read but the scene is always a plain one
void UGameUISceneClient::execCreateScene(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, sceneClass);
    P_GET_NAME_OPTX(sceneTag, NAME_None);
    P_FINISH;
    if (!sceneClass)
        sceneClass = UUIScene::StaticClass();
    *static_cast<UUIScene**>(Result) = CreateScene(static_cast<UUIScene*>(sceneClass->GetDefaultObject()), GObjTransientPkg, sceneTag);
}

// 822f3d78
UUIScene* UGameUISceneClient::CreateScene(UUIScene* archetype, UObject* outer, FName sceneTag)
{
    if (sceneTag == NAME_None)
        sceneTag = archetype->SceneTag;
    UUIScene* const scene = static_cast<UUIScene*>(
        StaticConstructObject(archetype->Class, outer, sceneTag, RF_Transient, archetype, GError, INVALID_OBJECT));
    scene->SceneClient = this;
    scene->SceneTag = sceneTag;
    scene->Created(nullptr);
    scene->InitializePlayerTracking();
    return scene;
}

// 822f3e38: the scene that holds the widgets made without a scene
void UGameUISceneClient::CreateTransientScene()
{
    if (FindSceneByTag(NAME_Transient, nullptr))
        return;
    UUIScene* const scene = static_cast<UUIScene*>(
        StaticConstructObject(UUIScene::StaticClass(), GObjTransientPkg, NAME_None, RF_Transient));
    scene->SceneClient = this;
    scene->bDisplayCursor = 0;
    scene->SceneTag = NAME_Transient;
    scene->SceneInputMode = INPUTMODE_None;
    scene->bPauseGameWhileActive = 0;
    scene->Created(nullptr);
    scene->InitializePlayerTracking();
    scene->Initialize(nullptr, nullptr);
    for (INT i = scene->InactiveStates.Num() - 1; i >= 0; i--)
        if (scene->InactiveStates(i) && scene->InactiveStates(i)->IsA(UUIState_Focused::StaticClass()))
            scene->InactiveStates.Remove(i);
    ActivateScene(scene);
}

// 822f3fd0
UUIObject* UGameUISceneClient::CreateTransientWidget(UClass* widgetClass, FName widgetTag, UUIObject* owner)
{
    UUIScene* const scene = FindSceneByTag(NAME_Transient, nullptr);
    UUIObject* const widget = static_cast<UUIObject*>(scene->CreateWidget(scene, widgetClass, nullptr));
    if (!widget)
        return nullptr;
    widget->WidgetTag = widgetTag;
    if (owner && scene->FindChild(owner->WidgetTag, 1))
        owner->InsertChild(widget, -1, 1);
    else
        scene->InsertChild(widget, -1, 1);
    return widget;
}

// 822f40a0: without a player the first scene of the name
UUIScene* UGameUISceneClient::FindSceneByTag(FName sceneTag, ULocalPlayer* sceneOwner)
{
    for (INT i = 0; i < ActiveScenes.Num(); i++) {
        UUIScene* const scene = ActiveScenes(i);
        if (scene->SceneTag == sceneTag && (!sceneOwner || scene->PlayerOwner == sceneOwner))
            return scene;
    }
    return nullptr;
}

// 822f4128
void UGameUISceneClient::Tick(FLOAT deltaTime)
{
    LatestDeltaTime = deltaTime;
    if (bUpdateInputProcessingStatus) {
        bUpdateInputProcessingStatus = 0;
        UpdateInputProcessingStatus();
    }
    UpdateMousePosition();
    if (bRenderCursor)
        UpdateActiveControl();
    for (INT i = 0; i < ActiveScenes.Num(); i++)
        if (GIsGame && ActiveScenes(i)->EventProvider && ActiveScenes(i)->EventProvider->EventContainer)
            ActiveScenes(i)->EventProvider->EventContainer->UpdateOp(deltaTime);
    for (INT i = 0; i < ActiveScenes.Num(); i++)
        ActiveScenes(i)->Tick(deltaTime);
}

// 822f4c90
UBOOL UGameUISceneClient::IsUIActive(DWORD flags)
{
    for (INT i = 0; i < ActiveScenes.Num(); i++) {
        UUIScene* const scene = ActiveScenes(i);
        if (!scene)
            continue;
        if (!(flags & SCENEFILTER_IncludeTransient) && scene == FindSceneByTag(NAME_Transient, nullptr))
            return 1;
        if (flags & SCENEFILTER_InputProcessorOnly && TakesInput(scene))
            return 1;
        if (flags & SCENEFILTER_PausersOnly && scene->bPauseGameWhileActive)
            return 1;
    }
    return 0;
}

// 822f4d90: a key that was down before the first scene opened does nothing until it is let go
UBOOL UGameUISceneClient::InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed)
{
    if (InitialPressedKeys.Num() > 0 && (eventType == IE_Repeat || eventType == IE_Released))
        if (TArray<FName>* const keys = InitialPressedKeys.Find(controllerId)) {
            const INT index = keys->FindItem(key);
            if (index != -1) {
                if (eventType == IE_Released)
                    keys->Remove(index);
                return 1;
            }
        }
    for (INT i = ActiveScenes.Num() - 1; i >= 0; i--)
        // a scene can close others while it takes the key
        if (const UBOOL taken = i < ActiveScenes.Num() ? ActiveScenes(i)->InputKey(controllerId, key, eventType, amountDepressed) : 0)
            return taken;
    return 0;
}

// 822f4e88
UBOOL UGameUISceneClient::InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime)
{
    for (INT i = ActiveScenes.Num() - 1; i >= 0; i--)
        if (i < ActiveScenes.Num() && ActiveScenes(i)->InputAxis(controllerId, key, delta, deltaTime))
            return 1;
    return 0;
}

// 822f4f28
UBOOL UGameUISceneClient::InputChar(INT controllerId, TCHAR character)
{
    for (INT i = ActiveScenes.Num() - 1; i >= 0; i--)
        if (i < ActiveScenes.Num() && ActiveScenes(i)->InputChar(controllerId, character))
            return 1;
    return 0;
}

// 82270228
void UGameUISceneClient::execCanUnpauseInternalUI(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = !IsUIActive(SCENEFILTER_IncludeTransient | SCENEFILTER_PausersOnly);
}

// 822701b0
void UGameUISceneClient::execRequestInputProcessingUpdate(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    bUpdateInputProcessingStatus = 1;
}

// 8226ff00
void UGameUISceneClient::execGetTransientScene(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UUIScene**>(Result) = FindSceneByTag(NAME_Transient, nullptr);
}

// 82383a10
void UInput::ResetInput() { PressedKeys.Empty(); }

// 822f4258: the scenes that show through, from the bottom up, and the cursor on top of them
void UGameUISceneClient::RenderScenes(FCanvas* canvas)
{
    // one entry for each player and a last one for the scenes that belong to none
    TArray<UBOOL> isVisible;
    for (INT i = 0; i <= GEngine->GamePlayers.Num(); i++)
        isVisible.AddItem(1);
    const INT shared = isVisible.Num() - 1;
    TArray<UUIScene*> scenes;
    for (INT i = ActiveScenes.Num() - 1; i >= 0; i--) {
        UUIScene* const scene = ActiveScenes(i);
        if (!scene)
            continue;
        const INT player = GEngine->GamePlayers.FindItem(scene->PlayerOwner);
        const INT owner = player == -1 ? shared : player;
        if ((isVisible(owner) == 1 && (scene->SceneRenderMode != SPLITRENDER_Fullscreen || isVisible(shared) == 1)) || scene->bAlwaysRenderScene)
            scenes.InsertItem(scene, 0);
        if (!scene->bRenderParentScenes) {
            isVisible(shared) = 0;
            isVisible(owner) = 0;
        }
    }

    const FLOAT alpha = canvas->AlphaModulate;
    for (INT i = 0; i < scenes.Num(); i++)
        if (!scenes(i)->bHidden)
            RenderScene(canvas, scenes(i));
    canvas->AlphaModulate = alpha;

    if (bRenderCursor && CurrentMouseCursor && MousePosition.Y >= 0) {
        FRenderParameters parameters = {};
        parameters.DrawX = static_cast<FLOAT>(MousePosition.X);
        parameters.DrawY = static_cast<FLOAT>(MousePosition.Y);
        parameters.Scaling.X = parameters.Scaling.Y = 1.f;
        parameters.TextAlignment[0] = parameters.TextAlignment[1] = UIALIGN_Default;
        CurrentMouseCursor->CalculateExtent(parameters.DrawXL, parameters.DrawYL);
        CurrentMouseCursor->Render_Texture(canvas, parameters);
    }

    if (bRenderDebugInfo) {
        const FLinearColor white = {1.f, 1.f, 1.f, 1.f};
        const FString active = ActiveControl ? ActiveControl->GetWidgetPathName() : FString(TEXT("NULL"));
        DrawString(canvas, 0.f, 0.f, *Printf(TEXT("Active: %s"), *active), GEngine->SmallFont, white);
        UUIObject* focused = nullptr;
        if (ActiveScenes.Num() > 0) {
            focused = ActiveScenes(ActiveScenes.Num() - 1)->FocusControls(0).FocusedControl;
            if (focused)
                if (UUIObject* const inner = focused->GetFocusedControl(1, 0))
                    focused = inner;
        }
        const FString name = focused ? focused->GetWidgetPathName() : FString(TEXT("NULL"));
        DrawString(canvas, 0.f, 16.f, *Printf(TEXT("Focused: %s"), *name), GEngine->SmallFont, white);
    }
}

// 822f4a78
void UGameUISceneClient::RenderScene(FCanvas* canvas, UUIScene* scene)
{
    scene->RenderStack.Empty(scene->GetObjectCount() - 1);
    const FLOAT alpha = canvas->AlphaModulate;
    canvas->AlphaModulate = scene->Opacity * alpha;
    RenderChildren(canvas, scene);
    canvas->AlphaModulate = alpha;
}

// 822f4b40: a widget is drawn under its children, and what it adds afterwards is on top of them
void UGameUISceneClient::RenderWidget(FCanvas* canvas, UUIObject* widget)
{
    const FLOAT alpha = canvas->AlphaModulate;
    canvas->AlphaModulate = widget->Opacity * alpha;
    widget->OwnerScene->RenderStack.AddItem(widget);
    canvas->PushRelativeTransform(widget->GenerateTransformMatrix());
    widget->Render_Widget(canvas);
    RenderChildren(canvas, widget);
    widget->PostRender_Widget(canvas);
    canvas->PopTransform();
    canvas->AlphaModulate = alpha;
}

// 822f4c18
void UGameUISceneClient::RenderChildren(FCanvas* canvas, UUIScreenObject* widget)
{
    for (INT i = 0; i < widget->Children.Num(); i++)
        if (!widget->Children(i)->bHidden)
            RenderWidget(canvas, widget->Children(i));
}

// 822f1418
void UUIInteraction::Tick(FLOAT deltaTime)
{
    Super::Tick(deltaTime);
    SceneClient->Tick(deltaTime);
}

// 822f0810
UBOOL UUIInteraction::InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed)
{
    return bProcessInput && SceneClient ? SceneClient->InputKey(controllerId, key, eventType, amountDepressed) : 0;
}

// 822f0b60
UBOOL UUIInteraction::InputChar(INT controllerId, TCHAR character)
{
    return bProcessInput && SceneClient ? SceneClient->InputChar(controllerId, character) : 0;
}

// 822f0850: an axis can stand for two keys, one for each direction, that repeat while it is held
UBOOL UUIInteraction::InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime)
{
    if (!bProcessInput || !SceneClient)
        return 0;
    const FUIAxisEmulationDefinition* const definition = AxisEmulationDefinitions.Find(key);
    if (definition && definition->bEmulateButtonPress) {
        const INT player = GetPlayerIndex(controllerId);
        if (player >= 0 && player < 4 && AxisInputEmulation[player].bEnabled) {
            FUIAxisEmulationData& state = AxisInputEmulation[player];
            const FName emulated = definition->InputKeyToEmulate[delta > 0.f ? 0 : 1];
            BYTE event = IE_MAX;
            UBOOL isUsed = 0;
            if (std::fabs(delta) >= UIJoystickDeadZone) {
                if (state.CurrentRepeatKey == key) {
                    event = IE_Repeat;
                } else if (state.CurrentRepeatKey == NAME_None || definition->AdjacentAxisInputKey == key) {
                    event = IE_Pressed;
                    state.CurrentRepeatKey = key;
                } else {
                    isUsed = 1;
                }
            } else if (state.CurrentRepeatKey == key) {
                event = IE_Released;
                state.CurrentRepeatKey = NAME_None;
            } else {
                isUsed = bCaptureUnprocessedInput;
            }

            const DOUBLE now = static_cast<DOUBLE>(appCycles()) * GSecondsPerCycle;
            if (event == IE_Repeat) {
                if (state.NextRepeatTime <= now) {
                    state.NextRepeatTime = static_cast<FLOAT>(AxisRepeatDelay * 0.5f + now);
                } else {
                    event = IE_MAX;
                    isUsed = 1;
                }
            } else if (event == IE_Pressed) {
                state.NextRepeatTime = static_cast<FLOAT>(AxisRepeatDelay * 1.5f + now);
            }
            if (event != IE_MAX)
                isUsed = SceneClient->InputKey(controllerId, emulated, event, 1.f);
            if (isUsed)
                return 1;
        }
    }
    return SceneClient->InputAxis(controllerId, key, delta, deltaTime) ? 1 : 0;
}
