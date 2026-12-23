// a scene: a screen of widgets with its docking, data stores and input.
#include "EngineNames.h"
#include "UnKeyNames.h"
#include "UnUI.h"
#include "UnViewport.h"
#include "UnWorld.h"

// the players of the game with the player's place among them, 0 for one that is not there
static INT GetPlayerSoundIndex(ULocalPlayer* player)
{
    const INT index = GEngine->GamePlayers.FindItem(player);
    return index > 0 ? index : 0;
}

template <class T, class I>
static T* GetInterface(UUIObject* widget)
{
    return static_cast<T*>(widget->GetInterfaceAddress(I::StaticClass()));
}

// 822ce5f8
void UUIScene::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (bInitialized)
        return;
    CreateDefaultStates();
    USceneDataStore* const store = GetSceneDataStore();
    store->OwnerScene = this;
    store->InitializeDataStore();
    UUIScreenObject::Initialize(scene, owner);
    bInitialized = 1;
    for (INT i = 0; i < Children.Num(); i++) {
        UUIObject* const child = Children(i);
        child->InitializePlayerTracking();
        child->Initialize(this, nullptr);
        child->ProcessEvent(child->FindFunctionChecked(ENGINE_PostInitialize), nullptr);
    }
    ProcessEvent(FindFunctionChecked(ENGINE_PostInitialize), nullptr);
}

// 822ce738
void UUIScene::InitializePlayerTracking()
{
    ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), nullptr);
    UUIScreenObject::InitializePlayerTracking();
}

// 822ce790
void UUIScene::CreatePlayerData(INT playerIndex, ULocalPlayer* addedPlayer)
{
    UUIScreenObject::CreatePlayerData(playerIndex, addedPlayer);
    ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), nullptr);
    RequestSceneUpdate(0, 1, 1, 0);
}

// 822ce808
void UUIScene::RemovePlayerData(INT playerIndex, ULocalPlayer* removedPlayer)
{
    UUIScreenObject::RemovePlayerData(playerIndex, removedPlayer);
    if (PlayerOwner == removedPlayer)
        PlayerOwner = GEngine->GamePlayers.Num() > 0 ? GEngine->GamePlayers(0) : nullptr;
    ProcessEvent(FindFunctionChecked(ENGINE_CalculateInputMask), nullptr);
    RequestSceneUpdate(0, 1, 1, 0);
}

// 822ce5e0
AWorldInfo* UUIScene::GetWorldInfo() { return GWorld->GetWorldInfo(); }

// 822ce8f8
USceneDataStore* UUIScene::GetSceneDataStore()
{
    if (!SceneData)
        SceneData = static_cast<USceneDataStore*>(StaticConstructObject(USceneDataStore::StaticClass(), this));
    return SceneData;
}

// 822ce978
void UUIScene::LoadSceneDataValues()
{
    const TArray<UUIObject*> widgets = GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++)
        if (IUIDataStoreSubscriber* const subscriber = GetInterface<IUIDataStoreSubscriber, UUIDataStoreSubscriber>(widgets(i)))
            subscriber->RefreshSubscriberValue(-1);
}

// 822cea48
void UUIScene::SaveSceneDataValues(UBOOL bUnbindSubscribers)
{
    TArray<IUIDataStoreSubscriber*> subscribers;
    TArray<UUIDataStore*> stores;
    const TArray<UUIObject*> widgets = GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++) {
        if (IUIDataStoreSubscriber* const subscriber = GetInterface<IUIDataStoreSubscriber, UUIDataStoreSubscriber>(widgets(i)))
            subscribers.AddItem(subscriber);
        if (IUIDataStorePublisher* const publisher = GetInterface<IUIDataStorePublisher, UUIDataStorePublisher>(widgets(i)))
            publisher->SaveSubscriberValue(stores, -1);
    }
    if (SceneData)
        stores.AddUniqueItem(SceneData);
    for (INT i = 0; i < stores.Num(); i++)
        stores(i)->OnCommit();
    if (bUnbindSubscribers == 1)
        for (INT i = 0; i < subscribers.Num(); i++)
            subscribers(i)->ClearBoundDataStores();
}

// 822ced08
void UUIScene::UnbindSubscribers()
{
    TArray<IUIDataStoreSubscriber*> subscribers;
    const TArray<UUIObject*> widgets = GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++)
        if (IUIDataStoreSubscriber* const subscriber = GetInterface<IUIDataStoreSubscriber, UUIDataStoreSubscriber>(widgets(i)))
            subscribers.AddItem(subscriber);
    for (INT i = 0; i < subscribers.Num(); i++)
        subscribers(i)->ClearBoundDataStores();
}

