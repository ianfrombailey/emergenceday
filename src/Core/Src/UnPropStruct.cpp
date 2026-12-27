// the properties of arrays, structs, maps and delegates.
#include "UnMisc.h"
#include "UnNet.h"
#include "UnOutputDevice.h"

#include "CoreClasses.h"
#include "Crt.h"

#include <algorithm>
#include <cmath>

IMPLEMENT_CLASS(UArrayProperty)
IMPLEMENT_CLASS(UMapProperty)
IMPLEMENT_CLASS(UStructProperty)
IMPLEMENT_CLASS(UDelegateProperty)

template <class T> static T& As(void* data) { return *static_cast<T*>(data); }
template <class T> static const T& As(const void* data) { return *static_cast<const T*>(data); }

static bool IsBlank(TCHAR c) { return c == ' ' || c == '\t'; }
static const TCHAR* SkipBlanks(const TCHAR* text)
{
    while (IsBlank(*text))
        text++;
    return text;
}

// 82430d10: false when the element is as in defaults
UBOOL UProperty::ExportElement(INT index, FString& text, const BYTE* data, const BYTE* defaults, UObject* parent,
    DWORD portFlags) const
{
    if (!IsCovered(portFlags))
        return 0;
    const INT offset = Offset + index * ElementSize;
    const BYTE* other = defaults ? defaults + offset : nullptr;
    if (data != defaults && Identical(data + offset, other, portFlags))
        return 0;
    ExportTextItem(text, data + offset, other, parent, portFlags);
    return 1;
}

// 82438ec0
void UStructProperty::InitializeValue(BYTE* data) const
{
    if (!Struct || !Struct->StructDefaults.Num() || !HasValue(Struct->StructDefaults.GetData(), 0))
        return;
    for (INT i = 0; i < ArrayDim; i++)
        CopySingleValue(data + i * ElementSize, Struct->StructDefaults.GetData(), nullptr, nullptr, nullptr);
}

static BYTE* Element(const FArray& array, const UProperty* inner, INT index)
{
    return static_cast<BYTE*>(array.Data) + index * inner->ElementSize;
}
static void SetSlack(FArray& array, const UProperty* inner, INT slack)
{
    array.ArrayNum = 0;
    if (array.ArrayMax != slack) {
        array.ArrayMax = slack;
        array.Realloc(inner->ElementSize, DEFAULT_ALIGNMENT);
    }
}
static INT AddZeroed(FArray& array, const UProperty* inner, INT count)
{
    const INT index = array.Add(count, inner->ElementSize, DEFAULT_ALIGNMENT);
    if (count)
        memset(Element(array, inner, index), 0, count * inner->ElementSize);
    return index;
}

void UArrayProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Inner)); }
void UArrayProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, Inner);
}

// 824358d8
FString UArrayProperty::GetCPPMacroType(FString& extended) const
{
    extended = Inner->GetCPPType();
    return FString(TEXT("TARRAY"));
}

// 82435770
FString UArrayProperty::GetCPPType(FString* extended, DWORD) const
{
    if (extended) {
        FString innerExtended;
        const FString inner = Inner->GetCPPType(&innerExtended);
        // keeps two closing brackets apart
        if (innerExtended.Len() && !appStricmp(*innerExtended.Right(1), TEXT(">")))
            innerExtended += TEXT(" ");
        *extended = Printf(TEXT("<%s%s>"), *inner, *innerExtended);
    }
    return FString(TEXT("TArray"));
}

// 824353e8
void UArrayProperty::Link(FArchive& ar, UProperty*)
{
    ar.Preload(Inner);
    Inner->Link(ar, nullptr);
    PlaceValue(sizeof(FArray));
    if (!(PropertyFlags & CPF_Native))
        PropertyFlags |= CPF_NeedCtorLink;
    if (Inner->Class == UInterfaceProperty::StaticClass())
        PropertyFlags = (PropertyFlags & ~(CPF_NeedCtorLink | CPF_ExportObject)) | CPF_InterfaceSet;
}

// 824354f0
UBOOL UArrayProperty::Identical(const void* a, const void* b, DWORD portFlags) const
{
    const FArray& left = As<FArray>(a);
    const FArray* right = static_cast<const FArray*>(b);
    if (left.ArrayNum != (right ? right->ArrayNum : 0))
        return 0;
    for (INT i = 0; i < left.ArrayNum; i++)
        if (!Inner->Identical(Element(left, Inner, i), Element(*right, Inner, i), portFlags))
            return 0;
    return 1;
}

