// kismet events and actions of the ui.
#include "EngineNames.h"
#include "UnClient.h"
#include "UnMisc.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "UnUIMarkup.h"

static void ActivateOutput(USequenceOp* op, INT index)
{
    if (!op->OutputLinks(index).bDisabled)
        op->OutputLinks(index).bHasImpulse = 1;
}

template <class T>
static void SetAll(const TArray<T*>& variables, const T& value)
{
    for (INT i = 0; i < variables.Num(); i++)
        *variables(i) = value;
}

static void SetInts(USequenceOp* op, const TCHAR* description, INT value)
{
    TArray<INT*> variables;
    op->GetIntVars(variables, description);
    SetAll(variables, value);
}

static void SetFloats(USequenceOp* op, const TCHAR* description, FLOAT value)
{
    TArray<FLOAT*> variables;
    op->GetFloatVars(variables, description);
    SetAll(variables, value);
}

static void SetStrings(USequenceOp* op, const TCHAR* description, const FString& value)
{
    TArray<FString*> variables;
    op->GetStringVars(variables, description);
    SetAll(variables, value);
}

static void SetObjects(USequenceOp* op, const TCHAR* description, UObject* value)
{
    TArray<UObject**> variables;
    op->GetObjectVars(variables, description);
    SetAll(variables, value);
}

// the gamepad of the player, 255 for a player who is not there
static INT GetGamepadId(INT playerIndex)
{
    return GEngine && playerIndex >= 0 && playerIndex < GEngine->GamePlayers.Num() ? GEngine->GamePlayers(playerIndex)->ControllerId : 255;
}

void BlockUIInput(UBOOL bBlock); // 8218c7d8, in WarfareGame

static UUISceneClient* GetSceneClient()
{
    UUIInteraction* const controller = GetUIController();
    return controller ? controller->SceneClient : nullptr;
}

static INT GetSelectedItem(const UUIList* list) { return list->Index >= 0 && list->Index < list->Items.Num() ? list->Items(list->Index) : -1; }

template <class T>
static T* FindTarget(const USequenceAction* action)
{
    for (INT i = 0; i < action->Targets.Num(); i++)
        if (T* const target = Cast<T>(action->Targets(i)))
            return target;
    return nullptr;
}

// the player of the op that starts another one
static INT GetPlayerIndex(USequenceOp* op)
{
    if (const UUIEvent* const event = Cast<UUIEvent>(op))
        return event->PlayerIndex;
    const UUIAction* const action = Cast<UUIAction>(op);
    return action ? action->PlayerIndex : -1;
}

// 823391c8
void UUIEvent::OnReceivedImpulse(USequenceOp* activator)
{
    if (Cast<UUIEvent>(activator) || Cast<UUIAction>(activator))
        PlayerIndex = GetPlayerIndex(activator);
}

// 82339908
UBOOL UUIEvent::RegisterEvent() { return Super::RegisterEvent(); }

// 82339918
UBOOL UUIEvent::CanBeActivated(INT controllerIndex, UUIScreenObject* owner, UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices)
{
    if (GWorld && (bClientSideOnly ? !GEngine->Client : GWorld->NetDriver && GWorld->NetDriver->ServerConnection))
        return 0;
    if (IsPendingKill() || !GIsGame || !owner || (MaxTriggerCount && TriggerCount >= MaxTriggerCount))
        return 0;
    if (TriggerCount && ReTriggerDelay != 0.f && GWorld && !(ReTriggerDelay < GWorld->GetTimeSeconds() - ActivationTime))
        return 0;
    return bEnabled;
}

// 82339a40
UBOOL UUIEvent::ConditionalActivateUIEvent(INT controllerIndex, UUIScreenObject* owner, UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices)
{
    return CanBeActivated(controllerIndex, owner, activator, bActivateImmediately, indices)
        && ActivateUIEvent(controllerIndex, owner, activator, bActivateImmediately, indices);
}

