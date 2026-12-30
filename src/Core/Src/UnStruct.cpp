// structs, classes and functions: how they are linked, loaded and how their values are stored.
#include "UnClass.h"
#include "UnObjectCollector.h"
#include "UnMisc.h"
#include "UnLinker.h"
#include "UnScript.h"

#include "Crt.h"

#include <cstdio>
#include <cstdlib>
#include <string>
#include <algorithm>
#include <cstdio>
#include <vector>

IMPLEMENT_CLASS(UFunction)
IMPLEMENT_CLASS(UScriptStruct)
IMPLEMENT_CLASS(UEnum)
IMPLEMENT_CLASS(UConst)

UProperty* GSerializedProperty; // 82bed210
UBOOL GIsGame;     // 82bf7a94

// sets GSerializedProperty for the time of one value
class FSerializedPropertyScope {
public:
    explicit FSerializedPropertyScope(UProperty* property) : Before(GSerializedProperty) { GSerializedProperty = property; }
    ~FSerializedPropertyScope() { GSerializedProperty = Before; }

private:
    UProperty* Before;
};

// 822ee7b0
static UScriptStruct* SuperStruct(const UScriptStruct* s) { return Cast<UScriptStruct>(s->SuperField); }

// development aid: EDAY_LAYOUT=file writes where script puts each property of a class or struct (layout.py compares them with the
// compiler's)
static void WriteLayout(UStruct* of)
{
    static FILE* const file = std::getenv("EDAY_LAYOUT") ? std::fopen(std::getenv("EDAY_LAYOUT"), "w") : nullptr;
    if (!file || (!Cast<UClass>(of) && !Cast<UScriptStruct>(of)))
        return;
    const auto text = [](const FString& from) {
        std::string to;
        for (const TCHAR* c = *from; *c; c++)
            to += static_cast<char>(*c);
        return to;
    };
    std::fprintf(file, "%s %s %d %d\n", Cast<UClass>(of) ? "class" : "struct", text(of->GetName()).c_str(), of->GetPropertiesSize(), of->MinAlignment);
    for (UField* field = of->Children; field && field->Outer == of; field = field->Next)
        if (field->Class->HasAnyClassFlags(CLASS_IsAUProperty))
            std::fprintf(file, " %s %d %d\n", text(field->GetName()).c_str(), static_cast<UProperty*>(field)->Offset, static_cast<UProperty*>(field)->GetSize());
    std::fflush(file);
}

// 822e9218
void UStruct::Link(FArchive& ar, UBOOL relinkExistingProperties)
{
    UProperty* previous = nullptr;
    if (relinkExistingProperties) {
        PropertiesSize = 0;
        MinAlignment = 1;
        if (UStruct* super = GetInheritanceSuper()) {
            ar.Preload(super);
            MinAlignment = super->MinAlignment;
            PropertiesSize = Align(super->GetPropertiesSize(), MinAlignment);
        }
        for (UField* field = Children; field; field = field->Next) {
            ar.Preload(field);
            if (field->Outer != this)
                break;
            if (!field->Class->HasAnyClassFlags(CLASS_IsAUProperty))
                continue;
            UProperty* property = static_cast<UProperty*>(field);
            // the table of a second base class: the compiler puts it into the room behind the parent's last member
            if (!previous && Cast<UClass>(this) && GetInheritanceSuper() && appStrfind(*field->GetName(), TEXT("VfTable")))
                PropertiesSize = GetInheritanceSuper()->GetPropertiesSize();
            property->Link(ar, previous);
            PropertiesSize = property->Offset + property->GetSize();
            MinAlignment = std::max(MinAlignment, property->GetMinAlignment());
            previous = property;
        }
        if (GetFName() == NAME_Matrix)
            MinAlignment = 16;
        else if (GetFName() == NAME_Color)
            MinAlignment = 4;
        else
            MinAlignment = std::max(MinAlignment, 4);
        // script declares these as words. they are one native value, whose size depends on the machine.
        const auto isNativeValue = [this](const TCHAR* name, INT size, INT alignment) {
            if (GetFName() != FName(name))
                return;
            PropertiesSize = size;
            MinAlignment = alignment;
        };
        if (Cast<UScriptStruct>(this)) {
            isNativeValue(TEXT("Pointer"), sizeof(void*), alignof(void*));
            isNativeValue(TEXT("QWord"), sizeof(QWORD), alignof(QWORD));
            isNativeValue(TEXT("Double"), sizeof(DOUBLE), alignof(DOUBLE));
        }
    } else {
        // native code has placed these: only the rest is computed
        for (UField* field = Children; field && field->Outer == this; field = field->Next) {
            if (!field->Class->HasAnyClassFlags(CLASS_IsAUProperty))
                continue;
            UProperty* property = static_cast<UProperty*>(field);
            UBoolProperty* flag = Cast<UBoolProperty>(property);
            const INT offset = property->Offset;
            const DWORD mask = flag ? flag->BitMask : 0;
            property->Link(ar, previous);
            property->Offset = offset;
            if (flag)
                flag->BitMask = mask;
            previous = property;
        }
    }
    WriteLayout(this);
    // the console turns the offsets of a color around here, so that B,G,R,A of script is A,R,G,B in memory. a little
    // endian word has them in the declared order already.

    UProperty** propertyEnd = &PropertyLink;
    UProperty** configEnd = &ConfigLink;
    UProperty** constructorEnd = &ConstructorLink;
    UProperty** refEnd = &RefLink;
    UProperty** componentEnd = &ComponentLink;
    for (FPropertyIterator it(this); it; ++it) {
        UProperty* property = *it;
        if (property->PropertyFlags & CPF_Component || property->IsA(UComponentProperty::StaticClass())) {
            *componentEnd = property;
            componentEnd = &property->ComponentLinkNext;
        }
        if (property->ContainsObjectReference()) {
            *refEnd = property;
            refEnd = &property->RefLinkNext;
        }
        if (property->PropertyFlags & CPF_NeedCtorLink) {
            *constructorEnd = property;
            constructorEnd = &property->ConstructorLinkNext;
        }
        if (property->PropertyFlags & CPF_Config) {
            *configEnd = property;
            configEnd = &property->ConfigLinkNext;
        }
        if (property->PropertyFlags & CPF_Net) {
            property->RepOwner = property;
            FArchive nothing;
            INT code = property->RepOffset;
            property->GetOwnerClass()->SerializeExpr(code, nothing);
        }
        *propertyEnd = property;
        propertyEnd = &property->PropertyLinkNext;
    }
    *propertyEnd = nullptr;
    *configEnd = nullptr;
    *constructorEnd = nullptr;
    *refEnd = nullptr;
    *componentEnd = nullptr;
}