// 824355e8
void UArrayProperty::SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void*) const
{
    FArray& array = As<FArray>(value);
    INT count = array.ArrayNum;
    ar << count;
    if (ar.ArIsLoading) {
        if (Inner->PropertyFlags & CPF_NeedCtorLink)
            DestroyValue(value);
        SetSlack(array, Inner, count);
        AddZeroed(array, Inner, count);
    }
    ar.CountBytes(array.ArrayNum * Inner->ElementSize, array.ArrayMax * Inner->ElementSize);
    for (INT i = 0; i < count; i++)
        Inner->SerializeItem(ar, Element(array, Inner, i), maxReadBytes > 0 ? maxReadBytes / count : 0);
}

// 82435980
void UArrayProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent,
    DWORD portFlags) const
{
    const FArray& array = As<FArray>(value);
    const FArray* other = reinterpret_cast<const FArray*>(defaults);
    for (INT i = 0; i < array.ArrayNum; i++) {
        text.AppendChar(i ? ',' : '(');
        const BYTE* element = Element(array, Inner, i);
        const BYTE* otherElement = other && i < other->ArrayNum ? Element(*other, Inner, i) : nullptr;
        // only what was translated is written for a localized file
        if (!(portFlags & PPF_LocalizedOnly) || !Inner->Identical(element, otherElement))
            Inner->ExportTextItem(text, element, otherElement, parent, portFlags | PPF_Delimited);
    }
    if (array.ArrayNum > 0)
        text += TEXT(")");
}

// 82435aa0: "(a,b,c)", where nothing between two commas is a zero
const TCHAR* UArrayProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
    FOutputDevice* errors) const
{
    if ((portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors)) || *text != '(')
        return nullptr;
    FArray& array = As<FArray>(data);
    // localized text goes over the values there are
    const bool overlay = (portFlags & PPF_LocalizedOnly) != 0;
    if (!overlay) {
        if (Inner->PropertyFlags & CPF_NeedCtorLink)
            DestroyValue(data);
        else
            SetSlack(array, Inner, 0);
    }
    INT index = 0;
    for (text = SkipBlanks(text + 1); *text != ')'; text = SkipBlanks(text + 1)) {
        while (*text == ',') {
            text++;
            if (index >= array.ArrayNum)
                AddZeroed(array, Inner, 1);
            index++;
            if (*text == ')')
                break;
        }
        if (*text == ')')
            break;
        if (index >= array.ArrayNum)
            AddZeroed(array, Inner, 1);
        text = Inner->ImportText(text, Element(array, Inner, index), portFlags | PPF_Delimited, parent, errors);
        index++;
        if (!text)
            return nullptr;
        text = SkipBlanks(text);
        if (*text != ',')
            break;
    }
    if (*text != ')')
        return nullptr;
    if (overlay && index < array.ArrayNum)
        array.Remove(index, array.ArrayNum - index, Inner->ElementSize, DEFAULT_ALIGNMENT);
    return text + 1;
}

UBOOL UArrayProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.Address = address;
    return address != nullptr;
}
// 82432388: takes the elements over without a copy
UBOOL UArrayProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        memcpy(address, value.Address, sizeof(FArray));
    return address != nullptr;
}

// 82435ea0
void UArrayProperty::CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner,
    FObjectInstancingGraph* graph) const
{
    if (src == dest)
        return;
    const bool owns = (Inner->PropertyFlags & CPF_NeedCtorLink) != 0;
    if (owns)
        DestroyValue(dest);
    FArray& to = As<FArray>(dest);
    const FArray& from = As<FArray>(src);
    SetSlack(to, Inner, from.ArrayNum);
    AddZeroed(to, Inner, from.ArrayNum);
    if (!owns) {
        if (from.ArrayNum)
            memcpy(to.Data, from.Data, from.ArrayNum * Inner->ElementSize);
        return;
    }
    for (INT i = 0; i < to.ArrayNum; i++)
        Inner->CopyCompleteValue(Element(to, Inner, i), Element(from, Inner, i), subobjectRoot, destOwner, graph);
}

// 82436220
UBOOL UArrayProperty::HasValue(const BYTE* data, DWORD portFlags) const
{
    const FArray& array = As<FArray>(data);
    if (array.ArrayNum < 1)
        return 0;
    if (!(portFlags & PPF_LocalizedOnly))
        return 1;
    if (Inner->Class != UStructProperty::StaticClass())
        return IsLocalized();
    for (INT i = 0; i < array.ArrayNum; i++)
        if (Inner->HasValue(Element(array, Inner, i), portFlags))
            return 1;
    return 0;
}

