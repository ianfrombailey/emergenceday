// the states of script objects.
#include <cstdlib>
#include "UnClass.h"

FScriptDebugger* GDebugger;

constexpr INT FirstProbe = NAME_UnusedProbe0;
constexpr INT LastProbe = NAME_All;

static QWORD ProbeBit(INT name) { return 1ull << (name - FirstProbe); }

static QWORD StateProbes(const UObject* object, const UState* state)
{
    return (object->Class->ProbeMask | state->ProbeMask) & state->IgnoreMask;
}

// 82170ce8
UBOOL UObject::IsProbing(FName probe) const
{
    return probe.Index < FirstProbe || probe.Index > LastProbe || !StateFrame
        || (StateFrame->ProbeMask & ProbeBit(probe.Index)) != 0;
}

DWORD GFunctionEpoch = 1;

static UFunction* LookUpFunction(const UStruct* state, const UStruct* type, FName name)
{
    for (const UField* s = state; s; s = s->SuperField)
        if (UFunction* function = static_cast<const UState*>(s)->FuncMap.FindRef(name))
            return function;
    for (const UField* s = type; s; s = s->SuperField)
        if (UFunction* function = static_cast<const UState*>(s)->FuncMap.FindRef(name))
            return function;
    return nullptr;
}

// port: what a class and state gave for a name last time. the console looks through the map of each parent for every call of a script.
// two threads may write one place at once: the check no longer fits what is there then, and the look up is done
struct FRememberedFunction {
    const UStruct* State;
    const UStruct* Type;
    FName Name{NoInit};
    DWORD Epoch;
    UFunction* Function;
    DWORD Check;
};
static FRememberedFunction GRememberedFunctions[2048];

static DWORD WordOf(const void* at) { return static_cast<DWORD>(reinterpret_cast<uintptr_t>(at) >> 3); }

// 822aa9b0
UFunction* UObject::FindFunctionChecked(FName name, UBOOL global) const
{
    const UStruct* const state = StateFrame && !global ? StateFrame->StateNode : nullptr;
    static const bool plain = std::getenv("EDAY_NO_FUNCTION_MEMORY") != nullptr;
    if (plain)
        return LookUpFunction(state, Class, name);
    const DWORD epoch = GFunctionEpoch;
    DWORD key = (WordOf(state) * 0x9e3779b1u ^ WordOf(Class)) * 0x85ebca77u ^ static_cast<DWORD>(name.Index) * 0xc2b2ae3du ^ static_cast<DWORD>(name.Number);
    key ^= key >> 15;
    FRememberedFunction& kept = GRememberedFunctions[key % 2048];
    const FRememberedFunction found = kept;
    if (found.State == state && found.Type == Class && found.Name == name && found.Epoch == epoch
        && found.Check == (key ^ epoch * 0x27d4eb2fu ^ WordOf(found.Function) * 0x165667b1u))
        return found.Function;
    UFunction* const function = LookUpFunction(state, Class, name);
    kept.State = state;
    kept.Type = Class;
    kept.Name = name;
    kept.Epoch = epoch;
    kept.Function = function;
    kept.Check = key ^ epoch * 0x27d4eb2fu ^ WordOf(function) * 0x165667b1u;
    return function;
}

// 82318b08
void UObject::eventEndState(FName nextState) { ProcessEvent(FindFunctionChecked(NAME_EndState), &nextState); }

// 82302a48
UBOOL UObject::GotoLabel(FName label)
{
    if (!StateFrame)
        return 0;
    StateFrame->LatentAction = 0;
    if (label != NAME_None) {
        struct FLabelEntry {
            INT NameIndex;
            INT NameNumber;
            INT Code;
        };
        for (UField* s = StateFrame->StateNode; s; s = s->SuperField) {
            UState* state = static_cast<UState*>(s);
            if (state->LabelTableOffset == UState::NoLabelTable)
                continue;
            for (const BYTE* at = state->Script.GetData() + state->LabelTableOffset;; at += sizeof(FLabelEntry)) {
                FLabelEntry entry;
                memcpy(&entry, at, sizeof(entry));
                if (!entry.NameIndex && !entry.NameNumber)
                    break;
                if (entry.NameIndex == label.Index && entry.NameNumber == label.Number) {
                    StateFrame->Node = state;
                    StateFrame->Code = state->Script.GetData() + entry.Code;
                    return 1;
                }
            }
        }
    }
    StateFrame->Code = nullptr;
    return 0;
}

static void EnterState(UObject* object, UState* state)
{
    FStateFrame* frame = object->StateFrame;
    frame->LatentAction = 0;
    frame->Node = state;
    frame->StateNode = state;
    frame->Code = nullptr;
    frame->ProbeMask = StateProbes(object, state);
}

