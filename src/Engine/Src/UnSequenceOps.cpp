// kismet actions and conditions.
#include "UnComponentReattach.h"
#include "UnNavigation.h"
#include "UnOutputDevices.h"

UBOOL SupportsVariableType(const FSeqVarLink& link, const UClass* variableClass, UBOOL bRequireExactClass); // 82347cb8

// 821fa6c8: SeqAct_Teleport calls OnTeleport
static FName GetHandlerName(const USequenceAction* action)
{
    const FString name = action->Class->GetName();
    const INT index = name.InStr(TEXT("_"));
    return index == -1 ? FName(NAME_None) : FName(*Printf(TEXT("On%s"), *name.Mid(index + 1, name.Len())));
}

// the function a target has for the action. a controller answers for its pawn and a pawn for its controller.
static UFunction* FindHandler(UObject*& target, FName name)
{
    if (UFunction* const function = target->FindFunctionChecked(name))
        return function;
    UObject* other = nullptr;
    if (target->IsA(APawn::StaticClass()))
        other = static_cast<APawn*>(target)->Controller;
    if (!other && target->IsA(AController::StaticClass()))
        other = static_cast<AController*>(target)->Pawn;
    if (!other)
        return nullptr;
    target = other;
    return target->FindFunctionChecked(name);
}

// 8234ea30: calls the handler of every target that takes this action as its only parameter
void USequenceAction::Activated()
{
    InitializeLinkedVariableValues();
    if (bCallHandler)
        CallHandlers();
}

void USequenceAction::CallHandlers()
{
    if (HandlerName == NAME_None)
        HandlerName = GetHandlerName(this);
    if (HandlerName == NAME_None)
        return;
    for (INT i = 0; i < Targets.Num(); i++) {
        UObject* target = Targets(i);
        if (!target || target->IsPendingKill())
            continue;
        UFunction* const function = FindHandler(target, HandlerName);
        if (!function || function->NumParms != 1)
            continue;
        const UObjectProperty* const parameter = Cast<UObjectProperty>(function->PropertyLink);
        if (!parameter || !Class->IsChildOf(parameter->PropertyClass))
            continue;
        if (target->IsA(AActor::StaticClass()))
            PreActorHandle(static_cast<AActor*>(target));
        USequenceAction* action = this;
        target->ProcessEvent(function, &action);
    }
}

// 8234ec90
void USeqAct_Latent::PreActorHandle(AActor* actor)
{
    if (!actor)
        return;
    LatentActors.AddItem(actor);
    actor->LatentActions.AddItem(this);
}

// 8234ecf0
void USeqAct_Latent::AbortFor(AActor* latentActor)
{
    if (!bAborted && LatentActors.FindItem(latentActor) != -1)
        bAborted = 1;
}

// 8234ed60
UBOOL USeqAct_Latent::UpdateOp(FLOAT deltaTime)
{
    if (bAborted)
        LatentActors.Empty();
    else
        for (INT i = 0; i < LatentActors.Num(); i++) {
            const AActor* const actor = LatentActors(i);
            if (!actor || actor->IsPendingKill() || actor->LatentActions.FindItem(this) == -1)
                LatentActors.Remove(i--);
        }
    return LatentActors.Num() == 0;
}

static void ActivateOutput(USequenceOp* op, INT index)
{
    if (!op->OutputLinks(index).bDisabled)
        op->OutputLinks(index).bHasImpulse = 1;
}

// 8234ee88: the second output is for an action that was aborted
void USeqAct_Latent::DeActivated()
{
    ActivateOutput(this, bAborted && OutputLinks.Num() > 1 ? 1 : 0);
    bAborted = 0;
}

// 82342378
void USeqAct_Gate::Activated()
{
    if (InputLinks(1).bHasImpulse)
        bOpen = 1;
    else if (InputLinks(2).bHasImpulse)
        bOpen = 0;
    else if (InputLinks(3).bHasImpulse)
        bOpen = !bOpen;
    if (bOpen && InputLinks(0).bHasImpulse)
        ActivateOutput(this, 0);
}

