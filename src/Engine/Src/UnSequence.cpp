// kismet sequences: their objects and links, and running the ops that are active.
#include "UnClient.h"
#include "UnNavigation.h"
#include "UnNetwork.h"
#include "UnOutputDevices.h"
#include "UnUI.h"

// 82347de0
UBOOL USequenceObject::IsPendingKill() const { return HasAnyFlags(RF_PendingKill) || (ParentSequence && ParentSequence->IsPendingKill()); }

// 8234aa68
void USequenceObject::PostEditChange(UProperty* property)
{
    Super::PostEditChange(property);
    MarkPackageDirty();
}

// 8235bd08
void USequenceOp::PostEditChange(UProperty* property)
{
    UpdateDynamicLinks();
    Super::PostEditChange(property);
}

// 823489d0: takes out links to nothing, and gives links without a property the one the class has now
void USequenceOp::CheckForErrors()
{
    const USequenceOp* const defaults = static_cast<USequenceOp*>(Class->GetDefaultObject());
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        FSeqVarLink& link = VariableLinks(i);
        for (INT j = 0; j < link.LinkedVariables.Num(); j++)
            if (!link.LinkedVariables(j)) {
                Modify(0);
                link.LinkedVariables.Remove(j--);
            }
        if (link.PropertyName == NAME_None && i < defaults->VariableLinks.Num()
            && !appStricmp(*link.LinkDesc, *defaults->VariableLinks(i).LinkDesc)) {
            Modify(0);
            link.PropertyName = defaults->VariableLinks(i).PropertyName;
        }
    }
    for (INT i = 0; i < OutputLinks.Num(); i++)
        for (INT j = 0; j < OutputLinks(i).Links.Num(); j++)
            if (!OutputLinks(i).Links(j).LinkedOp) {
                Modify(0);
                OutputLinks(i).Links.Remove(j--);
            }
}

// 8234a500
void USequenceOp::DeActivated()
{
    if (!bAutoActivateOutputLinks)
        return;
    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (!OutputLinks(i).bDisabled)
            OutputLinks(i).bHasImpulse = 1;
}

// 8234a560: the first variable of each link gives its value to the member
void USequenceOp::PublishLinkedVariableValues()
{
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        FSeqVarLink& link = VariableLinks(i);
        if (link.PropertyName == NAME_None || !link.LinkedVariables.Num())
            continue;
        if (!link.CachedProperty)
            link.CachedProperty = Class->FindField<UProperty, CLASS_IsAUProperty>(link.PropertyName);
        if (!link.CachedProperty)
            continue;
        for (INT j = 0; j < link.LinkedVariables.Num(); j++)
            if (USequenceVariable* const variable = link.LinkedVariables(j)) {
                variable->PublishValue(this, link.CachedProperty, link);
                break;
            }
    }
}

// 8234a2b8
void USequenceOp::GetLinkedObjects(TArray<USequenceObject*>& out_Objects, UClass* objectType, UBOOL bRecurse)
{
    for (INT i = 0; i < OutputLinks.Num(); i++)
        for (INT j = 0; j < OutputLinks(i).Links.Num(); j++)
            if (USequenceOp* const op = OutputLinks(i).Links(j).LinkedOp) {
                if (!objectType || op->IsA(objectType))
                    out_Objects.AddUniqueItem(op);
                if (bRecurse)
                    op->GetLinkedObjects(out_Objects, objectType, bRecurse);
            }
    for (INT i = 0; i < VariableLinks.Num(); i++)
        for (INT j = 0; j < VariableLinks(i).LinkedVariables.Num(); j++) {
            USequenceVariable* const variable = VariableLinks(i).LinkedVariables(j);
            if (variable && (!objectType || variable->IsA(objectType)))
                out_Objects.AddUniqueItem(variable);
        }
    for (INT i = 0; i < EventLinks.Num(); i++)
        for (INT j = 0; j < EventLinks(i).LinkedEvents.Num(); j++)
            if (USequenceEvent* const event = EventLinks(i).LinkedEvents(j)) {
                if (!objectType || event->IsA(objectType))
                    out_Objects.AddUniqueItem(event);
                if (bRecurse)
                    event->GetLinkedObjects(out_Objects, objectType, bRecurse);
            }
}