// 82436000
void UArrayProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    FArray& array = As<FArray>(data);
    if (portFlags & PPF_LocalizedOnly) {
        if (!IsLocalized())
            return;
        if (Inner->Class == UStructProperty::StaticClass()) {
            // elements that have other values too are kept
            UBOOL keep = 0;
            for (INT i = 0; i < array.ArrayNum; i++) {
                Inner->ClearValue(Element(array, Inner, i), portFlags);
                keep = keep || Inner->HasValue(Element(array, Inner, i), portFlags & ~PPF_LocalizedOnly);
            }
            if (keep)
                return;
        }
    }
    if (Inner->PropertyFlags & CPF_NeedCtorLink)
        DestroyValue(data);
    else
        SetSlack(array, Inner, 0);
}

// 82436148
void UArrayProperty::DestroyValue(void* dest) const
{
    // (no member of an object lies at its start. the original leaves the first array of a struct alone as well, and loses it: a
    // block for each fire link of a level's cover each time the level goes)
    if (!Offset && Outer && Outer->IsA(UClass::StaticClass()))
        return;
    FArray& array = As<FArray>(dest);
    if (Inner->PropertyFlags & CPF_NeedCtorLink)
        for (INT i = 0; i < array.ArrayNum; i++)
            Inner->DestroyValue(Element(array, Inner, i));
    if (array.Data)
        appFree(array.Data);
    ::new (&array) FArray;
}

// 82436378
void UArrayProperty::InstanceComponents(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const
{
    const FArray& array = As<FArray>(data);
    const FArray* other = static_cast<const FArray*>(defaults);
    if (PropertyFlags & CPF_Native || !(Inner->PropertyFlags & CPF_Component) || !array.Data)
        return;
    for (INT i = 0; i < array.ArrayNum; i++)
        Inner->InstanceComponents(Element(array, Inner, i),
            other && other->Data && i < other->ArrayNum ? Element(*other, Inner, i) : nullptr, owner, graph);
}

// 82435dc0
void UArrayProperty::InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const
{
    if (!Inner->ContainsInstancedObjectProperty())
        return;
    for (INT a = 0; a < ArrayDim; a++) {
        const FArray& array = static_cast<FArray*>(data)[a];
        const FArray& other = static_cast<const FArray*>(defaults)[a];
        for (INT i = 0; i < array.ArrayNum && i < other.ArrayNum; i++)
            Inner->InstanceSubobjects(Element(array, Inner, i), Element(other, Inner, i), owner, graph);
    }
}

// 82436470
void UMapProperty::StaticConstructor()
{
    Class->EmitObjectReference(OffsetIn(this, &Key));
    Class->EmitObjectReference(OffsetIn(this, &Value));
}
// 82436560
void UMapProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, Key);
    SerializeObject(ar, Value);
}
FString UMapProperty::GetCPPType(FString* extended, DWORD) const
{
    if (extended)
        *extended = TEXT("<fixme>");
    return FString(TEXT("TMap"));
}
// 824364d0
void UMapProperty::Link(FArchive&, UProperty*)
{
    PlaceValue(sizeof(FScriptMap));
    if (!(PropertyFlags & CPF_Native))
        PropertyFlags |= CPF_NeedCtorLink;
}

void UStructProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Struct)); }
void UStructProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, Struct);
}

// 824372e0
FString UStructProperty::GetCPPMacroType(FString& extended) const
{
    extended = GetCPPType(nullptr, 0);
    return FString(TEXT("STRUCT"));
}
// 824371c0
FString UStructProperty::GetCPPType(FString*, DWORD flags) const
{
    const bool prefix = !(flags & 1) && !Struct->GetOwnerClass()->HasAnyClassFlags(CLASS_NoExport)
        && Struct->StructFlags & UScriptStruct::STRUCT_Native;
    return Printf(TEXT("%sF%s"), prefix ? TEXT("struct ") : TEXT(""), Struct ? *Struct->GetName() : TEXT("None"));
}

INT UStructProperty::GetMinAlignment() const { return Struct->MinAlignment; }

// 824366a8
void UStructProperty::Link(FArchive& ar, UProperty*)
{
    ar.Preload(Struct);
    const INT alignment = GetMinAlignment();
    PlaceValue((Struct->PropertiesSize + alignment - 1) & ~(alignment - 1));
    if (Struct->ConstructorLink && !(PropertyFlags & CPF_Native))
        PropertyFlags |= CPF_NeedCtorLink;
}

