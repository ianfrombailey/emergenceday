// the base of all widgets and scenes: its children, states, events, input and focus.
#include "CoreEnums.h"
#include "EngineNames.h"
#include "UnArchive.h"
#include "UnKeyNames.h"
#include "UnUI.h"
#include "UnViewport.h"
#include "UnWorld.h"

UUIInteraction* GetUIController()
{
    return GEngine && GEngine->GameViewport ? GEngine->GameViewport->UIController : nullptr;
}

// 822e3620
UBOOL IsDelegateSet(const FScriptDelegate& delegate)
{
    return delegate.FunctionName != NAME_None && delegate.Object && !delegate.Object->IsPendingKill();
}

// grows the array with zeros or drops its end
template <class T>
static void SetNumZeroed(TArray<T>& array, INT num)
{
    if (array.Num() < num)
        array.AddZeroed(num - array.Num());
    else if (array.Num() > num)
        array.Remove(num, array.Num() - num);
}

template <class T>
static void InsertZeroed(TArray<T>& array, INT index)
{
    T zero;
    memset(static_cast<void*>(&zero), 0, sizeof(T));
    array.InsertItem(zero, index);
}

// 822f5150
void GetFaceBase(UUIScreenObject* owner, DWORD face, BYTE type, FLOAT& base, FLOAT& scale, UBOOL ownerIsContainer)
{
    base = 0.f;
    scale = 1.f;

    UUIScreenObject* container = nullptr;
    switch (type) {
    case EVALPOS_PixelOwner:
    case EVALPOS_PercentageOwner:
        container = ownerIsContainer == 1 ? owner : owner->GetParent();
        if (container)
            break;
        [[fallthrough]];
    case EVALPOS_PixelScene:
    case EVALPOS_PercentageScene:
        container = owner->GetScene();
        if (container != owner)
            break;
        [[fallthrough]];
    case EVALPOS_PercentageViewport: {
        FVector2D size;
        const UBOOL hasSize = owner->GetViewportSize(size);
        if (face == UIFACE_Left || face == UIFACE_Right)
            scale = hasSize ? size.X : 800.f;
        else if (face == UIFACE_Top || face == UIFACE_Bottom)
            scale = hasSize ? size.Y : 600.f;
        return;
    }
    default:
        return;
    }
    if (!container)
        return;

    const auto valueOf = [](UUIScreenObject* object, DWORD side) {
        FLOAT sideBase, sideScale;
        GetFaceBase(object, side, object->Position.ScaleType[side], sideBase, sideScale, 0);
        return object->Position.Value[side] * sideScale + sideBase;
    };
    const UBOOL inPixels = type == EVALPOS_PixelOwner || type == EVALPOS_PixelScene;
    switch (face) {
    case UIFACE_Left:
    case UIFACE_Top:
        base = valueOf(container, face);
        if (!inPixels)
            scale = valueOf(container, face + 2) - base;
        break;
    case UIFACE_Right:
    case UIFACE_Bottom:
        // the far faces count from the near face of the widget itself
        base = valueOf(owner, face - 2);
        if (!inPixels)
            scale = GetFaceExtent(container->Position, container, face != UIFACE_Right, EVALPOS_PixelViewport);
        break;
    }
}

// 822f57a0
FLOAT GetFaceValue(const FUIScreenValue_Bounds& bounds, UUIScreenObject* owner, DWORD face, BYTE outputType)
{
    if (outputType == EVALPOS_None)
        return bounds.Value[face];
    FLOAT base, scale;
    GetFaceBase(owner, face, bounds.ScaleType[face], base, scale, 0);
    FLOAT value = bounds.Value[face] * scale + base;
    if (outputType != EVALPOS_PixelViewport) {
        GetFaceBase(owner, face, outputType, base, scale, 0);
        value = (value - base) / scale;
    }
    return value;
}

// 822f5928
FLOAT GetFaceExtent(const FUIScreenValue_Bounds& bounds, UUIScreenObject* owner, UBOOL vertical, BYTE outputType)
{
    const FLOAT nearFace = GetFaceValue(bounds, owner, vertical ? UIFACE_Top : UIFACE_Left, outputType);
    return GetFaceValue(bounds, owner, vertical ? UIFACE_Bottom : UIFACE_Right, outputType) - nearFace;
}

// 822f0740
UBOOL UUIInteraction::PlayUISound(FName soundCueName, INT playerIndex)
{
    if (!SceneClient || !SceneClient->ActiveSkin)
        return 0;
    USoundCue* cue = nullptr;
    if (!SceneClient->ActiveSkin->GetUISoundCue(soundCueName, cue))
        return 0;
    if (cue) {
        if (playerIndex < 0 || playerIndex >= GEngine->GamePlayers.Num())
            playerIndex = 0;
        if (playerIndex < GEngine->GamePlayers.Num())
            if (APlayerController* player = GEngine->GamePlayers(playerIndex)->Actor)
                player->PlaySound(cue, 1, 1, 1, nullptr);
    }
    return 1;
}

// 82338030
void UUISequence::GetUIEvents(TArray<UUIEvent*>& events, UClass* limitClass)
{
    if (!GIsGame) {
        TArray<USequenceObject*> found;
        FindSeqObjectsByClass(limitClass ? limitClass : UUIEvent::StaticClass(), found, 0);
        for (INT i = 0; i < found.Num(); i++)
            events.AddItem(static_cast<UUIEvent*>(found(i)));
    } else if (!limitClass) {
        if (&events != &UIEvents)
            for (INT i = 0; i < UIEvents.Num(); i++)
                events.AddItem(UIEvents(i));
    } else {
        for (INT i = 0; i < UIEvents.Num(); i++)
            if (UIEvents(i)->IsA(limitClass))
                events.AddUniqueItem(UIEvents(i));
    }
}

// 822fa978
void UUIComp_Event::CreateEventContainer()
{
    ObjectFlags |= RF_Transactional;
    if (EventContainer)
        return;
    Modify(1);
    UUISequence* sequence = static_cast<UUISequence*>(StaticConstructObject(UUISequence::StaticClass(), this, NAME_None, RF_Transactional));
    sequence->ObjName = TEXT("Global_Sequence");
    EventContainer = sequence;
}

