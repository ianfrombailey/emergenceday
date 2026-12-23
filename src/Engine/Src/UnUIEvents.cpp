// the events of a widget: the component that makes them from the defaults, and the sequences that hold them.
#include "EngineNames.h"
#include "UnMap.h"
#include "UnUI.h"
#include "UnWorld.h"

// an event a widget already has and what holds it
struct FContainerEvent {
    IUIEventContainer* Container;
    UUIEvent* Event;
};

// 822fbff8
UBOOL UUIComp_Event::PushSequence(UUISequence* sequence) { return sequence ? EventContainer->AddNestedUISequence(sequence) : GIsGame; }

// 822fc020
UBOOL UUIComp_Event::PopSequence(UUISequence* sequence) { return sequence ? EventContainer->RemoveNestedUISequence(sequence) : GIsGame; }

// 822faa38: in the game only the default events that do something are made
UBOOL UUIComp_Event::GetNeededDefaultEvents(TArray<INT>& indices)
{
    indices.Empty();
    if (GIsGame != 1) {
        for (INT i = 0; i < DefaultEvents.Num(); i++)
            indices.AddItem(i);
        return 1;
    }
    if (!Outer)
        return 0;
    UBOOL needed = Outer->IsA(UUIScene::StaticClass());
    for (INT i = 0; i < DefaultEvents.Num(); i++) {
        UUIEvent* const event = DefaultEvents(i).EventTemplate;
        if (!event)
            continue;
        if (!event->HasLinkedOps(0)) {
            struct {
                UBOOL ReturnValue;
            } parms = {};
            event->ProcessEvent(event->FindFunctionChecked(ENGINE_ShouldAlwaysInstance), &parms);
            if (!parms.ReturnValue)
                continue;
        }
        indices.AddItem(i);
        needed = 1;
    }
    return needed;
}

// 822fac28
void UUIComp_Event::InitializeEvents(UBOOL bIsGame)
{
    const UBOOL isGame = GIsGame;
    TArray<INT> indices;
    if (GetNeededDefaultEvents(indices) && !EventContainer)
        CreateEventContainer();
    UUIScreenObject* const owner = static_cast<UUIScreenObject*>(Outer);
    if (!owner || !EventContainer)
        return;

    UpdateContainerParent();
    TMap<UClass*, UUIState*> states;
    owner->GetInstancedStates(states);
    for (INT i = 0; i < owner->InactiveStates.Num(); i++) {
        UUIState* const state = owner->InactiveStates(i);
        if (!state || state->StateSequence)
            continue;
        UBOOL needsSequence = !GIsGame || !states.Find(state->Class);
        for (INT j = 0; j < indices.Num() && !needsSequence; j++)
            needsSequence = DefaultEvents(indices(j)).EventState == state->Class;
        if (needsSequence)
            state->Created();
    }
    InstanceEvents(states, indices);
    if (!isGame)
        return;

    if (!InputProcessor)
        InputProcessor = static_cast<UUIEvent_ProcessInput*>(
            StaticConstructObject(UUIEvent_ProcessInput::StaticClass(), EventContainer, NAME_None, RF_Transient));
    EventContainer->InitializeSequence();
    for (INT i = 0; i < owner->InactiveStates.Num(); i++)
        if (owner->InactiveStates(i) && owner->InactiveStates(i)->StateSequence)
            owner->InactiveStates(i)->StateSequence->InitializeSequence();
}

// 822faf50: the container is inside that of the next widget above that has one
void UUIComp_Event::UpdateContainerParent()
{
    UUISequence* parent = nullptr;
    for (UUIScreenObject* widget = static_cast<UUIScreenObject*>(Outer)->GetParent(); widget; widget = widget->GetParent())
        if (widget->EventProvider && widget->EventProvider->EventContainer) {
            parent = widget->EventProvider->EventContainer;
            break;
        }
    if (EventContainer->ParentSequence == parent)
        return;
    if (EventContainer->ParentSequence)
        CleanupEventContainer();
    EventContainer->ParentSequence = parent;
    if (parent && parent->AddSequenceObject(EventContainer, 0))
        parent->AddNestedUISequence(EventContainer);
}

// 822fbb90
void UUIComp_Event::CleanupEventContainer()
{
    if (!EventContainer || !EventContainer->ParentSequence)
        return;
    USequence* const parent = EventContainer->ParentSequence;
    parent->RemoveSequenceObject(EventContainer);
    for (INT i = 0; i < parent->NestedSequences.Num(); i++)
        if (parent->NestedSequences(i) == EventContainer)
            parent->NestedSequences.Remove(i--);
}