// on, off or the other one, by the input that started the action
static UBOOL ToggledValue(const USequenceOp* op, UBOOL value)
{
    if (op->InputLinks(0).bHasImpulse)
        return 1;
    if (op->InputLinks(1).bHasImpulse)
        return 0;
    return op->InputLinks(2).bHasImpulse ? !value : value;
}

// 8234eee0
void USeqAct_Toggle::Activated()
{
    TArray<INT*> values;
    GetBoolVars(values, TEXT("Bool"));
    for (INT i = 0; i < values.Num(); i++)
        *values(i) = ToggledValue(this, *values(i));
    for (INT i = 0; i < EventLinks(0).LinkedEvents.Num(); i++)
        if (USequenceEvent* const event = EventLinks(0).LinkedEvents(i)) {
            event->bEnabled = ToggledValue(this, event->bEnabled);
            event->ProcessEvent(event->FindFunctionChecked(ENGINE_Toggled), nullptr);
        }
    Super::Activated();
}

// 8234f0d0
void USeqAct_ToggleDynamicChannel::Activated()
{
    for (INT i = 0; i < VariableLinks.Num(); i++)
        for (INT j = 0; j < VariableLinks(i).LinkedVariables.Num(); j++) {
            const USeqVar_Object* const variable = Cast<USeqVar_Object>(VariableLinks(i).LinkedVariables(j));
            const ALight* const light = variable ? Cast<ALight>(variable->ObjValue) : nullptr;
            if (!light || !light->LightComponent)
                continue;
            FComponentReattachContext reattach(light->LightComponent);
            light->LightComponent->LightingChannels.Dynamic = ToggledValue(this, light->LightComponent->LightingChannels.Dynamic);
        }
}

// an output for each of the switch's links
static void SetLinkCount(USequenceOp* op, INT& count)
{
    if (count < 1)
        count = 1;
    while (op->OutputLinks.Num() < count) {
        const INT index = op->OutputLinks.AddZeroed();
        op->OutputLinks(index).LinkDesc = Printf(TEXT("Link %d"), index + 1);
    }
    while (op->OutputLinks.Num() > count)
        op->OutputLinks.Remove(op->OutputLinks.Num() - 1);
}

// 82342ac0
void USeqAct_DelaySwitch::PostEditChange(UProperty* property)
{
    SetLinkCount(this, LinkCount);
    Super::PostEditChange(property);
}

// 82342ca8
void USeqAct_DelaySwitch::Activated()
{
    CurrentIdx = 0;
    TArray<FLOAT*> delays;
    GetFloatVars(delays, TEXT("Delay"));
    SwitchDelay = 0.f;
    for (INT i = 0; i < delays.Num(); i++)
        SwitchDelay += *delays(i);
    NextLinkTime = SwitchDelay;
}

// 82342d98
UBOOL USeqAct_DelaySwitch::UpdateOp(FLOAT deltaTime)
{
    if (NextLinkTime > 0.f)
        NextLinkTime -= deltaTime;
    else {
        if (CurrentIdx < OutputLinks.Num() && !OutputLinks(CurrentIdx).bDisabled) {
            OutputLinks(CurrentIdx).bHasImpulse = 1;
            TArray<INT*> active;
            GetIntVars(active, TEXT("Active Link"));
            for (INT i = 0; i < active.Num(); i++)
                *active(i) = CurrentIdx + 1;
            CurrentIdx++;
        }
        NextLinkTime = SwitchDelay;
    }
    return CurrentIdx >= OutputLinks.Num();
}

// 82343950
void USeqAct_RangeSwitch::PostEditChange(UProperty* property)
{
    while (OutputLinks.Num() < Ranges.Num())
        OutputLinks.AddZeroed();
    while (OutputLinks.Num() > Ranges.Num())
        OutputLinks.Remove(OutputLinks.Num() - 1);
    for (INT i = 0; i < Ranges.Num(); i++)
        OutputLinks(i).LinkDesc = Printf(TEXT("%d - %d"), Ranges(i).Min, Ranges(i).Max);
    Super::PostEditChange(property);
}