// 822c9bf0
INT UUIScreenObject::GetSupportedPlayerCount()
{
    const INT players = GEngine->GamePlayers.Num();
    if (GIsGame && GetScene()) {
        UUIScene* scene = GetScene();
        BYTE inputMode = INPUTMODE_None;
        scene->ProcessDelegate(ENGINE_GetSceneInputMode, &scene->__GetSceneInputMode__Delegate, &inputMode);
        if (inputMode == INPUTMODE_Free)
            return 4;
    }
    return players;
}

// 822c9ca8
void UUIScreenObject::Created(UUIScreenObject* creator)
{
    if (EventProvider)
        EventProvider->CreateEventContainer();
    TArray<UUIObject*> widgets;
    TObjectReferenceCollector<UUIObject> collector(widgets, this, 1, 0);
    Serialize(collector);
    for (INT i = 0; i < widgets.Num(); i++)
        widgets(i)->Created(this);
}

// 822c9e40
void UUIScreenObject::NotifyActiveSkinChanged()
{
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->NotifyActiveSkinChanged();
    if (IsDelegateSet(__NotifyActiveSkinChanged__Delegate))
        ProcessDelegate(ENGINE_NotifyActiveSkinChanged, &__NotifyActiveSkinChanged__Delegate, nullptr);
}

// 822c9f00
void UUIScreenObject::NotifyAddedChild(UUIScreenObject* widgetOwner, UUIObject* newChild)
{
    struct {
        UUIScreenObject* WidgetOwner;
        UUIObject* NewChild;
    } parms = { widgetOwner, newChild };
    ProcessEvent(FindFunctionChecked(ENGINE_AddedChild), &parms);
}

// 822c9f60
void UUIScreenObject::NotifyRemovedChild(UUIScreenObject* widgetOwner, UUIObject* oldChild)
{
    struct {
        UUIScreenObject* WidgetOwner;
        UUIObject* OldChild;
    } parms = { widgetOwner, oldChild };
    ProcessEvent(FindFunctionChecked(ENGINE_RemovedChild), &parms);
}

// 822c9fc0
void UUIScreenObject::NotifyRemovedFromParent(UUIScreenObject* widgetOwner)
{
    ProcessEvent(FindFunctionChecked(ENGINE_RemovedFromParent), &widgetOwner);
    if (EventProvider)
        EventProvider->CleanupEventContainer();
}

// 822ca028
void UUIScreenObject::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (EventProvider) {
        if (EventProvider->Outer != this) {
            // the provider still is the one of the archetype. take the own one, or make it.
            UUIComp_Event* own = nullptr;
            for (FObjectIterator it(UUIComp_Event::StaticClass()); it; ++it)
                if (it->Outer == this) {
                    own = static_cast<UUIComp_Event*>(*it);
                    break;
                }
            if (!own) {
                UUIScreenObject* archetype = Cast<UUIScreenObject>(ObjectArchetype);
                if (UUIComp_Event* source = archetype ? archetype->EventProvider : nullptr) {
                    own = static_cast<UUIComp_Event*>(StaticConstructObject(source->Class, this, NAME_None, 0, source, GError, this));
                    own->TemplateName = source->TemplateName;
                }
            }
            EventProvider = own;
            MarkPackageDirty();
        }
        if (EventProvider)
            EventProvider->InitializeEvents(GIsGame);
    }
    ProcessEvent(FindFunctionChecked(ENGINE_Initialized), nullptr);

    static UClass* initializedEvent = StaticLoadClass(UUIEvent::StaticClass(), nullptr, TEXT("Engine.UIEvent_Initialized"));
    const INT players = std::max(1, GetSupportedPlayerCount());
    for (INT i = 0; i < players; i++) {
        if (!HasActiveStateOfClass(InitialState, i))
            ActivateStateByClass(InitialState, i);
        ActivateEventByClass(i, initializedEvent, this, 1, TArray<INT>(), nullptr);
    }
}

// 822ca318
void UUIScreenObject::InitializePlayerTracking()
{
    const INT players = GetSupportedPlayerCount();
    SetNumZeroed(FocusControls, players);
    SetNumZeroed(FocusPropagation, players);
}

// 822ca420
void UUIScreenObject::CreatePlayerData(INT playerIndex, ULocalPlayer* addedPlayer)
{
    InsertZeroed(FocusControls, playerIndex);
    InsertZeroed(FocusPropagation, playerIndex);
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->CreatePlayerData(playerIndex, addedPlayer);
}

// 822ca500
void UUIScreenObject::RemovePlayerData(INT playerIndex, ULocalPlayer* removedPlayer)
{
    // the next player takes the focus over
    if (playerIndex + 1 < FocusControls.Num() && FocusControls(playerIndex).FocusedControl && !FocusControls(playerIndex + 1).FocusedControl)
        FocusControls(playerIndex + 1) = FocusControls(playerIndex);
    FocusControls.Remove(playerIndex);
    FocusPropagation.Remove(playerIndex);
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->RemovePlayerData(playerIndex, removedPlayer);
}

// 822ca5e8
ULocalPlayer* UUIScreenObject::GetPlayerOwner(INT playerIndex)
{
    if (playerIndex == -1) {
        UUIScene* scene = GetScene();
        if (!scene)
            return nullptr;
        if (!scene->PlayerOwner && GEngine && GEngine->GamePlayers.Num() > 0)
            return GEngine->GamePlayers(0);
        return scene->PlayerOwner;
    }
    return GEngine && playerIndex >= 0 && playerIndex < GEngine->GamePlayers.Num() ? GEngine->GamePlayers(playerIndex) : nullptr;
}

// 822ca698
void UUIScreenObject::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    keyNames.AddItem(UIKEY_Consume);
    keyNames.AddItem(UIKEY_NextControl);
    keyNames.AddItem(UIKEY_PrevControl);
    keyNames.AddItem(UIKEY_NavFocusUp);
    keyNames.AddItem(UIKEY_NavFocusDown);
    keyNames.AddItem(UIKEY_NavFocusLeft);
    keyNames.AddItem(UIKEY_NavFocusRight);
}

// 822ca730
void UUIScreenObject::CreateDefaultStates()
{
    AddRequiredDefaultStates();
    for (INT i = 0; i < DefaultStates.Num(); i++) {
        UClass* state = DefaultStates(i);
        if (!ContainsObjectOfClass(InactiveStates, state))
            AddSupportedState(static_cast<UUIState*>(state->GetDefaultObject()));
    }
}