// 82436790
UBOOL UStructProperty::Identical(const void* a, const void* b, DWORD portFlags) const
{
    return UStruct::CompareValues(Struct, static_cast<const BYTE*>(a), static_cast<const BYTE*>(b), portFlags);
}

// 82436798
void UStructProperty::SerializeItem(FArchive& ar, void* value, INT maxReadBytes, void* defaults) const
{
    constexpr INT VER_ImmutableStructs = 0x116, VER_ImmutableNotInherited = 0x117;
    UBOOL whole;
    if (ar.ArIsLoading && ar.ArVer < VER_ImmutableStructs) {
        const FName name = Struct->GetFName();
        whole = name == NAME_Vector || name == NAME_Rotator || name == NAME_Color;
    } else if (ar.ArIsLoading && ar.ArVer < VER_ImmutableNotInherited) {
        whole = 0;
        for (const UScriptStruct* s = Struct; s && !whole; s = Cast<UScriptStruct>(s->SuperField))
            whole = (s->StructFlags & UScriptStruct::STRUCT_Immutable) != 0;
    } else {
        whole = (!ar.ArIsLoading && !ar.ArIsSaving) || Struct->StructFlags & UScriptStruct::STRUCT_Immutable;
    }
    BYTE* data = static_cast<BYTE*>(value);
    if (!whole) {
        Struct->SerializeTaggedProperties(ar, data, Struct, static_cast<BYTE*>(defaults));
        return;
    }
    ar.Preload(Struct);
    if (!ar.ArIsPersistent && ar.ArPortFlags)
        Struct->SerializeBinEx(ar, data, static_cast<BYTE*>(defaults), Struct->GetPropertiesSize());
    else
        Struct->SerializeBin(ar, data, maxReadBytes);
}

static INT RoundToInt(FLOAT value) { return static_cast<INT>(std::floor(value + 0.5f)); }
static INT CeilLogTwo(DWORD value) { return value <= 1 ? 0 : 32 - __builtin_clz(value - 1); }

static void NetSerializeVector(FArchive& ar, FVector& vector)
{
    // whole numbers, with as many bits as the longest one needs
    INT values[3] = { RoundToInt(vector.X), RoundToInt(vector.Y), RoundToInt(vector.Z) };
    const DWORD largest = std::max({ std::abs(values[0]), std::abs(values[1]), std::abs(values[2]) });
    DWORD bits = std::clamp(CeilLogTwo(largest + 1), 1, 20) - 1;
    ar.SerializeInt(bits, 20);
    const INT bias = 1 << (bits + 1);
    for (INT& value : values) {
        DWORD biased = value + bias;
        ar.SerializeInt(biased, 1 << (bits + 2));
        value = static_cast<INT>(biased) - bias;
    }
    if (ar.ArIsLoading)
        vector = { static_cast<FLOAT>(values[0]), static_cast<FLOAT>(values[1]), static_cast<FLOAT>(values[2]) };
}

static void NetSerializeRotator(FArchive& ar, FRotator& rotator)
{
    // the high byte of each angle, after a bit that tells if it is there
    BYTE angles[3] = { static_cast<BYTE>(rotator.Pitch >> 8), static_cast<BYTE>(rotator.Yaw >> 8),
        static_cast<BYTE>(rotator.Roll >> 8) };
    for (BYTE& angle : angles) {
        BYTE present = angle != 0;
        ar.SerializeBits(&present, 1);
        if (present)
            ar << angle;
        else
            angle = 0;
    }
    if (ar.ArIsLoading)
        rotator = { angles[0] << 8, angles[1] << 8, angles[2] << 8 };
}

static void NetSerializePlane(FArchive& ar, FPlane& plane)
{
    short values[4] = { static_cast<short>(RoundToInt(plane.X)), static_cast<short>(RoundToInt(plane.Y)),
        static_cast<short>(RoundToInt(plane.Z)), static_cast<short>(RoundToInt(plane.W)) };
    for (short& value : values)
        ar.Serialize(&value, sizeof(value));
    if (ar.ArIsLoading) {
        plane.X = values[0];
        plane.Y = values[1];
        plane.Z = values[2];
        plane.W = values[3];
    }
}