// 8235bbd0: where the editor draws the end of a link: 0 inputs, 1 outputs, 2 variables, 3 events
FIntPoint USequenceOp::GetConnectionLocation(INT type, INT index)
{
    if (index < 0)
        return {0, 0};
    if (type == 0 && index < InputLinks.Num())
        return {ObjPosX - 10, InputLinks(index).DrawY};
    if (type == 1 && index < OutputLinks.Num())
        return {ObjPosX + DrawWidth + 10, OutputLinks(index).DrawY};
    if (type == 2 && index < VariableLinks.Num())
        return {VariableLinks(index).DrawX, ObjPosY + DrawHeight + 10};
    if (type == 3 && index < EventLinks.Num())
        return {EventLinks(index).DrawX, ObjPosY + DrawHeight + 10};
    return {0, 0};
}

// 8234def0
void USequenceEvent::DebugActivateEvent(AActor* originator, AActor* instigator, const TArray<INT>* outputs)
{
    ActivateEvent(originator, instigator, outputs, 0);
}

// 8234aaa0
UBOOL USequenceEvent::RegisterEvent()
{
    if (Originator && !Originator->IsPendingKill())
        Originator->GeneratedEvents.AddUniqueItem(this);
    ProcessEvent(FindFunctionChecked(ENGINE_RegisterEvent), nullptr);
    bRegistered = 1;
    return bRegistered;
}

// 8234e3e0
void USequenceEvent::execCheckActivate(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, originator);
    P_GET_OBJECT(AActor, instigator);
    P_GET_UBOOL_OPTX(bTest, 0);
    P_GET_OPTX_POINTER(TArray<INT>, activateIndices);
    P_FINISH;
    *static_cast<UBOOL*>(Result) =
        CheckActivate(originator, instigator, bTest, activateIndices && activateIndices->Num() > 0 ? activateIndices : nullptr);
}

// 823551e8
UBOOL USeqEvent_SequenceActivated::CheckActivateSimple()
{
    if (!bEnabled)
        return 0;
    if (bClientSideOnly ? !GEngine->Client : GWorld->NetDriver && GWorld->NetDriver->ServerConnection)
        return 0;
    if (MaxTriggerCount && TriggerCount >= MaxTriggerCount)
        return 0;
    ActivateEvent(nullptr, nullptr);
    return 1;
}

// 82347b00: the events of the actor have its name
void AActor::PostRename()
{
    if (!GWorld || (GWorld->PersistentLevel->Actors.Num() && GWorld->GetWorldInfo()->bBegunPlay))
        return;
    const TArray<USequence*>& sequences = GWorld->CurrentLevel->GameSequences;
    if (!sequences.Num() || !sequences(0))
        return;
    TArray<USequenceObject*> events;
    sequences(0)->FindSeqObjectsByClass(USequenceEvent::StaticClass(), events, 1);
    for (INT i = 0; i < events.Num(); i++) {
        USequenceEvent* const event = static_cast<USequenceEvent*>(events(i));
        if (event->Originator == this)
            event->ObjName = Printf(TEXT("%s %s"), *GetName(), *static_cast<USequenceEvent*>(event->Class->GetDefaultObject())->ObjName);
    }
}

// 8234b448
void USequence::FinishDestroy()
{
    if (FOutputDevice* const log = static_cast<FOutputDevice*>(LogFile)) {
        log->TearDown();
        delete log;
    }
    Super::FinishDestroy();
}