// 822ca7d0
void UUIScreenObject::AddRequiredDefaultStates()
{
    UClass* enabled = UUIState_Enabled::StaticClass();
    if (!InitialState)
        InitialState = enabled;

    UBOOL hasInitial = 0, hasEnabled = 0;
    for (INT i = 0; i < DefaultStates.Num() && !(hasInitial && hasEnabled); i++) {
        if (!DefaultStates(i))
            continue;
        hasInitial = hasInitial || DefaultStates(i)->IsChildOf(InitialState);
        hasEnabled = hasEnabled || DefaultStates(i)->IsChildOf(enabled);
    }
    for (INT i = 0; i < InactiveStates.Num() && !(hasInitial && hasEnabled); i++) {
        if (!InactiveStates(i))
            continue;
        hasInitial = hasInitial || InactiveStates(i)->IsA(InitialState);
        hasEnabled = hasEnabled || InactiveStates(i)->IsA(enabled);
    }
    if (!hasInitial)
        DefaultStates.AddUniqueItem(InitialState);
    if (!hasEnabled)
        DefaultStates.AddUniqueItem(enabled);
}

// 822ca9b0
void UUIScreenObject::GetInstancedStates(TMap<UClass*, UUIState*>& states)
{
    for (INT i = 0; i < InactiveStates.Num(); i++) {
        UUIState* state = InactiveStates(i);
        // the key is the default class at the place of the state, not the place the class was found at
        if (state && state->ObjectArchetype == state->Class->GetDefaultObject() && DefaultStates.FindItem(state->Class) != -1)
            states.Set(DefaultStates(i), state);
    }
}

// 822caa70
void UUIScreenObject::AddSupportedState(UUIState* stateTemplate)
{
    if (!stateTemplate)
        return;
    UObject* outer = this == INVALID_OBJECT ? static_cast<UObject*>(GObjTransientPkg) : this;
    UUIState* state = static_cast<UUIState*>(StaticConstructObject(stateTemplate->Class, outer, NAME_None, RF_Transactional, stateTemplate));
    if (state) {
        Modify(1);
        InactiveStates.AddItem(state);
    }
}

// 822cab20
UUIScreenObject* UUIScreenObject::CreateWidget(UUIScreenObject* owner, UClass* widgetClass, UObject* archetype)
{
    UObject* outer = owner == INVALID_OBJECT ? static_cast<UObject*>(GObjTransientPkg) : owner;
    UUIScreenObject* widget = static_cast<UUIScreenObject*>(StaticConstructObject(widgetClass, outer, NAME_None, RF_Transactional, archetype));
    widget->Created(owner);
    return widget;
}

// 822cabb0
UBOOL UUIScreenObject::GetViewportOrigin(FVector2D& out_ViewportOrigin)
{
    UUIScene* scene = GetScene();
    return scene && scene->SceneClient ? scene->SceneClient->GetViewportOrigin(scene, out_ViewportOrigin) : 0;
}

// 822cac30
UBOOL UUIScreenObject::GetViewportSize(FVector2D& out_ViewportSize)
{
    UUIScene* scene = GetScene();
    return scene && scene->SceneClient ? scene->SceneClient->GetViewportSize(scene, out_ViewportSize) : 0;
}

// 822cacb0
INT UUIScreenObject::InsertChild(UUIObject* newChild, INT insertIndex, UBOOL bRenameExisting)
{
    if (!newChild)
        return -1;
    if (insertIndex == -1)
        insertIndex = Children.Num();
    if (newChild->GetParent())
        return -1;
    UUIObject* existing = FindChild(newChild->WidgetTag, 0);
    if (existing && bRenameExisting != 1)
        return -1;
    Children.InsertItem(newChild, insertIndex);

    if (existing) {
        existing->Modify(0);
        existing->Rename(nullptr, this, 1);
    }
    if (newChild->Outer != this && newChild->RequiresParentAsOuter()) {
        newChild->Modify(0);
        newChild->Rename(*newChild->GetName(), this, 1);
    }
    if (bInitialized && newChild->GetScene() != GetScene()) {
        newChild->InitializePlayerTracking();
        newChild->Initialize(GetScene(), Cast<UUIObject>(this));
        newChild->ProcessEvent(newChild->FindFunctionChecked(ENGINE_PostInitialize), nullptr);
    }
    NotifyAddedChild(this, newChild);
    if (bInitialized && !(ObjectFlags & RF_ArchetypeObject)) {
        if (void* subscriber = newChild->GetInterfaceAddress(UUIDataStoreSubscriber::StaticClass()))
            static_cast<IUIDataStoreSubscriber*>(subscriber)->RefreshSubscriberValue(-1);
        RequestSceneUpdate(1, 0, 0, 0);
    }
    return insertIndex;
}

// 822cafc8
UBOOL UUIScreenObject::RemoveChild(UUIObject* existingChild)
{
    const INT index = Children.FindItem(existingChild);
    if (index == -1)
        return 0;
    Children.Remove(index);
    existingChild->NotifyRemovedFromParent(this);
    existingChild->OwnerScene = nullptr;
    existingChild->Owner = nullptr;
    NotifyRemovedChild(this, existingChild);
    RequestSceneUpdate(1, 0, 0, 0);
    return 1;
}

// 822cb0b0
UBOOL UUIScreenObject::ReplaceChild(UUIObject* existingChild, UUIObject* newChild)
{
    if (!existingChild || !newChild || newChild == existingChild)
        return 0;
    const INT index = Children.FindItem(existingChild);
    Modify(0);
    existingChild->Modify(0);
    if (index != -1 && RemoveChild(existingChild)) {
        newChild->Modify(0);
        if (InsertChild(newChild, index, 1) != -1)
            return 1;
        InsertChild(existingChild, index, 1);
    }
    return 0;
}

// 822cb1e8
UUIObject* UUIScreenObject::FindChild(FName widgetName, UBOOL bRecurse)
{
    const INT index = FindChildIndex(widgetName);
    if (index != -1 && Children(index))
        return Children(index);
    if (bRecurse)
        for (INT i = 0; i < Children.Num(); i++)
            if (UUIObject* found = Children(i)->FindChild(widgetName, 1))
                return found;
    return nullptr;
}