// 824369f0
UBOOL UStructProperty::NetSerializeItem(FArchive& ar, UPackageMap* map, void* data) const
{
    const FName name = Struct->GetFName();
    if (name == NAME_Vector)
        NetSerializeVector(ar, As<FVector>(data));
    else if (name == NAME_Rotator)
        NetSerializeRotator(ar, As<FRotator>(data));
    else if (name == NAME_Plane)
        NetSerializePlane(ar, As<FPlane>(data));
    else
        for (FPropertyIterator it(Struct); it; ++it)
            if (map->SupportsObject(*it))
                for (INT i = 0; i < it->ArrayDim; i++)
                    it->NetSerializeItem(ar, map, static_cast<BYTE*>(data) + it->Offset + i * it->ElementSize);
    return 1;
}

// 82437380: "(name=value,name[1]=value)" with what differs from defaults
void UStructProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE* defaults, UObject* parent,
    DWORD portFlags) const
{
    if (Struct->StructFlags & UScriptStruct::STRUCT_ExportWhole)
        defaults = value;
    INT count = 0;
    for (FPropertyIterator it(Struct); it; ++it) {
        if (!it->Port(portFlags))
            continue;
        for (INT i = 0; i < it->ArrayDim; i++) {
            FString item;
            if (!it->ExportElement(i, item, value, defaults, parent, portFlags | PPF_Delimited))
                continue;
            text += count++ ? TEXT(",") : TEXT("(");
            if (it->ArrayDim == 1)
                text += *Printf(TEXT("%s="), *it->GetName());
            else
                text += *Printf(TEXT("%s[%i]="), *it->GetName(), i);
            text += *item;
        }
    }
    if (count > 0)
        text += TEXT(")");
}

// 823820f0: keeps what is logged
class FStringOutputDevice : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD) override { Text += text; }
    FString Text;
};

static bool IsLetter(TCHAR c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= 0xc0 && c <= 0xff) || c == 0x9f || c == 0x8c || c == 0x9c;
}

static INT FindName(const TArray<FName>& names, FName name)
{
    for (INT i = 0; i < names.Num(); i++)
        if (names(i) == name)
            return i;
    return -1;
}

// 82437980: the number in "[3]", "[EnumName.Value]", "[Value]" or "[SomeConst]". -1 without a subscript.
static INT ReadSubscript(UStruct* scope, const TCHAR*& text, FOutputDevice& errors)
{
    const TCHAR* const start = text;
    text = SkipBlanks(text);
    if (*text != '[')
        return -1;
    FString token;
    for (text++; *text && *text != ']'; text++) {
        if (*text == '=') {
            errors.Logf(TEXT("Missing ']' in default properties subscript for '%s'"), start);
            return 0;
        }
        token.AppendChar(*text);
    }
    if (!*text) {
        errors.Logf(TEXT("Missing ']' in default properties subscript for '%s'"), start);
        return 0;
    }
    text++;
    if (!token.Len()) {
        errors.Logf(TEXT("Invalid subscript in default properties for '%s'"), start);
        return 0;
    }
    if (!IsLetter(**token))
        return appAtoi(*token);

    const TCHAR* const unresolved = TEXT("Invalid subscript in defaultproperties: Unable to resolve enum reference '%s'");
    const INT dot = token.InStr(TEXT("."));
    if (dot >= 0) {
        const FName enumName(*token.Left(dot), FNAME_Find);
        for (UStruct* s = scope; s; s = Cast<UStruct>(s->Outer)) {
            const UEnum* found = enumName != NAME_None ? s->FindField<UEnum, 0>(enumName) : nullptr;
            if (!found)
                continue;
            const FName value(*token.Mid(dot + 1), FNAME_Find);
            if (value == NAME_None)
                break;
            const INT index = FindName(found->Names, value);
            if (index == -1)
                errors.Logf(unresolved, *value.ToString());
            return index;
        }
    }
    const FName name(*token, FNAME_Find);
    if (name != NAME_None) {
        for (FObjectIterator it(UEnum::StaticClass()); it; ++it) {
            const INT index = it->HasAnyFlags(RF_ClassDefaultObject) ? -1 : FindName(static_cast<UEnum*>(*it)->Names, name);
            if (index != -1)
                return index;
        }
        errors.Logf(unresolved, *name.ToString());
        return 0;
    }
    // a name that is in the table is never looked for here, as in the original
    for (UStruct* s = scope; s; s = Cast<UStruct>(s->Outer))
        if (const UConst* found = s->FindField<UConst, 0>(FName(*token, FNAME_Find)))
            return appAtoi(*found->Value);
    errors.Logf(TEXT("Invalid subscript '%s' in default properties"), *token);
    return 0;
}