// 8234b4c8: what is not in a sequence any more goes with everything that is in it
void USequence::CheckForErrors()
{
    const UBOOL lost = HasAnyFlags(RF_PendingKill) || (ParentSequence && ParentSequence->SequenceObjects.FindItem(this) == -1);
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        USequenceObject* const object = SequenceObjects(i);
        if (!object || object->HasAnyFlags(RF_PendingKill)) {
            SequenceObjects.Remove(i--);
            continue;
        }
        object->ParentSequence = lost ? nullptr : this;
        if (lost)
            object->ObjectFlags |= RF_PendingKill;
        object->CheckForErrors();
    }
    if (Outer == GWorld)
        Rename(nullptr, GWorld->CurrentLevel);
}

// 82335028
void USequence::OnExport()
{
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        SequenceObjects(i)->OnExport();
    for (INT i = 0; i < OutputLinks.Num(); i++)
        OutputLinks(i).Links.Empty();
    for (INT i = 0; i < VariableLinks.Num(); i++)
        VariableLinks(i).LinkedVariables.Empty();
    for (INT i = 0; i < EventLinks.Num(); i++)
        EventLinks(i).LinkedEvents.Empty();
}

// 82335010
void USequence::OnCreated()
{
    Super::OnCreated();
    UpdateConnectors();
}

// 8234a7a0: the variables that the sequence around has at the link of the external variable
static void AddExternalVariables(FSeqVarLink& link, const USequenceVariable* external)
{
    if (!external || !external->ParentSequence)
        return;
    const TArray<FSeqVarLink>& outer = external->ParentSequence->VariableLinks;
    for (INT i = 0; i < outer.Num(); i++) {
        if (!(outer(i).LinkVar == external->GetFName()))
            continue;
        for (INT j = 0; j < outer(i).LinkedVariables.Num(); j++) {
            USequenceVariable* const variable = outer(i).LinkedVariables(j);
            if (!variable)
                continue;
            if (variable->IsA(USeqVar_External::StaticClass()))
                AddExternalVariables(link, variable);
            else
                link.LinkedVariables.AddUniqueItem(variable);
        }
    }
}

// 8234a8f8: the variable with the name, from the nearest sequence around that has one
static void AddNamedVariable(FSeqVarLink& link, const USeqVar_Named* named)
{
    if (!named || !named->ExpectedType || named->FindVarName == NAME_None)
        return;
    for (const USequence* sequence = named->ParentSequence; sequence; sequence = sequence->ParentSequence)
        for (INT i = 0; i < sequence->SequenceObjects.Num(); i++) {
            USequenceVariable* const variable = Cast<USequenceVariable>(sequence->SequenceObjects(i));
            if (variable && variable->VarName == named->FindVarName) {
                link.LinkedVariables.AddUniqueItem(variable);
                return;
            }
        }
}

static UBOOL HasVariable(const FSeqVarLink& link)
{
    for (INT i = 0; i < link.LinkedVariables.Num(); i++)
        if (link.LinkedVariables(i))
            return 1;
    return 0;
}

// 8234ad40: registers the events, and links the ops to the real variables behind external and named ones
void USequence::InitializeSequence()
{
    CreateLogFile();
    NestedSequences.Empty();
    TArray<USequenceVariable*> stands;
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        USequenceObject* const object = SequenceObjects(i);
        if (object->IsA(USequenceEvent::StaticClass())) {
            USequenceEvent* const event = static_cast<USequenceEvent*>(object);
            if (!event->RegisterEvent())
                UnregisteredEvents.AddItem(event);
        } else if (object->IsA(USeqVar_External::StaticClass()) || object->IsA(USeqVar_Named::StaticClass()))
            stands.AddItem(static_cast<USequenceVariable*>(object));
        else if (object->IsA(USequence::StaticClass()))
            NestedSequences.AddItem(static_cast<USequence*>(object));

        if (USequenceOp* const op = Cast<USequenceOp>(object))
            for (INT j = 0; j < op->VariableLinks.Num(); j++)
                if (!HasVariable(op->VariableLinks(j)))
                    op->VariableLinks.Remove(j--);
    }
    if (!stands.Num())
        return;

    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        USequenceOp* const op = Cast<USequenceOp>(SequenceObjects(i));
        if (!op)
            continue;
        for (INT j = 0; j < stands.Num(); j++)
            for (INT k = 0; k < op->VariableLinks.Num(); k++) {
                FSeqVarLink& link = op->VariableLinks(k);
                const INT index = link.LinkedVariables.FindItem(stands(j));
                if (index == -1)
                    continue;
                link.LinkedVariables.Remove(index);
                if (stands(j)->IsA(USeqVar_External::StaticClass()))
                    AddExternalVariables(link, stands(j));
                else
                    AddNamedVariable(link, static_cast<USeqVar_Named*>(stands(j)));
            }
    }
}