// 822cb2b8
UUIObject* UUIScreenObject::FindChildUsingID(FWIDGET_ID widgetID, UBOOL bRecurse)
{
    for (INT i = 0; i < Children.Num(); i++) {
        const FWIDGET_ID& id = Children(i)->WidgetID;
        if (id.A == widgetID.A && id.B == widgetID.B && id.C == widgetID.C && id.D == widgetID.D)
            return Children(i);
    }
    if (bRecurse)
        for (INT i = 0; i < Children.Num(); i++)
            if (UUIObject* found = Children(i)->FindChildUsingID(widgetID, 1))
                return found;
    return nullptr;
}

// 822cb3b8
INT UUIScreenObject::FindChildIndex(FName widgetName)
{
    for (INT i = 0; i < Children.Num(); i++)
        if (Children(i)->WidgetTag == widgetName)
            return i;
    return -1;
}

// 822cb418
UBOOL UUIScreenObject::ContainsChild(UUIObject* child, UBOOL bRecurse)
{
    if (!child)
        return 0;
    if (Children.FindItem(child) != -1)
        return 1;
    if (bRecurse)
        for (INT i = 0; i < Children.Num(); i++)
            if (Children(i)->ContainsChild(child, 1))
                return 1;
    return 0;
}

// 822cb4f0
TArray<UUIObject*> UUIScreenObject::GetChildren(UBOOL bRecurse)
{
    TArray<UUIObject*> children(Children);
    if (bRecurse)
        for (INT i = 0; i < Children.Num(); i++) {
            const TArray<UUIObject*> inside = Children(i)->GetChildren(1);
            for (INT j = 0; j < inside.Num(); j++)
                children.AddItem(inside(j));
        }
    return children;
}

// 822cb610
INT UUIScreenObject::GetObjectCount()
{
    INT count = 1;
    for (INT i = 0; i < Children.Num(); i++)
        count += Children(i)->GetObjectCount();
    return count;
}

// 822cb668
void UUIScreenObject::PreRenderCallback()
{
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->PreRenderCallback();
}

// 822cb6c0
void UUIScreenObject::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (chain.Size > 0)
        if (const UProperty* member = chain.Head->Property)
            if (member->GetFName() == FName(TEXT("Position")))
                RefreshPosition();
    PostEditChange(chain.ActivePropertyNode->Property);
}

// 822cb7b8
void UUIScreenObject::RefreshPosition()
{
    RequestSceneUpdate(0, 1, 0, 0);
    if (IsDelegateSet(__NotifyPositionChanged__Delegate)) {
        UUIScreenObject* sender = this;
        ProcessDelegate(ENGINE_NotifyPositionChanged, &__NotifyPositionChanged__Delegate, &sender);
    }
}

static FLOAT OriginOfFace(const FVector2D& origin, DWORD face) { return face == UIFACE_Left || face == UIFACE_Right ? origin.X : origin.Y; }

// 822cb848
FLOAT UUIScreenObject::GetPosition(BYTE face, BYTE outputType, UBOOL bZeroOrigin)
{
    FLOAT base, scale;
    GetFaceBase(this, face, Position.ScaleType[face], base, scale, 0);
    FVector2D origin;
    if (!GetViewportOrigin(origin))
        origin.X = origin.Y = 0.f;
    if (!bZeroOrigin)
        base += OriginOfFace(origin, face);
    FLOAT value = Position.Value[face] * scale + base;
    if (outputType != EVALPOS_PixelViewport) {
        GetFaceBase(this, face, outputType, base, scale, 0);
        value = (value - base) / scale;
    }
    return value;
}

// 822cb950
void UUIScreenObject::SetPosition(FLOAT value, BYTE face, BYTE inputType, UBOOL bZeroOrigin)
{
    if (inputType == Position.ScaleType[face]) {
        if (inputType == EVALPOS_PixelViewport && !bZeroOrigin) {
            FVector2D origin;
            if (!GetViewportOrigin(origin))
                origin.X = origin.Y = 0.f;
            value -= OriginOfFace(origin, face);
        }
    } else {
        FLOAT base, scale;
        GetFaceBase(this, face, inputType, base, scale, 0);
        value = scale * value + base;
        if (Position.ScaleType[face] != EVALPOS_PixelViewport) {
            GetFaceBase(this, face, Position.ScaleType[face], base, scale, 0);
            value = (value - base) / scale;
        }
    }
    if (Position.Value[face] != value && NumResolvedFaces())
        RequestSceneUpdate(0, 1, 0, 0);
    Position.Value[face] = value;
}

// 822cbab8
void UUIScreenObject::SetPosition(FLOAT left, FLOAT top, FLOAT right, FLOAT bottom, BYTE inputType, UBOOL bZeroOrigin, UBOOL bClampValues)
{
    if (bClampValues) {
        if (right < left)
            std::swap(left, right);
        if (bottom < top)
            std::swap(top, bottom);
    }
    SetPosition(left, UIFACE_Left, inputType, bZeroOrigin);
    SetPosition(top, UIFACE_Top, inputType, bZeroOrigin);
    SetPosition(right, UIFACE_Right, inputType, bZeroOrigin);
    SetPosition(bottom, UIFACE_Bottom, inputType, bZeroOrigin);
}

// 822cbb88
UBOOL UUIScreenObject::ContainsPoint(const FVector2D& point)
{
    FLOAT bounds[UIFACE_MAX];
    for (BYTE face = 0; face < UIFACE_MAX; face++) {
        FLOAT base, scale;
        GetFaceBase(this, face, Position.ScaleType[face], base, scale, 0);
        FVector2D origin;
        if (!GetViewportOrigin(origin))
            origin.X = origin.Y = 0.f;
        bounds[face] = Position.Value[face] * scale + OriginOfFace(origin, face) + base;
    }
    return !(point.X < bounds[UIFACE_Left] || bounds[UIFACE_Right] < point.X || point.Y < bounds[UIFACE_Top] || bounds[UIFACE_Bottom] < point.Y);
}

// 822cbca0
UUIState* UUIScreenObject::GetCurrentState(INT playerIndex)
{
    for (INT i = StateStack.Num() - 1; i >= 0; i--) {
        UUIState* state = StateStack(i);
        if (state && (!GIsGame || playerIndex == -1 || (state->PlayerIndexMask & (1 << playerIndex))))
            return state;
    }
    return nullptr;
}