// 822e97a0
static void SerializeBinProperty(UProperty* property, FArchive& ar, BYTE* data)
{
    FSerializedPropertyScope scope(property);
    for (INT i = 0; i < property->ArrayDim; i++)
        property->SerializeItem(ar, data + property->Offset + i * property->ElementSize);
}

// 822e9828
void UStruct::SerializeBin(FArchive& ar, BYTE* data, INT)
{
    if (ar.ArIsObjectReferenceCollector) {
        for (UProperty* p = RefLink; p; p = p->RefLinkNext)
            if (p->ShouldSerializeValue(ar))
                SerializeBinProperty(p, ar, data);
        return;
    }
    for (FPropertyIterator it(this); it; ++it)
        if (it->ShouldSerializeValue(ar))
            SerializeBinProperty(*it, ar, data);
}

// 822e9908
void UStruct::SerializeBinEx(FArchive& ar, BYTE* data, BYTE* defaults, INT defaultsSize)
{
    if (!defaults || !defaultsSize) {
        SerializeBin(ar, data, 0);
        return;
    }
    for (FPropertyIterator it(this); it; ++it) {
        if (!it->ShouldSerializeValue(ar))
            continue;
        for (INT i = 0; i < it->ArrayDim; i++) {
            const INT offset = it->Offset + i * it->ElementSize;
            const bool known = offset + it->ElementSize <= defaultsSize;
            if (it->Identical(data + offset, known ? defaults + offset : nullptr, ar.ArPortFlags))
                continue;
            FSerializedPropertyScope scope(*it);
            it->SerializeItem(ar, data + offset, 0, defaults + offset);
        }
    }
}

// what stands in front of a value that is stored by name
struct FPropertyTag {
    FName Type;         // 0x00
    UBOOL BoolValue;    // 0x08, a flag has no other value
    FName Name;         // 0x0c
    FName StructName;   // 0x14
    INT Size;           // 0x1c
    INT ArrayIndex;     // 0x20

    FPropertyTag() : BoolValue(0), Size(0), ArrayIndex(0) {}
    FPropertyTag(FArchive& saver, UProperty* property, INT index, BYTE* value, BYTE* defaults);
    void SerializeValue(FArchive& ar, UProperty* property, BYTE* value, INT maxReadBytes, BYTE* defaults) const;
};

// 820d9500: finds out how long a value is when it is saved
class FArchiveCountSize : public FArchive {
public:
    explicit FArchiveCountSize(FArchive& saver) : Size(0)
    {
        ArIsSaving = saver.ArIsSaving;
        ArIsPersistent = saver.ArIsPersistent;
        ArSerializingDefaults = saver.ArSerializingDefaults > 0;
    }
    void Serialize(void*, INT length) override { Size += length; } // 822e89e0
    // 822e88e8, 822e8950: an object is stored as one number and a name as two
    FArchive& operator<<(UObject*&) override
    {
        Size += 4;
        return *this;
    }
    FArchive& operator<<(FName&) override
    {
        Size += 8;
        return *this;
    }
    INT Size; // 0x6c
};

// 822e89f0
FPropertyTag::FPropertyTag(FArchive& saver, UProperty* property, INT index, BYTE* value, BYTE* defaults)
    : Type(property->GetID()), Name(property->GetFName()), ArrayIndex(index)
{
    if (const UStructProperty* structs = Cast<UStructProperty>(property))
        StructName = structs->Struct->GetFName();
    FArchiveCountSize counter(saver);
    SerializeValue(counter, property, value, 0, defaults);
    Size = counter.Size;
    const UBoolProperty* flag = Cast<UBoolProperty>(property);
    BoolValue = flag && *reinterpret_cast<DWORD*>(value) & flag->BitMask;
}