// 8234b140
void USequence::BeginPlay()
{
    InitializeSequence();
    for (INT i = 0; i < NestedSequences.Num(); i++)
        NestedSequences(i)->BeginPlay();
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        // the sequence of a level starts by itself
        if (Outer->IsA(ULevel::StaticClass()))
            if (USeqEvent_SequenceActivated* const event = Cast<USeqEvent_SequenceActivated>(SequenceObjects(i)))
                event->CheckActivateSimple();
        USequenceObject* const object = SequenceObjects(i);
        if (object && object->IsA(USeqEvent_LevelLoaded::StaticClass()))
            static_cast<USequenceEvent*>(object)->CheckActivate(GWorld->GetWorldInfo(), nullptr);
    }
}

// 8234b2a0
void USequence::NotifyMatchStarted(UBOOL bShouldActivateLevelStartupEvents, UBOOL bShouldActivateLevelBeginningEvents, UBOOL bShouldActivateLevelLoadedEvents)
{
    if (bShouldActivateLevelLoadedEvents)
        BeginPlay();
    for (INT i = 0; i < NestedSequences.Num(); i++)
        NestedSequences(i)->NotifyMatchStarted(bShouldActivateLevelStartupEvents, bShouldActivateLevelBeginningEvents, 0);
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        USequenceObject* const object = SequenceObjects(i);
        if (!object)
            continue;
        if (bShouldActivateLevelStartupEvents && object->IsA(USeqEvent_LevelStartup::StaticClass()))
            static_cast<USequenceEvent*>(object)->CheckActivate(GWorld->GetWorldInfo(), nullptr);
        if (bShouldActivateLevelBeginningEvents && object->IsA(USeqEvent_LevelBeginning::StaticClass()))
            static_cast<USequenceEvent*>(object)->CheckActivate(GWorld->GetWorldInfo(), nullptr);
    }
}