// 822cbd20
UBOOL UUIScreenObject::HasActiveStateOfClass(UClass* stateClass, INT playerIndex, INT* stateIndex)
{
    for (INT i = 0; i < StateStack.Num(); i++)
        if (StateStack(i)->IsA(stateClass) && (StateStack(i)->PlayerIndexMask & (1 << playerIndex))) {
            if (stateIndex)
                *stateIndex = i;
            return 1;
        }
    return 0;
}

// 822cbf10
UBOOL UUIScreenObject::ActivateState(UUIState* stateToActivate, INT playerIndex)
{
    return stateToActivate && InactiveStates.FindItem(stateToActivate) != -1 ? stateToActivate->ActivateState(this, playerIndex) : 0;
}

// 822cbf78
UBOOL UUIScreenObject::ActivateStateByClass(UClass* stateClass, INT playerIndex, UUIState** added)
{
    if (!stateClass)
        return 0;
    for (INT i = 0; i < InactiveStates.Num(); i++)
        if (InactiveStates(i)->Class->IsChildOf(stateClass) && ActivateState(InactiveStates(i), playerIndex)) {
            if (added)
                *added = InactiveStates(i);
            return 1;
        }
    return 0;
}

// 822cc048
UBOOL UUIScreenObject::ReplaceActiveState(UUIState* state)
{
    if (!state || StateStack.Num() != 1 || InactiveStates.FindItem(state) == -1 || StateStack(0) == state)
        return 0;
    StateStack(0) = state;
    return 1;
}

// 822cc238
UBOOL UUIScreenObject::DeactivateState(UUIState* stateToRemove, INT playerIndex)
{
    return stateToRemove && InactiveStates.FindItem(stateToRemove) != -1 ? stateToRemove->DeactivateState(this, playerIndex) : 0;
}

// 822cc2a0
UBOOL UUIScreenObject::DeactivateStateByClass(UClass* stateClass, INT playerIndex, UUIState** removed)
{
    if (!stateClass)
        return 0;
    for (INT i = StateStack.Num() - 1; i >= 0; i--)
        if (StateStack(i)->Class->IsChildOf(stateClass) && DeactivateState(StateStack(i), playerIndex)) {
            // reads the stack after the state left it
            if (removed)
                *removed = StateStack.GetData()[i];
            return 1;
        }
    return 0;
}

// 822cc788
void UUIScreenObject::ActivateEventByClass(INT controllerIndex, UClass* eventClass, UObject* activator, UBOOL bActivateImmediately,
    const TArray<INT>& indices, TArray<UUIEvent*>* activated)
{
    if (!GIsGame)
        return;
    TArray<UUIEvent*> local;
    TArray<UUIEvent*>& events = activated ? *activated : local;
    events.Empty();
    if (EventProvider && EventProvider->EventContainer)
        EventProvider->EventContainer->GetUIEvents(events, eventClass);
    for (INT i = 0; i < StateStack.Num(); i++)
        if (StateStack(i)->StateSequence)
            StateStack(i)->StateSequence->GetUIEvents(events, eventClass);
    for (INT i = 0; i < events.Num(); i++)
        events(i)->ConditionalActivateUIEvent(controllerIndex, this, activator, bActivateImmediately, indices.Num() ? &indices : nullptr);
}

// 822cc928
void UUIScreenObject::FindEventsOfClass(UClass* eventClassToFind, TArray<UUIEvent*>& out_EventInstances, UUIState* limitScope, UBOOL bExactClass)
{
    const INT first = out_EventInstances.Num();
    if (!limitScope && EventProvider && EventProvider->EventContainer)
        EventProvider->EventContainer->GetUIEvents(out_EventInstances, eventClassToFind);
    for (INT i = 0; i < StateStack.Num(); i++)
        if ((!limitScope || limitScope == StateStack(i)) && StateStack(i)->StateSequence)
            StateStack(i)->StateSequence->GetUIEvents(out_EventInstances, eventClassToFind);
    if (bExactClass == 1)
        for (INT i = out_EventInstances.Num() - 1; i >= first; i--)
            if (out_EventInstances(i)->Class != eventClassToFind)
                out_EventInstances.Remove(i);
}

// 822c8918
UBOOL UUIScreenObject::CallOnInputKey(INT playerIndex, FName key, BYTE eventType, FLOAT amount)
{
    struct {
        INT PlayerIndex;
        FName Key;
        BYTE EventType;
        FLOAT Amount;
        UBOOL ReturnValue;
    } parms = { playerIndex, key, eventType, amount, 0 };
    ProcessDelegate(ENGINE_OnInputKey, &__OnInputKey__Delegate, &parms);
    return parms.ReturnValue;
}

// 822ccb78
UBOOL UUIScreenObject::ProcessInputEvent(const FInputEventParameters& event)
{
    if (IsDelegateSet(__OnInputKey__Delegate) && CallOnInputKey(event.PlayerIndex, event.InputKeyName, event.EventType, event.InputDelta))
        return 1;
    if (const UBOOL processed = ProcessActions(event))
        return processed;
    return event.EventType == IE_Axis ? ProcessInputAxis(event) : ProcessInputKey(event);
}

// 822ccc30
UBOOL UUIScreenObject::ProcessActions(const FInputEventParameters& event)
{
    if (!EventProvider || !EventProvider->InputProcessor)
        return 0;
    UBOOL processed = 0;
    TArray<FInputKeyAction> actions;
    EventProvider->InputProcessor->ActionMap.MultiFind(event.InputKeyName, actions);
    for (INT i = 0; i < actions.Num(); i++) {
        if (actions(i).InputKeyState != event.EventType)
            continue;
        const TArray<UUIAction*>& toRun = actions(i).ActionsToExecute;
        // a key without actions is swallowed
        if (toRun.Num() == 0)
            return 1;
        for (INT j = 0; j < toRun.Num(); j++) {
            UUIAction* action = toRun(j);
            if (!action) {
                processed = 1;
                continue;
            }
            action->PlayerIndex = event.PlayerIndex;
            action->GamepadID = event.ControllerId;
            processed = action->ParentSequence->QueueSequenceOp(action, 0);
        }
    }
    return processed;
}