// 822ceed0: the scene below this one, or the top one while this one is not open
UUIScene* UUIScene::GetPreviousScene(UBOOL bRequireMatchingPlayerOwner)
{
    const UGameUISceneClient* const client = Cast<UGameUISceneClient>(SceneClient);
    if (!client)
        return nullptr;
    INT index = client->ActiveScenes.FindItem(this);
    if (index == -1)
        index = client->ActiveScenes.Num();
    while (--index >= 0) {
        UUIScene* const scene = client->ActiveScenes(index);
        if (scene && (!bRequireMatchingPlayerOwner || scene->PlayerOwner == PlayerOwner))
            return scene;
    }
    return nullptr;
}

// 822c89b0
void UUIScene::SceneActivated(UBOOL bInitialActivation)
{
    struct {
        UBOOL bInitialActivation;
    } parms = { bInitialActivation != 0 };
    ProcessEvent(FindFunctionChecked(ENGINE_SceneActivated), &parms);
}

// 822cefc0
void UUIScene::Activate()
{
    GCallbackEvent->Register(0x29, this);
    InitializePlayerTracking();
    RebuildNavigationLinks();
    LoadSceneDataValues();
    SceneActivated(1);
    const INT playerIndex = GetPlayerSoundIndex(PlayerOwner);
    if (UUIInteraction* const controller = GetUIController())
        controller->PlayUISound(SceneOpenedCue, playerIndex);
}

// 822cf0f0
void UUIScene::Deactivate()
{
    GCallbackEvent->Unregister(0x29, this);
    ProcessEvent(FindFunctionChecked(ENGINE_SceneDeactivated), nullptr);
    const INT playerIndex = GetPlayerSoundIndex(PlayerOwner);
    if (UUIInteraction* const controller = GetUIController())
        controller->PlayUISound(SceneClosedCue, playerIndex);
    if (bSaveSceneValuesOnClose)
        SaveSceneDataValues(1);
    else
        UnbindSubscribers();
    if (IsDelegateSet(__OnSceneDeactivated__Delegate)) {
        UUIScene* scene = this;
        ProcessDelegate(ENGINE_OnSceneDeactivated, &__OnSceneDeactivated__Delegate, &scene);
    }
}

// 822cf248
void UUIScene::NotifySceneActivated(UBOOL bInitialActivation)
{
    if (!bInitialActivation)
        SceneActivated(0);
    if (IsDelegateSet(__OnSceneActivated__Delegate)) {
        struct {
            UUIScene* Scene;
            UBOOL bInitialActivation;
        } parms = { this, bInitialActivation != 0 };
        ProcessDelegate(ENGINE_OnSceneActivated, &__OnSceneActivated__Delegate, &parms);
    }
}

// 822cf2c8
void UUIScene::UpdateScene()
{
    if (!bIssuedPreRenderCallback) {
        bIssuedPreRenderCallback = 1;
        PreRenderCallback();
    }
    if (bRefreshStringFormatting) {
        RefreshFormatting();
        bRefreshStringFormatting = 0;
        bUpdateScenePositions = 1;
    }
    if (bUpdateDockingStack)
        RebuildDockingStack();
    if (bUpdateScenePositions)
        ResolveScenePositions();
    if (bUpdateNavigationLinks) {
        bUpdateNavigationLinks = 0;
        RebuildNavigationLinks();
    }
    if (bRefreshWidgetStyles) {
        bRefreshWidgetStyles = 0;
        RefreshWidgetStyles();
    }
}

// 822cf3d0
void UUIScene::RefreshFormatting()
{
    const TArray<UUIObject*> widgets = GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++)
        widgets(i)->RefreshFormatting();
}

// 822cf4a0
void UUIScene::Tick(FLOAT deltaTime) { UpdateScene(); }

// 822cf4b0: the faces of all widgets, each after the ones it depends on
void UUIScene::RebuildDockingStack()
{
    bUpdateDockingStack = 0;
    INT count = 0;
    for (INT i = 0; i < Children.Num(); i++)
        count += Children(i)->GetObjectCount();
    DockingStack.Empty(count * UIFACE_MAX);
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->AddDockingNodes(DockingStack);
    RequestSceneUpdate(0, 1, 0, 0);
    if (GCallbackEvent)
        GCallbackEvent->Send(0x25, static_cast<UObject*>(this));
}