// 82339ab0: an immediate event runs alone, the other ops of the sequence wait until it is done
UBOOL UUIEvent::ActivateUIEvent(INT controllerIndex, UUIScreenObject* owner, UObject* activator, UBOOL bActivateImmediately, const TArray<INT>* indices)
{
    EventOwner = owner;
    EventActivator = activator;
    PlayerIndex = controllerIndex;
    ActivationTime = GWorld ? GWorld->GetTimeSeconds() : 0.f;
    bActive = 1;
    TriggerCount++;
    Activated();
    ProcessEvent(FindFunctionChecked(ENGINE_Activated), nullptr);
    InitializeLinkedVariableValues();

    const INT num = indices ? indices->Num() : OutputLinks.Num();
    for (INT i = 0; i < num; i++) {
        const INT index = indices ? (*indices)(i) : i;
        if (index >= 0 && index < OutputLinks.Num())
            ActivateOutput(this, index);
    }
    if (GEngine->bOnScreenKismetWarnings && bOutputObjCommentToScreen && GWorld)
        for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
            if (controller->IsA(APlayerController::StaticClass()))
                static_cast<APlayerController*>(controller)->eventClientMessage(ObjComment);
    if (!bActivateImmediately)
        return ParentSequence->QueueSequenceOp(this, 0);

    // a state is run by the sequence it is in
    USequence* sequence = ParentSequence;
    while (sequence && sequence->IsA(UUIStateSequence::StaticClass()))
        sequence = sequence->ParentSequence;
    const TArray<USequenceOp*> waiting = sequence->ActiveSequenceOps;
    sequence->ActiveSequenceOps.Empty();
    const UBOOL queued = sequence->QueueSequenceOp(this, 0) != 0;
    if (queued)
        sequence->ExecuteActiveOps(0.f);
    for (INT i = 0; i < waiting.Num(); i++)
        sequence->ActiveSequenceOps.AddItem(waiting(i));
    return queued;
}

#define P_GET_UI_ACTIVATION                          \
    P_GET_INT(controllerIndex);                      \
    P_GET_OBJECT(UUIScreenObject, owner);            \
    P_GET_OPTX(UObject*, activator, nullptr);         \
    P_GET_UBOOL_OPTX(bActivateImmediately, 0);       \
    P_GET_OPTX_POINTER(TArray<INT>, indices);        \
    P_FINISH

// 82339230
void UUIEvent::execCanBeActivated(FFrame& Stack, RESULT_DECL)
{
    P_GET_UI_ACTIVATION;
    *static_cast<UBOOL*>(Result) = CanBeActivated(controllerIndex, owner, activator, bActivateImmediately, indices);
}

// 82339478
void UUIEvent::execConditionalActivateUIEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_UI_ACTIVATION;
    *static_cast<UBOOL*>(Result) = ConditionalActivateUIEvent(controllerIndex, owner, activator, bActivateImmediately, indices);
}

// 823396c0
void UUIEvent::execActivateUIEvent(FFrame& Stack, RESULT_DECL)
{
    P_GET_UI_ACTIVATION;
    *static_cast<UBOOL*>(Result) = ActivateUIEvent(controllerIndex, owner, activator, bActivateImmediately, indices);
}

// 82339f28
void UUIEvent::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    SetObjects(this, TEXT("Activator"), EventActivator);
    SetInts(this, TEXT("Player Index"), PlayerIndex);
    SetInts(this, TEXT("Gamepad Id"), GetGamepadId(PlayerIndex));
}

// 8233a730
void UUIEvent_ProcessInput::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < ActionMap.Pairs.Num(); i++) {
        const TArray<UUIAction*>& actions = ActionMap.Pairs(i).Value.ActionsToExecute;
        for (INT j = 0; j < actions.Num(); j++)
            AddReferencedObject(objects, actions(j));
    }
}

// 8233aa40
void UUIEvent_State::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    if (UUIState* const state = EventOwner ? EventOwner->GetCurrentState(PlayerIndex) : nullptr)
        SetObjects(this, TEXT("State"), state);
}

// 8233aae8
void UUIEvent_CheckValueChanged::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    TArray<INT*> values;
    GetBoolVars(values, TEXT("Value"));
    SetAll(values, static_cast<INT>(static_cast<const UUICheckbox*>(EventActivator)->bIsChecked));
}

// 8233abc8
void UUIEvent_SliderValueChanged::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    if (const UUISlider* const slider = Cast<UUISlider>(EventActivator))
        SetFloats(this, TEXT("Value"), slider->SliderValue.GetCurrentValue());
}

// 8233ac90
void UUIEvent_ProgressBarValueChanged::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    if (const UUIProgressBar* const bar = Cast<UUIProgressBar>(EventActivator))
        SetFloats(this, TEXT("Value"), bar->ProgressBarValue.GetCurrentValue());
}

// 8233ad90
void UUIEvent_TextValueChanged::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    SetStrings(this, TEXT("Value"), static_cast<const UUIEditBox*>(EventActivator)->StringRenderComponent->UserText);
}

// 8233ae58
void UUIEvent_ListIndexChanged::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    SetInts(this, TEXT("Old Index"), PreviousIndex);
    SetInts(this, TEXT("New Index"), CurrentIndex);
}

// 8233afb0
void UUIEvent_SubmitTextData::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    SetStrings(this, TEXT("Value"), Value);
}

