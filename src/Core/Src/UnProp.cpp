// the properties of the simple kinds, of objects and of names and strings. containers are in UnPropStruct.cpp.
#include "UnMisc.h"
#include "UnNet.h"

#include "Crt.h"

IMPLEMENT_CLASS(UProperty)
IMPLEMENT_CLASS(UByteProperty)
IMPLEMENT_CLASS(UIntProperty)
IMPLEMENT_CLASS(UBoolProperty)
IMPLEMENT_CLASS(UFloatProperty)
IMPLEMENT_CLASS(UObjectProperty)
IMPLEMENT_CLASS(UComponentProperty)
IMPLEMENT_CLASS(UClassProperty)
IMPLEMENT_CLASS(UInterfaceProperty)
IMPLEMENT_CLASS(UNameProperty)
IMPLEMENT_CLASS(UStrProperty)

template <class T> static T& As(void* data) { return *static_cast<T*>(data); }
template <class T> static const T& As(const void* data) { return *static_cast<const T*>(data); }

static bool IsDigit(TCHAR c) { return c >= '0' && c <= '9'; }
static INT HexValue(TCHAR c)
{
    if (IsDigit(c))
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    return c >= 'A' && c <= 'F' ? c - 'A' + 10 : 0;
}
// 82334cd8, with the letters of latin-1
static bool IsAlnum(TCHAR c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || IsDigit(c) || (c >= 0xc0 && c <= 0xff) || c == 0x9f
        || c == 0x8c || c == 0x9c;
}

// 82430a50
void UProperty::StaticConstructor()
{
    for (UProperty** link : { &PropertyLinkNext, &ConfigLinkNext, &ConstructorLinkNext, &RefLinkNext, &RepOwner,
             &ComponentLinkNext })
        Class->EmitObjectReference(OffsetIn(this, link));
}

// 82430b10
void UProperty::Serialize(FArchive& ar)
{
    UField::Serialize(ar);
    ar << ArrayDim << PropertyFlags << Category;
    if (PropertyFlags & CPF_Net)
        ar << RepOffset;
    if (ar.ArIsLoading) {
        Offset = 0;
        ConstructorLinkNext = nullptr;
    }
}

// the end of every Link
void UProperty::PlaceValue(INT elementSize)
{
    ElementSize = elementSize;
    const INT alignment = GetMinAlignment();
    Offset = (static_cast<UField*>(Outer)->GetPropertiesSize() + alignment - 1) & ~(alignment - 1);
}

// 82430eb0
UBOOL UProperty::NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const
{
    SerializeItem(ar, data);
    return 1;
}

// 82430e18
void UProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    memcpy(dest, src, ElementSize);
}

// 82430e30
void UProperty::CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner,
    FObjectInstancingGraph* graph) const
{
    for (INT i = 0; i < ArrayDim; i++)
        CopySingleValue(static_cast<BYTE*>(dest) + i * ElementSize, static_cast<const BYTE*>(src) + i * ElementSize,
            subobjectRoot, destOwner, graph);
}

// 82430f10
UBOOL UProperty::Port(DWORD portFlags) const
{
    if (GetSize() <= 0 || (Category == NAME_None && PropertyFlags & (CPF_Native | CPF_Transient)))
        return 0;
    if (GetFName() == NAME_Class && const_cast<UProperty*>(this)->GetOwnerClass() == UObject::StaticClass())
        return 0;
    return !(portFlags & 0x80) || (PropertyFlags & CPF_Component);
}

// 82431010
FName UProperty::GetID() const { return Class->GetFName(); }

// 822ef620
UBOOL UProperty::ShouldSerializeValue(const FArchive& ar) const
{
    return !(PropertyFlags & CPF_Native)
        && !(PropertyFlags & CPF_Transient && ar.ArIsPersistent && ar.ArSerializingDefaults <= 0)
        && !(PropertyFlags & CPF_NotForSave && ar.ArIsSaving)
        && !(PropertyFlags & CPF_DuplicateTransient && ar.ArPortFlags & PPF_Duplicate);
}

// 82430bc8
UBOOL UProperty::ValidateImportFlags(FOutputDevice* errors) const
{
    if (!(PropertyFlags & (CPF_Config | CPF_Localized)))
        return 1;
    const TCHAR* kind = !(PropertyFlags & CPF_Config) ? TEXT("localized")
        : !(PropertyFlags & CPF_Localized)            ? TEXT("config")
                                                      : TEXT("config/localized");
    const FString message = Printf(TEXT("Import failed for '%s': property is %s (Check to see if the property is listed in "
                                        "the DefaultProperties.  It should only be listed in the specific .ini/.int file)"),
        *GetName(), kind);
    if (errors)
        errors->Logf(*message);
    else
        GWarn->Logf(NAME_Warning, *message);
    return 0;
}