// 82437f60
const TCHAR* UStructProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
    FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    const TCHAR* const start = text;
    const FString ownName = GetName();
    INT warnings = 0;
    const auto separator = [&] { return warnings ? TEXT("\r\n") : TEXT(""); };
    const auto fail = [&](const TCHAR* format, const TCHAR* detail) -> const TCHAR* {
        if (errors)
            errors->Logf(format, separator(), *ownName, detail);
        return nullptr;
    };

    if (*text++ != '(')
        return fail(TEXT("%sImportText (%s): Missing opening parenthesis: %s"), start);
    while (*text != ')') {
        text = SkipBlanks(text);
        TCHAR key[0x80];
        INT length = 0;
        while (length < 0x7f && *text && *text != '=' && *text != '[' && *text != '(' && !IsBlank(*text))
            key[length++] = *text++;
        key[length] = 0;

        FStringOutputDevice subscriptErrors;
        INT index = ReadSubscript(parent->Class, text, subscriptErrors);
        if (subscriptErrors.Text.Len())
            return fail(TEXT("%sImportText (%s): %s"), *subscriptErrors.Text);
        text = SkipBlanks(text);
        if (*text != '=')
            return length ? fail(TEXT("%sImportText (%s): Missing value for property '%s'"), key)
                          : fail(TEXT("%sImportText (%s): Missing key name in: %s"), start);
        text++;

        UProperty* property = nullptr;
        const FName name(key, FNAME_Find);
        if (name != NAME_None)
            for (FPropertyIterator it(Struct); it && !property; ++it)
                if (it->GetFName() == name && it->GetSize() != 0 && it->Port(portFlags))
                    property = *it;

        if (property) {
            const UArrayProperty* array = Cast<UArrayProperty>(property);
            if (index >= property->ArrayDim && !array) {
                if (errors)
                    errors->Logf(TEXT("%sImportText (%s): Array index out of bounds for property %s in: %s"), separator(),
                        *ownName, *property->GetName(), start);
                return nullptr;
            }
            text = SkipBlanks(text);
            if (*text && *text != ',' && *text != ')') {
                BYTE* value = data + property->Offset;
                if (!array || index == -1) {
                    if (index > 0)
                        value += index * property->ElementSize;
                    text = property->ImportText(text, value, portFlags | PPF_Delimited, parent, errors);
                } else {
                    // one element of a dynamic array, which grows to have it
                    FArray& elements = As<FArray>(value);
                    if (elements.ArrayNum <= index)
                        array->InsertElements(elements, elements.ArrayNum, index - elements.ArrayNum + 1);
                    text = array->Inner->ImportText(text, Element(elements, array->Inner, index),
                        (portFlags & PPF_RestrictImportTypes) | PPF_Delimited | PPF_CheckReferences, parent, nullptr);
                }
                if (!text)
                    return nullptr;
            }
        } else {
            if (errors) {
                errors->Logf(TEXT("%sImportText (%s): Unknown member %s in: %s"), separator(), *ownName, key, start);
                warnings++;
            }
            // passes the value. quotes get no special care, as in the original.
            INT depth = 0;
            for (; *text && *text != '\r' && *text != '\n' && (depth > 0 || (*text != ')' && *text != ',')); text++) {
                text = SkipBlanks(text);
                if (*text == '(')
                    depth++;
                else if (*text == ')' && --depth < 0)
                    return fail(TEXT("%sImportText (%s): Too many closing parenthesis in: %s"), start);
                if (!*text)
                    break;
            }
            if (depth > 0)
                return fail(TEXT("%sImportText(%s): Not enough closing parenthesis in: %s"), start);
        }

        text = SkipBlanks(text);
        if (*text == ',')
            text++;
        else if (*text != ')')
            return fail(TEXT("%sImportText (%s): Missing closing parenthesis: %s"), start);
        text = SkipBlanks(text);
    }
    return text + 1;
}

// 82438dc0
void UStructProperty::CopySingleValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner,
    FObjectInstancingGraph* graph) const
{
    if (!(PropertyFlags & CPF_NeedCtorLink)) {
        memcpy(dest, src, ElementSize);
        return;
    }
    for (FPropertyIterator it(Struct); it; ++it)
        it->CopyCompleteValue(static_cast<BYTE*>(dest) + it->Offset, static_cast<const BYTE*>(src) + it->Offset, subobjectRoot,
            destOwner, graph);
}
// 82438e90
void UStructProperty::CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner,
    FObjectInstancingGraph* graph) const
{
    if (PropertyFlags & CPF_NeedCtorLink)
        UProperty::CopyCompleteValue(dest, src, subobjectRoot, destOwner, graph);
    else
        memcpy(dest, src, GetSize());
}