// 8234b640: runs the ops from the end of the list, what they start comes next. 1 when none is left.
UBOOL USequence::ExecuteActiveOps(FLOAT deltaTime)
{
    for (INT i = 0; i < DelayedActivatedOps.Num(); i++) {
        FActivateOp& delayed = DelayedActivatedOps(i);
        delayed.RemainingDelay -= deltaTime;
        if (delayed.RemainingDelay <= 0.f) {
            FSeqOpInputLink& input = delayed.Op->InputLinks(delayed.InputIdx);
            if (!input.bDisabled) {
                input.bHasImpulse = 1;
                QueueSequenceOp(delayed.Op, 0);
            }
            DelayedActivatedOps.Remove(i--);
        }
    }

    constexpr INT maxSteps = 1000;
    TArray<USequenceOp*> latentOps;
    TArray<FActivateOp> started;
    for (INT steps = 1; ActiveSequenceOps.Num() > 0 && steps < maxSteps; steps++) {
        USequenceOp* const op = ActiveSequenceOps(ActiveSequenceOps.Num() - 1);
        ActiveSequenceOps.Remove(ActiveSequenceOps.Num() - 1);
        if (!op)
            continue;

        op->PublishLinkedVariableValues();
        if (!op->bActive) {
            op->bActive = 1;
            op->ActivateCount++;
            op->Activated();
            op->ProcessEvent(op->FindFunctionChecked(ENGINE_Activated), nullptr);
        }
        if (op->bActive) {
            const UBOOL done = op->UpdateOp(deltaTime);
            op->bActive = !done;
            if (done) {
                op->DeActivated();
                op->ProcessEvent(op->FindFunctionChecked(ENGINE_Deactivated), nullptr);
                op->PopulateLinkedVariableValues();
            } else if (op->bLatentExecution)
                latentOps.AddUniqueItem(op);

            if (done || op->bLatentExecution)
                for (INT i = 0; i < op->OutputLinks.Num(); i++) {
                    const FSeqOpOutputLink& output = op->OutputLinks(i);
                    if (!output.bHasImpulse)
                        continue;
                    for (INT j = 0; j < output.Links.Num(); j++) {
                        const FSeqOpOutputInputLink& link = output.Links(j);
                        if (!link.LinkedOp)
                            continue;
                        if (!(output.ActivateDelay > 0.f)) {
                            started.AddItem({nullptr, link.LinkedOp, link.InputLinkIdx, 0.f});
                            continue;
                        }
                        // a second start before the delay is over begins it again
                        INT index = 0;
                        while (index < DelayedActivatedOps.Num()
                               && !(DelayedActivatedOps(index).Op == link.LinkedOp && DelayedActivatedOps(index).InputIdx == link.InputLinkIdx))
                            index++;
                        if (index == DelayedActivatedOps.Num())
                            DelayedActivatedOps.AddItem({nullptr, link.LinkedOp, link.InputLinkIdx, 0.f});
                        DelayedActivatedOps(index).ActivatorOp = op;
                        DelayedActivatedOps(index).RemainingDelay = output.ActivateDelay;
                    }
                }
        }

        for (INT i = 0; i < op->InputLinks.Num(); i++)
            op->InputLinks(i).bHasImpulse = 0;
        for (INT i = 0; i < op->OutputLinks.Num(); i++)
            op->OutputLinks(i).bHasImpulse = 0;

        while (started.Num() > 0) {
            const FActivateOp next = started(started.Num() - 1);
            FSeqOpInputLink& input = next.Op->InputLinks(next.InputIdx);
            if (!input.bDisabled) {
                input.bHasImpulse = 1;
                next.Op->OnReceivedImpulse(op);
                QueueSequenceOp(next.Op, 1);
                if (GEngine->bOnScreenKismetWarnings && next.Op->bOutputObjCommentToScreen)
                    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
                        if (APlayerController* const player = Cast<APlayerController>(controller))
                            player->eventClientMessage(next.Op->ObjComment);
            }
            started.Remove(started.Num() - 1);
        }
    }

    while (latentOps.Num() > 0) {
        USequenceOp* const op = latentOps(latentOps.Num() - 1);
        latentOps.Remove(latentOps.Num() - 1);
        if (op && op->bActive)
            QueueSequenceOp(op, 1);
    }
    return ActiveSequenceOps.Num() == 0;
}

// 8234bf00
UBOOL USequence::UpdateOp(FLOAT deltaTime)
{
    for (INT i = 0; i < UnregisteredEvents.Num(); i++)
        if (UnregisteredEvents(i)->RegisterEvent())
            UnregisteredEvents.Remove(i--);
    if (!IsEnabled())
        return 0;
    ExecuteActiveOps(deltaTime);
    for (INT i = 0; i < NestedSequences.Num(); i++) {
        if (NestedSequences(i))
            NestedSequences(i)->UpdateOp(deltaTime);
        else
            NestedSequences.Remove(i--);
    }
    return 0;
}