// 8233b078
void UUIEvent_SubmitListData::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    if (const UUIList* const list = Cast<UUIList>(EventActivator)) {
        SelectedItem = GetSelectedItem(list);
        SetInts(this, TEXT("Selected Item"), SelectedItem);
    }
}

// 8233b158
UUIScreenObject* UUIAction::GetOwner() const
{
    UUISequence* const sequence = Cast<UUISequence>(ParentSequence);
    return sequence ? sequence->GetOwner() : nullptr;
}

// 8233b1b0
void UUIAction::InitializeLinkedVariableValues()
{
    SetInts(this, TEXT("Player Index"), PlayerIndex);
    SetInts(this, TEXT("Gamepad Id"), GamepadID);
}

// 8233b2f8
void UUIAction::Activated()
{
    if (bAutoTargetOwner && !Targets.Num())
        if (UUIScreenObject* const owner = GetOwner())
            Targets.AddItem(owner);
    Super::Activated();
}

// 8233b368: the owner is a target only while the action runs
void UUIAction::DeActivated()
{
    if (bAutoTargetOwner && Targets.Num() == 1) {
        const UUIScreenObject* const owner = GetOwner();
        if (owner && owner == Targets(0))
            Targets.Empty();
    }
    Super::DeActivated();
}

// 8233b400
void UUIAction::OnReceivedImpulse(USequenceOp* activator)
{
    PlayerIndex = GetPlayerIndex(activator);
    GamepadID = GetGamepadId(PlayerIndex);
}

static UBOOL HasState(UUIScreenObject* target, const UUIAction_ChangeState* action)
{
    return action->TargetState ? target->StateStack.FindItem(action->TargetState) != -1
                               : target->HasActiveStateOfClass(action->StateType, action->PlayerIndex);
}

// 8233b4b8: once a target failed the action has failed, except when a later one takes the state by class or has it
void UUIAction_ActivateState::Activated()
{
    bStateChangeFailed = 0;
    Super::Activated();
    if (!bCallHandler)
        for (INT i = 0; i < Targets.Num(); i++) {
            UUIScreenObject* const target = Cast<UUIScreenObject>(Targets(i));
            if (!target)
                continue;
            const UBOOL changed = TargetState ? target->ActivateState(TargetState, PlayerIndex)
                                              : target->ActivateStateByClass(StateType, PlayerIndex);
            bStateChangeFailed = !(changed || HasState(target, this)) || bStateChangeFailed;
        }
    ActivateOutput(this, bStateChangeFailed ? 1 : 0);
}

// 8233b620
void UUIAction_DeactivateState::Activated()
{
    bStateChangeFailed = 0;
    Super::Activated();
    if (!bCallHandler)
        for (INT i = 0; i < Targets.Num(); i++) {
            UUIScreenObject* const target = Cast<UUIScreenObject>(Targets(i));
            if (!target)
                continue;
            const UBOOL changed = TargetState ? target->DeactivateState(TargetState, PlayerIndex)
                                              : target->DeactivateStateByClass(StateType, PlayerIndex);
            bStateChangeFailed = (!changed && HasState(target, this)) || bStateChangeFailed;
        }
    ActivateOutput(this, bStateChangeFailed ? 1 : 0);
}

// 8233b788
void UUIAction_Scene::InitializeLinkedVariableValues()
{
    Super::InitializeLinkedVariableValues();
    if (Scene)
        SetObjects(this, TEXT("Scene"), Scene);
}

static void ActivateResultOutput(USequenceOp* op, UBOOL bSucceeded)
{
    const INT index = bSucceeded ? 0 : 1;
    if (index < op->OutputLinks.Num())
        ActivateOutput(op, index);
}

// 8233b838
void UUIAction_OpenScene::Activated()
{
    Super::Activated();
    UBOOL opened = 0;
    if (UUISceneClient* const client = GetSceneClient()) {
        UUIScreenObject* const owner = GetOwner();
        UUIScreenObject* const scene = owner ? owner->GetScene() : Scene;
        opened = client->OpenScene(Scene, scene ? scene->GetPlayerOwner(PlayerIndex) : nullptr, &OpenedScene);
    }
    ActivateResultOutput(this, opened);
}

// 8233b930: without a scene it is the one the action is in
void UUIAction_CloseScene::Activated()
{
    Super::Activated();
    UBOOL closed = 0;
    if (UUISceneClient* const client = GetSceneClient()) {
        UUIScene* scene = Scene;
        if (!scene && bAutoTargetOwner)
            if (UUIScreenObject* const owner = GetOwner())
                scene = owner->GetScene();
        closed = client->CloseScene(scene);
    }
    ActivateResultOutput(this, closed);
}