// 82439148
UBOOL UStructProperty::HasValue(const BYTE* data, DWORD portFlags) const
{
    for (const UProperty* p = Struct->PropertyLink; p; p = p->PropertyLinkNext)
        for (INT i = 0; i < std::max(p->ArrayDim, 1); i++)
            if (p->HasValue(data + p->Offset + i * p->ElementSize, portFlags))
                return 1;
    return 0;
}
// 82438f68
void UStructProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    for (const UProperty* p = Struct->PropertyLink; p; p = p->PropertyLinkNext)
        for (INT i = 0; i < std::max(p->ArrayDim, 1); i++)
            p->ClearValue(data + p->Offset + i * p->ElementSize, portFlags);
}
// 82439010
void UStructProperty::DestroyValue(void* dest) const
{
    for (const UProperty* p = Struct->ConstructorLink; p; p = p->ConstructorLinkNext)
        for (INT i = 0; i < std::max(ArrayDim, 1); i++)
            p->DestroyValue(static_cast<BYTE*>(dest) + i * ElementSize + p->Offset);
}

// 82439210
UBOOL UStructProperty::IsLocalized() const
{
    for (FPropertyIterator it(Struct); it; ++it)
        if (it->IsLocalized())
            return 1;
    return UProperty::IsLocalized();
}
// 824444f0
UBOOL UStructProperty::ContainsObjectReference() const
{
    for (const UProperty* p = Struct->PropertyLink; p; p = p->PropertyLinkNext)
        if (p->ContainsObjectReference())
            return 1;
    return 0;
}
// 82439320
UBOOL UStructProperty::ContainsInstancedObjectProperty() const
{
    for (const UProperty* p = Struct->RefLink; p; p = p->RefLinkNext)
        if (p->ContainsInstancedObjectProperty())
            return 1;
    return 0;
}