// 82430748
const TCHAR* UProperty::ReadToken(const TCHAR* text, FString& token, UBOOL dottedNames)
{
    if (*text == '"') {
        for (text++; *text && *text != '"' && *text != '\n' && *text != '\r';) {
            if (*text != '\\') {
                token.AppendChar(*text++);
            } else if (text[1] == '\\') {
                token += TEXT("\\");
                text += 2;
            } else if (text[1] == '"') {
                token.AppendChar('"');
                text += 2;
            } else {
                // two hexadecimal digits
                const INT code = HexValue(text[1]) * 16 + HexValue(text[2]);
                token = Printf(TEXT("%s%c"), *token, code);
                text += 3;
            }
        }
        return *text == '"' ? text + 1 : nullptr;
    }
    // a character that starts no name is added but not passed
    if (!IsAlnum(*text)) {
        token.AppendChar(*text);
        return text;
    }
    for (; IsAlnum(*text) || *text == '_' || *text == '-' || (dottedNames && *text == '.'); text++)
        token.AppendChar(*text);
    return text;
}

// 82436660
void UByteProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Enum)); }

// 82437170
void UByteProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, Enum);
}

// 82431138
UBOOL UByteProperty::Identical(const void* a, const void* b, DWORD) const { return As<BYTE>(a) == (b ? As<BYTE>(b) : 0); }

// 82431170
void UByteProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const { ar.Serialize(value, sizeof(BYTE)); }

static INT CeilLogTwo(DWORD value)
{
    INT bits = 0;
    while (bits < 32 && (1ull << bits) < value)
        bits++;
    return bits;
}

// 82431190: no more bits than the enum needs
UBOOL UByteProperty::NetSerializeItem(FArchive& ar, UPackageMap*, void* data) const
{
    ar.SerializeBits(data, Enum ? CeilLogTwo(Enum->Names.Num() - 1) : 8);
    return 1;
}

// 82431248
void UByteProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject*, DWORD) const
{
    if (!Enum)
        text += *appItoa(*value);
    else if (*value >= Enum->Names.Num() - 1)
        text += TEXT("(INVALID)");
    else
        text += *Enum->Names(*value).ToString();
}

// 82431360
const TCHAR* UByteProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject*, FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    if (Enum) {
        FString token;
        text = ReadToken(text, token);
        if (!text)
            return nullptr;
        const FName name(*token, FNAME_Find);
        if (name != NAME_None)
            for (INT i = 0; i < Enum->Names.Num(); i++)
                if (Enum->Names(i) == name) {
                    *data = static_cast<BYTE>(i);
                    return text;
                }
    }
    if (!IsDigit(*text))
        return nullptr;
    *data = static_cast<BYTE>(appAtoi(text));
    while (IsDigit(*text))
        text++;
    return text;
}

// 82431600, 82431620
UBOOL UByteProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.ByteValue = *address;
    return address != nullptr;
}
UBOOL UByteProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        *address = value.ByteValue;
    return address != nullptr;
}

// 82431100, 82431110
void UByteProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<BYTE>(dest) = As<BYTE>(src);
}
void UByteProperty::CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    memcpy(dest, src, ArrayDim);
}

// 82431538, 824315a8
UBOOL UByteProperty::HasValue(const BYTE* data, DWORD portFlags) const { return IsCovered(portFlags) && *data != 0; }
void UByteProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        *data = 0;
}

// 824316f8
UBOOL UIntProperty::Identical(const void* a, const void* b, DWORD) const { return As<INT>(a) == (b ? As<INT>(b) : 0); }
// 82432ae8
void UIntProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const { ar << As<INT>(value); }
// 82431730
UBOOL UIntProperty::NetSerializeItem(FArchive& ar, UPackageMap*, void* data) const
{
    ar << As<INT>(data);
    return 1;
}
// 824317a8
void UIntProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject*, DWORD) const
{
    text += *Printf(TEXT("%i"), As<INT>(value));
}

// 82431838
const TCHAR* UIntProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject*, FOutputDevice* errors) const
{
    if ((portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors)) || !text)
        return nullptr;
    const TCHAR* start = text;
    if (!appStrnicmp(text, TEXT("0x"), 2)) {
        for (text += 2; HexValue(*text) || *text == '0';)
            text++;
    } else {
        while (*text == '-' || *text == '+')
            text++;
        while (IsDigit(*text))
            text++;
    }
    As<INT>(data) = CrtWcstoi(start, nullptr, 0);
    return text;
}

// 82434248, 82434268
UBOOL UIntProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.IntValue = As<INT>(address);
    return address != nullptr;
}
UBOOL UIntProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        As<INT>(address) = value.IntValue;
    return address != nullptr;
}

// 824316b8, 824316c8
void UIntProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<INT>(dest) = As<INT>(src);
}
void UIntProperty::CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    memcpy(dest, src, GetSize());
}

// 82433840, 824338b0
UBOOL UIntProperty::HasValue(const BYTE* data, DWORD portFlags) const { return IsCovered(portFlags) && As<INT>(data) != 0; }
void UIntProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        As<INT>(data) = 0;
}

void UBoolProperty::SetBit(void* data, UBOOL set) const
{
    DWORD& word = As<DWORD>(data);
    word = set ? word | BitMask : word & ~BitMask;
}