// 822e8c98
void FPropertyTag::SerializeValue(FArchive& ar, UProperty* property, BYTE* value, INT maxReadBytes, BYTE* defaults) const
{
    if (property->Class == UBoolProperty::StaticClass()) {
        if (ar.ArIsLoading) {
            UPropertyValue flag;
            flag.BoolValue = BoolValue;
            property->SetPropertyValue(value, flag);
        }
        return;
    }
    FSerializedPropertyScope scope(property);
    property->SerializeItem(ar, value, maxReadBytes, defaults);
}

// 822e8b90
static FArchive& operator<<(FArchive& ar, FPropertyTag& tag)
{
    // port: a level has hundreds of thousands of these, and each number would go through three archives. from a package they are
    // taken where they lie, as long as the whole tag is in one piece
    constexpr INT VER_NamesWithNumbers = 0x15b;
    ULinkerLoad* const linker = ar.ArIsLoading && ar.ArVer >= VER_NamesWithNumbers ? ar.GetLinker() : nullptr;
    const bool direct = linker && static_cast<FArchive*>(linker) == &ar;
    if (const BYTE* const name = direct ? ar.TakeInPlace(8) : nullptr)
        tag.Name = linker->NameAt(name);
    else
        ar << tag.Name;
    if (tag.Name == NAME_None)
        return ar;
    if (const BYTE* const rest = direct ? ar.TakeInPlace(16) : nullptr) {
        tag.Type = linker->NameAt(rest);
        tag.Size = NumberAt(ar, rest + 8);
        tag.ArrayIndex = NumberAt(ar, rest + 12);
    } else {
        ar << tag.Type;
        ar << tag.Size << tag.ArrayIndex;
    }
    if (tag.Type == NAME_StructProperty)
        ar << tag.StructName;
    if (tag.Type == NAME_BoolProperty)
        ar << tag.BoolValue;
    return ar;
}

// the components of an actor are made again from its class, only the class default object stores the list
static bool IsInstanceComponentList(UProperty* property, const UClass* defaultsClass, const BYTE* data)
{
    return !GIsGame && !(GUglyHackFlags & 0x10) && defaultsClass && property->GetFName() == NAME_Components
        && property->GetOwnerClass()->GetFName() == NAME_Actor
        && !reinterpret_cast<const UObject*>(data)->HasAnyFlags(RF_ClassDefaultObject);
}

static bool IsRawDistribution(UProperty* property)
{
    const UStructProperty* structs = Cast<UStructProperty>(property);
    return structs
        && (structs->Struct->GetFName() == NAME_RawDistributionFloat || structs->Struct->GetFName() == NAME_RawDistributionVector);
}

static void SaveTaggedProperties(UStruct* type, FArchive& ar, BYTE* data, UStruct* defaultsStruct, BYTE* defaults)
{
    const UClass* defaultsClass = Cast<UClass>(defaultsStruct);
    INT defaultsSize = 0;
    bool whole = false;
    if (defaultsClass) {
        if (const UObject* archetype = reinterpret_cast<UObject*>(data)->ObjectArchetype)
            defaultsSize = archetype->Class->ClassDefaultObject ? archetype->Class->GetPropertiesSize() : 0;
    } else if (const UScriptStruct* s = Cast<UScriptStruct>(defaultsStruct)) {
        defaultsSize = s->StructDefaults.Num();
        whole = (s->StructFlags & UScriptStruct::STRUCT_ExportWhole) != 0;
    }
    const bool compare = defaults || type->IsA(UClass::StaticClass());
    for (UProperty* p = type->PropertyLink; p; p = p->PropertyLinkNext) {
        if (!p->ShouldSerializeValue(ar) || IsInstanceComponentList(p, defaultsClass, data))
            continue;
        for (INT i = 0; i < p->ArrayDim; i++) {
            const INT offset = p->Offset + i * p->ElementSize;
            BYTE* other = defaults && offset + p->ElementSize <= defaultsSize ? defaults + offset : nullptr;
            if (compare && p->Identical(data + offset, other, ar.ArPortFlags))
                continue;
            if (whole)
                other = nullptr;
            FPropertyTag tag(ar, p, i, data + offset, other);
            ar << tag;
            tag.SerializeValue(ar, p, data + offset, 0, other);
        }
    }
    FName none(NAME_None);
    ar << none;
}

static UProperty* NextStored(UProperty* property, const FArchive& ar)
{
    for (property = property->PropertyLinkNext; property && !property->ShouldSerializeValue(ar);)
        property = property->PropertyLinkNext;
    return property;
}

static UProperty* FindFrom(UProperty* first, const UProperty* end, FName name)
{
    for (; first && first != end; first = first->PropertyLinkNext)
        if (first->GetFName() == name)
            return first;
    return nullptr;
}