// 8234ccc0: an input of the sequence starts the event it stands for
void USequence::Activated()
{
    InitializeLinkedVariableValues();
    TArray<USeqEvent_SequenceActivated*> events;
    UBOOL collected = 0;
    for (INT i = 0; i < InputLinks.Num(); i++) {
        if (!InputLinks(i).bHasImpulse)
            continue;
        if (!collected) {
            collected = 1;
            for (INT j = 0; j < SequenceObjects.Num(); j++)
                if (USeqEvent_SequenceActivated* const event = Cast<USeqEvent_SequenceActivated>(SequenceObjects(j)))
                    events.AddUniqueItem(event);
        }
        for (INT j = 0; j < events.Num(); j++)
            if (events(j) == InputLinks(i).LinkedOp)
                events(j)->CheckActivateSimple();
    }
    bActive = 0;
}

template <class T>
static INT FindConnector(const TArray<T>& links, const USequenceOp* op, const FString& label)
{
    for (INT i = 0; i < links.Num(); i++)
        if (links(i).LinkedOp == op || (!links(i).LinkedOp && !appStricmp(*links(i).LinkDesc, *label)))
            return i;
    return -1;
}

template <class T>
static void UpdateConnector(TArray<T>& links, USequenceOp* op, const FString& label, TArray<FName>& names)
{
    INT index = FindConnector(links, op, label);
    if (index == -1)
        index = links.AddZeroed();
    links(index).LinkDesc = label;
    links(index).LinkedOp = op;
    names.AddItem(op->GetFName());
}

// 8234c048: the links of the sequence follow the events, finish actions and external variables in it
void USequence::UpdateConnectors()
{
    TArray<FName> outputNames, inputNames, variableNames;
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        USequenceObject* const object = SequenceObjects(i);
        if (object->IsA(USeqAct_FinishSequence::StaticClass())) {
            USeqAct_FinishSequence* const finish = static_cast<USeqAct_FinishSequence*>(object);
            UpdateConnector(OutputLinks, finish, finish->OutputLabel, outputNames);
        } else if (object->IsA(USeqEvent_SequenceActivated::StaticClass())) {
            USeqEvent_SequenceActivated* const start = static_cast<USeqEvent_SequenceActivated*>(object);
            UpdateConnector(InputLinks, start, start->InputLabel, inputNames);
        } else if (object->IsA(USeqVar_External::StaticClass())) {
            const USeqVar_External* const external = static_cast<USeqVar_External*>(object);
            INT index = 0;
            while (index < VariableLinks.Num() && !(VariableLinks(index).LinkVar == external->GetFName()))
                index++;
            if (index == VariableLinks.Num()) {
                VariableLinks.AddZeroed();
                VariableLinks(index).LinkVar = external->GetFName();
                VariableLinks(index).MinVars = 0;
                VariableLinks(index).MaxVars = 255;
            }
            VariableLinks(index).LinkDesc = external->VariableLabel;
            VariableLinks(index).ExpectedType = external->ExpectedType;
            variableNames.AddItem(external->GetFName());
        }
    }

    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (!OutputLinks(i).LinkedOp || outputNames.FindItem(OutputLinks(i).LinkedOp->GetFName()) == -1)
            OutputLinks.Remove(i--);

    // the links to the inputs behind a removed one move down
    const USequence* const parent = Cast<USequence>(Outer);
    for (INT i = 0; i < InputLinks.Num(); i++) {
        if (InputLinks(i).LinkedOp && inputNames.FindItem(InputLinks(i).LinkedOp->GetFName()) != -1)
            continue;
        InputLinks.Remove(i);
        for (INT j = 0; parent && j < parent->SequenceObjects.Num(); j++) {
            USequenceOp* const op = Cast<USequenceOp>(parent->SequenceObjects(j));
            for (INT k = 0; op && k < op->OutputLinks.Num(); k++) {
                TArray<FSeqOpOutputInputLink>& links = op->OutputLinks(k).Links;
                for (INT l = 0; l < links.Num(); l++) {
                    if (links(l).LinkedOp != this)
                        continue;
                    if (links(l).InputLinkIdx == i)
                        links.Remove(l--);
                    else if (links(l).InputLinkIdx > i)
                        links(l).InputLinkIdx--;
                }
            }
        }
        i--;
    }

    for (INT i = 0; i < VariableLinks.Num(); i++)
        if (variableNames.FindItem(VariableLinks(i).LinkVar) == -1)
            VariableLinks.Remove(i--);
}