// 82432488
void UBoolProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    if (!ar.ArIsLoading && !ar.ArIsSaving)
        ar << BitMask;
}

// 824323b8: takes the next bit of the flag before it. the first flag has the highest bit on the console and the lowest
// one here, as the compilers place bit fields.
void UBoolProperty::Link(FArchive& ar, UProperty* previous)
{
    constexpr DWORD FirstBit = 1;
    const UBoolProperty* before = Cast<UBoolProperty>(previous);
    if (static_cast<UField*>(Outer)->MergeBools() && before && before->BitMask << 1) {
        ElementSize = sizeof(DWORD);
        Offset = before->Offset;
        BitMask = before->BitMask << 1;
    } else {
        PlaceValue(sizeof(DWORD));
        BitMask = FirstBit;
    }
}

// 824327a0
UBOOL UBoolProperty::Identical(const void* a, const void* b, DWORD) const
{
    return !((As<DWORD>(a) ^ (b ? As<DWORD>(b) : 0)) & BitMask);
}

// 824327d0
void UBoolProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const
{
    BYTE set = (As<DWORD>(value) & BitMask) != 0;
    ar << set;
    SetBit(value, set);
}

// 82432868
UBOOL UBoolProperty::NetSerializeItem(FArchive& ar, UPackageMap*, void* data) const
{
    BYTE set = (As<DWORD>(data) & BitMask) != 0;
    ar.SerializeBits(&set, 1);
    SetBit(data, set);
    return 1;
}

TCHAR GTrueText[64] = { 'T', 'r', 'u', 'e' };
TCHAR GFalseText[64] = { 'F', 'a', 'l', 's', 'e' };
TCHAR GYesText[64] = { 'Y', 'e', 's' };
TCHAR GNoText[64] = { 'N', 'o' };
TCHAR GNoneText[64] = { 'N', 'o', 'n', 'e' };

// 82432530
void UBoolProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject*, DWORD portFlags) const
{
    const bool set = (As<DWORD>(value) & BitMask) != 0;
    if (portFlags & PPF_Localized)
        text += set ? GTrueText : GFalseText;
    else
        text += set ? TEXT("True") : TEXT("False");
}

// 82432610
const TCHAR* UBoolProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject*, FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    FString token;
    text = ReadToken(text, token);
    if (!text)
        return nullptr;
    if (!appStricmp(*token, TEXT("1")) || !appStricmp(*token, TEXT("True")) || !appStricmp(*token, GTrueText))
        SetBit(data, 1);
    else if (!appStricmp(*token, TEXT("0")) || !appStricmp(*token, TEXT("False")) || !appStricmp(*token, GFalseText))
        SetBit(data, 0);
    else
        return nullptr;
    return text;
}

// 824329f8, 82432a30
UBOOL UBoolProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.BoolValue = (As<DWORD>(address) & BitMask) != 0;
    return address != nullptr;
}
UBOOL UBoolProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        SetBit(address, value.BoolValue);
    return address != nullptr;
}

// 82432908
void UBoolProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    SetBit(dest, (As<DWORD>(src) & BitMask) != 0);
}

// 82432928, 82432990
UBOOL UBoolProperty::HasValue(const BYTE* data, DWORD portFlags) const
{
    return IsCovered(portFlags) && (As<DWORD>(data) & BitMask) != 0;
}
void UBoolProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        SetBit(data, 0);
}

// 82432ab8
UBOOL UFloatProperty::Identical(const void* a, const void* b, DWORD) const { return As<FLOAT>(a) == (b ? As<FLOAT>(b) : 0.f); }
void UFloatProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const { SerializeNumber(ar, *static_cast<FLOAT*>(value)); }
UBOOL UFloatProperty::NetSerializeItem(FArchive& ar, UPackageMap*, void* data) const
{
    ar.Serialize(data, sizeof(FLOAT));
    return 1;
}
// 82432b40
void UFloatProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject*, DWORD) const
{
    text += *Printf(TEXT("%f"), As<FLOAT>(value));
}

// 82432be0
const TCHAR* UFloatProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject*, FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    const auto isPart = [](TCHAR c) { return c == '+' || c == '-' || c == '.' || IsDigit(c); };
    if (!isPart(*text))
        return nullptr;
    As<FLOAT>(data) = static_cast<FLOAT>(CrtWtof(text));
    while (isPart(*text))
        text++;
    return *text == 'f' || *text == 'F' ? text + 1 : text;
}

// 82432d80, 82432da0
UBOOL UFloatProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.FloatValue = As<FLOAT>(address);
    return address != nullptr;
}
UBOOL UFloatProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        As<FLOAT>(address) = value.FloatValue;
    return address != nullptr;
}

// 82432a78, 82432a88
void UFloatProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    memcpy(dest, src, sizeof(FLOAT));
}
void UFloatProperty::CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    memcpy(dest, src, GetSize());
}