// 823024f0: the events that are of exactly this class
static UBOOL FindEventsOfClass(const TArray<UUIEvent*>& events, const UClass* eventClass, TArray<UUIEvent*>& found)
{
    for (INT i = 0; i < events.Num(); i++)
        if (events(i)->Class == eventClass)
            found.AddItem(events(i));
    return found.Num() > 0;
}

// 822fb050
void UUIComp_Event::InstanceEvents(const TMap<UClass*, UUIState*>& states, const TArray<INT>& indices)
{
    if (DefaultEvents.Num() <= 0)
        return;
    TMap<UClass*, UUIState*>& allStates = const_cast<TMap<UClass*, UUIState*>&>(states);
    TArray<FContainerEvent> existing;
    GetInstancedEvents(allStates, existing);
    for (INT i = 0; i < DefaultEvents.Num(); i++) {
        UUIEvent* const eventTemplate = DefaultEvents(i).EventTemplate;
        IUIEventContainer* container = EventContainer;
        if (DefaultEvents(i).EventState) {
            UUIState* const* const state = allStates.Find(DefaultEvents(i).EventState);
            if (!state || !*state)
                continue;
            container = *state;
        }

        // the newest one is the first
        TArray<UUIEvent*> events;
        for (INT j = existing.Num() - 1; j >= 0; j--)
            if (existing(j).Container == container)
                events.AddItem(existing(j).Event);
        TArray<UUIEvent*> found;
        const UBOOL exists = FindEventsOfClass(events, eventTemplate->Class, found);
        if (eventTemplate->IsA(UUIEvent_ProcessInput::StaticClass())) {
            if (exists) {
                TArray<USequenceObject*> objects;
                for (INT j = 0; j < found.Num(); j++)
                    objects.AddItem(found(j));
                container->RemoveSequenceObjects(objects);
            }
            continue;
        }
        if (!exists) {
            if (indices.FindItem(i) != -1)
                AddEvent(container, CreateDefaultEvent(container, i));
            continue;
        }
        for (INT j = 0; j < found.Num(); j++) {
            if (found(j)->ObjectArchetype != eventTemplate)
                found(j)->SetArchetype(eventTemplate, 1);
            AddEvent(container, found(j));
        }
    }
}

// 822fb460
UUIEvent* UUIComp_Event::CreateDefaultEvent(IUIEventContainer* container, INT index)
{
    if (index < 0 || index >= DefaultEvents.Num())
        return nullptr;
    UUIEvent* const eventTemplate = DefaultEvents(index).EventTemplate;
    UUIEvent* const event = static_cast<UUIEvent*>(StaticConstructObject(eventTemplate->Class, container->GetUObjectInterface(),
        eventTemplate->GetFName(), 0, eventTemplate, GError, INVALID_OBJECT));
    event->OnCreated();
    return event;
}

// a copy of an object that the template of an event links to
template <class T>
static T* InstanceLinkedObject(T* object, UObject* outer)
{
    T* const copy = static_cast<T*>(
        UObject::StaticConstructObject(object->Class, outer, object->GetFName(), 0, object, GError, INVALID_OBJECT));
    copy->OnCreated();
    return copy;
}

// 822fb558: what the op links to is copied from the templates too
void UUIComp_Event::AddEvent(IUIEventContainer* container, USequenceOp* op)
{
    if (!container->AddSequenceObject(op, 0))
        return;
    constexpr QWORD templateFlags = RF_ClassDefaultObject | RF_ArchetypeObject;
    UObject* const outer = container->GetUObjectInterface();
    if (UUIEvent* const event = Cast<UUIEvent>(op))
        event->EventOwner = static_cast<UUIScreenObject*>(Outer);
    for (INT i = 0; i < op->OutputLinks.Num(); i++) {
        TArray<FSeqOpOutputInputLink>& links = op->OutputLinks(i).Links;
        for (INT j = 0; j < links.Num(); j++)
            if (IsTemplate(links(j).LinkedOp, templateFlags)) {
                links(j).LinkedOp = InstanceLinkedObject(links(j).LinkedOp, outer);
                AddEvent(container, links(j).LinkedOp);
            }
    }
    for (INT i = 0; i < op->VariableLinks.Num(); i++) {
        TArray<USequenceVariable*>& variables = op->VariableLinks(i).LinkedVariables;
        for (INT j = 0; j < variables.Num(); j++)
            if (IsTemplate(variables(j), templateFlags))
                variables(j) = InstanceLinkedObject(variables(j), outer);
    }
    for (INT i = 0; i < op->EventLinks.Num(); i++) {
        TArray<USequenceEvent*>& events = op->EventLinks(i).LinkedEvents;
        for (INT j = 0; j < events.Num(); j++)
            if (IsTemplate(events(j), templateFlags)) {
                events(j) = InstanceLinkedObject(events(j), outer);
                AddEvent(container, events(j));
            }
    }
}