// 822e9a78
void UStruct::SerializeTaggedProperties(FArchive& ar, BYTE* data, UStruct* defaultsStruct, BYTE* defaults)
{
    if (!ar.ArIsLoading) {
        SaveTaggedProperties(this, ar, data, defaultsStruct, defaults);
        return;
    }
    constexpr INT VER_SourceStateIsObject = 0xff, VER_StyleReference = 0x119, VER_RawDistributions = 0x12e;
    UClass* defaultsClass = Cast<UClass>(defaultsStruct);

    // the values are mostly stored in the order of the properties
    UProperty* property = PropertyLink;
    INT remaining = property ? property->ArrayDim : 0;
    bool advance = false;
    for (;;) {
        FPropertyTag tag;
        ar << tag;
        if (tag.Name == NAME_None)
            return;
        if (advance && --remaining <= 0) {
            property = NextStored(property, ar);
            remaining = property ? property->ArrayDim : 0;
        }
        if (!property || property->GetFName() != tag.Name) {
            UProperty* found = FindFrom(property, nullptr, tag.Name);
            property = found ? found : FindFrom(PropertyLink, property, tag.Name);
            remaining = property ? property->ArrayDim : 0;
        }
        advance = false;

        // before the raw kinds came in, a distribution was only the object
        const bool oldDistribution = ar.ArVer < VER_RawDistributions && tag.Type == NAME_ObjectProperty && property
            && IsRawDistribution(property);
        bool take = property && !(property->PropertyFlags & (CPF_EditorOnly | CPF_NotForConsole));
        if (!property && tag.Name == NAME_InitChild2StartBone && defaultsClass) {
            // one name became a list of them
            const UArrayProperty* list
                = Cast<UArrayProperty>(defaultsClass->FindField<UProperty, CLASS_IsAUProperty>(FName(TEXT("BranchStartBoneName"))));
            if (list && list->Inner->IsA(UNameProperty::StaticClass())) {
                FName name;
                ar << name;
                reinterpret_cast<TArray<FName>*>(data + list->Offset)->AddItem(name);
                continue;
            }
        }
        if (take && tag.Type == NAME_StrProperty && property->GetID() == NAME_NameProperty) {
            FString text;
            ar << text;
            *reinterpret_cast<FName*>(data + property->Offset + tag.ArrayIndex * property->ElementSize) = FName(*text);
            advance = true;
            continue;
        }
        take = take && (oldDistribution || tag.Type == property->GetID()) && tag.ArrayIndex < property->ArrayDim;
        if (take && !oldDistribution && tag.Type == NAME_StructProperty)
            take = tag.StructName == static_cast<UStructProperty*>(property)->Struct->GetFName();
        if (take && !property->ShouldSerializeValue(ar))
            take = ar.ArVer < VER_StyleReference && GetFName() == NAME_StyleDataReference
                && property->GetFName() == NAME_SourceStyle;
        if (!take || IsInstanceComponentList(property, defaultsClass, data)) {
            // (in blocks: byte by byte each one is a read of its own through all archives)
            BYTE skipped[512];
            for (INT left = tag.Size; left > 0; left -= static_cast<INT>(sizeof(skipped)))
                ar.Serialize(skipped, std::min(left, static_cast<INT>(sizeof(skipped))));
            continue;
        }

        BYTE* value = data + property->Offset + tag.ArrayIndex * property->ElementSize;
        if (oldDistribution) {
            property = static_cast<UStructProperty*>(property)->Struct->FindField<UObjectProperty, CLASS_IsAUObjectProperty>(
                FName(TEXT("Distribution")));
            value += property->Offset;
        }
        tag.SerializeValue(ar, property, value, tag.Size, nullptr);
        if (defaultsStruct && defaultsStruct->GetFName() == NAME_StyleDataReference && ar.ArVer < VER_SourceStateIsObject
            && tag.Name == NAME_SourceState) {
            UObject*& state = *reinterpret_cast<UObject**>(value);
            state = static_cast<UClass*>(state)->GetDefaultObject();
        }
        advance = true;
    }
}