// 823025f8: None leaves for the class itself, Auto goes to the state marked auto
EGotoState UObject::GotoState(FName state, UBOOL forceEvents, UBOOL keepStack)
{
    if (!StateFrame)
        return GOTOSTATE_NotFound;
    const FName oldState = StateFrame->StateNode != Class ? StateFrame->StateNode->GetFName() : FName(NAME_None);

    UState* node = nullptr;
    if (state != NAME_Auto)
        node = FindState(state);
    else if (!(Class->StateFlags & UState::STATE_Auto))
        for (FStateIterator it(Class); it && !node; ++it)
            if (it->StateFlags & UState::STATE_Auto)
                node = *it;
    if (!node) {
        node = Class;
        state = NAME_None;
    } else if (state == NAME_Auto) {
        state = node->GetFName();
    }

    if (!keepStack) {
        if (StateFrame->StateNode && StateFrame->StateStack.Num())
            PopState(1);
        else
            StateFrame->StateStack.Empty();
    }

    // the console build tells the state it leaves before it changes anything
    if (forceEvents || (oldState != NAME_None && state != oldState)) {
        if ((!StateFrame || StateFrame->ProbeMask & ProbeBit(NAME_EndState)) && !(ObjectFlags & RF_InEndState)) {
            ObjectFlags = (ObjectFlags & ~RF_StateChanged) | RF_InEndState;
            eventEndState(state);
            ObjectFlags &= ~RF_InEndState;
            if (ObjectFlags & RF_StateChanged)
                return GOTOSTATE_Preempted;
        }
        if (GDebugger && StateFrame->Node == StateFrame->StateNode)
            GDebugger->DebugInfo(this, StateFrame, DI_PrevStack, 0, 0);
    }

    EnterState(this, node);

    if (forceEvents || (state != NAME_None && state != oldState && IsProbing(NAME_BeginState))) {
        ObjectFlags &= ~RF_StateChanged;
        FName previous = oldState;
        ProcessEvent(FindFunctionChecked(NAME_BeginState), &previous);
        if (ObjectFlags & RF_StateChanged)
            return GOTOSTATE_Preempted;
    }
    if (state == NAME_None)
        return GOTOSTATE_NotFound;
    ObjectFlags |= RF_StateChanged;
    return GOTOSTATE_Success;
}

// 82314c90
void UObject::PushState(FName state, FName label)
{
    if (!StateFrame)
        return;
    UState* node = FindState(state);
    if (!node)
        return;
    for (INT i = 0; i < StateFrame->StateStack.Num(); i++)
        if (StateFrame->StateStack(i).State == node)
            return;
    if (node == StateFrame->StateNode)
        return;

    ProcessEvent(FindFunctionChecked(NAME_PausedState), nullptr);
    StateFrame->StateStack.AddItem({ StateFrame->StateNode, StateFrame->Node, StateFrame->Code });
    if (GDebugger)
        GDebugger->DebugInfo(this, StateFrame, DI_PrevStack, 0, 0);
    EnterState(this, node);
    ProcessEvent(FindFunctionChecked(NAME_PushedState), nullptr);
    GotoLabel(label != NAME_None ? label : FName(NAME_Begin));
}

// 82314fc0
void UObject::PopState(UBOOL popAll)
{
    if (!StateFrame || !StateFrame->StateNode || !StateFrame->StateStack.Num())
        return;
    INT popped = 0;
    do {
        if (!popAll && popped)
            return;
        ProcessEvent(FindFunctionChecked(NAME_PoppedState), nullptr);
        // the event may have emptied the stack
        if (const INT count = StateFrame->StateStack.Num()) {
            if (GDebugger)
                GDebugger->DebugInfo(this, StateFrame, DI_PrevStack, 0, 0);
            const FStateFrame::FPushedState below = StateFrame->StateStack(count - 1);
            StateFrame->StateStack.Remove(count - 1);
            popped++;
            EnterState(this, below.State);
            StateFrame->Node = below.Node;
            StateFrame->Code = below.Code;
            if (GDebugger)
                GDebugger->DebugInfo(this, StateFrame, DI_NewStack, 0, 0);
            ProcessEvent(FindFunctionChecked(NAME_ContinuedState), nullptr);
        }
    } while (StateFrame->StateStack.Num());
}

static FName CurrentState(const UObject* object)
{
    return object->StateFrame && object->StateFrame->StateNode ? object->StateFrame->StateNode->GetFName() : FName(NAME_None);
}