// 82432cc0, 82432d28
UBOOL UFloatProperty::HasValue(const BYTE* data, DWORD portFlags) const { return IsCovered(portFlags) && As<FLOAT>(data) != 0.f; }
void UFloatProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        As<FLOAT>(data) = 0.f;
}

void UObjectProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &PropertyClass)); }
void UObjectProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, PropertyClass);
}

static FString NameOrNone(const UObject* object) { return object ? object->GetName() : FString(TEXT("None")); }

// 82433398
FString UObjectProperty::GetCPPMacroType(FString& extended) const
{
    extended = Printf(TEXT("%s%s"), PropertyClass->GetPrefixCPP(), *NameOrNone(PropertyClass));
    return FString(TEXT("OBJECT"));
}
// 824332b8
FString UObjectProperty::GetCPPType(FString*, DWORD) const
{
    return Printf(TEXT("class %s%s*"), PropertyClass->GetPrefixCPP(), *NameOrNone(PropertyClass));
}

// 82432dc0: an object edited in place belongs to its owner, which must copy it
void UObjectProperty::Link(FArchive& ar, UProperty* previous)
{
    PlaceValue(sizeof(UObject*));
    if (PropertyFlags & CPF_EditInline && PropertyFlags & CPF_ExportObject && !(PropertyFlags & CPF_Component))
        PropertyFlags |= CPF_NeedCtorLink;
}

// 82433238
UBOOL UObjectProperty::Identical(const void* a, const void* b, DWORD) const
{
    return (a ? As<UObject*>(a) : nullptr) == (b ? As<UObject*>(b) : nullptr);
}
// 82433280
void UObjectProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const { ar << As<UObject*>(value); }
// 82433298
UBOOL UObjectProperty::NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const
{
    return map->SerializeObject(ar, PropertyClass, As<UObject*>(data));
}

static UObject* Outermost(UObject* object)
{
    while (object && object->Outer)
        object = object->Outer;
    return object;
}

// 82434678, for objects and interfaces
static void ExportObject(FString& text, UObject* object, UObject* parent, DWORD portFlags)
{
    if (!object) {
        text += TEXT("None");
        return;
    }
    FString name;
    UBOOL simple = 0;
    if (portFlags & PPF_SimpleObjectText && parent) {
        const UObject* package = Outermost(parent);
        for (const UObject* o = object->Outer; o && !simple; o = o->Outer)
            simple = o == package;
    }
    if (simple)
        name = object->GetName();
    else
        name = object->GetPathName(portFlags & PPF_Duplicate ? Outermost(parent) : nullptr);
    text += *Printf(TEXT("%s'%s'"), *NameOrNone(object->Class), *name);
}

void UObjectProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject* parent, DWORD portFlags) const
{
    ExportObject(text, As<UObject*>(value), parent, portFlags);
}

// 822b44a0: on the console objects are loaded with the package they are in, so this only looks for them
UObject* StaticLoadObject(UClass* c, UObject* outer, const TCHAR* path)
{
    FString name(path);
    UObject::ResolveName(outer, name, 1, 1);
    return outer ? UObject::StaticFindObjectFast(c, outer, FName(*name), 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading) : nullptr;
}

// 822b4598
UClass* StaticLoadClass(UClass* base, UObject* outer, const TCHAR* path)
{
    UClass* found = static_cast<UClass*>(StaticLoadObject(UClass::StaticClass(), outer, path));
    if (found && !found->IsChildOf(base))
        appErrorf(*LocalizeError(TEXT("LoadClassMismatch")), *UObject::GetFullName(found), *UObject::GetFullName(base));
    return found;
}

// 824336e0
UObject* UObjectProperty::FindImportedObject(UObject* parent, UClass* c, const TCHAR* text, UBOOL tryLastName)
{
    UObject* found = nullptr;
    for (UObject* outer = parent; outer && !found; outer = outer->Outer)
        found = StaticFindObject(c, outer, text);
    if (!found)
        found = StaticFindObject(c, ANY_PACKAGE, text);
    if (!found) {
        const TCHAR* dot = nullptr;
        for (const TCHAR* s = text; *s; s++)
            if (*s == '.')
                dot = s;
        if (dot && tryLastName)
            found = FindImportedObject(parent, c, dot + 1, 0);
        if (dot && !found)
            found = StaticLoadObject(c, nullptr, text);
    }
    // an object that is private to an other package cannot be used
    if (found && !found->HasAnyFlags(RF_Public) && parent && Outermost(found) != Outermost(parent))
        return nullptr;
    return found;
}

// 824334c0
const TCHAR* UObjectProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
    FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    FString token;
    text = ReadToken(text, token, 1);
    if (!text)
        return nullptr;
    UObject*& value = As<UObject*>(data);
    if (!appStricmp(*token, TEXT("None"))) {
        value = nullptr;
        return text;
    }
    while (*text == ' ')
        text++;
    const UBOOL tryLastName = (portFlags & PPF_AttemptNonQualifiedSearch) != 0;
    if (*text != '\'') {
        value = FindImportedObject(parent, PropertyClass, *token, tryLastName);
    } else {
        // Class'Path'
        FString path;
        text = ReadToken(text + 1, path, 1);
        if (!text || *text++ != '\'')
            return nullptr;
        UClass* c = static_cast<UClass*>(StaticFindObject(UClass::StaticClass(), ANY_PACKAGE, *token));
        if (!c || !c->IsChildOf(PropertyClass))
            return nullptr;
        value = FindImportedObject(parent, c, *path, tryLastName);
    }
    if (value && !value->Class->IsChildOf(PropertyClass))
        value = nullptr;
    return value ? text : nullptr;
}