// 822cf600
void UUIScene::ResolveScenePositions()
{
    bUpdateScenePositions = 0;
    bUpdateNavigationLinks = 1;
    for (INT i = 0; i < DockingStack.Num(); i++)
        DockingStack(i).Widget->DockTargets.bResolved[DockingStack(i).Face] = 0;
    for (INT i = 0; i < DockingStack.Num(); i++)
        DockingStack(i).Widget->ResolveFacePosition(DockingStack(i).Face);
    if (GCallbackEvent)
        GCallbackEvent->Send(0x26);
}

// 822cf6d8
void UUIScene::RefreshWidgetStyles()
{
    const TArray<UUIObject*> widgets = GetChildren(1);
    for (INT i = 0; i < widgets.Num(); i++)
        if (UUIObject* const widget = widgets(i)) {
            widget->ToggleStyleDirtiness(1);
            widget->ResolveStyles(0);
        }
}

// 822cf7c0: what was docked to the widget is not any more
void UUIScene::NotifyRemovedChild(UUIScreenObject* widgetOwner, UUIObject* oldChild)
{
    UUIScreenObject::NotifyRemovedChild(widgetOwner, oldChild);
    if (!oldChild)
        return;
    for (INT i = 0; i < DockingStack.Num(); i++) {
        const FUIDockingNode node = DockingStack(i);
        if (node.Widget->DockTargets.GetDockTarget(node.Face) == oldChild)
            node.Widget->SetDockTarget(node.Face, nullptr, UIFACE_MAX);
    }
}

// 822cf888: the last one to subscribe is the first to get the event
UBOOL UUIScene::SubscribeInputEvent(FName key, UUIScreenObject* subscriber, INT playerIndex)
{
    TArray<FInputEventSubscription>* subscriptions = InputSubscriptions.Find(key);
    if (!subscriptions) {
        subscriptions = &InputSubscriptions.Set(key, {});
        for (INT i = 0; i < 4; i++) {
            FInputEventSubscription subscription;
            subscription.KeyName = key;
            subscriptions->AddItem(subscription);
        }
    }
    TArray<INT> players;
    subscriber->GetInputMaskPlayers(players);
    if (players.FindItem(playerIndex) == -1)
        return 0;
    TArray<UUIScreenObject*>& subscribers = (*subscriptions)(playerIndex).Subscribers;
    if (subscribers.FindItem(subscriber) != -1)
        return 0;
    subscribers.InsertItem(subscriber, 0);
    return 1;
}

// 822cfaa0: 1 when it was subscribed
UBOOL UUIScene::UnsubscribeInputEvent(FName key, UUIScreenObject* subscriber, INT playerIndex)
{
    TArray<FInputEventSubscription>* const subscriptions = InputSubscriptions.Find(key);
    if (!subscriptions)
        return 0;
    TArray<INT> players;
    subscriber->GetInputMaskPlayers(players);
    if (players.FindItem(playerIndex) == -1)
        return 0;
    TArray<UUIScreenObject*>& subscribers = (*subscriptions)(playerIndex).Subscribers;
    const INT index = subscribers.FindItem(subscriber);
    if (index == -1)
        return 0;
    subscribers.Remove(index);
    return 1;
}

// 822cfb90
UBOOL UUIScene::GetInputEventSubscribers(FName key, INT playerIndex, FInputEventSubscription** subscription)
{
    if (!subscription)
        return 0;
    TArray<FInputEventSubscription>* const subscriptions = InputSubscriptions.Find(key);
    if (!subscriptions)
        return 0;
    *subscription = &(*subscriptions)(playerIndex);
    return 1;
}

// 822cfc00: 1 when the scene takes input of the controller. inputMode and playerIndex are set either way.
UBOOL UUIScene::PreprocessInput(INT controllerId, DWORD& inputMode, INT& playerIndex)
{
    BYTE mode = INPUTMODE_None;
    ProcessDelegate(ENGINE_GetSceneInputMode, &__GetSceneInputMode__Delegate, &mode);
    inputMode = mode;
    playerIndex = UUIInteraction::GetPlayerIndex(controllerId);
    if (mode == INPUTMODE_None)
        return 0;
    if (playerIndex == -1) {
        // a controller without a player
        if (mode != INPUTMODE_Free)
            return 0;
        playerIndex = GEngine->GamePlayers.Num();
        LastPlayerIndex = playerIndex;
        return 1;
    }
    if (playerIndex >= 0 && playerIndex < 4 && (PlayerInputMask & (1 << playerIndex))) {
        LastPlayerIndex = playerIndex;
        return 1;
    }
    return 0;
}