// 822ea9a0
BYTE UStruct::SerializeExpr(INT& index, FArchive& ar)
{
    // code is packed: a number goes through a copy, in the byte order of the file
    const auto number = [&](auto value) {
        memcpy(&value, &Script(index), sizeof(value));
        ar << value;
        memcpy(&Script(index), &value, sizeof(value));
        index += sizeof(value);
    };
    const auto serialize = [&](INT length) {
        if (length == sizeof(DWORD))
            number(DWORD{});
        else if (length == sizeof(WORD))
            number(WORD{});
        else
            number(BYTE{});
    };
    const auto expression = [&](INT count = 1) {
        while (count--)
            SerializeExpr(index, ar);
    };
    const auto expressionsToEnd = [&] {
        while (SerializeExpr(index, ar) != EX_EndFunctionParms) {
        }
    };
    const auto object = [&] {
        UObject* value = ar.ArIsLoading ? nullptr : ReadScriptObject(&Script(index));
        ar << value;
        if (!ar.ArIsSaving)
            WriteScriptObject(&Script(index), value);
        index += ScriptObjectSize;
    };
    const auto name = [&] {
        FName value;
        if (!ar.ArIsLoading)
            memcpy(static_cast<void*>(&value), &Script(index), sizeof(value));
        ar << value;
        if (!ar.ArIsSaving)
            memcpy(&Script(index), &value, sizeof(value));
        index += sizeof(value);
        return value;
    };

    serialize(1);
    const BYTE token = Script(index - 1);
    if (token >= EX_FirstNative) {
        expressionsToEnd();
        return token;
    }
    if (token >= EX_ExtendedNative) {
        serialize(1);
        expressionsToEnd();
        return token;
    }
    switch (token) {
    case EX_LocalVariable:
    case EX_InstanceVariable:
    case EX_DefaultVariable:
    case EX_LocalOutVariable:
    case EX_EatReturnValue:
    case EX_ObjectConst:
    case EX_NativeParm:
    case EX_ReturnNothing:
        object();
        break;
    case EX_Switch:
    case EX_PrimitiveCast:
        serialize(1);
        expression();
        break;
    case EX_Jump:
        serialize(2);
        break;
    case EX_JumpIfNot:
    case EX_Skip:
        serialize(2);
        expression();
        break;
    case EX_Assert:
        serialize(2);
        serialize(1);
        expression();
        break;
    case EX_Case: {
        serialize(2);
        WORD next;
        memcpy(&next, &Script(index - 2), sizeof(next));
        if (next != 0xffff)
            expression();
        break;
    }
    case EX_LabelTable:
        while (name() != NAME_None)
            serialize(4);
        serialize(4);
        break;
    case EX_New:
        expression(4);
        break;
    case EX_DynArrayInsert:
    case EX_DynArrayRemove:
    case EX_DynArrayFindStruct:
        expression(3);
        break;
    case EX_Let:
    case EX_DynArrayElement:
    case EX_LetBool:
    case EX_ArrayElement:
    case EX_LetDelegate:
    case EX_DynArrayFind:
        expression(2);
        break;
    case EX_Return:
    case EX_GotoLabel:
    case EX_BoolVariable:
    case EX_DynArrayLength:
    case EX_InterfaceContext:
        expression();
        break;
    case EX_ClassContext:
    case EX_Context:
        expression();
        serialize(2);
        serialize(1);
        expression();
        break;
    case EX_MetaCast:
    case EX_DynamicCast:
    case EX_StructMember:
    case EX_InterfaceCast:
        object();
        expression();
        break;
    case EX_VirtualFunction:
    case EX_GlobalFunction:
        name();
        expressionsToEnd();
        break;
    case EX_FinalFunction:
        object();
        expressionsToEnd();
        break;
    case EX_IntConst:
    case EX_FloatConst:
        serialize(4);
        break;
    case EX_StringConst:
        do
            serialize(1);
        while (Script(index - 1));
        break;
    case EX_UnicodeStringConst:
        do
            serialize(2);
        while (Script(index - 1) || Script(index - 2));
        break;
    case EX_NameConst:
    case EX_DelegateProperty:
        name();
        break;
    case EX_RotationConst:
    case EX_VectorConst:
        serialize(4);
        serialize(4);
        serialize(4);
        break;
    case EX_ByteConst:
    case EX_IntConstByte:
        serialize(1);
        break;
    case EX_Iterator:
        expression();
        serialize(2);
        break;
    case EX_StructCmpEq:
    case EX_StructCmpNe:
        object();
        expression(2);
        break;
    case EX_DebugInfo:
        serialize(4);
        serialize(4);
        serialize(4);
        serialize(1);
        break;
    case EX_DelegateFunction:
        serialize(1);
        object();
        name();
        break;
    case EX_Conditional:
        expression();
        serialize(2);
        expression();
        serialize(2);
        expression();
        break;
    case EX_DefaultParmValue:
        serialize(2);
        expression();
        serialize(1);
        break;
    default:
        break;
    }
    return token;
}

// 822ea720
void UStruct::Serialize(FArchive& ar)
{
    UField::Serialize(ar);
    ar << ScriptText;
    SerializeObject(ar, Children);
    ar << CppText;
    ar << Line << TextPos;

    INT size = Script.Num();
    ar << size;
    if (ar.ArIsSaving && size) {
        if (Script(size - 1) != EX_EndOfScript)
            size = Script.AddItem(EX_EndOfScript) + 1;
    } else if (ar.ArIsLoading) {
        Script.Empty(size);
        Script.AddZeroed(size);
    }
    for (INT index = 0; index < size;)
        SerializeExpr(index, ar);

    if (ar.ArIsLoading) {
        ScriptObjectReferences.Empty();
        FArchiveObjectReferenceCollector collector(ScriptObjectReferences);
        for (INT index = 0; index < Script.Num();)
            SerializeExpr(index, collector);
        Link(ar, 1);
    }
}

// 822ebe38: a function that has a local struct with defaults must set it up on every call
void UStruct::PropagateStructDefaults()
{
    for (UField* field = Children; field; field = field->Next) {
        if (!field->Class->HasAnyClassFlags(CLASS_IsAUFunction))
            continue;
        UFunction* function = static_cast<UFunction*>(field);
        for (const UField* f = function->Children; f; f = f->Next) {
            if (!f->Class->HasAnyClassFlags(CLASS_IsAUStructProperty))
                continue;
            const UStructProperty* local = static_cast<const UStructProperty*>(f);
            if (!(local->PropertyFlags & CPF_Parm) && local->Struct->StructDefaults.Num() > 0) {
                function->FunctionFlags |= UFunction::FUNC_HasDefaults;
                break;
            }
        }
    }
}