template <class T>
static T* GetInterface(UObject* object, const UClass* interface)
{
    return static_cast<T*>(object->GetInterfaceAddress(interface));
}

// 8233ba20
void UUIAction_RefreshBindingValue::Activated()
{
    Super::Activated();
    for (INT i = 0; i < Targets.Num(); i++)
        if (UUIScreenObject* const target = Cast<UUIScreenObject>(Targets(i)))
            if (IUIDataStoreSubscriber* const subscriber = GetInterface<IUIDataStoreSubscriber>(target, UUIDataStoreSubscriber::StaticClass()))
                subscriber->RefreshSubscriberValue(BindingIndex);
}

// 8233baa8
void UUIAction_PublishValue::Activated()
{
    Super::Activated();
    TArray<UUIDataStore*> stores;
    for (INT i = 0; i < Targets.Num(); i++) {
        if (UUIObject* const widget = Cast<UUIObject>(Targets(i))) {
            if (IUIDataStorePublisher* const publisher = GetInterface<IUIDataStorePublisher>(widget, UUIDataStorePublisher::StaticClass()))
                publisher->SaveSubscriberValue(stores, BindingIndex);
        } else if (UUIScene* const scene = Cast<UUIScene>(Targets(i)))
            scene->SaveSceneDataValues(0);
    }
    for (INT i = 0; i < stores.Num(); i++)
        stores(i)->OnCommit();
}

// 8233bbf8: only when there are as many variables as lists
void UUIAction_GetListIndex::Activated()
{
    Super::Activated();
    TArray<UUIList*> lists;
    for (INT i = 0; i < Targets.Num(); i++)
        if (UUIList* const list = Cast<UUIList>(Targets(i)))
            lists.AddItem(list);
    TArray<INT*> items;
    GetIntVars(items, TEXT("Current Item"));
    if (lists.Num() != items.Num())
        return;
    for (INT i = 0; i < lists.Num(); i++) {
        *items(i) = GetSelectedItem(lists(i));
        ActivateResultOutput(this, *items(i) != -1);
    }
}

// 8233be28: the markup has to be one tag. the scene is the one of the first target when none is given.
UBOOL UUIAction_DataStoreField::ResolveDataStoreMarkup(UUIDataProvider*& owner, FString& field, INT& arrayIndex)
{
    if (!DataFieldMarkupString.Len())
        return 0;
    if (!TargetScene)
        if (UUIScreenObject* const target = FindTarget<UUIScreenObject>(this))
            TargetScene = target->GetScene();
    if (!TargetScene)
        return 0;
    const FUIStringParser parser(DataFieldMarkupString, 0);
    FString tag;
    FString path;
    if (parser.Chunks.Num() != 1 || !parser.Chunks(0)->IsMarkup() || !parser.Chunks(0)->GetDataStoreMarkup(tag, path))
        return 0;
    UUIDataStore* const store = TargetScene->ResolveDataStore(FName(*tag));
    return store && store->ParseDataStoreReference(path, owner, field, arrayIndex);
}

// 8233bfe8
void UUIAction_SetDatafieldValue::Activated()
{
    Super::Activated();
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex = -1;
    UBOOL saved = 0;
    if (ResolveDataStoreMarkup(owner, field, arrayIndex)) {
        FUIProviderScriptFieldValue value{};
        value.PropertyTag = FName(*field);
        value.RangeValue = DataFieldRangeValue;
        if (DataFieldRangeValue.HasValue())
            value.PropertyType = DATATYPE_RangeProperty;
        else if (DataFieldArrayValue.Num() > 0)
            value.PropertyType = DATATYPE_Collection;
        value.StringValue = DataFieldStringValue;
        value.ImageValue = DataFieldImageValue;
        value.ArrayValue = DataFieldArrayValue;
        saved = owner->SetDataStoreValue(field, value);
    }
    ActivateOutput(this, saved ? 1 : 0);
}

// 8233c190: an output for each kind of value that was found, the first when there was none
void UUIAction_GetDatafieldValue::Activated()
{
    Super::Activated();
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex = -1;
    if (ResolveDataStoreMarkup(owner, field, arrayIndex)) {
        FUIProviderFieldValue value{};
        if (owner->GetDataStoreValue(field, value)) {
            DataFieldStringValue = value.StringValue;
            DataFieldImageValue = value.ImageValue;
            DataFieldArrayValue = value.ArrayValue;
            DataFieldRangeValue = value.RangeValue;
            if (DataFieldStringValue.Len() > 0)
                ActivateOutput(this, 1);
            if (DataFieldImageValue)
                ActivateOutput(this, 2);
            if (DataFieldArrayValue.Num() > 0)
                ActivateOutput(this, 3);
            if (DataFieldRangeValue.HasValue())
                ActivateOutput(this, 4);
            return;
        }
    }
    ActivateOutput(this, 0);
}