// 8234cee8: the game keeps a list of the nested sequences, the editor looks for them
void USequence::FindSeqObjectsByClass(UClass* c, TArray<USequenceObject*>& objects, UBOOL bRecurse) const
{
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        if (SequenceObjects(i) && SequenceObjects(i)->IsA(c))
            objects.AddItem(SequenceObjects(i));
    if (!bRecurse)
        return;
    if (GIsGame) {
        for (INT i = 0; i < NestedSequences.Num(); i++)
            if (NestedSequences(i))
                NestedSequences(i)->FindSeqObjectsByClass(c, objects, bRecurse);
        return;
    }
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        if (const USequence* const sequence = Cast<USequence>(SequenceObjects(i)))
            sequence->FindSeqObjectsByClass(c, objects, bRecurse);
}

// 8234dd80
void USequence::execFindSeqObjectsByClass(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, desiredClass);
    P_GET_UBOOL(bRecursive);
    P_GET_REF(TArray<USequenceObject*>, outputObjects, TArray<USequenceObject*>());
    P_FINISH;
    FindSeqObjectsByClass(desiredClass, *outputObjects, bRecursive);
}

// 8234d088: the variables with the name, or the ones that look for it
void USequence::FindNamedVariables(FName name, UBOOL bFindUses, TArray<USequenceVariable*>& variables, UBOOL bRecurse) const
{
    if (name == NAME_None)
        return;
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        if (bFindUses) {
            USeqVar_Named* const named = Cast<USeqVar_Named>(SequenceObjects(i));
            if (named && named->FindVarName == name)
                variables.AddUniqueItem(named);
        } else {
            USequenceVariable* const variable = Cast<USequenceVariable>(SequenceObjects(i));
            if (variable && variable->VarName == name)
                variables.AddUniqueItem(variable);
        }
        if (bRecurse)
            if (const USequence* const sequence = Cast<USequence>(SequenceObjects(i)))
                sequence->FindNamedVariables(name, bFindUses, variables, 1);
    }
}

static UBOOL LinksToOp(const FSeqOpOutputLink& output, const USequenceOp* op)
{
    for (INT i = 0; i < output.Links.Num(); i++)
        if (output.Links(i).LinkedOp == op)
            return 1;
    return 0;
}

// 8234d490
void USequence::FindLinksToSeqOp(USequenceOp* op, TArray<FSeqOpOutputLink*>& links)
{
    if (!op)
        return;
    for (INT i = 0; i < SequenceObjects.Num(); i++)
        if (USequenceOp* const other = Cast<USequenceOp>(SequenceObjects(i)))
            for (INT j = 0; j < other->OutputLinks.Num(); j++)
                if (LinksToOp(other->OutputLinks(j), op))
                    links.AddItem(&other->OutputLinks(j));
}

static UBOOL ReferencesObject(const USequenceOp* op, const USequenceObject* object, const USequenceOp* objectOp)
{
    if (objectOp) {
        for (INT i = 0; i < op->OutputLinks.Num(); i++)
            if (LinksToOp(op->OutputLinks(i), objectOp))
                return 1;
        return 0;
    }
    for (INT i = 0; i < op->VariableLinks.Num(); i++)
        for (INT j = 0; j < op->VariableLinks(i).LinkedVariables.Num(); j++)
            if (op->VariableLinks(i).LinkedVariables(j) == object)
                return 1;
    return 0;
}