// 822ebd40
void UStruct::InstanceComponentTemplates(BYTE* data, const BYTE* defaults, UObject* owner, FObjectInstancingGraph* graph)
{
    for (const UProperty* p = ComponentLink; p; p = p->ComponentLinkNext)
        p->InstanceComponents(data + p->Offset, defaults ? defaults + p->Offset : nullptr, owner, graph);
}

// 822ebdb8
void UStruct::InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph)
{
    for (const UProperty* p = RefLink; p; p = p->RefLinkNext)
        if (p->ContainsInstancedObjectProperty())
            p->InstanceSubobjects(static_cast<BYTE*>(data) + p->Offset, static_cast<const BYTE*>(defaults) + p->Offset, owner,
                graph);
}

// 82318a10
UBOOL UStruct::CompareValues(UStruct* type, const BYTE* a, const BYTE* b, DWORD portFlags)
{
    for (FPropertyIterator it(type); it; ++it)
        for (INT i = 0; i < it->ArrayDim; i++) {
            const INT offset = it->Offset + i * it->ElementSize;
            if (!it->Identical(a + offset, b ? b + offset : nullptr, portFlags))
                return 0;
        }
    return 1;
}

// 822ebf60
void UScriptStruct::AllocateStructDefaults()
{
    const INT size = Align(GetPropertiesSize(), MinAlignment);
    StructDefaults.Empty(size);
    StructDefaults.AddZeroed(size);
}

// 822ec1b8
void UScriptStruct::FinishDestroy()
{
    DefaultStructPropText = TEXT("");
    UStruct::FinishDestroy();
}

// 822ec008
void UScriptStruct::Serialize(FArchive& ar)
{
    UStruct::Serialize(ar);
    ar << StructFlags;
    UScriptStruct* super = SuperStruct(this);
    BYTE* superDefaults = super ? super->StructDefaults.GetData() : nullptr;
    ar.ArSerializingDefaults++;
    if (ar.ArIsLoading || ar.ArIsSaving) {
        if (ar.ArIsLoading)
            AllocateStructDefaults();
        SerializeTaggedProperties(ar, StructDefaults.GetData(), static_cast<UStruct*>(SuperField), superDefaults);
    } else {
        ar.CountBytes(StructDefaults.ArrayNum, StructDefaults.ArrayMax);
        SerializeBin(ar, StructDefaults.GetData(), 0);
    }
    ar.ArSerializingDefaults--;
}

static void InitializeStructMembers(UStruct* type, BYTE* defaults, QWORD excluded)
{
    for (UField* field = type->Children; field; field = field->Next) {
        if (!field->Class->HasAnyClassFlags(CLASS_IsAUStructProperty))
            continue;
        UStructProperty* property = static_cast<UStructProperty*>(field);
        if (property->PropertyFlags & excluded)
            continue;
        property->Struct->PropagateStructDefaults();
        property->InitializeValue(defaults + property->Offset);
    }
}

// 822ec110
void UScriptStruct::PropagateStructDefaults()
{
    if (BYTE* defaults = StructDefaults.GetData())
        InitializeStructMembers(this, defaults, 0);
    UStruct::PropagateStructDefaults();
}

// 822ed538
void UClass::PropagateStructDefaults()
{
    if (UObject* defaults = GetDefaultObject())
        InitializeStructMembers(this, reinterpret_cast<BYTE*>(defaults), CPF_Native);
    UStruct::PropagateStructDefaults();
}

// 824105b0
void UEnum::Serialize(FArchive& ar)
{
    UField::Serialize(ar);
    ar << Names;
}
// 822edea0
void UConst::Serialize(FArchive& ar)
{
    UField::Serialize(ar);
    ar << Value;
}

// 822eda88
void UFunction::Serialize(FArchive& ar)
{
    UStruct::Serialize(ar);
    ar.Field34 = 1;
    ar << iNative << OperPrecedence << FunctionFlags;
    if (FunctionFlags & FUNC_Net)
        ar << RepOffset;
    if (ar.ArIsLoading) {
        NumParms = 0;
        ParmsSize = 0;
        ReturnValueOffset = NoReturnValue;
        // the parameters come first
        for (UField* field = Children; field && field->Class->HasAnyClassFlags(CLASS_IsAUProperty); field = field->Next) {
            UProperty* property = static_cast<UProperty*>(field);
            if (property->PropertyFlags & CPF_Parm) {
                NumParms++;
                ParmsSize = static_cast<WORD>(property->Offset + property->GetSize());
                if (property->PropertyFlags & CPF_ReturnParm)
                    ReturnValueOffset = static_cast<WORD>(property->Offset);
            } else if (!(FunctionFlags & FUNC_HasDefaults)) {
                break;
            } else if (const UStructProperty* local = Cast<UStructProperty>(property)) {
                if (local->Struct->StructDefaults.Num()) {
                    FirstStructWithDefaults = property;
                    break;
                }
            }
        }
    }
    ar << FriendlyName;
}

NativeLookup GNativeLookups[MaxNativeLookups]; // 82bec5e8

// asks every native class that has functions for script
static const void* FindNative(const char* name)
{
    for (const NativeLookup lookup : GNativeLookups)
        if (lookup)
            if (const void* found = lookup(name))
                return found;
    return nullptr;
}