// 822ccd60
UBOOL UUIScreenObject::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action) != 1)
        return 0;
    if (action == UIKEY_Consume)
        return 1;
    const UBOOL pressed = event.EventType == IE_Pressed || event.EventType == IE_Repeat;

    if (action == UIKEY_NextControl || action == UIKEY_PrevControl) {
        UBOOL next = action == UIKEY_NextControl;
        UUIScene* scene = GetScene();
        if (scene && scene->SceneClient)
            if (const FViewport* viewport = scene->SceneClient->RenderViewport)
                if (viewport->KeyState(KEY_LeftShift) || viewport->KeyState(KEY_RightShift))
                    next = !next;
        if (!pressed)
            return 1;
        return next ? NextControl(this, event.PlayerIndex) : PrevControl(this, event.PlayerIndex);
    }

    FName cue;
    BYTE direction;
    if (action == UIKEY_NavFocusUp) {
        cue = NavigateUpCue;
        direction = UIFACE_Top;
    } else if (action == UIKEY_NavFocusDown) {
        cue = NavigateDownCue;
        direction = UIFACE_Bottom;
    } else if (action == UIKEY_NavFocusLeft) {
        cue = NavigateLeftCue;
        direction = UIFACE_Left;
    } else if (action == UIKEY_NavFocusRight) {
        cue = NavigateRightCue;
        direction = UIFACE_Right;
    } else {
        return 0;
    }
    if (!pressed)
        return 1;
    const UBOOL moved = NavigateFocus(nullptr, direction, event.PlayerIndex);
    if (moved)
        if (UUIInteraction* controller = GetUIController())
            controller->PlayUISound(cue, event.PlayerIndex);
    return moved;
}

// 822cd048
UBOOL UUIScreenObject::ProcessInputAxis(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action) != 1)
        return 0;
    BYTE direction;
    if (action == UIKEY_NavFocusUp)
        direction = UIFACE_Top;
    else if (action == UIKEY_NavFocusDown)
        direction = UIFACE_Bottom;
    else if (action == UIKEY_NavFocusLeft)
        direction = UIFACE_Left;
    else if (action == UIKEY_NavFocusRight)
        direction = UIFACE_Right;
    else
        return action == UIKEY_Consume;
    return NavigateFocus(nullptr, direction, event.PlayerIndex);
}

// 822cd170
UBOOL UUIScreenObject::ProcessInputChar(INT playerIndex, TCHAR character)
{
    if (!EventProvider || !EventProvider->InputProcessor)
        return 0;
    UBOOL processed = 0;
    TArray<FInputKeyAction> actions;
    EventProvider->InputProcessor->ActionMap.MultiFind(KEY_Character, actions);
    for (INT i = 0; i < actions.Num(); i++)
        for (INT j = 0; j < actions(i).ActionsToExecute.Num(); j++) {
            UUIAction* action = actions(i).ActionsToExecute(j);
            action->PlayerIndex = playerIndex;
            processed = EventProvider->EventContainer->QueueSequenceOp(action, 0) || processed;
        }
    return processed;
}

// 822cd280
void UUIScreenObject::GetInputMaskPlayers(TArray<INT>& players)
{
    players.Empty();
    for (INT i = 0; i < 4; i++)
        if (PlayerInputMask & (1 << i))
            players.AddItem(i);
}

// 822cd360
UBOOL UUIScreenObject::TranslateKey(const FInputEventParameters& event, FName& action)
{
    UUIInteraction* controller = GetUIController();
    FUIInputAliasClassMap** widget = controller ? controller->WidgetInputAliasLookupTable.Find(Class) : nullptr;
    if (!widget || !*widget)
        return 0;
    // the lowest state that knows the key wins
    UBOOL found = 0;
    for (INT i = StateStack.Num() - 1; i >= 0; i--)
        if (FUIInputAliasMap* aliases = (*widget)->StateLookupTable.Find(StateStack(i)->Class))
            if (const FName* alias = aliases->InputAliasLookupTable.Find(event.InputKeyName)) {
                found = 1;
                action = *alias;
            }
    return found;
}

// 822cd438
UBOOL UUIScene::IsControlDown() const
{
    const FViewport* viewport = SceneClient ? SceneClient->RenderViewport : nullptr;
    return viewport && (viewport->KeyState(KEY_LeftControl) || viewport->KeyState(KEY_RightControl));
}

// 822cd4c8
INT UUIScreenObject::GetBestPlayerIndex()
{
    UUIScene* scene = GetScene();
    if (!scene)
        return 0;
    INT index = scene->LastPlayerIndex;
    if (index == -1 && scene->PlayerOwner)
        index = GEngine->GamePlayers.FindItem(scene->PlayerOwner);
    return index == -1 ? 0 : index;
}

// 822cd590
void UUIScreenObject::RebuildNavigationLinks()
{
    ResetNavigationLinks();
    RebuildKeyboardNavigationLinks();
    RebuildAutomaticNavigationLinks();
    for (INT i = 0; i < Children.Num(); i++)
        Children(i)->RebuildNavigationLinks();
}

// 822cd620
void UUIScreenObject::RebuildKeyboardNavigationLinks()
{
    for (INT player = 0; player < FocusPropagation.Num(); player++) {
        FocusPropagation(player).FirstFocusTarget = nullptr;
        FocusPropagation(player).LastFocusTarget = nullptr;
        for (INT i = 0; i < Children.Num(); i++) {
            Children(i)->FocusPropagation(player).NextFocusTarget = nullptr;
            Children(i)->FocusPropagation(player).PrevFocusTarget = nullptr;
        }

        TArray<UUIObject*> stops;
        for (INT i = 0; i < Children.Num(); i++)
            if (Children(i) && Children(i)->CanAcceptFocus(player))
                stops.AddItem(Children(i));
        // 822e2f40
        Sort(stops.GetData(), stops.Num(), [](const UUIObject* a, const UUIObject* b) { return a->TabIndex - b->TabIndex; });
        const INT count = stops.Num();
        if (count <= 0)
            continue;
        FocusPropagation(player).FirstFocusTarget = stops(0);
        FocusPropagation(player).LastFocusTarget = stops(count - 1);
        for (INT i = 0; i < count; i++) {
            FUIFocusPropagationData& links = stops(i)->FocusPropagation(player);
            links.NextFocusTarget = i + 1 < count ? stops(i + 1) : nullptr;
            links.PrevFocusTarget = i > 0 ? stops(i - 1) : nullptr;
        }
    }
}