// 82343b98
void USeqAct_RangeSwitch::Activated()
{
    TArray<INT*> values;
    GetIntVars(values, TEXT("Index"));
    for (INT i = 0; i < values.Num(); i++) {
        const INT value = *values(i);
        for (INT j = 0; j < Ranges.Num(); j++)
            if (Ranges(j).Min <= value && value <= Ranges(j).Max)
                ActivateOutput(this, j);
    }
}

// 82345610
void USeqAct_Switch::PostEditChange(UProperty* property)
{
    SetLinkCount(this, LinkCount);
    Super::PostEditChange(property);
}

// 823457f8: the indices start at 1
void USeqAct_Switch::Activated()
{
    for (INT i = 0; i < Indices.Num(); i++) {
        const INT output = Indices(i) - 1;
        if (output >= 0 && output < OutputLinks.Num() && !OutputLinks(output).bDisabled) {
            OutputLinks(output).bHasImpulse = 1;
            if (bAutoDisableLinks)
                OutputLinks(output).bDisabled = 1;
        }
        if (IncrementAmount) {
            const INT next = Indices(i) + IncrementAmount;
            Indices(i) = bLooping ? (next - 1) % OutputLinks.Num() + 1 : next;
        }
    }
}

// 82345a40
void USeqAct_RandomSwitch::Activated()
{
    TArray<INT> outputs;
    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (!OutputLinks(i).bDisabled)
            outputs.AddItem(i);
    if (!outputs.Num())
        return;
    const INT output = outputs(appRand() % outputs.Num());
    OutputLinks(output).bHasImpulse = 1;
    if (bAutoDisableLinks)
        OutputLinks(output).bDisabled = 1;
    for (INT i = 0; i < Indices.Num(); i++)
        Indices(i) = output + 1;
}

// 82345c98
void USeqAct_Timer::Activated()
{
    Time = 0.f;
    ActivationTime = GWorld ? GWorld->GetTimeSeconds() : 0.f;
}

// 82345cd0: runs until the second input stops it
UBOOL USeqAct_Timer::UpdateOp(FLOAT deltaTime)
{
    if (!InputLinks(1).bHasImpulse) {
        Time += deltaTime;
        PopulateLinkedVariableValues();
        return 0;
    }
    Time = GWorld ? GWorld->GetTimeSeconds() - ActivationTime : 0.f;
    return 1;
}

// 82350fd8
void USeqAct_ModifyObjectList::Activated()
{
    for (INT i = 0; i < 3; i++)
        if (InputLinks(i).bHasImpulse) {
            ModifyList(i);
            break;
        }
    TArray<UObject**> objects;
    GetObjectVars(objects, TEXT("ObjectListVar"));
    ListEntriesCount = objects.Num();
}

// 82351288
void USeqAct_ModifyObjectList::DeActivated()
{
    for (INT i = 0; i < OutputLinks.Num(); i++)
        ActivateOutput(this, i);
}

// 82351088: 0 adds the objects, 1 removes them, 2 makes the lists empty
void USeqAct_ModifyObjectList::ModifyList(INT operation)
{
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        const FSeqVarLink& link = VariableLinks(i);
        if (!SupportsVariableType(link, USeqVar_ObjectList::StaticClass(), 1) || appStricmp(*link.LinkDesc, TEXT("ObjectListVar")) != 0)
            continue;
        for (INT j = 0; j < link.LinkedVariables.Num(); j++) {
            USeqVar_ObjectList* const list = Cast<USeqVar_ObjectList>(link.LinkedVariables(j));
            if (!list)
                continue;
            if (operation == 2) {
                list->ObjList.Empty();
                continue;
            }
            TArray<UObject**> objects;
            GetObjectVars(objects, TEXT("ObjectRef"));
            for (INT k = 0; k < objects.Num(); k++) {
                if (operation == 0)
                    list->ObjList.AddUniqueItem(*objects(k));
                else if (operation == 1)
                    for (INT l = 0; l < list->ObjList.Num(); l++)
                        if (list->ObjList(l) == *objects(k))
                            list->ObjList.Remove(l--);
            }
        }
    }
}

// 823512d8
void USeqAct_IsInObjectList::Activated()
{
    bObjectFound = 0;
    bObjectFound = bCheckForAllObjects ? TestForAllObjects() : TestForAnyObject();
}