UBOOL UObjectProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.ObjectValue = As<UObject*>(address);
    return address != nullptr;
}
UBOOL UObjectProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        As<UObject*>(address) = value.ObjectValue;
    return address != nullptr;
}
void UObjectProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<UObject*>(dest) = As<UObject*>(src);
}

constexpr QWORD RF_Template = RF_ClassDefaultObject | RF_ArchetypeObject;
// the flags a copy takes over from its owner
constexpr QWORD RF_InstanceInherit = 0x500000400ull;

static UBOOL IsInTemplate(const UObject* object)
{
    for (; object; object = object->Outer)
        if (object->HasAnyFlags(RF_Template))
            return 1;
    return 0;
}

// 82432fb8: an owned object is copied for the new owner
void UObjectProperty::CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner,
    FObjectInstancingGraph* graph) const
{
    UObject** to = static_cast<UObject**>(dest);
    UObject* const* from = static_cast<UObject* const*>(src);
    if (!(PropertyFlags & CPF_NeedCtorLink) || !destOwner || GUglyHackFlags & 1 || (graph && !graph->Field18)) {
        for (INT i = 0; i < ArrayDim; i++)
            to[i] = from[i];
        return;
    }
    for (INT i = 0; i < ArrayDim; i++) {
        UObject* source = from[i];
        if (!source) {
            to[i] = nullptr;
            continue;
        }
        UBOOL makesArchetype = destOwner->HasAnyFlags(RF_ArchetypeObject) && !IsInTemplate(source);
        UBOOL updatesArchetype = (GUglyHackFlags & 4) != 0;
        if (graph) {
            makesArchetype = makesArchetype && graph->IsCreatingArchetype(1);
            updatesArchetype = updatesArchetype && graph->UpdatingArchetype;
        }
        // an archetype made from an instance is based on what the instance was based on
        FName name = NAME_None;
        UObject* archetype = nullptr;
        if (makesArchetype) {
            archetype = source->ObjectArchetype;
            if (updatesArchetype) {
                name = archetype->GetFName();
                archetype = archetype->ObjectArchetype;
            }
        }
        UObject* copy = StaticConstructObject(source->Class, destOwner, name, destOwner->ObjectFlags & RF_InstanceInherit, source,
            GError, subobjectRoot, graph);
        to[i] = copy;
        if (makesArchetype) {
            copy->SetArchetype(archetype);
            if (UComponent* component = Cast<UComponent>(copy)) {
                const UComponent* base = static_cast<UComponent*>(archetype);
                component->TemplateOwnerClass = base->TemplateOwnerClass;
                component->TemplateName = base->TemplateName;
            }
        }
    }
}

UBOOL UObjectProperty::HasValue(const BYTE* data, DWORD portFlags) const { return IsCovered(portFlags) && As<UObject*>(data); }
void UObjectProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        As<UObject*>(data) = nullptr;
}

// 82432e68: replaces an object that still belongs to the template of the owner
void UObjectProperty::InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const
{
    if (!(PropertyFlags & CPF_NeedCtorLink))
        return;
    UObject** values = static_cast<UObject**>(data);
    UObject* const* templates = static_cast<UObject* const*>(defaults);
    for (INT i = 0; i < ArrayDim; i++) {
        UObject* value = values[i];
        UObject* source = templates[i];
        if (!IsInTemplate(value))
            continue;
        if (value != source) {
            // the value may come from an archetype further up
            if (!owner->ObjectArchetype->HasAnyFlags(RF_ArchetypeObject) || !source)
                continue;
            const UObject* base = source->ObjectArchetype;
            while (base && base != value)
                base = base->ObjectArchetype;
            if (!base || (graph && graph->UpdatingArchetype))
                continue;
        }
        values[i] = StaticConstructObject(value->Class, owner, NAME_None, owner->ObjectFlags & RF_InstanceInherit, source, GError,
            graph ? graph->DestinationRoot : owner, graph);
    }
}

// the reference token stream: kind in bits 16 to 23, how many levels end after it in the top byte
enum EReferenceToken : DWORD {
    GCRT_Object = 1 << 16,
    GCRT_PersistentObject = 2 << 16, // never cleared when the object goes
    GCRT_ArrayObject = 3 << 16,
    GCRT_ArrayStruct = 4 << 16, // the element size and where to go on follow
    GCRT_FixedArray = 5 << 16,  // the element size and the count follow
    GCRT_ScriptDelegate = 7 << 16,
};