// 822cfce8
UBOOL UUIScene::InputKey(INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed)
{
    DWORD inputMode;
    INT playerIndex;
    if (!PreprocessInput(controllerId, inputMode, playerIndex))
        return inputMode != INPUTMODE_None && inputMode != INPUTMODE_MatchingOnly;
    if (IsDelegateSet(__OnInputKey__Delegate) && CallOnInputKey(playerIndex, key, eventType, amountDepressed))
        return 1;

    UBOOL handled = 0;
    FInputEventSubscription* subscription = nullptr;
    if (GetInputEventSubscribers(key, playerIndex, &subscription) && subscription) {
        FInputEventParameters event;
        event.PlayerIndex = playerIndex;
        event.ControllerId = controllerId;
        event.InputKeyName = key;
        event.EventType = eventType;
        event.InputDelta = amountDepressed;
        event.DeltaTime = 0.f;
        for (INT i = 0; i < subscription->Subscribers.Num() && !handled; i++)
            handled = subscription->Subscribers(i)->ProcessInputEvent(event) != 0;
    }
    return handled || inputMode != INPUTMODE_MatchingOnly;
}

// 822cfe48
UBOOL UUIScene::InputAxis(INT controllerId, FName key, FLOAT delta, FLOAT deltaTime)
{
    UBOOL handled = bDisplayCursor;
    DWORD inputMode;
    INT playerIndex;
    if (!PreprocessInput(controllerId, inputMode, playerIndex))
        return inputMode != INPUTMODE_None && inputMode != INPUTMODE_MatchingOnly;

    FInputEventSubscription* subscription = nullptr;
    if (GetInputEventSubscribers(key, playerIndex, &subscription) && subscription) {
        FInputEventParameters event;
        event.PlayerIndex = playerIndex;
        event.ControllerId = controllerId;
        event.InputKeyName = key;
        event.EventType = 4; // IE_Axis
        event.InputDelta = delta;
        event.DeltaTime = deltaTime;
        for (INT i = 0; i < subscription->Subscribers.Num(); i++)
            if (subscription->Subscribers(i)->ProcessInputEvent(event)) {
                handled = 1;
                break;
            }
    }
    return handled || inputMode != INPUTMODE_MatchingOnly;
}

// 822cff70
UBOOL UUIScene::InputChar(INT controllerId, TCHAR character)
{
    DWORD inputMode;
    INT playerIndex;
    if (!PreprocessInput(controllerId, inputMode, playerIndex))
        return inputMode != INPUTMODE_None && inputMode != INPUTMODE_MatchingOnly;

    UBOOL handled = 0;
    FInputEventSubscription* subscription = nullptr;
    if (GetInputEventSubscribers(KEY_Character, playerIndex, &subscription) && subscription)
        for (INT i = 0; i < subscription->Subscribers.Num() && !handled; i++)
            handled = subscription->Subscribers(i)->ProcessInputChar(playerIndex, character) != 0;
    return handled || inputMode != INPUTMODE_MatchingOnly;
}

// 822d0068
UBOOL UUIScene::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (event.EventType == 1 /* IE_Released */ && TranslateKey(event, action) && action == UIKEY_CloseScene) {
        SceneClient->CloseScene(this);
        return 1;
    }
    return UUIScreenObject::ProcessInputKey(event);
}

// 822d0110
UUIDataStore* UUIScene::ResolveDataStore(FName dataStoreTag, ULocalPlayer* playerOwner)
{
    if (dataStoreTag == NAME_SceneData)
        return GetSceneDataStore();
    if (!SceneClient || !SceneClient->DataStoreManager)
        return nullptr;
    return SceneClient->DataStoreManager->FindDataStore(dataStoreTag, playerOwner ? playerOwner : PlayerOwner);
}

// 822d0198: the viewport changed its size
void UUIScene::Send(DWORD type, FViewport* viewport, DWORD message)
{
    if (type == 0x29 && SceneClient && SceneClient->RenderViewport == viewport) {
        RequestFormattingUpdate();
        RequestSceneUpdate(0, 1, 1, 0);
    }
}

// 822d0218
void UUIScene::PostDuplicate()
{
    if (SceneTag != GetFName())
        SceneTag = GetFName();
}

// 822d02f0
void UUIScene::PostRename()
{
    if (SceneTag == GetFName())
        return;
    SceneTag = GetFName();
    MarkPackageDirty();
    if (GCallbackEvent)
        GCallbackEvent->Send(0x27, static_cast<UObject*>(this));
}

// 822d0400
void UUIScene::PreSave()
{
    if (EventProvider && EventProvider->EventContainer)
        EventProvider->EventContainer->CalculateSequenceLoadFlags();
}