// 82351638
void USeqAct_IsInObjectList::DeActivated() { ActivateOutput(this, bObjectFound ? 0 : 1); }

// 82351338: the result is that of the last object, and every entry of the list has to be the object
UBOOL USeqAct_IsInObjectList::TestForAllObjects()
{
    TArray<UObject**> list, objects;
    GetObjectVars(list, TEXT("ObjectListVar"));
    GetObjectVars(objects, TEXT("Object(s)ToTest"));
    UBOOL found = 0;
    for (INT i = 0; i < objects.Num(); i++)
        for (INT j = 0; j < list.Num(); j++) {
            found = !(objects(i) && list(j) && *objects(i) != *list(j));
            if (!found)
                break;
        }
    return found;
}

// 823514b8: the result is that of the last object
UBOOL USeqAct_IsInObjectList::TestForAnyObject()
{
    TArray<UObject**> list, objects;
    GetObjectVars(list, TEXT("ObjectListVar"));
    GetObjectVars(objects, TEXT("Object(s)ToTest"));
    UBOOL found = 0;
    for (INT i = 0; i < objects.Num(); i++)
        for (INT j = 0; j < list.Num(); j++) {
            found = objects(i) && list(j) && *objects(i) == *list(j);
            if (found)
                break;
        }
    return found;
}

// the outputs are a <= b, a > b, a == b, a < b and a >= b. the last one is also taken when a value is not a number.
template <class T>
static void ActivateComparison(USequenceOp* op, T a, T b)
{
    if (a <= b)
        op->OutputLinks(0).bHasImpulse = 1;
    if (b < a)
        op->OutputLinks(1).bHasImpulse = 1;
    if (a == b)
        op->OutputLinks(2).bHasImpulse = 1;
    if (a < b)
        op->OutputLinks(3).bHasImpulse = 1;
    else
        op->OutputLinks(4).bHasImpulse = 1;
}

// 823460f0
void USeqCond_CompareFloat::Activated() { ActivateComparison(this, ValueA, ValueB); }

// 82346228
void USeqCond_CompareInt::Activated() { ActivateComparison(this, ValueA, ValueB); }

// 82346480
void USeqCond_Increment::Activated()
{
    ValueA += IncrementAmount;
    // (gates open on these: the log shows which count a shut one still lacks)
    GLog->Logf(TEXT("kismet counts: %s of %s, %d of %d"), *GetName(), ParentSequence ? *ParentSequence->GetName() : TEXT("nothing"), ValueA, ValueB);
    ActivateComparison(this, ValueA, ValueB);
}

// 823465c0
void USeqCond_IncrementFloat::Activated()
{
    ValueA += IncrementAmount;
    ActivateComparison(this, ValueA, ValueB);
}

// 82346790
void USeqCond_IsLoggedIn::Activated()
{
    UBOOL loggedIn = 0;
    ProcessEvent(FindFunctionChecked(ENGINE_CheckLogins), &loggedIn);
    OutputLinks(loggedIn == 1 ? 0 : 1).bHasImpulse = 1;
}

template <class T> static INT FindLinkByDesc(const TArray<T>& links, const FString& desc)
{
    for (INT i = 0; i < links.Num(); i++)
        if (links(i).LinkDesc == desc)
            return i;
    return -1;
}

// a link that is gone from the class may still name an editable property: it is made again for a variable that holds its type
static void AddPropertyLink(USequenceOp* op, const FSeqVarLink& oldLink)
{
    UProperty* property = op->Class->FindField<UProperty, CLASS_IsAUProperty>(*oldLink.PropertyName.ToString());
    if (!property || !(property->PropertyFlags & CPF_Edit))
        property = op->Class->FindField<UProperty, CLASS_IsAUProperty>(*oldLink.LinkDesc);
    if (!property || !(property->PropertyFlags & CPF_Edit))
        return;

    TArray<UClass*> variableClasses;
    for (FObjectIterator it(UClass::StaticClass()); it; ++it) {
        auto* const variableClass = static_cast<UClass*>(*it);
        if (variableClass->IsChildOf(USequenceVariable::StaticClass()))
            variableClasses.AddItem(variableClass);
    }
    for (INT i = 0; i < variableClasses.Num(); i++) {
        auto* const variable = static_cast<USequenceVariable*>(variableClasses(i)->GetDefaultObject());
        if (!variable || !variable->SupportsProperty(property))
            continue;
        FSeqVarLink& link = op->VariableLinks(op->VariableLinks.AddZeroed());
        link.LinkDesc = property->GetName();
        link.PropertyName = property->GetFName();
        link.ExpectedType = variableClasses(i);
        link.MinVars = 0;
        link.MaxVars = 255;
        link.LinkedVariables = oldLink.LinkedVariables;
        break;
    }
}