static void AddContainerEvents(IUIEventContainer* container, UUISequence* sequence, TArray<FContainerEvent>& events)
{
    TArray<USequenceObject*> objects;
    sequence->FindSeqObjectsByClass(UUIEvent::StaticClass(), objects, 0);
    for (INT i = 0; i < objects.Num(); i++)
        events.AddItem({ container, static_cast<UUIEvent*>(objects(i)) });
}

// 822fb908: a state that a default event wants and the widget has not gets a place in states without an object
void UUIComp_Event::GetInstancedEvents(TMap<UClass*, UUIState*>& states, TArray<FContainerEvent>& events)
{
    for (INT i = 0; i < DefaultEvents.Num(); i++) {
        UClass* const stateClass = DefaultEvents(i).EventState;
        if (!stateClass)
            continue;
        UUIState* const* const found = states.Find(stateClass);
        if (!found) {
            states.Set(stateClass, nullptr);
            continue;
        }
        UUIState* const state = *found;
        if (!state || !state->StateSequence)
            continue;
        UBOOL known = 0;
        for (INT j = 0; j < events.Num() && !known; j++)
            known = events(j).Container == state;
        if (!known)
            AddContainerEvents(state, state->StateSequence, events);
    }
    if (EventContainer)
        AddContainerEvents(EventContainer, EventContainer, events);
}

// 822fbc08
void UUIComp_Event::RegisterInputEvents(UUIState* inputEventOwner, INT playerIndex)
{
    UUIScreenObject* const owner = static_cast<UUIScreenObject*>(Outer);
    if (!inputEventOwner || !owner)
        return;
    UUIScene* const scene = owner->GetScene();
    for (INT i = 0; i < inputEventOwner->StateInputActions.Num(); i++) {
        const FInputKeyAction& action = inputEventOwner->StateInputActions(i);
        if (InputProcessor)
            InputProcessor->ActionMap.AddPair(action.InputKeyName, action);
        scene->SubscribeInputEvent(action.InputKeyName, owner, playerIndex);
    }

    FUIInputAliasClassMap* const* const classMap = GetUIController()->WidgetInputAliasLookupTable.Find(owner->Class);
    if (!classMap)
        return;
    FUIInputAliasStateMap* const* const stateMap = (*classMap)->StateStructLookupTable.Find(inputEventOwner->Class);
    if (!stateMap)
        return;
    const TArray<FUIInputActionAlias>& aliases = (*stateMap)->StateInputAliases;
    for (INT i = 0; i < aliases.Num(); i++)
        if (DisabledEventAliases.FindItem(aliases(i).InputAliasName) == -1)
            for (INT j = 0; j < aliases(i).InputKeyNames.Num(); j++)
                scene->SubscribeInputEvent(aliases(i).InputKeyNames(j), owner, playerIndex);
}

// 822fbe10: a key that another active state still has an action for stays subscribed
void UUIComp_Event::UnregisterInputEvents(UUIState* inputEventOwner, INT playerIndex)
{
    UUIScreenObject* const owner = static_cast<UUIScreenObject*>(Outer);
    if (!inputEventOwner || !owner)
        return;
    UUIScene* const scene = owner->GetScene();
    for (INT i = 0; i < inputEventOwner->StateInputActions.Num(); i++) {
        const FInputKeyAction& action = inputEventOwner->StateInputActions(i);
        if (InputProcessor) {
            InputProcessor->ActionMap.RemovePair(action.InputKeyName, action);
            if (InputProcessor->ActionMap.Find(action.InputKeyName))
                continue;
        }
        scene->UnsubscribeInputEvent(action.InputKeyName, owner, playerIndex);
    }

    FUIInputAliasClassMap* const* const classMap = GetUIController()->WidgetInputAliasLookupTable.Find(owner->Class);
    if (!classMap || !*classMap)
        return;
    const FUIInputAliasMap* const aliases = (*classMap)->StateLookupTable.Find(inputEventOwner->Class);
    if (!aliases)
        return;
    for (INT i = 0; i < aliases->InputAliasLookupTable.Num(); i++)
        scene->UnsubscribeInputEvent(aliases->InputAliasLookupTable.Pairs(i).Key, owner, playerIndex);
}

// 822be788
void UUIDataStore::OnRegister(ULocalPlayer* playerOwner)
{
    ProcessEvent(FindFunctionChecked(ENGINE_Registered), &playerOwner);
}