static std::vector<char> Narrow(const FString& text)
{
    std::vector<char> narrow(text.Len() + 1);
    for (INT i = 0; i < text.Len(); i++)
        narrow[i] = static_cast<char>(text(i));
    return narrow;
}

constexpr BYTE CLASSPLATFORM_Console = 0x4;
static bool IsForConsole(const UClass* c) { return !c->ClassPlatformFlags || c->ClassPlatformFlags & CLASSPLATFORM_Console; }

// 822edcf0
void UFunction::Bind()
{
    UClass* owner = GetOwnerClass();
    if (!(FunctionFlags & FUNC_Native) || owner->HasAnyClassFlags(CLASS_Interface) || !IsForConsole(owner)) {
        Func = &UObject::ProcessInternal;
    } else if (iNative) {
        Func = GNatives[iNative];
    } else {
        const FString name = Printf(TEXT("int%s%sexec%s"), owner->GetPrefixCPP(), *owner->GetName(), *GetName());
        if (const void* found = FindNative(Narrow(name).data()))
            Func = *static_cast<const Native*>(found);
    }
}

// 822ec238
void UState::Serialize(FArchive& ar)
{
    UStruct::Serialize(ar);
    ar.Field34 = 1;
    ar << ProbeMask << IgnoreMask << LabelTableOffset << StateFlags;
    ar << FuncMap;
    if (ar.ArIsLoading)
        GFunctionEpoch++;
}

static void SkipOldClassId(FArchive& ar)
{
    // 82456d80
    DWORD id[4];
    for (DWORD& part : id)
        ar << part;
}

// 822ecf60
void UClass::Serialize(FArchive& ar)
{
    constexpr INT VER_NoComponentNames = 0xf8, VER_NoComponentList = 0x10b, VER_PlatformFlags = 0x114, VER_InterfaceMap = 0x120;
    UState::Serialize(ar);
    ar << ClassFlags;
    if (ar.ArIsLoading && ar.ArVer < VER_PlatformFlags)
        SkipOldClassId(ar);
    else
        ar << ClassPlatformFlags;
    SerializeObject(ar, ClassWithin);
    ar << ClassConfigName;
    ar << HideCategories;
    if (ar.ArIsLoading && ar.ArVer < VER_NoComponentNames) {
        TMap<UObject*, FName> names;
        ar << names;
    }
    if (ar.ArIsLoading && ar.ArVer < VER_NoComponentList) {
        TArray<UObject*> components;
        ar << components;
    }
    ar << ComponentNameToDefaultObjectMap;
    if (ar.ArIsLoading && ar.ArVer < VER_InterfaceMap) {
        TArray<UObject*> interfaces;
        ar << interfaces;
        for (INT i = 0; i < interfaces.Num(); i++) {
            const FName name(*Printf(TEXT("VfTable_I%s"), *interfaces(i)->GetName()), FNAME_Find);
            Interfaces.Set(static_cast<UClass*>(interfaces(i)),
                name != NAME_None ? FindField<UProperty, CLASS_IsAUProperty>(name) : nullptr);
        }
    } else {
        ar << Interfaces;
    }
    ar << AutoExpandCategories;

    ar.ArSerializingDefaults++;
    if (ar.ArIsLoading) {
        ar << ClassDefaultObject;
        ClassUnique = 0;
    } else if (!ar.ArIgnoreArchetypeRef) {
        ar << ClassDefaultObject;
    } else if (ClassDefaultObject) {
        ClassDefaultObject->Serialize(ar);
    }
    ar.ArSerializingDefaults--;
}

// 822ecc00
void UClass::PostLoad()
{
    UField::PostLoad();
    Bind();
    if (SuperField)
        SuperField->ConditionalPostLoad();
}

// 822ecb88
void UClass::FinishDestroy()
{
    NetFields.Empty();
    ClassDefaultObject = nullptr;
    ClassHeaderFilename = TEXT("");
    UStruct::FinishDestroy();
}

// 822ec7b0
void UClass::Bind()
{
    if (!ClassConstructor && ObjectFlags & RF_Native && IsForConsole(this))
        if (const void* found = FindNative(Narrow(Printf(TEXT("autoclass%s"), *GetName())).data()))
            ClassConstructor = (*static_cast<UClass* const*>(found))->ClassConstructor;
    if (!ClassConstructor && SuperField) {
        SuperField->Bind();
        ClassConstructor = GetSuperClass()->ClassConstructor;
    }
}