// 822cd8b8
UUIObject* UUIScreenObject::GetFocusedControl(UBOOL bRecurse, INT playerIndex)
{
    UUIObject* focused = FocusControls(playerIndex).FocusedControl;
    if (focused && bRecurse)
        if (UUIObject* inside = focused->GetFocusedControl(bRecurse, playerIndex))
            return inside;
    return focused;
}

// 822cd910
UUIObject* UUIScreenObject::GetLastFocusedControl(UBOOL bRecurse, INT playerIndex)
{
    UUIObject* last = FocusControls(playerIndex).LastFocusedControl;
    // looks one level down only, and there at the first player
    if (last && bRecurse)
        if (UUIObject* inside = last->GetLastFocusedControl(0, 0))
            return inside;
    return last;
}

// 822cd970
UBOOL UUIScreenObject::GainFocus(UUIObject* focusedChild, INT playerIndex)
{
    UClass* focusedState = UUIState_Focused::StaticClass();
    UUIScreenObject* parent = GetParent();
    UBOOL released = 1;
    if (!parent || (HasActiveStateOfClass(focusedState, playerIndex) && parent->FocusControls(playerIndex).FocusedControl == this)) {
        // whatever has the focus of the scene gives it up first
        UUIScreenObject* scene = GetScene();
        if (!scene)
            scene = this;
        FocusPropagation(playerIndex).bPendingReceiveFocus = HasActiveStateOfClass(focusedState, playerIndex);
        UUIObject* focused = scene->FocusControls(playerIndex).FocusedControl;
        if (focused)
            if (UUIObject* inside = focused->GetFocusedControl(1, playerIndex))
                focused = inside;
        if (focused)
            released = focused->KillFocus(nullptr, playerIndex);
    }

    UBOOL gained = 0;
    if (released) {
        UUIState* state = nullptr;
        if (HasActiveStateOfClass(focusedState, playerIndex) || ActivateStateByClass(focusedState, playerIndex, &state)) {
            gained = 1;
            if (parent)
                parent->SetFocus(this, playerIndex);
            if (state)
                EventProvider->RegisterInputEvents(state, playerIndex);
            FPlayerInteractionData& focus = FocusControls(playerIndex);
            focus.LastFocusedControl = focus.FocusedControl;
            focus.FocusedControl = focusedChild;
        }
    }
    FocusPropagation(playerIndex).bPendingReceiveFocus = 0;
    if (gained && !focusedChild)
        if (UUIInteraction* controller = GetUIController())
            controller->PlayUISound(FocusedCue, playerIndex);
    return gained;
}

// 822cdba8
UBOOL UUIScreenObject::SetFocus(UUIScreenObject* sender, INT playerIndex)
{
    if (sender ? sender == GetParent() : CanAcceptFocus(playerIndex)) {
        const UBOOL childTookIt = SetFocusToChild(FocusControls(playerIndex).LastFocusedControl, playerIndex);
        if (childTookIt || !CanAcceptFocus(playerIndex))
            return childTookIt;
        return GainFocus(nullptr, playerIndex);
    }
    UUIObject* child = Cast<UUIObject>(sender);
    return child && ContainsChild(child, 0) ? GainFocus(child, playerIndex) : 0;
}

// 822cdce0
UBOOL UUIScreenObject::SetFocusToChild(UUIObject* childToFocus, INT playerIndex)
{
    UBOOL focused = 0;
    if (childToFocus && ContainsChild(childToFocus, 0))
        focused = childToFocus->SetFocus(this, playerIndex);
    if (!focused) {
        UUIObject* first = FocusPropagation(playerIndex).FirstFocusTarget;
        if (first && ContainsChild(first, 0))
            focused = first->SetFocus(this, playerIndex);
    }
    return focused;
}

// 822cdda0
UBOOL UUIScreenObject::LoseFocus(UUIObject* focusedChild, INT playerIndex)
{
    if (FocusPropagation(playerIndex).bPendingReceiveFocus)
        return 0;
    const UBOOL lost = DeactivateStateByClass(UUIState_Focused::StaticClass(), playerIndex);
    if (lost) {
        FPlayerInteractionData& focus = FocusControls(playerIndex);
        focus.LastFocusedControl = focus.FocusedControl;
        focus.FocusedControl = nullptr;
        if (UUIScreenObject* parent = GetParent())
            parent->KillFocus(this, playerIndex);
    }
    return lost;
}

// 822cde60
UBOOL UUIScreenObject::KillFocus(UUIScreenObject* sender, INT playerIndex)
{
    if (sender ? sender == GetParent() : CanAcceptFocus(playerIndex)) {
        if (UUIObject* focused = FocusControls(playerIndex).FocusedControl) {
            if (ContainsChild(focused, 0))
                return focused->KillFocus(this, playerIndex);
            focused->KillFocus(nullptr, playerIndex);
        }
        return LoseFocus(nullptr, playerIndex);
    }
    UUIObject* child = Cast<UUIObject>(sender);
    return child && ContainsChild(child, 0) ? LoseFocus(child, playerIndex) : 0;
}

// 822cdf98
UBOOL UUIScreenObject::NextControl(UUIScreenObject* sender, INT playerIndex)
{
    UUIObject* child = Cast<UUIObject>(sender);
    if (child && ContainsChild(child, 1))
        if (UUIObject* next = child->FocusPropagation(playerIndex).NextFocusTarget)
            if (next->SetFocusToChild(next->FocusPropagation(playerIndex).FirstFocusTarget, playerIndex) || SetFocusToChild(next, playerIndex))
                return 1;
    UUIScreenObject* parent = GetParent();
    if (parent && sender != parent && parent->NextControl(this, playerIndex))
        return 1;
    // around to the first
    UUIObject* first = FocusPropagation(playerIndex).FirstFocusTarget;
    if (!first)
        return 0;
    return first->SetFocusToChild(first->FocusPropagation(playerIndex).FirstFocusTarget, playerIndex) || SetFocusToChild(first, playerIndex);
}

// 822ce118
UBOOL UUIScreenObject::PrevControl(UUIScreenObject* sender, INT playerIndex)
{
    UUIObject* child = Cast<UUIObject>(sender);
    if (child && ContainsChild(child, 1))
        if (UUIObject* previous = child->FocusPropagation(playerIndex).PrevFocusTarget)
            if (previous->SetFocusToChild(previous->FocusPropagation(playerIndex).LastFocusTarget, playerIndex)
                || SetFocusToChild(previous, playerIndex))
                return 1;
    UUIScreenObject* parent = GetParent();
    if (parent && sender != parent && parent->PrevControl(this, playerIndex))
        return 1;
    // around to the last
    UUIObject* last = FocusPropagation(playerIndex).LastFocusTarget;
    if (!last)
        return 0;
    return last->SetFocusToChild(last->FocusPropagation(playerIndex).LastFocusTarget, playerIndex) || SetFocusToChild(last, playerIndex);
}