static void BeginFixedArray(const UProperty* property, TArray<DWORD>& tokens, INT baseOffset)
{
    if (property->ArrayDim > 1) {
        tokens.AddItem(GCRT_FixedArray | ((property->Offset + baseOffset) & 0xffff));
        tokens.AddItem(property->ElementSize);
        tokens.AddItem(property->ArrayDim);
    }
}
static void EndLevel(TArray<DWORD>& tokens) { tokens(tokens.Num() - 1) += 1 << 24; }

static void EmitReference(const UProperty* property, TArray<DWORD>& tokens, INT baseOffset, DWORD kind)
{
    BeginFixedArray(property, tokens, baseOffset);
    tokens.AddItem(kind | ((property->Offset + baseOffset) & 0xffff));
    if (property->ArrayDim > 1)
        EndLevel(tokens);
}

// 82444568
void UObjectProperty::EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const
{
    const bool persistent = Outer->GetFName() == FName(NAME_Object)
        && (GetFName() == FName(NAME_Outer) || GetFName() == FName(NAME_ObjectArchetype));
    EmitReference(this, tokens, baseOffset, persistent ? GCRT_PersistentObject : GCRT_Object);
}
// 82444ae8
void UInterfaceProperty::EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const
{
    EmitReference(this, tokens, baseOffset, GCRT_Object);
}
// 82444ba8
void UDelegateProperty::EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const
{
    EmitReference(this, tokens, baseOffset, GCRT_ScriptDelegate);
}

// 82444730
void UArrayProperty::EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const
{
    if (!Inner->ContainsObjectReference())
        return;
    const DWORD at = (Offset + baseOffset) & 0xffff;
    if (Inner->IsA(UObjectProperty::StaticClass())) {
        tokens.AddItem(GCRT_ArrayObject | at);
        return;
    }
    const bool isStruct = Inner->IsA(UStructProperty::StaticClass()), isInterface = Inner->IsA(UInterfaceProperty::StaticClass());
    if (!isStruct && !isInterface && !Inner->IsA(UDelegateProperty::StaticClass()))
        return;
    tokens.AddItem(GCRT_ArrayStruct | at);
    tokens.AddItem(Inner->ElementSize);
    const INT skip = tokens.AddItem(0xdeadbabe);
    if (isStruct)
        Inner->EmitReferenceInfo(tokens, 0);
    else
        tokens.AddItem(isInterface ? GCRT_Object : GCRT_ScriptDelegate);
    EndLevel(tokens);
    const DWORD levels = tokens(tokens.Num() - 1) >> 24;
    tokens(skip) = (levels - 1) << 24 | ((tokens.Num() - skip) & 0xffffff);
}

// 824449f8
void UStructProperty::EmitReferenceInfo(TArray<DWORD>& tokens, INT baseOffset) const
{
    if (!ContainsObjectReference())
        return;
    BeginFixedArray(this, tokens, baseOffset);
    for (const UProperty* p = Struct->PropertyLink; p; p = p->PropertyLinkNext)
        p->EmitReferenceInfo(tokens, Offset + baseOffset);
    if (ArrayDim > 1)
        EndLevel(tokens);
}

// 82433a70
static UBOOL CompareComponents(const UComponent* a, const UComponent* b, DWORD portFlags)
{
    if (a->Class != b->Class)
        return 0;
    UBOOL deep = (portFlags & PPF_DeepComparison) != 0;
    if (portFlags & PPF_DeepCompareInstances) {
        const UBOOL aIsTemplate = IsInTemplate(a), bIsTemplate = IsInTemplate(b);
        deep = deep || aIsTemplate != bIsTemplate;
        // an instance without a template is only itself
        if ((!aIsTemplate && a->TemplateName == NAME_None) || (!bIsTemplate && b->TemplateName == NAME_None))
            return a == b;
    }
    if (!deep)
        return a == b;
    for (UProperty* p = a->Class->PropertyLink; p; p = p->PropertyLinkNext) {
        const UBOOL counts = portFlags & PPF_EditOnlyComparison ? (p->PropertyFlags & CPF_Edit) != 0
                                                                : p->Port() && p->GetOwnerClass() != UObject::StaticClass();
        for (INT i = 0; counts && i < p->ArrayDim; i++) {
            const INT offset = p->Offset + i * p->ElementSize;
            if (!p->Identical(reinterpret_cast<const BYTE*>(a) + offset, reinterpret_cast<const BYTE*>(b) + offset, portFlags))
                return 0;
        }
    }
    return a->AreNativePropertiesIdenticalTo(b);
}

// 82433f48
UBOOL UComponentProperty::Identical(const void* a, const void* b, DWORD portFlags) const
{
    const UComponent* left = a ? As<UComponent*>(a) : nullptr;
    const UComponent* right = b ? As<UComponent*>(b) : nullptr;
    if (left == right)
        return 1;
    if (!left || !right || GUglyHackFlags & 0x10)
        return 0;
    return CompareComponents(left, right, portFlags);
}

