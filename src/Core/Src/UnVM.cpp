// the script interpreter: one function for each token, script function calls and events.
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <new>

#include "Crt.h"
#include "UnClass.h"
#include "UnMath.h"
#include "UnMisc.h"
#include "UnTickTimes.h"
#if defined(__vita__)
#include <psp2/kernel/processmgr.h>
#endif

INT GScriptEntry;                       // 82c0e8dc
FScriptCallTracker* GScriptCallTracker;
static INT DuplicateNative;             // 82bf7c7c
static INT DuplicateCast;               // 82bf7c80
Native GCasts[0xff];                    // 82be3dc0
static BYTE NullVariable[64];           // 82c12348, takes what is assigned to nothing

// 82316b80
BYTE GRegisterNative(INT token, Native function)
{
    static bool initialized; // 82c0e8d4
    if (!initialized) {
        initialized = true;
        for (Native& native : GNatives)
            native = &UObject::execUndefined;
    }
    if (token == -1)
        return 0;
    if (token < 0 || token >= MaxNatives || GNatives[token] != &UObject::execUndefined) {
        DuplicateNative = token;
        if (token < 0 || token >= MaxNatives)
            return 0; // the original writes past the table
    }
    GNatives[token] = function;
    return 0;
}

// 82316c70
BYTE GRegisterCast(INT code, Native function)
{
    static bool initialized; // 82c0e8d8
    if (!initialized) {
        initialized = true;
        for (Native& cast : GCasts)
            cast = &UObject::execUndefined;
    }
    if (GCasts[code] != &UObject::execUndefined)
        DuplicateCast = code;
    GCasts[code] = function;
    return 0;
}

// zeroed memory for a value, freed when the function that asks for it returns
#define STACK_VALUE(size) memset(__builtin_alloca_with_align((size) + 1, 128), 0, (size) + 1)

QWORD appCycles()
{
#if defined(__vita__)
    // counts from the start of the game as the console's does, see appSeconds
    return static_cast<QWORD>(sceKernelGetProcessTimeWide()) * 1000;
#else
    return static_cast<QWORD>(std::chrono::steady_clock::now().time_since_epoch().count());
#endif
}

// notes which function was called and how long it ran: a pointer, and at the end the time with bit 0 set
struct FScriptCallRecorder {
    // 82318150
    explicit FScriptCallRecorder(UFunction* function)
    {
        if (!GScriptCallTracker)
            return;
        Function = function;
        Start = appCycles();
        GScriptCallTracker->AddItem(reinterpret_cast<uintptr_t>(function));
    }
    // 823180d8
    ~FScriptCallRecorder()
    {
        if (GScriptCallTracker && Function)
            GScriptCallTracker->AddItem((static_cast<uintptr_t>(appCycles() - Start) & ~static_cast<uintptr_t>(3)) | 1);
    }

    UFunction* Function = nullptr;
    QWORD Start = 0;
};

static FString NameOf(const UObject* object) { return object ? object->GetName() : FString(TEXT("None")); }

// 82438ec0 for struct properties that have default values
static void InitializeStruct(UProperty* property, BYTE* data)
{
    if (UStructProperty* structs = Cast<UStructProperty>(property))
        structs->InitializeValue(data);
}

static BYTE* FindOutParm(const FFrame& stack, const UProperty* property)
{
    const FOutParmRec* parm = stack.OutParms;
    while (parm->Property != property)
        parm = parm->Next;
    return parm->Address;
}

static void MarkDirty()
{
    if (GPropObject && GProperty && GProperty->PropertyFlags & CPF_Net)
        GPropObject->NetDirty(GProperty);
}

// a bool passed to a function is the first bit of its own word there
static void ConvertBoolParm(const UProperty* property, BYTE* data)
{
    if (property->Class != UBoolProperty::StaticClass())
        return;
    DWORD& value = *reinterpret_cast<DWORD*>(data);
    if (value)
        value = static_cast<const UBoolProperty*>(property)->BitMask;
}

// adds count zeroed elements at index
static void GrowArray(const UArrayProperty* property, FArray& array, INT index, INT count)
{
    const INT size = property->Inner->ElementSize;
    const INT moved = array.Num() - index;
    array.Add(count, size, DEFAULT_ALIGNMENT);
    BYTE* at = static_cast<BYTE*>(array.Data) + index * size;
    memmove(at + count * size, at, moved * size);
    memset(at, 0, count * size);
}

// what the value of a missing object was written to last. let clears the whole variable then: the size in the code
// is the one of the console, where a pointer has four bytes.
static const void* ClearedResult;

void UObject::execUndefined(FFrame& Stack, RESULT_DECL) { ProcessUndefinedNative(Stack, Result); } // 82302c60
void UObject::ProcessUndefinedNative(FFrame&, void*) {}
void UObject::execNothing(FFrame&, RESULT_DECL) {} // 82482408