// 822be7e0
void UUIDataStore::OnUnregister(ULocalPlayer* playerOwner)
{
    ProcessEvent(FindFunctionChecked(ENGINE_Unregistered), &playerOwner);
}

// 82171948
void USequenceObject::OnCreated() { ObjInstanceVersion = ObjClassVersion; }

template <class T>
static UBOOL HasLinks(const TArray<T*>& objects)
{
    for (INT i = 0; i < objects.Num(); i++)
        if (objects(i))
            return 1;
    return 0;
}

// 8234a110
UBOOL USequenceOp::HasLinkedOps(UBOOL bConsiderInputLinks)
{
    for (INT i = 0; i < OutputLinks.Num(); i++)
        for (INT j = 0; j < OutputLinks(i).Links.Num(); j++)
            if (OutputLinks(i).Links(j).LinkedOp)
                return 1;
    for (INT i = 0; i < VariableLinks.Num(); i++)
        if (HasLinks(VariableLinks(i).LinkedVariables))
            return 1;
    for (INT i = 0; i < EventLinks.Num(); i++)
        if (HasLinks(EventLinks(i).LinkedEvents))
            return 1;
    if (bConsiderInputLinks)
        for (INT i = 0; i < InputLinks.Num(); i++)
            if (InputLinks(i).LinkedOp)
                return 1;
    return 0;
}

// 8234dc48
void USequence::RemoveSequenceObjects(const TArray<USequenceObject*>& objects)
{
    for (INT i = 0; i < objects.Num(); i++)
        RemoveSequenceObject(objects(i));
}

// 82337fe0
UUIScreenObject* UUISequence::GetOwner()
{
    UUIScreenObject* owner = nullptr;
    for (UObject* outer = Outer; outer && !owner; outer = outer->Outer)
        owner = Cast<UUIScreenObject>(outer);
    return owner;
}

// 82337cd0
void UUISequence::InitializeSequence()
{
    Super::InitializeSequence();
    UIEvents.Empty();
    TArray<USequenceObject*> objects;
    FindSeqObjectsByClass(UUIEvent::StaticClass(), objects, 0);
    for (INT i = 0; i < objects.Num(); i++)
        UIEvents.AddItem(static_cast<UUIEvent*>(objects(i)));
}

// 82338170
UBOOL UUISequence::AddSequenceObject(USequenceObject* object, UBOOL bRecurse)
{
    const UBOOL added = Super::AddSequenceObject(object, bRecurse);
    if (added == 1)
        if (UUIEvent* const event = Cast<UUIEvent>(object))
            UIEvents.AddUniqueItem(event);
    return added;
}

// 823382b8
void UUISequence::RemoveSequenceObject(USequenceObject* object)
{
    Super::RemoveSequenceObject(object);
    UUIEvent* const event = Cast<UUIEvent>(object);
    if (!event)
        return;
    for (INT i = 0; i < UIEvents.Num(); i++)
        if (UIEvents(i) == event)
            UIEvents.Remove(i--);
}

// 82338360
void UUISequence::RemoveSequenceObjects(const TArray<USequenceObject*>& objects) { USequence::RemoveSequenceObjects(objects); }

// 82337e68
UBOOL UUISequence::AddNestedUISequence(UUISequence* sequence)
{
    if (!sequence)
        return 0;
    if (NestedSequences.FindItem(sequence) != -1)
        return 1;
    Modify(1);
    if (!AddSequenceObject(sequence, 0))
        return 0;
    NestedSequences.AddItem(sequence);
    return 1;
}

// 82337f30
UBOOL UUISequence::RemoveNestedUISequence(UUISequence* sequence)
{
    if (!sequence)
        return 0;
    const INT index = NestedSequences.FindItem(sequence);
    if (index == -1)
        return 0;
    Modify(1);
    NestedSequences.Remove(index);
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        if (SequenceObjects(i) == sequence)
            SequenceObjects.Remove(i--);
    return 1;
}

// 82338368
UBOOL UUISequence::IsStandaloneSequenceOp(USequenceObject* object) { return object && object->IsStandalone(); }

constexpr QWORD RF_NotForClientOrServer = RF_NotForClient | RF_NotForServer;
constexpr QWORD SequenceLoadFlags = RF_Marked | RF_LoadForClient | RF_LoadForServer | RF_NotForClientOrServer;