// 8233c388
void UUIAction_AddDataField::Activated()
{
    Super::Activated();
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex = -1;
    UBOOL added = 0;
    if (ResolveDataStoreMarkup(owner, field, arrayIndex))
        if (UUIDynamicFieldProvider* const provider = Cast<UUIDynamicFieldProvider>(owner))
            added = provider->AddField(FName(*field), nullptr);
    ActivateOutput(this, added ? 1 : 0);
}

// 8233c4c0: the value of one cell of the first list, and the markup that leads to it
void UUIAction_GetCellValue::Activated()
{
    Super::Activated();
    UBOOL found = 0;
    const UUIList* const list = CellFieldName != NAME_None ? FindTarget<UUIList>(this) : nullptr;
    const INT item = !list ? -1 : CollectionIndex == -1 ? GetSelectedItem(list) : CollectionIndex;
    IUIListElementProvider* const elements =
        list && list->DataProvider.Object ? static_cast<IUIListElementProvider*>(list->DataProvider.Interface) : nullptr;
    if (elements && list->DataSource.ResolvedDataStore && item != -1) {
        const FName listField = list->DataSource.DataStoreField;
        const FScriptInterface cell = elements->GetElementCellValueProvider(listField, item);
        IUIListElementCellProvider* const provider = cell.Object ? static_cast<IUIListElementCellProvider*>(cell.Interface) : nullptr;
        FUIProviderFieldValue value{};
        if (provider && provider->GetCellFieldValue(CellFieldName, item, value)) {
            CellFieldStringValue = value.StringValue;
            CellFieldImageValue = value.ImageValue;
            CellFieldRangeValue = value.RangeValue;
            if (UUIDataProvider* const data = Cast<UUIDataProvider>(cell.Object)) {
                UUIDataStore* const store = list->DataSource.ResolvedDataStore;
                const FString listMarkup = data->BuildMarkup(store, listField);
                if (listMarkup.Len() > 0)
                    CellFieldMarkup = Printf(TEXT("<%s;%i.%s>"), *listMarkup, item, *CellFieldName.ToString());
                else {
                    const FString cellMarkup = data->BuildMarkup(store, CellFieldName);
                    CellFieldMarkup = cellMarkup.Len() > 0 ? Printf(TEXT("<%s>"), *cellMarkup) : data->eventGenerateScriptMarkupString(CellFieldName);
                }
            }
            found = 1;
        }
    }
    ActivateOutput(this, found ? 0 : 1);
}

// 8233c828
void UUIAction_ShowDeviceSelectionUI::WriteToVariables()
{
    SetInts(this, TEXT("DeviceID"), DeviceID);
    SetStrings(this, TEXT("Device Name"), DeviceName);
}

// 8233c980
void UUIAction_GetPrivilegeLevel::Activated()
{
    struct {
        INT ControllerId;
        BYTE ReturnValue;
    } parms = {GetGamepadId(PlayerID), 0};
    ProcessEvent(FindFunctionChecked(ENGINE_GetPrivilegeLevel), &parms);
    ActivateOutput(this, parms.ReturnValue == 1 || parms.ReturnValue == 2 ? parms.ReturnValue : 0);
    Super::Activated();
}

// 8233ca60
void UUIAction_PlayUISoundCue::Activated()
{
    Super::Activated();
    UBOOL played = 0;
    if (SoundCueName.Len() > 0)
        if (UUIInteraction* const controller = GetUIController())
            played = controller->PlayUISound(FName(*SoundCueName), PlayerIndex);
    ActivateOutput(this, played == 1 ? 0 : 1);
}

// 8233cb48
void UUIAction_SetFocus::Activated()
{
    Super::Activated();
    for (INT i = 0; i < Targets.Num(); i++)
        if (UUIObject* const target = Cast<UUIObject>(Targets(i)))
            target->SetFocus(nullptr, 0);
}

// 8233cbb8: without a parent it is the scene of the action
void UUIAction_GetLastFocused::Activated()
{
    LastFocused = nullptr;
    UUIScreenObject* const parent = Parent ? Parent : GetOwner()->GetScene();
    if (parent) {
        UUIObject* const focused = parent->FocusControls(0).LastFocusedControl;
        UUIObject* const inner = focused ? focused->GetLastFocusedControl(0, 0) : nullptr;
        LastFocused = inner ? inner : focused;
    }
    ActivateOutput(this, LastFocused ? 0 : 1);
}

