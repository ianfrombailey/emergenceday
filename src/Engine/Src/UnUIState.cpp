// the states of a widget: what happens when a widget gets into one or leaves it.
#include "EngineNames.h"
#include "UnUI.h"

static BYTE PlayerBit(INT playerIndex) { return playerIndex >= 0 && playerIndex < 8 ? static_cast<BYTE>(1 << playerIndex) : 0; }

// 822f6f88
void UUIState::Created()
{
    if (!StateSequence)
        CreateStateSequence();
}

// 822f6fd0
void UUIState::CreateStateSequence(FName sequenceName)
{
    Modify(1);
    StateSequence = static_cast<UUIStateSequence*>(
        StaticConstructObject(UUIStateSequence::StaticClass(), this, sequenceName, RF_Transactional));
    StateSequence->ObjName = Printf(TEXT("%s_Sequence"), *GetName());
}

// 822f72d0: every state the widget is in has to allow the new one
UBOOL UUIState::ActivateState(UUIScreenObject* target, INT playerIndex)
{
    for (INT i = 0; i < target->StateStack.Num(); i++) {
        UUIState* const active = target->StateStack(i);
        struct {
            UUIScreenObject* Target;
            UUIState* NewState;
            INT PlayerIndex;
            UBOOL ReturnValue;
        } parms = { target, this, playerIndex, 0 };
        active->ProcessEvent(active->FindFunctionChecked(ENGINE_IsStateAllowed), &parms);
        if (!parms.ReturnValue)
            return 0;
    }

    struct {
        UUIScreenObject* Target;
        INT PlayerIndex;
        UBOOL ReturnValue;
    } parms = { target, playerIndex, 0 };
    ProcessEvent(FindFunctionChecked(ENGINE_ActivateState), &parms);
    if (!parms.ReturnValue)
        return 0;

    const UBOOL pushed = PlayerIndexMask == 0;
    PlayerIndexMask |= PlayerBit(playerIndex);
    OnActivate(target, playerIndex, pushed);
    struct {
        UUIScreenObject* Target;
        INT PlayerIndex;
        UBOOL bPushedState;
    } activated = { target, playerIndex, pushed };
    ProcessEvent(FindFunctionChecked(ENGINE_OnActivate), &activated);
    return 1;
}

// 822f7470
UBOOL UUIState::DeactivateState(UUIScreenObject* target, INT playerIndex)
{
    if (target->StateStack.FindItem(this) == -1)
        return 0;
    struct {
        UUIScreenObject* Target;
        INT PlayerIndex;
        UBOOL ReturnValue;
    } parms = { target, playerIndex, 0 };
    ProcessEvent(FindFunctionChecked(ENGINE_DeactivateState), &parms);
    if (!parms.ReturnValue)
        return 0;

    PlayerIndexMask &= ~PlayerBit(playerIndex);
    const UBOOL popped = PlayerIndexMask == 0;
    OnDeactivate(target, playerIndex, popped);
    struct {
        UUIScreenObject* Target;
        INT PlayerIndex;
        UBOOL bPoppedState;
    } deactivated = { target, playerIndex, popped };
    ProcessEvent(FindFunctionChecked(ENGINE_OnDeactivate), &deactivated);
    return 1;
}

// 822f75c8
void UUIState::OnActivate(UUIScreenObject* target, INT playerIndex, UBOOL bPushed)
{
    if (bPushed == 1)
        target->StateStack.AddItem(this);
    target->ActivateEventByClass(playerIndex, UUIEvent_OnEnterState::StaticClass(), this, 0, TArray<INT>(), nullptr);
    if (!GIsGame)
        return;
    if (bPushed == 1)
        target->EventProvider->PushSequence(StateSequence);
    target->EventProvider->RegisterInputEvents(this, playerIndex);
}

// 822f7680
void UUIState::OnDeactivate(UUIScreenObject* target, INT playerIndex, UBOOL bPopped)
{
    if (bPopped == 1)
        for (INT i = 0; i < target->StateStack.Num(); i++)
            if (target->StateStack(i) == this)
                target->StateStack.Remove(i--);
    target->ActivateEventByClass(playerIndex, UUIEvent_OnLeaveState::StaticClass(), this, 0, TArray<INT>(), nullptr);
    if (!GIsGame)
        return;
    if (bPopped == 1)
        target->EventProvider->PopSequence(StateSequence);
    target->EventProvider->UnregisterInputEvents(this, playerIndex);
}

// 822f7788
void UUIState::AddInputAction(const FInputKeyAction& action)
{
    if (StateInputActions.FindItem(action) != -1)
        return;
    Modify(1);
    StateInputActions.AddItem(action);
    const INT disabled = DisabledInputActions.FindItem(action);
    if (disabled != -1)
        DisabledInputActions.Remove(disabled);
}