// 822ecc50
void UClass::Link(FArchive& ar, UBOOL relinkExistingProperties)
{
    UStruct::Link(ar, relinkExistingProperties);

    // what is sent over the network: the values of the supers come first
    NetFields.Empty();
    if (SuperField)
        ClassReps = GetSuperClass()->ClassReps;
    else
        ClassReps.Empty();
    for (UField* field = Children; field; field = field->Next) {
        if (UProperty* property = Cast<UProperty>(field)) {
            if (!(property->PropertyFlags & CPF_Net))
                continue;
            NetFields.AddItem(property);
            if (property->Outer == this) {
                property->RepIndex = static_cast<WORD>(ClassReps.Num());
                for (INT i = 0; i < property->ArrayDim; i++)
                    ClassReps.AddItem({ property, i });
            }
        } else if (UFunction* function = Cast<UFunction>(field)) {
            if (function->FunctionFlags & UFunction::FUNC_Net && !function->SuperField)
                NetFields.AddItem(function);
        }
    }
    // both ends must have the same order: that of the file
    if (!GUseSeekFreePackageMap)
        std::stable_sort(NetFields.GetData(), NetFields.GetData() + NetFields.Num(), [](const UField* a, const UField* b) {
            return a->Linker && b->Linker && a->LinkerIndex < b->LinkerIndex;
        });

    if (relinkExistingProperties)
        for (UField* field = Children; field; field = field->Next)
            if (field->Class->HasAnyClassFlags(CLASS_IsAUProperty))
                static_cast<UProperty*>(field)->EmitReferenceInfo(ReferenceTokenStream, 0);
    NeedsDefaultProperties = !PropertyLink && !(GUglyHackFlags & 2);
}

// 822ec950
const TCHAR* UClass::GetPrefixCPP() const
{
    for (const UField* c = this; c; c = c->SuperField)
        if (c->GetFName() == NAME_Actor)
            return TEXT("A");
    return TEXT("U");
}

void FObjectInstancingGraph::AddComponent(UObject* source, UObject* copy)
{
    // 82411ac0
    if (!source)
        return;
    if (copy)
        SourceToDestinationMap.Set(source, copy);
    if (!source->HasAnyFlags(RF_ClassDefaultObject))
        ComponentMap.Set(source, copy);
}

// 824113f8
FName TemplateNameOf(const UComponent* component)
{
    return component->TemplateName != NAME_None ? component->TemplateName : component->GetFName();
}

// 82411620
UComponent* FObjectInstancingGraph::GetInstancedComponent(UComponent* source, UComponent* current, UObject* owner)
{
    if (!source || !current || !InstanceComponents)
        return KeepComponent();
    // a component that is based on the one in the template is the owner's already, others are made from the template's
    if (!UpdatingArchetype) {
        const UObject* base = source->ObjectArchetype;
        while (base && base != current)
            base = base->ObjectArchetype;
        if (base)
            current = source;
    }
    bool inSource = !SourceRoot;
    for (const UObject* o = source->Outer; o && !inSource; o = o->Outer)
        inSource = o == SourceRoot;
    if (!inSource && !(SourceRoot && current->Outer == owner->ObjectArchetype))
        return KeepComponent();

    if (UObject** made = ComponentMap.Find(source)) {
        UComponent* component = static_cast<UComponent*>(*made);
        if (component) {
            if (Field1C && component->Class->HasAnyClassFlags(CLASS_HasComponents))
                component->ConditionalPostLoadSubobjects(this);
            return component;
        }
    }

    if (current != source && current->Outer == owner && !UpdatingArchetype) {
        // the owner has its own, which only gets its template again
        if (current->TemplateName == NAME_None)
            return current;
        current->MarkPackageDirty();
        current->SetArchetype(source);
        current->TemplateOwnerClass
            = source->Outer->HasAnyFlags(RF_ClassDefaultObject) ? source->Outer->Class : source->TemplateOwnerClass;
        current->TemplateName = source->TemplateName;
        return current;
    }

    // distributions are no longer made for each owner
    if (current->IsA(UDistributionFloat::StaticClass()) || current->IsA(UDistributionVector::StaticClass()))
        return nullptr;
    const UBOOL forClient = source->NeedsLoadForClient(), forServer = source->NeedsLoadForServer();
    if (GUglyHackFlags & 0x40 || !((GIsClient && forClient) || (GIsServer && forServer)))
        return nullptr;

    UObject* outer = nullptr;
    if (UObject** found = SourceToDestinationMap.Find(source->Outer))
        outer = *found;
    if (!outer && UpdatingArchetype == 1) {
        outer = source->Outer->ObjectArchetype;
        SourceToDestinationMap.Set(source->Outer, outer);
    }
    FName name = NAME_None;
    if (UpdatingArchetype)
        name = current != source ? current->GetFName() : TemplateNameOf(source);
    else if (CreatingArchetype)
        name = TemplateNameOf(source);
    UObject* archetype = current->ObjectArchetype;
    UComponent* copy = static_cast<UComponent*>(UObject::StaticConstructObject(current->Class,
        outer == KeepComponent() ? UObject::GObjTransientPkg : outer, name, outer->ObjectFlags & 0x500000400ull, source, GError,
        DestinationRoot, this));
    if (CreatingArchetype && !Field1C) {
        copy->SetArchetype(archetype);
        copy->TemplateName = TemplateNameOf(source);
    }
    AddComponent(source, copy);
    return copy;
}

// 822ec8e0
UComponent* UClass::FindComponent(FName name, UBOOL recursive)
{
    if (UObject* const component = ComponentNameToDefaultObjectMap.FindRef(name))
        return static_cast<UComponent*>(component);
    return ClassDefaultObject ? ClassDefaultObject->FindComponent(name, recursive) : nullptr;
}

// 822eca20: the name for the editor from the localization files, else the name of the class
FString UClass::GetDescription() const
{
    const FString description = Localize(TEXT("Objects"), *GetName(), TEXT("Descriptions"), nullptr, 1);
    return description.Len() ? description : GetName();
}