// 8234d198: an event counts as an op here, links to it as an event are not looked at
UBOOL USequence::ReferencesSequenceObject(USequenceObject* object, TArray<USequenceObject*>* referencers)
{
    const USequenceOp* const objectOp = Cast<USequenceOp>(object);
    if (!objectOp && !Cast<USequenceVariable>(object))
        return 0;
    UBOOL referenced = 0;
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        USequenceOp* const op = SequenceObjects(i) != object ? Cast<USequenceOp>(SequenceObjects(i)) : nullptr;
        if (!op || !ReferencesObject(op, object, objectOp))
            continue;
        referenced = 1;
        if (!referencers)
            break;
        referencers->AddUniqueItem(op);
    }
    return referenced;
}

// 8234d640
UBOOL USequence::AddSequenceObject(USequenceObject* object, UBOOL bRecurse)
{
    if (!object)
        return 0;
    object->Modify(0);
    if (SequenceObjects.FindItem(object) == -1) {
        Modify(!object->HasAnyFlags(RF_Transient));
        SequenceObjects.AddItem(object);
        if (bRecurse)
            if (USequenceOp* const op = Cast<USequenceOp>(object)) {
                TArray<USequenceObject*> linked;
                op->GetLinkedObjects(linked, nullptr, 1);
                for (INT i = 0; i < linked.Num(); i++)
                    AddSequenceObject(linked(i), 0);
            }
    }
    object->ParentSequence = this;
    return 1;
}

// 8234d7a0: takes the links to it out of the other objects too
void USequence::RemoveSequenceObject(USequenceObject* object)
{
    const INT index = SequenceObjects.FindItem(object);
    if (index == -1 || !object->bDeletable)
        return;
    Modify(1);
    SequenceObjects.Remove(index);
    object->Modify(1);
    if (object->ParentSequence == this)
        object->ParentSequence = nullptr;

    if (USequenceOp* const op = Cast<USequenceOp>(object)) {
        for (INT i = 0; i < SequenceObjects.Num(); i++) {
            USequenceOp* const other = Cast<USequenceOp>(SequenceObjects(i));
            if (!other || other == op)
                continue;
            for (INT j = 0; j < other->OutputLinks.Num(); j++)
                for (INT k = 0; k < other->OutputLinks(j).Links.Num(); k++)
                    if (other->OutputLinks(j).Links(k).LinkedOp == op) {
                        other->Modify(1);
                        other->OutputLinks(j).Links.Remove(k--);
                    }
        }
        op->InputLinks.Empty();
        op->OutputLinks.Empty();
        op->VariableLinks.Empty();
        for (INT i = 0; i < ActiveSequenceOps.Num(); i++)
            if (ActiveSequenceOps(i) == op)
                ActiveSequenceOps.Remove(i--);
        return;
    }

    if (const USequenceVariable* const variable = Cast<USequenceVariable>(object))
        for (INT i = 0; i < SequenceObjects.Num(); i++) {
            USequenceOp* const op = Cast<USequenceOp>(SequenceObjects(i));
            for (INT j = 0; op && j < op->VariableLinks.Num(); j++)
                for (INT k = 0; k < op->VariableLinks(j).LinkedVariables.Num(); k++)
                    if (op->VariableLinks(j).LinkedVariables(k) == variable) {
                        op->Modify(1);
                        op->VariableLinks(j).LinkedVariables.Remove(k--);
                    }
        }
}

// 82337d48: only the outermost sequence of a scene has a log
void UUISequence::CreateLogFile()
{
    if (ParentSequence || LogFile)
        return;
    const FString name = Printf(TEXT("%sUIKismet_%s.log"), *appGameLogDir(), *GetOwner()->GetScene()->GetTag().ToString());
    LogFile = static_cast<FOutputDevice*>(new FOutputDeviceFile(*name));
}