// 82433d90: inside a class default object a component goes by its template name
void UComponentProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent,
    DWORD portFlags) const
{
    if (parent && !parent->HasAnyFlags(RF_ClassDefaultObject)) {
        UObjectProperty::ExportTextItem(text, value, defaults, parent, portFlags);
        return;
    }
    UComponent* component = As<UComponent*>(value);
    if (!component)
        text += TEXT("None");
    else if (parent && component->TemplateName != NAME_None)
        text += *component->TemplateName.ToString();
    else
        text += *component->GetPathName(portFlags & PPF_Duplicate ? Outermost(parent) : nullptr);
}

// 82433fe0
const TCHAR* UComponentProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
    FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    const UObject* defaults = parent;
    while (defaults && !defaults->HasAnyFlags(RF_ClassDefaultObject))
        defaults = defaults->Outer;
    if (!defaults)
        return UObjectProperty::ImportText(text, data, portFlags, parent, errors);

    FString token;
    text = ReadToken(text, token, 1);
    if (!text)
        return nullptr;
    UObject*& value = As<UObject*>(data);
    value = nullptr;
    if (!appStricmp(*token, TEXT("None")))
        return text;
    if (defaults->Class)
        if (UObject** found = defaults->Class->ComponentNameToDefaultObjectMap.Find(FName(*token, FNAME_Find)))
            if (*found && (*found)->IsA(PropertyClass))
                value = *found;
    return value ? text : nullptr;
}

// 82433c80
void UComponentProperty::InstanceComponents(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const
{
    if (PropertyFlags & CPF_Native)
        return;
    UComponent** values = static_cast<UComponent**>(data);
    UComponent* const* templates = static_cast<UComponent* const*>(defaults);
    for (INT i = 0; i < ArrayDim; i++) {
        UComponent* value = values[i];
        if (!value)
            continue;
        UComponent* source = templates ? templates[i] : nullptr;
        UComponent* current = value;
        if (!source) {
            source = value;
            // a component of an object the owner was made from does not carry over
            const UObject* base = owner->ObjectArchetype;
            while (base && value->Outer != base)
                base = base->ObjectArchetype;
            if (base) {
                values[i] = nullptr;
                continue;
            }
        } else if (graph->UpdatingArchetype) {
            UComponent* archetype = Cast<UComponent>(value->ObjectArchetype);
            if (!archetype->HasAnyFlags(RF_ClassDefaultObject))
                current = archetype;
        }
        UComponent* instance = graph->GetInstancedComponent(source, current, owner);
        if (instance != FObjectInstancingGraph::KeepComponent())
            values[i] = instance;
    }
}

// 82433908
void UClassProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &MetaClass)); }

// 82433940
void UClassProperty::Serialize(FArchive& ar)
{
    UObjectProperty::Serialize(ar);
    SerializeObject(ar, MetaClass);
}

// 82433a20
FString UClassProperty::GetCPPMacroType(FString& extended) const
{
    extended = TEXT("UClass");
    return FString(TEXT("OBJECT"));
}

// 824339a8
const TCHAR* UClassProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
    FOutputDevice* errors) const
{
    text = UObjectProperty::ImportText(text, data, portFlags, parent, errors);
    if (text) {
        // the class must come from the one the property asks for
        UObject*& value = As<UObject*>(data);
        if (value && (value->Class != UClass::StaticClass() || !MetaClass || !static_cast<UClass*>(value)->IsChildOf(MetaClass)))
            value = nullptr;
    }
    return text;
}

void UInterfaceProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &InterfaceClass)); }
void UInterfaceProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, InterfaceClass);
}

FString UInterfaceProperty::NativeInterfaceName() const
{
    const UClass* c = InterfaceClass;
    while (c && !c->HasAnyClassFlags(CLASS_Native))
        c = c->GetSuperClass();
    return NameOrNone(c);
}

// 824342c8
FString UInterfaceProperty::GetCPPMacroType(FString& extended) const
{
    extended = Printf(TEXT("I%s"), *NativeInterfaceName());
    return FString(TEXT("TINTERFACE"));
}
// 82434408
FString UInterfaceProperty::GetCPPType(FString* extended, DWORD) const
{
    if (extended)
        *extended = Printf(TEXT("<class I%s>"), *NativeInterfaceName());
    return FString(TEXT("TScriptInterface"));
}

// 82434508
void UInterfaceProperty::Link(FArchive& ar, UProperty* previous)
{
    PlaceValue(sizeof(FScriptInterface));
    PropertyFlags = (PropertyFlags & ~(CPF_NeedCtorLink | CPF_ExportObject)) | CPF_InterfaceSet;
}

static void* InterfaceOf(const FScriptInterface& value) { return value.Object ? value.Interface : nullptr; }

// 824345a8
UBOOL UInterfaceProperty::Identical(const void* a, const void* b, DWORD) const
{
    const FScriptInterface& left = As<FScriptInterface>(a);
    if (!b)
        return !left.Object;
    const FScriptInterface& right = As<FScriptInterface>(b);
    return left.Object == right.Object && InterfaceOf(left) == InterfaceOf(right);
}