// 822f7828
void UUIState::RemoveInputAction(const FInputKeyAction& action)
{
    const INT index = StateInputActions.FindItem(action);
    if (index == -1)
        return;
    Modify(1);
    StateInputActions.Remove(index);
}

// 822f7880
void UUIState::GetUIEvents(TArray<UUIEvent*>& events, UClass* limitClass)
{
    if (StateSequence)
        StateSequence->GetUIEvents(events, limitClass);
}

// 822f78a8
UBOOL UUIState::AddSequenceObject(USequenceObject* object, UBOOL bRecurse)
{
    return object && StateSequence ? StateSequence->AddSequenceObject(object, 0) : 0;
}

// 822f78e0
void UUIState::RemoveSequenceObject(USequenceObject* object)
{
    if (StateSequence)
        StateSequence->RemoveSequenceObject(object);
}

// 822f7908
void UUIState::RemoveSequenceObjects(const TArray<USequenceObject*>& objects)
{
    if (StateSequence)
        StateSequence->USequence::RemoveSequenceObjects(objects);
}

// 822f7920
void UUIState_Active::OnActivate(UUIScreenObject* target, INT playerIndex, UBOOL bPushed)
{
    target->GetScene()->SceneClient->ActiveControl = target;
    Super::OnActivate(target, playerIndex, bPushed);
}

// 822f7978
void UUIState_Active::OnDeactivate(UUIScreenObject* target, INT playerIndex, UBOOL bPopped)
{
    Super::OnDeactivate(target, playerIndex, bPopped);
    if (target->GetScene()->SceneClient->ActiveControl == target)
        target->GetScene()->SceneClient->ActiveControl = nullptr;
}

// 822f79e8: the input keys of this state are not registered here
void UUIState_Focused::OnActivate(UUIScreenObject* target, INT playerIndex, UBOOL bPushed)
{
    if (bPushed == 1)
        target->StateStack.AddItem(this);
    target->ActivateEventByClass(playerIndex, UUIEvent_OnEnterState::StaticClass(), this, 0, TArray<INT>(), nullptr);
    if (GIsGame && bPushed == 1)
        target->EventProvider->PushSequence(StateSequence);
}

// 822f7a90
void UUIState_Focused::OnDeactivate(UUIScreenObject* target, INT playerIndex, UBOOL bPopped)
{
    Super::OnDeactivate(target, playerIndex, bPopped);
    target->DeactivateStateByClass(UUIState_Pressed::StaticClass(), playerIndex);
}

// 822f7ae0
void UUIState_Pressed::OnActivate(UUIScreenObject* target, INT playerIndex, UBOOL bPushed)
{
    target->SetFocus(nullptr, playerIndex);
    Super::OnActivate(target, playerIndex, bPushed);
}

static void LeaveState(UUIScreenObject* target, UClass* stateClass, INT playerIndex)
{
    INT index = -1;
    if (!target)
        return;
    target->HasActiveStateOfClass(stateClass, playerIndex, &index);
    if (index != -1)
        target->DeactivateState(target->StateStack(index), playerIndex);
}

// 822f7b30
void UUIState_Disabled::OnActivate(UUIScreenObject* target, INT playerIndex, UBOOL bPushed)
{
    Super::OnActivate(target, playerIndex, bPushed);
    LeaveState(target, UUIState_Enabled::StaticClass(), playerIndex);
}

// 822f7bc0
void UUIState_Enabled::OnActivate(UUIScreenObject* target, INT playerIndex, UBOOL bPushed)
{
    Super::OnActivate(target, playerIndex, bPushed);
    LeaveState(target, UUIState_Disabled::StaticClass(), playerIndex);
}

// 82269b78
void UUIState::execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<USequenceObject*>, objectsToRemove, TArray<USequenceObject*>());
    P_FINISH;
    RemoveSequenceObjects(*objectsToRemove);
}

// 82269ad0
void UUIState::execRemoveSequenceObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USequenceObject, objectToRemove);
    P_FINISH;
    RemoveSequenceObject(objectToRemove);
}

// 822699c8
void UUIState::execAddSequenceObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USequenceObject, object);
    P_GET_UBOOL_OPTX(bRecurse, 0);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AddSequenceObject(object, bRecurse);
}

// 82269880
void UUIState::execGetUIEvents(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<UUIEvent*>, out_Events, TArray<UUIEvent*>());
    P_GET_OPTX(UClass*, limitClass, nullptr);
    P_FINISH;
    GetUIEvents(*out_Events, limitClass);
}