// 82347e58: takes the links from the archetype and connects them again as they were, by their descriptions
void USequenceOp::UpdateObject()
{
    Modify(0);
    USequenceOp* const defaults = Cast<USequenceOp>(ObjectArchetype);
    auto* const old = static_cast<USequenceOp*>(UObject::StaticConstructObject(Class, UObject::GObjTransientPkg, NAME_None, 0, this));
    TArray<FSeqOpOutputLink*> incoming;
    ParentSequence->FindLinksToSeqOp(this, incoming);

    InputLinks = defaults->InputLinks;
    OutputLinks = defaults->OutputLinks;
    VariableLinks = defaults->VariableLinks;
    EventLinks = defaults->EventLinks;
    UpdateDynamicLinks();

    while (incoming.Num() > 0) {
        auto& links = incoming(incoming.Num() - 1)->Links;
        incoming.Remove(incoming.Num() - 1);
        for (INT i = 0; i < links.Num(); i++) {
            if (links(i).LinkedOp != this)
                continue;
            const INT oldIndex = links(i).InputLinkIdx;
            const INT index = oldIndex >= 0 && oldIndex < old->InputLinks.Num() ? FindLinkByDesc(InputLinks, old->InputLinks(oldIndex).LinkDesc) : -1;
            if (index != -1)
                links(i).InputLinkIdx = index;
            else
                links.Remove(i--);
        }
    }

    for (INT i = 0; i < old->OutputLinks.Num(); i++) {
        const FSeqOpOutputLink& oldLink = old->OutputLinks(i);
        const INT index = oldLink.Links.Num() > 0 ? FindLinkByDesc(OutputLinks, oldLink.LinkDesc) : -1;
        if (index == -1)
            continue;
        FSeqOpOutputLink& link = OutputLinks(index);
        link.Links = oldLink.Links;
        link.bHidden = 0;
        link.ActivateDelay = oldLink.ActivateDelay;
        link.bDisabled = oldLink.bDisabled;
        link.bDisabledPIE = oldLink.bDisabledPIE;
    }
    for (INT i = 0; i < old->VariableLinks.Num(); i++) {
        const FSeqVarLink& oldLink = old->VariableLinks(i);
        if (oldLink.LinkedVariables.Num() <= 0)
            continue;
        const INT index = FindLinkByDesc(VariableLinks, oldLink.LinkDesc);
        if (index == -1) {
            AddPropertyLink(this, oldLink);
            continue;
        }
        VariableLinks(index).LinkedVariables = oldLink.LinkedVariables;
        VariableLinks(index).bHidden = 0;
    }
    for (INT i = 0; i < old->EventLinks.Num(); i++) {
        const FSeqEventLink& oldLink = old->EventLinks(i);
        const INT index = oldLink.LinkedEvents.Num() > 0 ? FindLinkByDesc(EventLinks, oldLink.LinkDesc) : -1;
        if (index != -1)
            EventLinks(index).LinkedEvents = oldLink.LinkedEvents;
    }

    old->ObjectFlags |= RF_PendingKill;
    ObjInstanceVersion = ObjClassVersion;
}

// 823458e8: the number of outputs is the user's, the archetype does not reset it
void USeqAct_Switch::UpdateObject()
{
    const TArray<FSeqOpOutputLink> outputs = OutputLinks;
    Super::UpdateObject();
    OutputLinks = outputs;
}

// 82357ee8: the material is asked for a use, its answer is not looked at
void USeqAct_SetMaterial::PostEditChange(UProperty* property) { Super::PostEditChange(property); }