// 82302c70
void UObject::execLocalVariable(FFrame& Stack, RESULT_DECL)
{
    GPropObject = nullptr;
    GProperty = Stack.ReadProperty();
    GPropAddr = Stack.Locals + GProperty->Offset;
    if (Result)
        GProperty->CopyCompleteValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82302d18
void UObject::execInstanceVariable(FFrame& Stack, RESULT_DECL)
{
    GProperty = Stack.ReadProperty();
    GPropObject = this;
    GPropAddr = reinterpret_cast<BYTE*>(this) + GProperty->Offset;
    if (Result)
        GProperty->CopyCompleteValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82302db8
void UObject::execDefaultVariable(FFrame& Stack, RESULT_DECL)
{
    GProperty = Stack.ReadProperty();
    UObject* source = this;
    if (!HasAnyFlags(RF_ClassDefaultObject)) {
        source = ObjectArchetype;
        // the archetype is of a parent class that does not have the variable
        if (source->Class->GetPropertiesSize() <= GProperty->Offset)
            source = Class->GetDefaultObject();
    }
    GPropAddr = reinterpret_cast<BYTE*>(source) + GProperty->Offset;
    GPropObject = nullptr;
    if (Result)
        GProperty->CopyCompleteValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82302eb0
void UObject::execLocalOutVariable(FFrame& Stack, RESULT_DECL)
{
    GPropObject = nullptr;
    GProperty = Stack.ReadProperty();
    GPropAddr = FindOutParm(Stack, GProperty);
    if (Result)
        GProperty->CopyCompleteValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82302f70: runs only when the caller left the parameter out
void UObject::execDefaultParmValue(FFrame& Stack, RESULT_DECL)
{
    const WORD size = Stack.ReadWord();
    if (GRuntimeUCFlags & RUC_SkippedOptionalParm) {
        while (*Stack.Code != EX_EndParmValue)
            Stack.Step(Stack.Object, Result);
        GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
        Stack.Code++;
    } else {
        GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
        Stack.Code += size;
    }
}

// 82303050
void UObject::execInterfaceContext(FFrame& Stack, RESULT_DECL)
{
    FScriptInterface value = {};
    Stack.Step(this, &value);
    if (Result)
        *static_cast<UObject**>(Result) = value.Object;
}

// the object an expression goes through is missing: the rest is skipped and gives zero
static void SkipContext(FFrame& stack, void* result)
{
    if (GDebugger)
        GDebugger->NotifyAccessedNone();
    GProperty = nullptr;
    GPropAddr = nullptr;
    GPropObject = nullptr;
    const WORD skip = stack.ReadWord();
    const BYTE size = *stack.Code++;
    stack.Code += skip;
    if (result) {
        memset(result, 0, size);
        ClearedResult = result;
    }
}

// 823030c0
void UObject::execClassContext(FFrame& Stack, RESULT_DECL)
{
    UClass* c = nullptr;
    Stack.Step(this, &c);
    if (c) {
        Stack.Code += 3;
        Stack.Step(c->GetDefaultObject(), Result);
        return;
    }
    if (GProperty)
        Stack.Logf(NAME_ScriptWarning, TEXT("Accessed null class context '%s'"), *GProperty->GetName());
    else
        Stack.Logf(NAME_ScriptWarning, TEXT("Accessed null class context"));
    SkipContext(Stack, Result);
}

// 82304f30
void UObject::execContext(FFrame& Stack, RESULT_DECL)
{
    UObject* object = nullptr;
    Stack.Step(this, &object);
    if (object) {
        Stack.Code += 3;
        Stack.Step(object, Result);
        return;
    }
    if (GProperty)
        Stack.Logf(NAME_Warning, TEXT("Accessed None '%s'"), *GProperty->GetName());
    else
        Stack.Logf(NAME_Warning, TEXT("Accessed None"));
    SkipContext(Stack, Result);
}

// 82303270
void UObject::execArrayElement(FFrame& Stack, RESULT_DECL)
{
    INT index = 0;
    Stack.Step(Stack.Object, &index);
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    GPropObject = this;
    if (!GProperty || !GPropAddr)
        return;
    if (index < 0 || index >= GProperty->ArrayDim) {
        Stack.Logf(NAME_ScriptWarning, TEXT("Accessed array '%s.%s' out of bounds (%i/%i)"), *NameOf(this), *GProperty->GetName(),
            index, GProperty->ArrayDim);
        index = index < 0 ? 0 : std::min(index, GProperty->ArrayDim - 1);
    }
    GPropAddr += GProperty->ElementSize * index;
    if (Result)
        GProperty->CopySingleValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82303478: writing past the end makes the array longer
void UObject::execDynArrayElement(FFrame& Stack, RESULT_DECL)
{
    INT index = 0;
    Stack.Step(Stack.Object, &index);
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    GPropObject = this;
    if (!GProperty || !GPropAddr)
        return;
    const UArrayProperty* property = static_cast<UArrayProperty*>(GProperty);
    FArray& array = *reinterpret_cast<FArray*>(GPropAddr);
    const INT size = property->Inner->ElementSize;
    if (index < 0 || index >= array.Num()) {
        if (Result || index < 0) {
            Stack.Logf(NAME_ScriptWarning, TEXT("Accessed array '%s.%s' out of bounds (%i/%i)"), *NameOf(this), *NameOf(GProperty),
                index, array.Num());
            GPropAddr = nullptr;
            GPropObject = nullptr;
            if (Result)
                memset(Result, 0, size);
            return;
        }
        const INT first = array.Num();
        GrowArray(property, array, first, index + 1 - first);
        for (INT i = first; i <= index; i++)
            InitializeStruct(property->Inner, static_cast<BYTE*>(array.Data) + i * size);
    }
    GPropAddr = static_cast<BYTE*>(array.Data) + index * size;
    if (Result)
        property->Inner->CopySingleValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82303758: without a result the length is going to be assigned
void UObject::execDynArrayLength(FFrame& Stack, RESULT_DECL)
{
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    GPropObject = this;
    if (!GPropAddr)
        return;
    if (Result)
        *static_cast<INT*>(Result) = reinterpret_cast<FArray*>(GPropAddr)->Num();
    else
        GRuntimeUCFlags |= RUC_ArrayLengthMutated;
}

// 82303800
void UObject::execDynArrayInsert(FFrame& Stack, RESULT_DECL)
{
    GPropObject = this;
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    const UArrayProperty* property = Cast<UArrayProperty>(GProperty);
    FArray* array = reinterpret_cast<FArray*>(GPropAddr);
    INT index = 0, count = 0;
    Stack.Step(Stack.Object, &index);
    Stack.Step(Stack.Object, &count);
    if (!array || !count)
        return;
    if (count < 0) {
        Stack.Logf(TEXT("Attempt to insert a negative number of elements '%s'"), *NameOf(property));
        return;
    }
    if (index < 0 || index > array->Num()) {
        Stack.Logf(TEXT("Attempt to insert %i elements at %i an %i-element array '%s'"), count, index, array->Num(), *NameOf(property));
        index = std::clamp(index, 0, array->Num());
    }
    GrowArray(property, *array, index, count);
    // the original stops at count, not at index + count: later elements stay zero
    for (INT i = index; i < count; i++)
        InitializeStruct(property->Inner, static_cast<BYTE*>(array->Data) + i * property->Inner->ElementSize);
}

// destroys the elements and closes the gap
static void RemoveElements(const UArrayProperty* property, FArray& array, INT index, INT count)
{
    const INT size = property->Inner->ElementSize;
    for (INT i = index + count - 1; i >= index; i--)
        property->Inner->DestroyValue(static_cast<BYTE*>(array.Data) + i * size);
    array.Remove(index, count, size, DEFAULT_ALIGNMENT);
}

// 82303ad0
void UObject::execDynArrayRemove(FFrame& Stack, RESULT_DECL)
{
    GPropObject = this;
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    const UArrayProperty* property = Cast<UArrayProperty>(GProperty);
    FArray* array = reinterpret_cast<FArray*>(GPropAddr);
    INT index = 0, count = 0;
    Stack.Step(Stack.Object, &index);
    Stack.Step(Stack.Object, &count);
    if (!array || !count)
        return;
    if (count < 0) {
        Stack.Logf(TEXT("Attempt to remove a negative number of elements '%s'"), *NameOf(property));
        return;
    }
    if (index < 0 || index >= array->Num() || index + count > array->Num()) {
        if (count == 1)
            Stack.Logf(TEXT("Attempt to remove element %i in an %i-element array '%s'"), index, array->Num(), *NameOf(property));
        else
            Stack.Logf(TEXT("Attempt to remove elements %i through %i in an %i-element array '%s'"), index, index + count - 1,
                array->Num(), *NameOf(property));
        index = std::clamp(index, 0, array->Num());
        count = std::min(count, array->Num() - index);
    }
    RemoveElements(property, *array, index, count);
}

// 82303e08
void UObject::execDynArrayFind(FFrame& Stack, RESULT_DECL)
{
    GPropObject = this;
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    const UProperty* inner = Cast<UArrayProperty>(GProperty)->Inner;
    const FArray* array = reinterpret_cast<FArray*>(GPropAddr);
    void* value = STACK_VALUE(inner->ElementSize);
    Stack.Step(Stack.Object, value);
    INT found = -1;
    for (INT i = 0; array && i < array->Num() && found == -1; i++)
        if (inner->Identical(value, static_cast<const BYTE*>(array->Data) + i * inner->ElementSize, 0))
            found = i;
    // the original leaves the memory of a string behind
    inner->DestroyValue(value);
    *static_cast<INT*>(Result) = found;
}

// 82303f58: the first element whose member has a value
void UObject::execDynArrayFindStruct(FFrame& Stack, RESULT_DECL)
{
    GPropObject = this;
    GProperty = nullptr;
    Stack.Step(this, nullptr);
    const UStructProperty* inner = static_cast<UStructProperty*>(Cast<UArrayProperty>(GProperty)->Inner);
    const FArray* array = reinterpret_cast<FArray*>(GPropAddr);
    FName name = NAME_None;
    Stack.Step(Stack.Object, &name);
    const UProperty* member = inner->Struct->FindField<UProperty, CLASS_IsAUProperty>(name);
    BYTE* value = static_cast<BYTE*>(STACK_VALUE(member->ArrayDim * member->ElementSize));
    Stack.Step(Stack.Object, value);
    INT found = -1;
    for (INT i = 0; array && i < array->Num() && found == -1; i++) {
        const BYTE* data = static_cast<const BYTE*>(array->Data) + i * inner->ElementSize + member->Offset;
        INT same = 0;
        while (same < member->ArrayDim && member->Identical(value + same * member->ElementSize, data + same * member->ElementSize, 0))
            same++;
        if (same == member->ArrayDim)
            found = i;
    }
    member->DestroyValue(value);
    *static_cast<INT*>(Result) = found;
}

// 82304128
void UObject::execBoolVariable(FFrame& Stack, RESULT_DECL)
{
    // the variable follows its token, whatever kind it is
    UBoolProperty* property = static_cast<UBoolProperty*>(ReadScriptObject(Stack.Code + 1));
    Stack.Step(this, nullptr);
    GPropObject = this;
    GProperty = property;
    if (Result)
        *static_cast<UBOOL*>(Result) = GPropAddr && (*reinterpret_cast<DWORD*>(GPropAddr) & property->BitMask) != 0;
}

// 823041f8
void UObject::execStructMember(FFrame& Stack, RESULT_DECL)
{
    UProperty* property = Stack.ReadProperty();
    const UStruct* owner = static_cast<UStruct*>(property->Outer);
    // the expression can be of a struct that extends the member's own, and all of that one is copied here. the heirs of vectors
    // and the like add a word at most, no other adds more than 112 bytes
    const INT size = Align(owner->GetPropertiesSize(), owner->MinAlignment);
    BYTE* value = static_cast<BYTE*>(STACK_VALUE(size + (size <= 12 ? 8 : 128)));
    GPropAddr = nullptr;
    Stack.Step(this, value);
    GProperty = property;
    GPropObject = this;
    if (GPropAddr)
        GPropAddr += property->Offset;
    if (Result)
        property->CopyCompleteValue(Result, value + property->Offset, nullptr, nullptr, nullptr);
    for (UProperty* p = owner->ConstructorLink; p; p = p->ConstructorLinkNext)
        p->DestroyValue(value + p->Offset);
}

static void ClearReturnValue(UProperty* property, void* result)
{
    if (property->PropertyFlags & CPF_NeedCtorLink)
        property->DestroyValue(result);
    memset(result, 0, property->GetSize());
}

// 82304388
void UObject::execReturnNothing(FFrame& Stack, RESULT_DECL)
{
    Stack.Logf(NAME_ScriptWarning, TEXT("Control reached the end of non-void function"));
    ClearReturnValue(Stack.ReadProperty(), Result);
}

// 82304448: an optional parameter that was left out
void UObject::execEmptyParmValue(FFrame&, RESULT_DECL) { GRuntimeUCFlags |= RUC_SkippedOptionalParm; }

// 82304460: a parameter of a native function with a script body
void UObject::execNativeParm(FFrame& Stack, RESULT_DECL)
{
    UProperty* property = Stack.ReadProperty();
    if (!Result)
        return;
    GPropObject = nullptr;
    if (property->PropertyFlags & CPF_OutParm) {
        GPropAddr = FindOutParm(Stack, property);
        return;
    }
    GPropAddr = Stack.Locals + property->Offset;
    property->CopyCompleteValue(Result, GPropAddr, nullptr, nullptr, nullptr);
}

// 82304550: stays there, for the parameters that follow
void UObject::execEndFunctionParms(FFrame& Stack, RESULT_DECL)
{
    GPropObject = nullptr;
    Stack.Code--;
}

void UObject::execStop(FFrame& Stack, RESULT_DECL) { Stack.Code = nullptr; } // 82304570

constexpr INT SwitchValueSize = 1024;

// 82304580
void UObject::execSwitch(FFrame& Stack, RESULT_DECL)
{
    INT size = *Stack.Code++;
    // objects have more bytes than the code says on a 64 bit host. both buffers are zero past the value.
    if (size == ScriptObjectSize)
        size = sizeof(UObject*);
    alignas(16) BYTE value[SwitchValueSize] = {}, label[SwitchValueSize] = {};
    Stack.Step(Stack.Object, value);
    // each case has the place of the next one
    for (;;) {
        Stack.Code++;
        const WORD next = Stack.ReadWord();
        if (next == NoCase)
            break;
        Stack.Step(Stack.Object, label);
        const INT difference = size ? memcmp(value, label, size)
                                    : appStricmp(**reinterpret_cast<FString*>(value), **reinterpret_cast<FString*>(label));
        if (!difference)
            break;
        Stack.Code = &Stack.Node->Script(next);
    }
    if (!size) {
        reinterpret_cast<FString*>(value)->~FString();
        reinterpret_cast<FString*>(label)->~FString();
    }
}

// 82304740: reached from the case above, so the label is passed over
void UObject::execCase(FFrame& Stack, RESULT_DECL)
{
    if (Stack.ReadWord() == NoCase)
        return;
    alignas(16) BYTE label[SwitchValueSize] = {};
    Stack.Step(Stack.Object, label);
}

// 823047c8
void UObject::execJump(FFrame& Stack, RESULT_DECL) { Stack.Code = &Stack.Node->Script(Stack.ReadWord()); }

// 82304800
void UObject::execJumpIfNot(FFrame& Stack, RESULT_DECL)
{
    const WORD offset = Stack.ReadWord();
    UBOOL value = 0;
    Stack.Step(Stack.Object, &value);
    if (!value)
        Stack.Code = &Stack.Node->Script(offset);
}

// 823048a0
void UObject::execConditional(FFrame& Stack, RESULT_DECL)
{
    UBOOL value = 0;
    Stack.Step(Stack.Object, &value);
    const WORD skipFirst = Stack.ReadWord();
    if (!value)
        Stack.Code += skipFirst + sizeof(WORD);
    Stack.Step(Stack.Object, Result);
    if (value) {
        const WORD skipSecond = Stack.ReadWord();
        Stack.Code += skipSecond;
    }
}

// 82304990
void UObject::execAssert(FFrame& Stack, RESULT_DECL)
{
    const WORD line = Stack.ReadWord();
    const BYTE halt = *Stack.Code++;
    UBOOL value = 0;
    Stack.Step(Stack.Object, &value);
    if (!value && (!GDebugger || !GDebugger->NotifyAssertionFailed(line)))
        Stack.Logf(halt ? NAME_Critical : NAME_ScriptWarning, TEXT("Assertion failed, line %i"), line);
}

// 82304a70
void UObject::execGotoLabel(FFrame& Stack, RESULT_DECL)
{
    FName label = NAME_None;
    Stack.Step(Stack.Object, &label);
    if (!GotoLabel(label))
        Stack.Logf(NAME_ScriptWarning, TEXT("GotoLabel (%s): Label not found"), *label.ToString());
}

// 82304b48
void UObject::execLet(FFrame& Stack, RESULT_DECL)
{
    const BYTE target = *Stack.Code;
    GPropAddr = nullptr;
    Stack.Step(Stack.Object, nullptr);
    if (!GPropAddr) {
        Stack.Logf(NAME_ScriptWarning, TEXT("Attempt to assign variable through None"));
        memset(NullVariable, 0, sizeof(NullVariable));
        GPropAddr = NullVariable;
    } else {
        MarkDirty();
    }
    BYTE* address = GPropAddr;
    const UProperty* property = GProperty;
    if (!(GRuntimeUCFlags & RUC_ArrayLengthMutated)) {
        ClearedResult = nullptr;
        Stack.Step(Stack.Object, address);
        if (ClearedResult == address && address != NullVariable && property) {
            if (target == EX_DynArrayElement)
                property = static_cast<const UArrayProperty*>(property)->Inner;
            memset(address, 0, property->ElementSize);
        }
        return;
    }
    GRuntimeUCFlags &= ~RUC_ArrayLengthMutated;
    INT length = 0;
    Stack.Step(Stack.Object, &length);
    const UArrayProperty* arrays = static_cast<const UArrayProperty*>(property);
    FArray& array = *reinterpret_cast<FArray*>(address);
    const INT oldLength = array.Num();
    if (length > oldLength) {
        GrowArray(arrays, array, oldLength, length - oldLength);
        // the original stops at the number of new elements: later ones stay zero
        for (INT i = oldLength; i < length - oldLength; i++)
            InitializeStruct(arrays->Inner, static_cast<BYTE*>(array.Data) + i * arrays->Inner->ElementSize);
    } else if (length < oldLength) {
        // the original also destroys what is in front of the array when the length is negative
        length = std::max(length, 0);
        RemoveElements(arrays, array, length, oldLength - length);
    }
}

// 82304db0
void UObject::execLetBool(FFrame& Stack, RESULT_DECL)
{
    GPropAddr = nullptr;
    GProperty = nullptr;
    GPropObject = nullptr;
    Stack.Step(Stack.Object, nullptr);
    DWORD* address = reinterpret_cast<DWORD*>(GPropAddr);
    const UProperty* property = GProperty;
    if (property && property->Class == UArrayProperty::StaticClass())
        property = static_cast<const UArrayProperty*>(property)->Inner;
    MarkDirty();
    UBOOL value = 0;
    Stack.Step(Stack.Object, &value);
    if (!address || !property || property->Class != UBoolProperty::StaticClass())
        return;
    const DWORD mask = static_cast<const UBoolProperty*>(property)->BitMask;
    *address = value ? *address | mask : *address & ~mask;
}

void UObject::execSelf(FFrame&, RESULT_DECL) { *static_cast<UObject**>(Result) = this; } // 82304f28

// 823050d0
void UObject::execVirtualFunction(FFrame& Stack, RESULT_DECL) { CallFunction(Stack, Result, FindFunctionChecked(Stack.ReadName())); }

// 82305148
void UObject::execFinalFunction(FFrame& Stack, RESULT_DECL)
{
    CallFunction(Stack, Result, static_cast<UFunction*>(Stack.ReadObject()));
}

// 823051a0: the function of the class, also when the state has one of its own
void UObject::execGlobalFunction(FFrame& Stack, RESULT_DECL)
{
    const FName name = Stack.ReadName();
    UFunction* function = nullptr;
    for (UClass* c = Class; c && !function; c = c->GetSuperClass())
        function = c->FuncMap.FindRef(name);
    CallFunction(Stack, Result, function);
}

// 82305240
void UObject::execDelegateFunction(FFrame& Stack, RESULT_DECL)
{
    const BYTE isLocal = *Stack.Code++;
    const UProperty* property = Stack.ReadProperty();
    FScriptDelegate& delegate
        = *reinterpret_cast<FScriptDelegate*>((isLocal ? Stack.Locals : reinterpret_cast<BYTE*>(this)) + property->Offset);
    const FName name = Stack.ReadName();
    if (delegate.Object && delegate.Object->IsPendingKill())
        delegate = {};
    if (UObject* object = delegate.Object) {
        object->CallFunction(Stack, Result, object->FindFunctionChecked(delegate.FunctionName));
        return;
    }
    // no object: the function here of that name, or the body of the delegate itself
    CallFunction(Stack, Result, FindFunctionChecked(delegate.FunctionName == NAME_None ? name : delegate.FunctionName));
}

// 82305398
void UObject::execDelegateProperty(FFrame& Stack, RESULT_DECL)
{
    FScriptDelegate& delegate = *static_cast<FScriptDelegate*>(Result);
    delegate.FunctionName = Stack.ReadName();
    delegate.Object = delegate.FunctionName == NAME_None ? nullptr : this;
}

// 82305400
void UObject::execLetDelegate(FFrame& Stack, RESULT_DECL)
{
    GProperty = nullptr;
    GPropAddr = nullptr;
    GPropObject = nullptr;
    Stack.Step(Stack.Object, nullptr);
    FScriptDelegate* address = reinterpret_cast<FScriptDelegate*>(GPropAddr);
    FScriptDelegate value = {};
    Stack.Step(Stack.Object, &value);
    if (address)
        *address = value;
}

static UBOOL StepStructs(UObject* object, FFrame& stack)
{
    UStruct* type = static_cast<UStruct*>(stack.ReadObject());
    const INT size = Align(type->GetPropertiesSize(), type->MinAlignment);
    BYTE* a = static_cast<BYTE*>(STACK_VALUE(size));
    BYTE* b = static_cast<BYTE*>(STACK_VALUE(size));
    stack.Step(object, a);
    stack.Step(object, b);
    const UBOOL same = UStruct::CompareValues(type, a, b, 0);
    // the original leaves the memory of strings and arrays behind
    for (UProperty* p = type->ConstructorLink; p; p = p->ConstructorLinkNext) {
        p->DestroyValue(a + p->Offset);
        p->DestroyValue(b + p->Offset);
    }
    return same;
}

// 823054b8, 82305620
void UObject::execStructCmpEq(FFrame& Stack, RESULT_DECL) { *static_cast<UBOOL*>(Result) = StepStructs(this, Stack); }
void UObject::execStructCmpNe(FFrame& Stack, RESULT_DECL) { *static_cast<UBOOL*>(Result) = !StepStructs(this, Stack); }

// 82305790, 823057d0
void UObject::execIntConst(FFrame& Stack, RESULT_DECL) { *static_cast<INT*>(Result) = Stack.ReadInt(); }
void UObject::execFloatConst(FFrame& Stack, RESULT_DECL)
{
    memcpy(Result, Stack.Code, sizeof(FLOAT));
    Stack.Code += sizeof(FLOAT);
}

// the console uses the function of the int here
void UObject::execObjectConst(FFrame& Stack, RESULT_DECL) { *static_cast<UObject**>(Result) = Stack.ReadObject(); }

// 82305810
void UObject::execStringConst(FFrame& Stack, RESULT_DECL)
{
    FString text;
    for (; *Stack.Code; Stack.Code++)
        text.AppendChar(*Stack.Code);
    Stack.Code++;
    *static_cast<FString*>(Result) = text;
}

// 823058c8
void UObject::execUnicodeStringConst(FFrame& Stack, RESULT_DECL)
{
    FString text;
    while (const WORD c = Stack.ReadWord())
        text.AppendChar(static_cast<TCHAR>(c));
    *static_cast<FString*>(Result) = text;
}

void UObject::execNameConst(FFrame& Stack, RESULT_DECL) { *static_cast<FName*>(Result) = Stack.ReadName(); } // 82305980

// 8230b830, 8230b8e8
void UObject::execRotationConst(FFrame& Stack, RESULT_DECL)
{
    INT* rotation = static_cast<INT*>(Result);
    for (INT i = 0; i < 3; i++)
        rotation[i] = Stack.ReadInt();
}
void UObject::execVectorConst(FFrame& Stack, RESULT_DECL)
{
    memcpy(Result, Stack.Code, 3 * sizeof(FLOAT));
    Stack.Code += 3 * sizeof(FLOAT);
}

void UObject::execByteConst(FFrame& Stack, RESULT_DECL) { *static_cast<BYTE*>(Result) = *Stack.Code++; } // 823059c8
void UObject::execIntZero(FFrame&, RESULT_DECL) { *static_cast<INT*>(Result) = 0; }                      // 823059e8
void UObject::execIntOne(FFrame&, RESULT_DECL) { *static_cast<INT*>(Result) = 1; }                       // 823059f8
void UObject::execNoObject(FFrame&, RESULT_DECL) { *static_cast<UObject**>(Result) = nullptr; }
void UObject::execIntConstByte(FFrame& Stack, RESULT_DECL) { *static_cast<INT*>(Result) = *Stack.Code++; } // 82305a08

// 82305a28
void UObject::execDynamicCast(FFrame& Stack, RESULT_DECL)
{
    const UClass* c = static_cast<UClass*>(Stack.ReadObject());
    UObject* object = nullptr;
    Stack.Step(Stack.Object, &object);
    if (!c->HasAnyClassFlags(CLASS_Interface)) {
        *static_cast<UObject**>(Result) = object && object->IsA(c) ? object : nullptr;
        return;
    }
    FScriptInterface& result = *static_cast<FScriptInterface*>(Result);
    result = {};
    // a class lists only its own interfaces, those of its supers count too
    const UClass* lister = object ? object->Class : nullptr;
    while (lister && !lister->ImplementsInterface(c))
        lister = lister->GetSuperClass();
    if (!lister)
        return;
    result.Object = object;
    result.Interface = object->GetInterfaceAddress(c);
}

// 82305b78
void UObject::execMetaCast(FFrame& Stack, RESULT_DECL)
{
    const UClass* c = static_cast<UClass*>(Stack.ReadObject());
    UObject* object = nullptr;
    Stack.Step(Stack.Object, &object);
    UClass* value = Cast<UClass>(object);
    *static_cast<UObject**>(Result) = value && value->IsChildOf(c) ? value : nullptr;
}

// 82305c68
void UObject::execPrimitiveCast(FFrame& Stack, RESULT_DECL)
{
    const BYTE code = *Stack.Code++;
    (Stack.Object->*GCasts[code])(Stack, Result);
}

// 82305c98
void UObject::execInterfaceCast(FFrame& Stack, RESULT_DECL) { (Stack.Object->*GCasts[CST_ObjectToInterface])(Stack, Result); }

// 82310e38: calls a function whose value nobody wants
void UObject::execEatReturnValue(FFrame& Stack, RESULT_DECL)
{
    UProperty* property = Stack.ReadProperty();
    void* value = STACK_VALUE(property->GetSize());
    Stack.Step(Stack.Object, value);
    property->DestroyValue(value);
}

// 823142a0
void UObject::execNew(FFrame& Stack, RESULT_DECL)
{
    const auto step = [&](void* value) {
        GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
        Stack.Step(Stack.Object, value);
    };
    UObject* outer = nullptr;
    FString name(TEXT(""));
    INT flags = 0;
    UClass* c = nullptr;
    UObject* source = nullptr;
    step(&outer);
    step(&name);
    step(&flags);
    step(&c);
    step(&source);
    constexpr QWORD allowed = 0x0078400500000000;
    if (static_cast<QWORD>(static_cast<s64>(flags)) & ~allowed)
        Stack.Logf(TEXT("new: Flags %08X not allowed"), flags);
    for (UClass* parent = c; parent; parent = parent->GetSuperClass())
        if (parent->GetFName() == NAME_Actor) {
            Stack.Logf(NAME_ScriptWarning, TEXT("Attempt to create Actor subclass '%s' through 'new'; Use 'Spawn' instead"),
                *c->GetName());
            *static_cast<UObject**>(Result) = nullptr;
            return;
        }
    *static_cast<UObject**>(Result) = StaticConstructObject(c, outer ? outer : GObjTransientPkg,
        name.Len() ? FName(*name) : FName(NAME_None), static_cast<QWORD>(static_cast<s64>(flags)) & allowed, source, &Stack,
        source ? INVALID_OBJECT : nullptr);
}

// 82302b18
void UObject::execDebugInfo(FFrame& Stack, RESULT_DECL)
{
    constexpr INT version = 100;
    if (Stack.ReadInt() != version) {
        // not debug information
        Stack.Code -= sizeof(INT) + 1;
        return;
    }
    const INT line = Stack.ReadInt();
    const INT position = Stack.ReadInt();
    const BYTE opcode = *Stack.Code++;
    if (GDebugger)
        GDebugger->DebugInfo(this, &Stack, opcode, line, position);
}

// 82313fa8, 82313fd0, 82314000, 82314030, 82314060, 82314090, 823140c0, 823140f0, 82314120, 82314150, 82314180, 823141b0, 823141e0,
// 82314210, 82314240, 82314270: natives with a two byte token
template <INT High> void UObject::execHighNative(FFrame& Stack, RESULT_DECL)
{
    const BYTE low = *Stack.Code++;
    (this->*GNatives[High * 0x100 + low])(Stack, Result);
}

// 822edc38
UProperty* UFunction::GetReturnProperty()
{
    for (TFieldIterator<UProperty, CLASS_IsAUProperty> it(this); it && it->PropertyFlags & CPF_Parm; ++it)
        if (it->PropertyFlags & CPF_ReturnParm)
            return *it;
    return nullptr;
}

// 823171d8: reads the parameters of a call that is not made
void UObject::SkipFunction(FFrame& Stack, RESULT_DECL, UFunction* function)
{
    BYTE* locals = static_cast<BYTE*>(STACK_VALUE(function->PropertiesSize));
    UProperty* property = static_cast<UProperty*>(function->Children);
    for (; *Stack.Code != EX_EndFunctionParms; property = static_cast<UProperty*>(property->Next)) {
        GPropAddr = nullptr;
        GPropObject = nullptr;
        Stack.Step(Stack.Object, property->PropertyFlags & CPF_OutParm ? nullptr : locals + property->Offset);
    }
    Stack.Code++;
    if (*Stack.Code == EX_DebugInfo)
        Stack.Step(Stack.Object, nullptr);
    for (UProperty* p = function->ConstructorLink; p; p = p->ConstructorLinkNext)
        if (!(p->PropertyFlags & CPF_OutParm))
            p->DestroyValue(locals + p->Offset);
    UProperty* returned = function->GetReturnProperty();
    if (returned && Result)
        ClearReturnValue(returned, Result);
}

static void AddOutParm(FFrame& frame, FOutParmRec**& last, FOutParmRec* record, UProperty* property, BYTE* address)
{
    record->Property = property;
    record->Address = address;
    record->Next = nullptr;
    *last = record;
    last = &record->Next;
}

// 82317398
void UObject::CallFunction(FFrame& Stack, RESULT_DECL, UFunction* function)
{
    FScriptCallRecorder recorder(function);
    FTickTime time(function);
    if (function->iNative) {
        (this->*function->Func)(Stack, Result);
        return;
    }
    if (function->FunctionFlags & UFunction::FUNC_Native) {
        alignas(16) BYTE buffer[1024];
        if (ProcessRemoteFunction(function, buffer, &Stack))
            SkipFunction(Stack, Result, function);
        else
            (this->*function->Func)(Stack, Result);
        return;
    }
    if (!(function->FunctionFlags & UFunction::FUNC_Defined)) {
        SkipFunction(Stack, Result, function);
        return;
    }
    BYTE* locals = static_cast<BYTE*>(STACK_VALUE(function->PropertiesSize));
    FFrame frame;
    frame.Node = function;
    frame.Object = this;
    frame.Code = function->Script.GetData();
    frame.Locals = locals;
    frame.PreviousFrame = &Stack;
    frame.OutParms = nullptr;
    FOutParmRec** lastOutParm = &frame.OutParms;

    UProperty* property = static_cast<UProperty*>(function->Children);
    for (; *Stack.Code != EX_EndFunctionParms; property = static_cast<UProperty*>(property->Next)) {
        GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
        GPropAddr = nullptr;
        GPropObject = nullptr;
        BYTE* address = locals + property->Offset;
        if (property->PropertyFlags & CPF_OutParm) {
            Stack.Step(Stack.Object, nullptr);
            // without a variable the parameter is a local
            if (GPropAddr)
                address = GPropAddr;
            AddOutParm(frame, lastOutParm, static_cast<FOutParmRec*>(__builtin_alloca(sizeof(FOutParmRec))), property, address);
            if (!(property->PropertyFlags & CPF_Const))
                MarkDirty();
        } else {
            Stack.Step(Stack.Object, address);
            ConvertBoolParm(property, address);
        }
        if (property->PropertyFlags & CPF_OptionalParm) {
            if (GRuntimeUCFlags & RUC_SkippedOptionalParm)
                InitializeStruct(property, address);
            // the code of the function starts with the default values
            frame.Step(this, address);
            ConvertBoolParm(property, address);
        }
    }
    Stack.Code++;
    // optional parameters after the last one given
    for (; property && property->PropertyFlags & CPF_OptionalParm; property = static_cast<UProperty*>(property->Next)) {
        GPropAddr = nullptr;
        GPropObject = nullptr;
        BYTE* address = locals + property->Offset;
        if (property->PropertyFlags & CPF_OutParm)
            AddOutParm(frame, lastOutParm, static_cast<FOutParmRec*>(__builtin_alloca(sizeof(FOutParmRec))), property, address);
        frame.Step(this, address);
    }
    if (*Stack.Code == EX_DebugInfo)
        Stack.Step(Stack.Object, nullptr);

    for (UProperty* p = function->FirstStructWithDefaults; p; p = static_cast<UProperty*>(p->Next))
        InitializeStruct(p, locals + p->Offset);
    ProcessInternal(frame, Result);
    for (UProperty* p = function->ConstructorLink; p; p = p->ConstructorLinkNext)
        if (!(p->PropertyFlags & CPF_OutParm) || p->PropertyFlags & CPF_OptionalParm)
            p->DestroyValue(locals + p->Offset);
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
}

// 82317970
void UObject::ProcessInternal(FFrame& Stack, RESULT_DECL)
{
    UFunction* function = static_cast<UFunction*>(Stack.Node);
    const bool singular = (function->FunctionFlags & UFunction::FUNC_Singular) != 0;
    if (ProcessRemoteFunction(function, Stack.Locals, nullptr) || !IsProbing(function->GetFName())
        || (singular && HasAnyFlags(RF_InSingularFunc))) {
        if (UProperty* returned = function->GetReturnProperty())
            ClearReturnValue(returned, Result);
        return;
    }
    if (singular)
        ObjectFlags |= RF_InSingularFunc;
    alignas(16) BYTE buffer[1024];
    while (*Stack.Code != EX_Return)
        Stack.Step(Stack.Object, buffer);
    Stack.Code++;
    Stack.Step(Stack.Object, Result);
    if (*Stack.Code == EX_DebugInfo)
        Stack.Step(Stack.Object, Result);
    if (singular)
        ObjectFlags &= ~RF_InSingularFunc;
}

// 82317b68
void UObject::ProcessEvent(UFunction* function, void* parms, void*)
{
    if (!(function->FunctionFlags & (UFunction::FUNC_Native | UFunction::FUNC_Defined)))
        return;
    if (!IsProbing(function->GetFName()) || IsPendingKill() || function->iNative)
        return;
    if (function->FunctionFlags & UFunction::FUNC_Native && ProcessRemoteFunction(function, parms, nullptr))
        return;
    // port: an event whose body only returns, without a value, changes nothing (EDAY_EMPTY_EVENTS=1: called all the same)
    if (function->Script.Num() >= 2 && function->Script(0) == EX_Return && function->Script(1) == EX_Nothing && !(function->FunctionFlags & (UFunction::FUNC_Native | UFunction::FUNC_Net))) {
        static const bool all = std::getenv("EDAY_EMPTY_EVENTS") != nullptr;
        if (!all) {
            GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
            return;
        }
    }
    GScriptEntry++;
    {
        FScriptCallRecorder recorder(function);
        FTickTime time(function);
        BYTE* values = static_cast<BYTE*>(parms);
        BYTE* locals = static_cast<BYTE*>(STACK_VALUE(function->PropertiesSize));
        if (function->ParmsSize)
            memcpy(locals, values, function->ParmsSize);
        FFrame frame;
        frame.Node = function;
        frame.Object = this;
        frame.Code = function->Script.GetData();
        frame.Locals = locals;
        frame.PreviousFrame = nullptr;
        frame.OutParms = nullptr;
        if (function->FunctionFlags & UFunction::FUNC_HasOutParms) {
            FOutParmRec** last = &frame.OutParms;
            for (UProperty* p = static_cast<UProperty*>(function->Children);
                 p && (p->PropertyFlags & (CPF_Parm | CPF_ReturnParm)) == CPF_Parm; p = static_cast<UProperty*>(p->Next))
                if (p->PropertyFlags & CPF_OutParm)
                    AddOutParm(frame, last, static_cast<FOutParmRec*>(__builtin_alloca(sizeof(FOutParmRec))), p, values + p->Offset);
        }
        for (UProperty* p = function->FirstStructWithDefaults; p; p = static_cast<UProperty*>(p->Next))
            InitializeStruct(p, locals + p->Offset);

        void* result = function->ReturnValueOffset == UFunction::NoReturnValue ? nullptr : values + function->ReturnValueOffset;
        (this->*function->Func)(frame, result);

        for (UProperty* p = function->ConstructorLink; p; p = p->ConstructorLinkNext) {
            if (p->Offset >= function->ParmsSize)
                p->DestroyValue(locals + p->Offset);
            else if (!(p->PropertyFlags & CPF_OutParm))
                memcpy(values + p->Offset, locals + p->Offset, p->GetSize()); // the caller destroys it
        }
    }
    GScriptEntry--;
    GRuntimeUCFlags &= ~RUC_SkippedOptionalParm;
}

// 82317e80
void UObject::ProcessDelegate(FName name, FScriptDelegate* delegate, void* parms, void* result)
{
    if (delegate->FunctionName != NAME_None) {
        UObject* object = delegate->Object ? delegate->Object : this;
        if (!object->IsPendingKill()) {
            object->ProcessEvent(object->FindFunctionChecked(delegate->FunctionName), parms, result);
            return;
        }
    }
    if (name != NAME_None)
        ProcessEvent(FindFunctionChecked(name), parms, result);
}

// conversions between the types of script. the value follows the code.
template <class T> static T StepValue(FFrame& stack)
{
    T value{};
    stack.Step(stack.Object, &value);
    return value;
}
static FString& StringResult(void* result) { return *static_cast<FString*>(result); }
static UBOOL& BoolResult(void* result) { return *static_cast<UBOOL*>(result); }

// 82305cb0, 82305d18, 82305d90
void UObject::execByteToInt(FFrame& Stack, RESULT_DECL) { *static_cast<INT*>(Result) = StepValue<BYTE>(Stack); }
void UObject::execByteToBool(FFrame& Stack, RESULT_DECL) { BoolResult(Result) = StepValue<BYTE>(Stack) != 0; }
void UObject::execByteToFloat(FFrame& Stack, RESULT_DECL) { *static_cast<FLOAT*>(Result) = StepValue<BYTE>(Stack); }

// 82305e08: the name when the last variable was of an enum
void UObject::execByteToString(FFrame& Stack, RESULT_DECL)
{
    const BYTE value = StepValue<BYTE>(Stack);
    const UByteProperty* property = Cast<UByteProperty>(GProperty);
    if (property && property->Enum && value < property->Enum->Names.Num() - 1)
        StringResult(Result) = property->Enum->Names(value).ToString();
    else
        StringResult(Result) = Printf(TEXT("%i"), value);
}

// 82305f30, 82305f98, 82306018, 823060d0, 82306140, 823061b0, 82306230
void UObject::execIntToByte(FFrame& Stack, RESULT_DECL) { *static_cast<BYTE*>(Result) = static_cast<BYTE>(StepValue<INT>(Stack)); }
void UObject::execIntToFloat(FFrame& Stack, RESULT_DECL) { *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(StepValue<INT>(Stack)); }
void UObject::execIntToString(FFrame& Stack, RESULT_DECL) { StringResult(Result) = Printf(TEXT("%i"), StepValue<INT>(Stack)); }
void UObject::execBoolToByte(FFrame& Stack, RESULT_DECL) { *static_cast<BYTE*>(Result) = StepValue<UBOOL>(Stack) & 1; }
void UObject::execBoolToInt(FFrame& Stack, RESULT_DECL) { *static_cast<INT*>(Result) = StepValue<UBOOL>(Stack) & 1; }
void UObject::execBoolToFloat(FFrame& Stack, RESULT_DECL) { *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(StepValue<UBOOL>(Stack) & 1); }
void UObject::execBoolToString(FFrame& Stack, RESULT_DECL)
{
    StringResult(Result) = StepValue<UBOOL>(Stack) ? GTrueText : GFalseText;
}

// 823062c8, 82306348, 823063b8, 82306440
void UObject::execFloatToByte(FFrame& Stack, RESULT_DECL) { *static_cast<BYTE*>(Result) = static_cast<BYTE>(appTrunc(StepValue<FLOAT>(Stack))); }
void UObject::execFloatToInt(FFrame& Stack, RESULT_DECL) { *static_cast<INT*>(Result) = appTrunc(StepValue<FLOAT>(Stack)); }
void UObject::execFloatToBool(FFrame& Stack, RESULT_DECL) { BoolResult(Result) = StepValue<FLOAT>(Stack) != 0.f; }
void UObject::execFloatToString(FFrame& Stack, RESULT_DECL)
{
    StringResult(Result) = Printf(TEXT("%.4f"), static_cast<double>(StepValue<FLOAT>(Stack)));
}

// 82306500: the console has one function for both
void UObject::execObjectToBool(FFrame& Stack, RESULT_DECL) { BoolResult(Result) = StepValue<UObject*>(Stack) != nullptr; }
void UObject::execIntToBool(FFrame& Stack, RESULT_DECL) { BoolResult(Result) = StepValue<INT>(Stack) != 0; }

// 82306578
void UObject::execObjectToInterface(FFrame& Stack, RESULT_DECL)
{
    const UClass* c = Cast<UClass>(Stack.ReadObject());
    UObject* object = StepValue<UObject*>(Stack);
    FScriptInterface& result = *static_cast<FScriptInterface*>(Result);
    result.Object = object;
    result.Interface = object ? object->GetInterfaceAddress(c) : nullptr;
}

// 82306638, 82306738, 82306848
void UObject::execObjectToString(FFrame& Stack, RESULT_DECL) { StringResult(Result) = NameOf(StepValue<UObject*>(Stack)); }
void UObject::execInterfaceToString(FFrame& Stack, RESULT_DECL)
{
    const FScriptInterface value = StepValue<FScriptInterface>(Stack);
    StringResult(Result) = NameOf(value.Interface ? value.Object : nullptr);
}
void UObject::execInterfaceToBool(FFrame& Stack, RESULT_DECL)
{
    const FScriptInterface value = StepValue<FScriptInterface>(Stack);
    BoolResult(Result) = value.Object && value.Interface;
}

// 823068d8, 82306970, 82306a20
void UObject::execNameToBool(FFrame& Stack, RESULT_DECL) { BoolResult(Result) = StepValue<FName>(Stack) != NAME_None; }
void UObject::execNameToString(FFrame& Stack, RESULT_DECL) { StringResult(Result) = StepValue<FName>(Stack).ToString(); }
void UObject::execStringToName(FFrame& Stack, RESULT_DECL) { *static_cast<FName*>(Result) = FName(*StepValue<FString>(Stack)); }

// 82306b00, 82306bc0
void UObject::execStringToByte(FFrame& Stack, RESULT_DECL) { *static_cast<BYTE*>(Result) = static_cast<BYTE>(appAtoi(*StepValue<FString>(Stack))); }
void UObject::execStringToInt(FFrame& Stack, RESULT_DECL) { *static_cast<INT*>(Result) = appAtoi(*StepValue<FString>(Stack)); }

// 82306c80: the words, in english or the language of the game, or a number
void UObject::execStringToBool(FFrame& Stack, RESULT_DECL)
{
    const FString text = StepValue<FString>(Stack);
    if (!appStricmp(*text, TEXT("True")) || !appStricmp(*text, GTrueText))
        BoolResult(Result) = 1;
    else if (!appStricmp(*text, TEXT("False")) || !appStricmp(*text, GFalseText))
        BoolResult(Result) = 0;
    else
        BoolResult(Result) = appAtoi(*text) != 0;
}

// 82306de8
void UObject::execStringToFloat(FFrame& Stack, RESULT_DECL)
{
    *static_cast<FLOAT*>(Result) = static_cast<FLOAT>(CrtWtof(*StepValue<FString>(Stack)));
}

// up to three numbers with commas between
template <class T, class Convert> static void ReadThree(const FString& text, T* values, Convert convert)
{
    const TCHAR* s = *text;
    values[0] = values[1] = values[2] = 0;
    for (INT i = 0;;) {
        values[i] = convert(s);
        while (*s && *s != ',')
            s++;
        if (!*s || ++i == 3)
            return;
        s++;
    }
}

// 8230bf28, 8230c058, 8230c180, 8230c230
void UObject::execStringToVector(FFrame& Stack, RESULT_DECL)
{
    ReadThree(StepValue<FString>(Stack), &static_cast<FVector*>(Result)->X, [](const TCHAR* s) { return static_cast<FLOAT>(CrtWtof(s)); });
}
void UObject::execStringToRotator(FFrame& Stack, RESULT_DECL)
{
    ReadThree(StepValue<FString>(Stack), &static_cast<FRotator*>(Result)->Pitch, appAtoi);
}
void UObject::execVectorToBool(FFrame& Stack, RESULT_DECL)
{
    const FVector v = StepValue<FVector>(Stack);
    BoolResult(Result) = v.X != 0.f || v.Y != 0.f || v.Z != 0.f;
}
void UObject::execVectorToString(FFrame& Stack, RESULT_DECL)
{
    const FVector v = StepValue<FVector>(Stack);
    StringResult(Result) = Printf(TEXT("%.2f,%.2f,%.2f"), static_cast<double>(v.X), static_cast<double>(v.Y), static_cast<double>(v.Z));
}

// 8230c308, 8230c398, 8230c428, 8230c4e0
void UObject::execVectorToRotator(FFrame& Stack, RESULT_DECL) { *static_cast<FRotator*>(Result) = VectorRotation(StepValue<FVector>(Stack)); }
void UObject::execRotatorToBool(FFrame& Stack, RESULT_DECL)
{
    const FRotator r = StepValue<FRotator>(Stack);
    BoolResult(Result) = ((r.Pitch | r.Yaw | r.Roll) & 0xffff) != 0; // whole turns are nothing
}
void UObject::execRotatorToVector(FFrame& Stack, RESULT_DECL) { *static_cast<FVector*>(Result) = MakeRotationMatrix(StepValue<FRotator>(Stack)).XPlane; }
void UObject::execRotatorToString(FFrame& Stack, RESULT_DECL)
{
    const FRotator r = StepValue<FRotator>(Stack);
    StringResult(Result) = Printf(TEXT("%i,%i,%i"), r.Pitch, r.Yaw, r.Roll);
}

struct FTokenFunction {
    INT Token;
    Native Function;
};

static const FTokenFunction TokenFunctions[] = {
    { EX_LocalVariable, &UObject::execLocalVariable },
    { EX_InstanceVariable, &UObject::execInstanceVariable },
    { EX_DefaultVariable, &UObject::execDefaultVariable },
    { EX_Switch, &UObject::execSwitch },
    { EX_Jump, &UObject::execJump },
    { EX_JumpIfNot, &UObject::execJumpIfNot },
    { EX_Stop, &UObject::execStop },
    { EX_Assert, &UObject::execAssert },
    { EX_Case, &UObject::execCase },
    { EX_Nothing, &UObject::execNothing },
    { EX_GotoLabel, &UObject::execGotoLabel },
    { EX_EatReturnValue, &UObject::execEatReturnValue },
    { EX_Let, &UObject::execLet },
    { EX_DynArrayElement, &UObject::execDynArrayElement },
    { EX_New, &UObject::execNew },
    { EX_ClassContext, &UObject::execClassContext },
    { EX_MetaCast, &UObject::execMetaCast },
    { EX_LetBool, &UObject::execLetBool },
    { EX_EndFunctionParms, &UObject::execEndFunctionParms },
    { EX_Self, &UObject::execSelf },
    { EX_Context, &UObject::execContext },
    { EX_ArrayElement, &UObject::execArrayElement },
    { EX_VirtualFunction, &UObject::execVirtualFunction },
    { EX_FinalFunction, &UObject::execFinalFunction },
    { EX_IntConst, &UObject::execIntConst },
    { EX_FloatConst, &UObject::execFloatConst },
    { EX_StringConst, &UObject::execStringConst },
    { EX_ObjectConst, &UObject::execObjectConst },
    { EX_NameConst, &UObject::execNameConst },
    { EX_RotationConst, &UObject::execRotationConst },
    { EX_VectorConst, &UObject::execVectorConst },
    { EX_ByteConst, &UObject::execByteConst },
    { EX_IntZero, &UObject::execIntZero },
    { EX_IntOne, &UObject::execIntOne },
    { EX_True, &UObject::execIntOne },
    { EX_False, &UObject::execIntZero },
    { EX_NativeParm, &UObject::execNativeParm },
    { EX_NoObject, &UObject::execNoObject },
    { EX_IntConstByte, &UObject::execIntConstByte },
    { EX_BoolVariable, &UObject::execBoolVariable },
    { EX_DynamicCast, &UObject::execDynamicCast },
    { EX_Iterator, &UObject::execNothing },
    { EX_IteratorPop, &UObject::execNothing },
    { EX_StructCmpEq, &UObject::execStructCmpEq },
    { EX_StructCmpNe, &UObject::execStructCmpNe },
    { EX_UnicodeStringConst, &UObject::execUnicodeStringConst },
    { EX_StructMember, &UObject::execStructMember },
    { EX_DynArrayLength, &UObject::execDynArrayLength },
    { EX_GlobalFunction, &UObject::execGlobalFunction },
    { EX_PrimitiveCast, &UObject::execPrimitiveCast },
    { EX_DynArrayInsert, &UObject::execDynArrayInsert },
    { EX_ReturnNothing, &UObject::execReturnNothing },
    { EX_DynArrayRemove, &UObject::execDynArrayRemove },
    { EX_DebugInfo, &UObject::execDebugInfo },
    { EX_DelegateFunction, &UObject::execDelegateFunction },
    { EX_DelegateProperty, &UObject::execDelegateProperty },
    { EX_LetDelegate, &UObject::execLetDelegate },
    { EX_Conditional, &UObject::execConditional },
    { EX_DynArrayFind, &UObject::execDynArrayFind },
    { EX_DynArrayFindStruct, &UObject::execDynArrayFindStruct },
    { EX_LocalOutVariable, &UObject::execLocalOutVariable },
    { EX_DefaultParmValue, &UObject::execDefaultParmValue },
    { EX_EmptyParmValue, &UObject::execEmptyParmValue },
    { EX_InterfaceContext, &UObject::execInterfaceContext },
    { EX_InterfaceCast, &UObject::execInterfaceCast },
    { EX_EndOfScript, &UObject::execNothing },
    { EX_ExtendedNative + 0, &UObject::execHighNative<0> },
    { EX_ExtendedNative + 1, &UObject::execHighNative<1> },
    { EX_ExtendedNative + 2, &UObject::execHighNative<2> },
    { EX_ExtendedNative + 3, &UObject::execHighNative<3> },
    { EX_ExtendedNative + 4, &UObject::execHighNative<4> },
    { EX_ExtendedNative + 5, &UObject::execHighNative<5> },
    { EX_ExtendedNative + 6, &UObject::execHighNative<6> },
    { EX_ExtendedNative + 7, &UObject::execHighNative<7> },
    { EX_ExtendedNative + 8, &UObject::execHighNative<8> },
    { EX_ExtendedNative + 9, &UObject::execHighNative<9> },
    { EX_ExtendedNative + 10, &UObject::execHighNative<10> },
    { EX_ExtendedNative + 11, &UObject::execHighNative<11> },
    { EX_ExtendedNative + 12, &UObject::execHighNative<12> },
    { EX_ExtendedNative + 13, &UObject::execHighNative<13> },
    { EX_ExtendedNative + 14, &UObject::execHighNative<14> },
    { EX_ExtendedNative + 15, &UObject::execHighNative<15> },
};

static const FTokenFunction CastFunctions[] = {
    { CST_ByteToInt, &UObject::execByteToInt },
    { CST_ByteToBool, &UObject::execByteToBool },
    { CST_ByteToFloat, &UObject::execByteToFloat },
    { CST_ByteToString, &UObject::execByteToString },
    { CST_IntToByte, &UObject::execIntToByte },
    { CST_IntToBool, &UObject::execIntToBool },
    { CST_IntToFloat, &UObject::execIntToFloat },
    { CST_IntToString, &UObject::execIntToString },
    { CST_BoolToByte, &UObject::execBoolToByte },
    { CST_BoolToInt, &UObject::execBoolToInt },
    { CST_BoolToFloat, &UObject::execBoolToFloat },
    { CST_BoolToString, &UObject::execBoolToString },
    { CST_FloatToByte, &UObject::execFloatToByte },
    { CST_FloatToInt, &UObject::execFloatToInt },
    { CST_FloatToBool, &UObject::execFloatToBool },
    { CST_FloatToString, &UObject::execFloatToString },
    { CST_ObjectToBool, &UObject::execObjectToBool },
    { CST_ObjectToInterface, &UObject::execObjectToInterface },
    { CST_ObjectToString, &UObject::execObjectToString },
    { CST_InterfaceToString, &UObject::execInterfaceToString },
    { CST_InterfaceToBool, &UObject::execInterfaceToBool },
    { CST_NameToBool, &UObject::execNameToBool },
    { CST_NameToString, &UObject::execNameToString },
    { CST_StringToName, &UObject::execStringToName },
    { CST_StringToByte, &UObject::execStringToByte },
    { CST_StringToInt, &UObject::execStringToInt },
    { CST_StringToBool, &UObject::execStringToBool },
    { CST_StringToFloat, &UObject::execStringToFloat },
    { CST_StringToVector, &UObject::execStringToVector },
    { CST_StringToRotator, &UObject::execStringToRotator },
    { CST_VectorToBool, &UObject::execVectorToBool },
    { CST_VectorToString, &UObject::execVectorToString },
    { CST_VectorToRotator, &UObject::execVectorToRotator },
    { CST_RotatorToBool, &UObject::execRotatorToBool },
    { CST_RotatorToVector, &UObject::execRotatorToVector },
    { CST_RotatorToString, &UObject::execRotatorToString },
};

static const bool TokensRegistered = [] {
    for (const FTokenFunction& token : TokenFunctions)
        GRegisterNative(token.Token, token.Function);
    for (const FTokenFunction& cast : CastFunctions)
        GRegisterCast(cast.Token, cast.Function);
    return true;
}();