// 823386d8: whether something that starts by itself leads to the object. an object that was looked at has its mark.
UBOOL UUISequence::IsUsedByStandaloneOp(USequenceObject* object)
{
    if (!object)
        return 0;
    if (object->HasAnyFlags(RF_Marked))
        return (object->ObjectFlags & RF_NotForClientOrServer) != RF_NotForClientOrServer;
    if (IsStandaloneSequenceOp(object))
        return 1;
    object->ObjectFlags |= RF_Marked;
    TArray<USequenceObject*> referencers;
    if (!ReferencesSequenceObject(object, &referencers))
        return 0;
    for (INT i = 0; i < referencers.Num(); i++)
        if (IsUsedByStandaloneOp(referencers(i)))
            return 1;
    return 0;
}

// 823383b0: what no event leads to is left out of the cooked game. 1 when the sequence is needed.
UBOOL UUISequence::CalculateSequenceLoadFlags()
{
    UBOOL needed = 0, stateNeeded = 0;
    ObjectFlags &= ~SequenceLoadFlags;
    for (INT i = SequenceObjects.Num() - 1; i >= 0; i--)
        if (SequenceObjects(i))
            SequenceObjects(i)->ObjectFlags &= ~SequenceLoadFlags;

    for (INT i = SequenceObjects.Num() - 1; i >= 0; i--) {
        USequenceObject* const object = SequenceObjects(i);
        if (!object) {
            SequenceObjects.Remove(i);
            continue;
        }
        if (object->HasAnyFlags(RF_Marked))
            continue;
        if (!IsStandaloneSequenceOp(object)) {
            if (!IsUsedByStandaloneOp(object))
                object->ObjectFlags |= RF_NotForClientOrServer;
            continue;
        }
        object->ObjectFlags |= RF_Marked;
        if (USequenceEvent* const event = Cast<USequenceEvent>(object)) {
            if (event->HasLinkedOps(0))
                needed = 1;
            else
                event->ObjectFlags |= RF_NotForClientOrServer;
        } else if (UUISequence* const sequence = Cast<UUISequence>(object)) {
            if (sequence->CalculateSequenceLoadFlags() && !stateNeeded)
                stateNeeded = sequence->IsA(UUIStateSequence::StaticClass());
        } else
            needed = 1;
    }
    ObjectFlags |= RF_Marked;

    UUIScreenObject* const owner = GetOwner();
    if (owner->EventProvider->EventContainer == this) {
        for (INT i = 0; i < owner->InactiveStates.Num(); i++) {
            UUIStateSequence* const sequence = owner->InactiveStates(i) ? owner->InactiveStates(i)->StateSequence : nullptr;
            if (sequence && SequenceObjects.FindItem(sequence) == -1 && sequence->CalculateSequenceLoadFlags())
                stateNeeded = 1;
        }
        needed = needed || stateNeeded || Cast<UUIScene>(owner);
    }
    if (!needed)
        ObjectFlags |= RF_NotForClientOrServer;
    return needed;
}

// 82338200
void UUISequence::execAddSequenceObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USequenceObject, object);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AddSequenceObject(object, 0);
}

// 82338820
UUIState* UUIStateSequence::GetOwnerState()
{
    UUIState* state = nullptr;
    for (UObject* outer = Outer; outer && !state; outer = outer->Outer)
        state = Cast<UUIState>(outer);
    return state;
}

// 82338968: the sequence of the widget runs what is in here
UBOOL UUIStateSequence::QueueSequenceOp(USequenceOp* op, UBOOL bPushTop)
{
    return ParentSequence ? ParentSequence->QueueSequenceOp(op, bPushTop) : Super::QueueSequenceOp(op, bPushTop);
}

// 823388b0
UBOOL UUIStateSequence::IsStateInputAction(UUIAction* action)
{
    if (!action)
        return 0;
    const UUIState* const state = GetOwnerState();
    if (!state)
        return 0;
    for (INT i = 0; i < state->StateInputActions.Num(); i++)
        if (state->StateInputActions(i).ActionsToExecute.FindItem(action) != -1)
            return 1;
    return 0;
}

// 82338990
UBOOL UUIStateSequence::IsStandaloneSequenceOp(USequenceObject* object)
{
    return Super::IsStandaloneSequenceOp(object) || IsStateInputAction(Cast<UUIAction>(object));
}

// 82338a08
UBOOL UUIStateSequence::ReferencesSequenceObject(USequenceObject* object, TArray<USequenceObject*>* referencers)
{
    UBOOL referenced = Super::ReferencesSequenceObject(object, referencers);
    if (referenced && !referencers)
        return referenced;
    UUIAction* const action = Cast<UUIAction>(object);
    if (action && IsStateInputAction(action)) {
        if (referencers)
            referencers->AddUniqueItem(this);
        referenced = 1;
    }
    return referenced;
}