// 8233cc70: the first list of the targets, the item that is selected when there is no index
void UUIAction_MoveListItem::Activated()
{
    Super::Activated();
    UUIList* const list = FindTarget<UUIList>(this);
    const UBOOL moved = list && list->MoveElement(ElementIndex == -1 ? list->Index : ElementIndex, MoveCount) == 1;
    ActivateOutput(this, moved ? 1 : 0);
}

// 8233cd20
void UUIAction_JoinOnlineGame::Activated()
{
    bIsDone = 1;
    UUIList* const list = FindTarget<UUIList>(this);
    const INT item = list ? GetSelectedItem(list) : -1;
    UUIDataStore_OnlineGameSearch* const search = item != -1 ? Cast<UUIDataStore_OnlineGameSearch>(list->DataSource.ResolvedDataStore) : nullptr;
    if (!search)
        return;
    struct {
        INT ListIndex;
        FOnlineGameSearchResult Result;
        UBOOL ReturnValue;
    } found = {item, {}, 0};
    search->ProcessEvent(search->FindFunctionChecked(ENGINE_GetSearchResultFromIndex), &found);
    if (!found.ReturnValue)
        return;
    bIsDone = 0;
    BlockUIInput(1);
    struct {
        BYTE ControllerId;
        FOnlineGameSearchResult GameToJoin;
        AWorldInfo* InWorldInfo;
    } join = {static_cast<BYTE>(GetGamepadId(PlayerIndex)), found.Result, GWorld->GetWorldInfo()};
    ProcessEvent(FindFunctionChecked(ENGINE_JoinOnlineGame), &join);
}

// 8233cef0
UBOOL UUIAction_JoinOnlineGame::UpdateOp(FLOAT deltaTime)
{
    if (bIsDone) {
        BlockUIInput(0);
        ActivateOutput(this, bResult ? 1 : 0);
    }
    return bIsDone;
}

// 8233cf68: the first output is for a failure here and in the actions after it
void UUIAction_CreateOnlineGame::Activated()
{
    UBOOL created = 0;
    if (const UUISceneClient* const client = GetSceneClient())
        if (UUIDataStore_OnlineGameSettings* const settings =
                Cast<UUIDataStore_OnlineGameSettings>(client->DataStoreManager->FindDataStore(DataStoreName, nullptr))) {
            struct {
                AWorldInfo* WorldInfo;
                BYTE ControllerIndex;
                UBOOL ReturnValue;
            } parms = {GWorld->GetWorldInfo(), static_cast<BYTE>(GetGamepadId(PlayerIndex)), 0};
            settings->ProcessEvent(settings->FindFunctionChecked(ENGINE_CreateGame), &parms);
            created = parms.ReturnValue;
        }
    ActivateOutput(this, created == 1 ? 1 : 0);
}

// 8233d070
void UUIAction_FindOnlineGames::Activated()
{
    UBOOL started = 0;
    if (const UUISceneClient* const client = GetSceneClient())
        if (UUIDataStore_OnlineGameSearch* const search =
                Cast<UUIDataStore_OnlineGameSearch>(client->DataStoreManager->FindDataStore(DataStoreName, nullptr))) {
            struct {
                BYTE ControllerIndex;
                UBOOL ReturnValue;
            } parms = {static_cast<BYTE>(GetGamepadId(PlayerIndex)), 0};
            search->ProcessEvent(search->FindFunctionChecked(ENGINE_SubmitGameSearch), &parms);
            started = parms.ReturnValue;
        }
    ActivateOutput(this, started == 1 ? 1 : 0);
}

// 8233d190
void UUIAction_GetListItemCount::Activated()
{
    UUIList* const list = FindTarget<UUIList>(this);
    ItemCount = list ? list->GetItemCount() : 0;
}

// 8233d208
void UUIAction_ShowGamercardForServerHost::Activated()
{
    UBOOL shown = 0;
    if (const UUIList* const list = FindTarget<UUIList>(this)) {
        const INT item = GetSelectedItem(list);
        UUIDataStore_OnlineGameSearch* const search =
            item != -1 ? Cast<UUIDataStore_OnlineGameSearch>(list->DataSource.ResolvedDataStore) : nullptr;
        if (search) {
            struct {
                BYTE ControllerIndex;
                INT ListIndex;
                UBOOL ReturnValue;
            } parms = {static_cast<BYTE>(GetGamepadId(PlayerIndex)), item, 0};
            search->ProcessEvent(search->FindFunctionChecked(ENGINE_ShowHostGamercard), &parms);
            shown = parms.ReturnValue;
        }
    }
    ActivateOutput(this, shown == 1 ? 1 : 0);
}