// 82314870
void UObject::execGotoState(FFrame& Stack, RESULT_DECL)
{
    const FName current = StateFrame && StateFrame->StateNode != Class ? CurrentState(this) : FName(NAME_None);
    P_GET_NAME_OPTX(NewState, current);
    P_GET_NAME_OPTX(Label, NAME_None);
    P_GET_UBOOL_OPTX(bForceEvents, 0);
    P_GET_UBOOL_OPTX(bKeepStack, 0);
    P_FINISH;

    if (NewState != current || bForceEvents) {
        const EGotoState result = GotoState(NewState, bForceEvents, bKeepStack);
        if (result != GOTOSTATE_Success) {
            if (result != GOTOSTATE_NotFound)
                return;
            if (NewState == NAME_None) {
                if (GDebugger)
                    GDebugger->DebugInfo(this, &Stack, DI_PrevStack, 0, 0);
            } else if (NewState != NAME_Auto) {
                Stack.Logf(TEXT("GotoState (%s %s): State not found"), *NewState.ToString(), *Label.ToString());
            }
            return;
        }
    }
    if (!GotoLabel(Label == NAME_None ? FName(NAME_Begin) : Label) && Label != NAME_None)
        Stack.Logf(TEXT("GotoState (%s %s): Label not found"), *NewState.ToString(), *Label.ToString());
}

// 82314ed8
void UObject::execPushState(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(NewState);
    P_GET_NAME_OPTX(NewLabel, NAME_None);
    P_FINISH;
    PushState(NewState, NewLabel);
}

// 823151a8
void UObject::execPopState(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bPopAll, 0);
    P_FINISH;
    PopState(bPopAll);
}

// 82315268: the lines it logged are not in this build
void UObject::execDumpStateStack(FFrame& Stack, RESULT_DECL) { P_FINISH; }

static UBOOL IsProbe(const UObject* object, const FName& name)
{
    return name.Index >= FirstProbe && name.Index <= LastProbe && object->StateFrame;
}

// 823152f8
void UObject::execEnable(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(ProbeFunc);
    if (IsProbe(this, ProbeFunc))
        StateFrame->ProbeMask |= StateProbes(this, StateFrame->StateNode) & ProbeBit(ProbeFunc.Index);
    else
        Stack.Logf(TEXT("Enable: '%s' is not a probe function"), *ProbeFunc.ToString());
    P_FINISH;
}

// 82315438
void UObject::execDisable(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(ProbeFunc);
    P_FINISH;
    if (IsProbe(this, ProbeFunc))
        StateFrame->ProbeMask &= ~ProbeBit(ProbeFunc.Index);
    else
        Stack.Logf(TEXT("Disable: '%s' is not a probe function"), *ProbeFunc.ToString());
}

// 82316268
void UObject::execIsInState(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(TestState);
    P_GET_UBOOL_OPTX(bTestStateStack, 0);
    P_FINISH;
    UBOOL found = 0;
    if (StateFrame) {
        for (const UField* s = StateFrame->StateNode; s && !found; s = s->SuperField)
            found = s->GetFName() == TestState;
        if (bTestStateStack)
            for (INT i = 0; i < StateFrame->StateStack.Num() && !found; i++)
                found = StateFrame->StateStack(i).State->GetFName() == TestState;
    }
    *static_cast<UBOOL*>(Result) = found;
}

// 82316488
void UObject::execIsChildState(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(TestState);
    P_GET_NAME(TestParentState);
    P_FINISH;
    UBOOL isChild = 0;
    if (const UState* parent = FindState(TestParentState))
        if (const UState* child = FindState(TestState))
            isChild = child->IsChildOf(parent);
    *static_cast<UBOOL*>(Result) = isChild;
}

// 823165a8
void UObject::execGetStateName(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FName*>(Result) = CurrentState(this);
}

// 823166a0
void UObject::execGetFuncName(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FName*>(Result) = Stack.Node ? Stack.Node->GetFName() : FName(NAME_None);
}

// 821d8710: script tracing is not in this build
void UObject::execIsUTracing(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = 0;
}

// 82316788
void UObject::execSetUTracing(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bShouldUTrace);
    P_FINISH;
}

// 82316840
void UObject::execIsA(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(ClassName);
    P_FINISH;
    const UField* c = Class;
    while (c && c->GetFName() != ClassName)
        c = c->SuperField;
    *static_cast<UBOOL*>(Result) = c != nullptr;
}

// 82314770
void UObject::execClassIsChildOf(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, TestClass);
    P_GET_OBJECT(UClass, ParentClass);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ParentClass && TestClass && TestClass->IsChildOf(ParentClass);
}

// 82316960
void UObject::execPathName(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UObject, CheckObject);
    P_FINISH;
    *static_cast<FString*>(Result) = CheckObject ? CheckObject->GetPathName() : FString(TEXT("None"));
}