// 824390b8
void UStructProperty::InstanceComponents(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const
{
    if (PropertyFlags & CPF_Native)
        return;
    for (INT i = 0; i < ArrayDim; i++)
        Struct->InstanceComponentTemplates(static_cast<BYTE*>(data) + i * ElementSize,
            defaults ? static_cast<const BYTE*>(defaults) + i * ElementSize : nullptr, owner, graph);
}
// 82438d58
void UStructProperty::InstanceSubobjects(void* data, const void* defaults, UObject* owner, FObjectInstancingGraph* graph) const
{
    for (INT i = 0; i < ArrayDim; i++)
        Struct->InstanceSubobjects(static_cast<BYTE*>(data) + i * ElementSize,
            static_cast<const BYTE*>(defaults) + i * ElementSize, owner, graph);
}

void UArrayProperty::InsertElements(FArray& array, INT index, INT count) const
{
    const INT moved = array.ArrayNum - index;
    AddZeroed(array, Inner, count);
    BYTE* at = Element(array, Inner, index);
    if (moved > 0) {
        memmove(at + count * Inner->ElementSize, at, moved * Inner->ElementSize);
        memset(at, 0, count * Inner->ElementSize);
    }
    if (const UStructProperty* structs = Cast<UStructProperty>(Inner))
        for (INT i = 0; i < count; i++)
            structs->InitializeValue(at + i * Inner->ElementSize);
}

void UDelegateProperty::StaticConstructor() { Class->EmitObjectReference(OffsetIn(this, &Function)); }
// 82432240
void UDelegateProperty::Serialize(FArchive& ar)
{
    UProperty::Serialize(ar);
    SerializeObject(ar, Function);
    ar << DelegateName;
}

// 82431978
void UDelegateProperty::Link(FArchive&, UProperty*)
{
    PlaceValue(sizeof(FScriptDelegate));
    PropertyFlags |= CPF_NeedCtorLink;
}

// 82431c30: the object does not count against nothing
UBOOL UDelegateProperty::Identical(const void* a, const void* b, DWORD) const
{
    const FScriptDelegate& left = As<FScriptDelegate>(a);
    if (!b)
        return left.FunctionName == NAME_None;
    const FScriptDelegate& right = As<FScriptDelegate>(b);
    return left.Object == right.Object && left.FunctionName == right.FunctionName;
}

// 82431c90
void UDelegateProperty::SerializeItem(FArchive& ar, void* value, INT, void*) const
{
    FScriptDelegate& item = As<FScriptDelegate>(value);
    ar << item.Object;
    ar << item.FunctionName;
}
// 82431ce8
UBOOL UDelegateProperty::NetSerializeItem(FArchive& ar, UPackageMap*, void* data) const
{
    SerializeItem(ar, data, 0, nullptr);
    return 1;
}

// 82431db0
void UDelegateProperty::ExportTextItem(FString& text, const BYTE* value, const BYTE*, UObject* parent, DWORD) const
{
    const FScriptDelegate& item = As<FScriptDelegate>(value);
    FString object(TEXT("(null)"));
    if (item.Object)
        object = item.Object->GetName();
    else if (item.FunctionName != NAME_None && parent)
        object = parent->GetName();
    text += *Printf(TEXT("%s.%s"), *object, *item.FunctionName.ToString());
}

// 82431f88: "Object.Function", where the function must take the same parameters
const TCHAR* UDelegateProperty::ImportText(const TCHAR* text, BYTE* data, DWORD portFlags, UObject* parent,
    FOutputDevice* errors) const
{
    if (portFlags & PPF_RestrictImportTypes && !ValidateImportFlags(errors))
        return nullptr;
    FString objectName, functionName;
    for (; *text && *text != '.' && *text != ')' && *text != ','; text++)
        objectName.AppendChar(*text);
    if (*text)
        for (text++; *text && *text != ')' && *text != ','; text++)
            functionName.AppendChar(*text);

    UObject* object = StaticFindObject(UObject::StaticClass(), ANY_PACKAGE, *objectName);
    UFunction* function = nullptr;
    if (object) {
        UClass* c = Cast<UClass>(object);
        if (!c)
            c = object->Class;
        else if (parent == c->GetDefaultObject())
            object = nullptr; // a default object names its class, each instance then calls itself
        const FName name(*functionName, FNAME_Find);
        if (name != NAME_None)
            function = c->FindField<UFunction, CLASS_IsAUFunction>(name);
        if (function && function->NumParms == Function->NumParms) {
            FPropertyIterator a(function), b(Function);
            for (INT i = 0; i < Function->NumParms && function; i++, ++a, ++b)
                if (a->Class != b->Class || (a->PropertyFlags ^ b->PropertyFlags) & CPF_OutParm)
                    function = nullptr;
        } else {
            function = nullptr;
        }
        if (!function)
            object = nullptr;
    }
    FScriptDelegate& value = As<FScriptDelegate>(data);
    value.Object = object;
    value.FunctionName = function ? function->GetFName() : FName(NAME_None);
    return function ? text : nullptr;
}

UBOOL UDelegateProperty::GetPropertyValue(BYTE* address, UPropertyValue& value) const
{
    if (address)
        value.Address = address;
    return address != nullptr;
}
UBOOL UDelegateProperty::SetPropertyValue(BYTE* address, const UPropertyValue& value) const
{
    if (address)
        As<FScriptDelegate>(address) = As<FScriptDelegate>(value.Address);
    return address != nullptr;
}

// 82431a00
void UDelegateProperty::CopySingleValue(void* dest, const void* src, UObject*, UObject*, FObjectInstancingGraph*) const
{
    As<FScriptDelegate>(dest) = As<FScriptDelegate>(src);
}

// 82431a20: a delegate of a default object is for the new owner, or for the object that one is part of
void UDelegateProperty::CopyCompleteValue(void* dest, const void* src, UObject* subobjectRoot, UObject* destOwner,
    FObjectInstancingGraph*) const
{
    for (INT i = 0; i < ArrayDim; i++) {
        FScriptDelegate value = static_cast<const FScriptDelegate*>(src)[i];
        if (destOwner && value.Object && value.Object->HasAnyFlags(RF_ClassDefaultObject)) {
            UClass* c = value.Object->Class;
            if (destOwner->IsA(c))
                value.Object = destOwner;
            else if (subobjectRoot->IsA(c))
                value.Object = subobjectRoot;
        }
        static_cast<FScriptDelegate*>(dest)[i] = value;
    }
}

// 824322a8, 82432328
UBOOL UDelegateProperty::HasValue(const BYTE* data, DWORD portFlags) const
{
    return IsCovered(portFlags) && As<FScriptDelegate>(data).FunctionName != NAME_None;
}
void UDelegateProperty::ClearValue(BYTE* data, DWORD portFlags) const
{
    if (!IsCovered(portFlags))
        return;
    FScriptDelegate& value = As<FScriptDelegate>(data);
    value.Object = nullptr;
    value.FunctionName = NAME_None;
}