// 8233d358
void UUIAction_RefreshStats::Activated()
{
    Super::Activated();
    UBOOL started = 0;
    if (UUIList* const list = FindTarget<UUIList>(this)) {
        list->DataSource.ResolveMarkup({list, static_cast<IUIDataStoreSubscriber*>(list)});
        if (UUIDataStore_OnlineStats* const stats = Cast<UUIDataStore_OnlineStats>(list->DataSource.ResolvedDataStore)) {
            struct {
                BYTE ControllerIndex;
                UBOOL ReturnValue;
            } parms = {static_cast<BYTE>(GetGamepadId(PlayerIndex)), 0};
            stats->ProcessEvent(stats->FindFunctionChecked(ENGINE_RefreshStats), &parms);
            started = parms.ReturnValue;
        }
    }
    ActivateOutput(this, started == 1 ? 1 : 0);
}

// 8233d498
void UUIAction_SaveProfileSettings::Activated()
{
    bIsDone = 1;
    const UUISceneClient* const client = GetSceneClient();
    if (!client || PlayerIndex < 0 || PlayerIndex >= GEngine->GamePlayers.Num())
        return;
    UUIDataStore_OnlinePlayerData* const data = Cast<UUIDataStore_OnlinePlayerData>(
        client->DataStoreManager->FindDataStore(FName(TEXT("OnlinePlayerData")), GEngine->GamePlayers(PlayerIndex)));
    if (!data)
        return;
    ProcessEvent(FindFunctionChecked(ENGINE_RegisterDelegate), nullptr);
    UBOOL started = 0;
    data->ProcessEvent(data->FindFunctionChecked(ENGINE_SaveProfileData), &started);
    if (!started)
        ProcessEvent(FindFunctionChecked(ENGINE_ClearDelegate), nullptr);
}

// 8233d610: outputs for unknown, open, moderate and strict
void UUIAction_GetNATType::Activated()
{
    INT output = 0;
    if (bAlwaysOpen)
        output = 1;
    else {
        struct {
            BYTE OutNATType;
            UBOOL ReturnValue;
        } parms = {0, 0};
        ProcessEvent(FindFunctionChecked(ENGINE_GetNATType), &parms);
        if (parms.ReturnValue && parms.OutNATType <= 3)
            output = parms.OutNATType;
    }
    ActivateOutput(this, output);
}

// 8233d700
void UUIAction_GetLoggedInPlayerCount::Activated()
{
    ProcessEvent(FindFunctionChecked(ENGINE_GetLoginStatus), nullptr);
    Super::Activated();
}

// 8233d758: starts the remote events of the level with the name
void UUIAction_ActivateLevelEvent::Activated()
{
    APlayerController* instigator = nullptr;
    UUISequence* const parent = Cast<UUISequence>(ParentSequence);
    if (UUIScreenObject* const owner = parent ? parent->GetOwner() : nullptr) {
        if (PlayerIndex < 0 || PlayerIndex >= GEngine->GamePlayers.Num())
            PlayerIndex = 0;
        if (const ULocalPlayer* const player = owner->GetPlayerOwner(PlayerIndex))
            instigator = player->Actor;
    }

    UBOOL found = 0;
    AWorldInfo* const info = GWorld ? GWorld->GetWorldInfo() : nullptr;
    const USequence* root = info && GWorld->CurrentLevel->GameSequences.Num() ? GWorld->CurrentLevel->GameSequences(0) : nullptr;
    if (root) {
        while (root->ParentSequence)
            root = root->ParentSequence;
        TArray<USequenceObject*> events;
        root->FindSeqObjectsByClass(USeqEvent_RemoteEvent::StaticClass(), events, 1);
        for (INT i = 0; i < events.Num(); i++) {
            USeqEvent_RemoteEvent* const event = static_cast<USeqEvent_RemoteEvent*>(events(i));
            if (event && event->EventName == EventName && event->bEnabled) {
                event->CheckActivate(info, instigator);
                found = 1;
            }
        }
    }
    ActivateOutput(this, found ? 1 : 0);
}

// 82336258
UBOOL UUIAction_SaveProfileSettings::UpdateOp(FLOAT deltaTime)
{
    ActivateOutput(this, bWroteProfile ? 1 : 0);
    return bIsDone;
}

// 823365b8
void UUIAction_ShowDeviceSelectionUI::Activated()
{
    bIsDone = 0;
    bResult = 0;
    ProcessEvent(FindFunctionChecked(ENGINE_SelectDevice), nullptr);
}

// 82336610
UBOOL UUIAction_ShowDeviceSelectionUI::UpdateOp(FLOAT deltaTime)
{
    if (bIsDone)
        ActivateOutput(this, bResult ? 1 : 0);
    return bIsDone;
}