static UUIObject* NavigationTargetOf(const UUIObject* widget, BYTE face)
{
    if (!widget || face == UIFACE_MAX)
        return nullptr;
    const FUINavigationData& links = widget->NavigationTargets;
    if (links.ForcedNavigationTarget[face])
        return links.ForcedNavigationTarget[face];
    return links.bNullOverride[face] ? nullptr : links.NavigationTarget[face];
}

// 822ce2a8
UBOOL UUIScreenObject::NavigateFocus(UUIScreenObject* sender, BYTE direction, INT playerIndex)
{
    UUIObject* child = Cast<UUIObject>(sender);
    if (child && ContainsChild(child, 1)) {
        // skips the disabled ones. ahead takes two steps for each of target and meets it when the links go in a circle.
        UUIObject* target = NavigationTargetOf(child, direction);
        UUIObject* ahead = target;
        while (target) {
            if (target->HasActiveStateOfClass(UUIState_Enabled::StaticClass(), playerIndex)) {
                if (const UBOOL focused = SetFocusToChild(target, playerIndex))
                    return focused;
                break;
            }
            if (ahead) {
                ahead = NavigationTargetOf(ahead, direction);
                if (ahead == target)
                    break;
                if (ahead) {
                    ahead = NavigationTargetOf(ahead, direction);
                    if (ahead == target)
                        break;
                }
            }
            target = NavigationTargetOf(target, direction);
        }
    }
    UUIScreenObject* parent = GetParent();
    return parent ? parent->NavigateFocus(this, direction, playerIndex) : 0;
}

// 822ce4c8
UBOOL UUIScreenObject::CanAcceptFocus(INT playerIndex)
{
    if (bHidden || !HasActiveStateOfClass(UUIState_Enabled::StaticClass(), playerIndex) || static_cast<DWORD>(playerIndex) >= 4
        || !(PlayerInputMask & (1 << playerIndex)))
        return 0;
    const TArray<UUIObject*> children = GetChildren(0);
    for (INT i = 0; i < children.Num(); i++)
        if (children(i)->CanAcceptFocus(playerIndex))
            return 1;
    return ContainsObjectOfClass(InactiveStates, UUIState_Focused::StaticClass());
}

// 822c9800
void UUIScreenObject::execIsInitialized(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = bInitialized;
}

// 822c9880
void UUIScreenObject::execRequestSceneUpdate(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bDockingStackChanged);
    P_GET_UBOOL(bPositionsChanged);
    P_GET_UBOOL_OPTX(bNavLinksOutdated, 0);
    P_GET_UBOOL_OPTX(bWidgetStylesChanged, 0);
    P_FINISH;
    RequestSceneUpdate(bDockingStackChanged, bPositionsChanged, bNavLinksOutdated, bWidgetStylesChanged);
}

// 822c9b78
void UUIScreenObject::execGetActivePlayerCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GEngine->GamePlayers.Num();
}

// 822cbdc0
void UUIScreenObject::execHasActiveStateOfClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, stateClass);
    P_GET_INT(playerIndex);
    P_GET_OPTX_POINTER(INT, stateIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = HasActiveStateOfClass(stateClass, playerIndex, stateIndex);
}

// 822cc0e8
void UUIScreenObject::execActivateStateByClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, stateToActivate);
    P_GET_INT(playerIndex);
    P_GET_OPTX_POINTER(UUIState*, stateThatWasAdded);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ActivateStateByClass(stateToActivate, playerIndex, stateThatWasAdded);
}

// 822cc368
void UUIScreenObject::execDeactivateStateByClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, stateToRemove);
    P_GET_INT(playerIndex);
    P_GET_OPTX_POINTER(UUIState*, stateThatWasRemoved);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = DeactivateStateByClass(stateToRemove, playerIndex, stateThatWasRemoved);
}

// 822cc4b8
void UUIScreenObject::execActivateEventByClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(controllerIndex);
    P_GET_OBJECT(UClass, eventClassToActivate);
    P_GET_OPTX(UObject*, inEventActivator, nullptr);
    P_GET_UBOOL_OPTX(bActivateImmediately, 0);
    P_GET_OPTX(TArray<INT>, indicesToActivate, {});
    P_GET_OPTX_POINTER(TArray<UUIEvent*>, out_ActivatedEvents);
    P_FINISH;
    ActivateEventByClass(controllerIndex, eventClassToActivate, inEventActivator, bActivateImmediately, indicesToActivate, out_ActivatedEvents);
}

// 822cca60
void UUIScreenObject::execPlayUISound(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(soundCueName);
    P_GET_INT_OPTX(playerIndex, 0);
    P_FINISH;
    UUIInteraction* controller = GetUIController();
    *static_cast<UBOOL*>(Result) = controller ? controller->PlayUISound(soundCueName, playerIndex) : 0;
}

// 82267320
void UUIScreenObject::execGetChildren(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_FINISH;
    *static_cast<TArray<UUIObject*>*>(Result) = GetChildren(bRecurse);
}

// 822681e0
void UUIScreenObject::execGetFocusedControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_GET_INT_OPTX(playerIndex, 0);
    P_FINISH;
    *static_cast<UUIObject**>(Result) = GetFocusedControl(bRecurse, playerIndex);
}

// 82268420
void UUIScreenObject::execAcceptsPlayerInput(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(playerIndex);
    P_FINISH;
    // the mask has bits for four players only
    *static_cast<UBOOL*>(Result) = playerIndex >= 0 && playerIndex < 4 && (PlayerInputMask & (1 << playerIndex)) != 0;
}

// 822685f0
void UUIScreenObject::execSetPosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newValue);
    P_GET_BYTE(face);
    P_GET_OPTX(BYTE, inputType, EVALPOS_PixelOwner);
    P_GET_UBOOL_OPTX(bZeroOrigin, 0);
    P_FINISH;
    SetPosition(newValue, face, inputType, bZeroOrigin);
}