// 82434608
void UInterfaceProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const
{
    FScriptInterface& item = As<FScriptInterface>(value);
    ar << item.Object;
    if (ar.ArIsLoading)
        item.Interface = item.Object ? item.Object->GetInterfaceAddress(InterfaceClass) : nullptr;
}

// 82434678
void UInterfaceProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent,
    DWORD portFlags) const
{
    ExportObject(text, As<FScriptInterface>(value).Object, parent, portFlags);
}

// 82434908
const TCHAR* UInterfaceProperty::ImportText(const TCHAR*, BYTE*, DWORD, UObject*, FOutputDevice* errors) const
{
    if (errors)
        errors->Logf(TEXT("Importing string values for interface properties is not supported"));
    return nullptr;
}

// 82436458, for all kinds whose value is given by address
static UBOOL GetByAddress(BYTE* address, UPropertyValue& value)
{
    if (address)
        value.Address = address;
    return address != nullptr;
}
template <class T>
static UBOOL SetByAddress(BYTE* address, const UPropertyValue& value)
{
    if (address)
        As<T>(address) = As<T>(value.Address);
    return address != nullptr;
}

UBOOL UInterfaceProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const { return GetByAddress(address, value); }
// 82434e50
UBOOL UInterfaceProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    return SetByAddress<FScriptInterface>(address, value);
}
void UInterfaceProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<FScriptInterface>(dest) = As<FScriptInterface>(src);
}

// 82434948, 824349d0
UBOOL UInterfaceProperty::HasValue(const BYTE* data, DWORD portFlags) const
{
    return IsCovered(portFlags) && InterfaceOf(As<FScriptInterface>(data));
}
void UInterfaceProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        As<FScriptInterface>(data) = {};
}

// 82434b20
UBOOL UNameProperty::Identical(const void* a, const void* b, DWORD) const
{
    return As<FName>(a) == (b ? As<FName>(b) : FName(NAME_None));
}
// 82434b68
void UNameProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const { ar << As<FName>(value); }

// 82434bf0
void UNameProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject*, DWORD portFlags) const
{
    const FName& name = As<FName>(value);
    if (!(portFlags & PPF_Delimited))
        text += *name.ToString();
    else if (HasValue(value, 0))
        text += *Printf(TEXT("\"%s\""), *name.ToString());
}

// 82434cf8
const TCHAR* UNameProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject*, FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    FString token;
    text = ReadToken(text, token);
    if (text)
        As<FName>(data) = FName(*token);
    return text;
}

UBOOL UNameProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const { return GetByAddress(address, value); }
UBOOL UNameProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const { return SetByAddress<FName>(address, value); }

// 82434aa0, 82434ab8
void UNameProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<FName>(dest) = As<FName>(src);
}
void UNameProperty::CopyCompleteValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    for (INT i = 0; i < ArrayDim; i++)
        static_cast<FName*>(dest)[i] = static_cast<const FName*>(src)[i];
}

// 82434dd0
UBOOL UNameProperty::HasValue(const BYTE* data, DWORD portFlags) const { return IsCovered(portFlags) && As<FName>(data) != NAME_None; }
void UNameProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        As<FName>(data) = NAME_None;
}

// 82434e78
void UStrProperty::Link(FArchive& ar, UProperty* previous)
{
    PlaceValue(sizeof(FString));
    if (!(PropertyFlags & CPF_Native))
        PropertyFlags |= CPF_NeedCtorLink;
}

// 82434f08
UBOOL UStrProperty::Identical(const void* a, const void* b, DWORD) const
{
    return !appStricmp(*As<FString>(a), b ? *As<FString>(b) : TEXT(""));
}
void UStrProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const { ar << As<FString>(value); }

// 82434ff8
void UStrProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject*, DWORD portFlags) const
{
    const FString& string = As<FString>(value);
    if (!(portFlags & PPF_Delimited))
        text += *string;
    else if (HasValue(value, 0))
        text += *Printf(TEXT("\"%s\""), *string.ReplaceQuotesWithEscapedQuotes());
}

// 824350f0
const TCHAR* UStrProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject*, FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    FString& string = As<FString>(data);
    if (!(portFlags & PPF_Delimited)) {
        // all there is
        string = text;
        return text + appStrlen(text);
    }
    FString token;
    text = ReadToken(text, token);
    if (text)
        string = token;
    return text;
}

UBOOL UStrProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const { return GetByAddress(address, value); }
// 824353b0
UBOOL UStrProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const { return SetByAddress<FString>(address, value); }
// 824351b8
void UStrProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<FString>(dest) = As<FString>(src);
}

// 824352c8, 82435338
UBOOL UStrProperty::HasValue(const BYTE* data, DWORD portFlags) const { return IsCovered(portFlags) && As<FString>(data).Len() > 0; }
void UStrProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (IsCovered(portFlags))
        As<FString>(data).Empty();
}

// 824351c8
void UStrProperty::DestroyValue(void* dest) const
{
    for (INT i = 0; i < ArrayDim; i++) {
        FString& string = static_cast<FString*>(dest)[i];
        string.~FString();
        ::new (&string) FString;
    }
}