// 82336838
void UUIAction_ShowKeyboardUI::Activated() { ProcessEvent(FindFunctionChecked(ENGINE_ReadKeyboardInput), nullptr); }

// 82336888
UBOOL UUIAction_ShowKeyboardUI::UpdateOp(FLOAT deltaTime) { return bIsDone; }

// 82336900
void UUIAction_ShowLoginUI::Activated()
{
    bIsDone = 0;
    ProcessEvent(FindFunctionChecked(ENGINE_ShowUI), nullptr);
}

// 82336958
UBOOL UUIAction_ShowLoginUI::UpdateOp(FLOAT deltaTime) { return bIsDone; }

static UUIState* GetOwnerState(const UUIEvent_MetaObject* event)
{
    UUIStateSequence* const sequence = Cast<UUIStateSequence>(event->Outer);
    return sequence ? sequence->GetOwnerState() : nullptr;
}

// 8233a150
void UUIEvent_MetaObject::FinishDestroy()
{
    GCallbackEvent->UnregisterAll(this);
    Super::FinishDestroy();
}

// 8233a1b8: what is linked to the outputs becomes the actions of the state's keys
void UUIEvent_MetaObject::SaveInputActions()
{
    UUIState* const state = GetOwnerState(this);
    if (!state)
        return;
    for (INT i = 0; i < OutputLinks.Num(); i++) {
        const FSeqOpOutputLink& link = OutputLinks(i);
        if (link.Links.Num() <= 0)
            continue;
        TArray<UUIAction*>& actions = state->StateInputActions(i).ActionsToExecute;
        actions.Empty();
        for (INT j = 0; j < link.Links.Num(); j++)
            actions.AddItem(Cast<UUIAction>(link.Links(j).LinkedOp));
    }
}

// 8233a2d8: an output for each key of the state
void UUIEvent_MetaObject::RebuildOutputLinks()
{
    UUIState* const state = GetOwnerState(this);
    if (!state)
        return;
    OutputLinks.Empty();
    OutputLinks.AddZeroed(state->StateInputActions.Num());
    for (INT i = 0; i < state->StateInputActions.Num(); i++) {
        const FInputKeyAction& action = state->StateInputActions(i);
        FSeqOpOutputLink& link = OutputLinks(i);
        GetInputActionText(action, link.LinkDesc);
        link.Links.AddZeroed(action.ActionsToExecute.Num());
        for (INT j = 0; j < action.ActionsToExecute.Num(); j++)
            link.Links(j).LinkedOp = action.ActionsToExecute(j);
    }
}

// 8233a418: "key (event)", and the name of the widget's own action when the key takes its place
void UUIEvent_MetaObject::GetInputActionText(const FInputKeyAction& action, FString& text)
{
    static UEnum* const InputEvents = static_cast<UEnum*>(StaticFindObject(UEnum::StaticClass(), ANY_PACKAGE, TEXT("EInputEvent"), 1));
    const FString event = InputEvents && action.InputKeyState <= 5 ? InputEvents->Names(action.InputKeyState).ToString() : FString(TEXT("Unknown"));
    text = Printf(TEXT("%s (%s)"), *action.InputKeyName.ToString(), *event);

    const UUIInteraction* const defaults = static_cast<UUIInteraction*>(UUIInteraction::StaticClass()->GetDefaultObject());
    const UUIState* const state = GetOwnerState(this);
    UUIScreenObject* widget = nullptr;
    for (UObject* outer = state->Outer; outer && !widget; outer = outer->Outer)
        widget = Cast<UUIScreenObject>(outer);
    FUIInputAliasClassMap* const* const classMap = defaults->WidgetInputAliasLookupTable.Find(widget->Class);
    const FUIInputAliasMap* const stateMap = classMap ? (*classMap)->StateLookupTable.Find(state->Class) : nullptr;
    const FName* const alias = stateMap ? stateMap->InputAliasLookupTable.Find(action.InputKeyName) : nullptr;
    if (alias && widget->EventProvider->DisabledEventAliases.FindItem(*alias) == -1)
        text += *Printf(TEXT("%s: %s"), *Localize(TEXT("UIEditor"), TEXT("UIEditor_OverrideSuffix"), TEXT("UnrealEd")), *alias->ToString());
}

// 8233a718
void UUIEvent_MetaObject::Send(DWORD type)
{
    if (type == 40)
        RebuildOutputLinks();
}

// 82338a90
void UUIStateSequence::PreSave()
{
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        if (UUIEvent_MetaObject* const keys = Cast<UUIEvent_MetaObject>(SequenceObjects(i))) {
            keys->SaveInputActions();
            return;
        }
}
