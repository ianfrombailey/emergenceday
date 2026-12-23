// data providers: markup such as <Store:Provider;2.Field> is followed from provider to provider to the field.
#include <cmath>

#include "EngineClasses.h"
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnProp.h"
#include "UnScript.h"
#include "UnUIInterfaces.h"
#include "UnUIMarkup.h"

// 822f4fa0
UBOOL FUIRangeData::HasValue() const
{
    return CurrentValue != 0.f || MinValue != 0.f || MaxValue != 0.f || NudgeValue != 0.f || bIntRange;
}

// 822f4ff8
FLOAT FUIRangeData::GetCurrentValue() const { return bIntRange ? std::floor(CurrentValue + 0.5f) : CurrentValue; }

// 822bd2b8
UBOOL FUIDataProviderField::GetProviders(TArray<UUIDataProvider*>& providers) const
{
    if (FieldType != DATATYPE_Provider && FieldType != DATATYPE_ProviderCollection)
        return 0;
    providers = FieldProviders;
    return 1;
}

// 822bd380
UBOOL FUIProviderScriptFieldValue::HasValue() const
{
    switch (PropertyType) {
    case DATATYPE_Property:
        return StringValue.Len() > 0 || ImageValue;
    case DATATYPE_RangeProperty:
        return RangeValue.HasValue();
    case DATATYPE_Collection:
    case DATATYPE_ProviderCollection:
        return ArrayValue.Num() > 0;
    default:
        return 0;
    }
}

// 822bd410
void UUIDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    TArray<FUIDataProviderField> parms = fields;
    ProcessEvent(FindFunctionChecked(ENGINE_GetSupportedScriptFields), &parms);
    fields = parms;
}

// 822ba770
FString UUIDataProvider::eventGenerateFillerData(const FString& dataTag)
{
    struct {
        FString DataTag;
        FString ReturnValue;
    } parms = {dataTag, FString()};
    ProcessEvent(FindFunctionChecked(ENGINE_GenerateFillerData), &parms);
    return parms.ReturnValue;
}

// 822ba858
FString UUIDataProvider::eventGenerateScriptMarkupString(FName dataTag)
{
    struct {
        FName DataTag;
        FString ReturnValue;
    } parms = {dataTag, FString()};
    ProcessEvent(FindFunctionChecked(ENGINE_GenerateScriptMarkupString), &parms);
    return parms.ReturnValue;
}

// 822bd490
FString UUIDataProvider::GenerateFillerData(const FString& dataTag) { return eventGenerateFillerData(dataTag); }

// 822bd4c0
UBOOL UUIDataProvider::GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value)
{
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex = -1;
    return ParseDataStoreReference(markup, owner, field, arrayIndex) && owner->GetFieldValue(field, value, arrayIndex);
}

// 822bd568
UBOOL UUIDataProvider::SetDataStoreValue(const FString& markup, const FUIProviderScriptFieldValue& value)
{
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex = -1;
    return ParseDataStoreReference(markup, owner, field, arrayIndex) && owner->WriteAccessType != ACCESS_ReadOnly
        && owner->SetFieldValue(field, value, arrayIndex);
}

// 822bd618
UBOOL UUIDataProvider::IsDataTagSupported(FName dataTag)
{
    TArray<FUIDataProviderField> fields;
    GetSupportedDataFields(fields);
    FString text = dataTag.ToString();
    ParseArrayDelimiter(text);
    const FName field(*text);
    for (INT i = 0; i < fields.Num(); i++)
        if (fields(i).FieldTag == field)
            return 1;
    IUIListElementCellProvider* const cells =
        static_cast<IUIListElementCellProvider*>(GetInterfaceAddress(UUIListElementCellProvider::StaticClass()));
    if (!cells)
        return 0;
    TArray<FName> tags;
    cells->GetElementCellTags(tags);
    return tags.FindItem(field) != -1;
}

// 822bd888: the provider that has this one among its fields
UBOOL UUIDataProvider::ContainsProvider(UUIDataProvider* provider, UUIDataProvider*& owner)
{
    UUIDataProvider* const inner = GetDefaultDataProvider();
    if (inner != this && provider == inner) {
        owner = this;
        return 1;
    }
    UBOOL found = 0;
    TArray<FUIDataProviderField> fields;
    GetSupportedDataFields(fields);
    for (INT i = 0; i < fields.Num(); i++) {
        TArray<UUIDataProvider*> providers;
        if (!fields(i).GetProviders(providers))
            continue;
        for (INT j = 0; j < providers.Num(); j++)
            if (providers(j) == provider) {
                owner = this;
                found = 1;
            } else if (providers(j)->ContainsProvider(provider, owner)) {
                found = 1;
                break;
            }
    }
    return found;
}

// 822bda10
FString UUIDataProvider::BuildMarkup(UUIDataStore* store, const FName& dataTag)
{
    FString markup;
    if (!IsDataTagSupported(dataTag))
        return markup;
    if (store == this)
        markup = Printf(TEXT("%s:"), *store->GetDataStoreID().ToString());
    else {
        UUIDataProvider* owner = nullptr;
        if (store->ContainsProvider(this, owner))
            owner->BuildPathToProvider(store, this, markup);
    }
    markup += *dataTag.ToString();
    return markup;
}

// 822bdb40
void UUIDataProvider::BuildPathToProvider(UUIDataStore* store, UUIDataProvider* provider, FString& path)
{
    const FName tag = GetProviderDataTag(provider);
    if (tag != NAME_None) {
        path = BuildMarkup(store, tag) + TEXT(".");
        return;
    }
    // the default provider of a store has no tag of its own
    UUIDataProvider* const inner = GetDefaultDataProvider();
    if (inner != this && inner == provider && store == this)
        path = Printf(TEXT("%s:"), *store->GetDataStoreID().ToString());
}

// 822bdc78
FName UUIDataProvider::GetProviderDataTag(UUIDataProvider* provider)
{
    TArray<FUIDataProviderField> fields;
    GetSupportedDataFields(fields);
    for (INT i = 0; i < fields.Num(); i++) {
        TArray<UUIDataProvider*> providers;
        if (!fields(i).GetProviders(providers))
            continue;
        const INT index = providers.FindItem(provider);
        if (index == -1)
            continue;
        FString tag = fields(i).FieldTag.ToString();
        if (fields(i).FieldType == DATATYPE_ProviderCollection)
            tag += *Printf(TEXT(";%i"), index);
        return FName(*tag);
    }
    return NAME_None;
}

// 822bde90: the last part has no separator behind it, and then nothing is left
UBOOL UUIDataProvider::ParseNextDataTag(FString& markup, FString& tag)
{
    INT end = markup.InStr(TEXT(":"));
    if (end == -1)
        end = markup.InStr(TEXT("."));
    if (end == -1) {
        tag = markup;
        markup.Empty();
        return 0;
    }
    tag = markup.Left(end);
    markup = markup.Mid(end + 1);
    return 1;
}

// 822be010: takes the ";2" off and gives the 2
INT UUIDataProvider::ParseArrayDelimiter(FString& dataTag)
{
    const INT start = dataTag.InStr(TEXT(";"));
    if (start == -1)
        return -1;
    const INT index = appAtoi(*dataTag.Mid(start + 1));
    dataTag = dataTag.Left(start);
    return index;
}

// 822be100
UBOOL UUIDataProvider::ParseDataStoreReference(const FString& markup, UUIDataProvider*& owner, FString& field, INT& arrayIndex)
{
    FString rest = markup;
    FString tag;
    if (!ParseNextDataTag(rest, tag)) {
        if (!tag.Len())
            return 0;
        owner = GetDefaultDataProvider();
        arrayIndex = ParseArrayDelimiter(tag);
        field = tag;
        return 1;
    }

    UBOOL found = 0;
    INT index = ParseArrayDelimiter(tag);
    TArray<FUIDataProviderField> fields;
    GetSupportedDataFields(fields);
    for (INT i = 0; i < fields.Num(); i++) {
        TArray<UUIDataProvider*> providers;
        if (fields(i).FieldTag != FName(*tag) || !fields(i).GetProviders(providers))
            continue;
        if (index == -1)
            index = 0;
        if (index >= 0 && index < providers.Num())
            found = providers(index)->ParseDataStoreReference(rest, owner, field, arrayIndex);
    }
    return found;
}

// 822c1560
UBOOL UUIPropertyDataProvider::CanReadProperty(UProperty* property)
{
    return property && ComplexPropertyTypes.FindItem(property->Class) == -1;
}

// 822bc0f0
UBOOL UUIPropertyDataProvider::eventGetCustomPropertyValue(FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    struct {
        FUIProviderScriptFieldValue PropertyValue;
        INT ArrayIndex;
        UBOOL ReturnValue;
    } parms = {value, arrayIndex, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_GetCustomPropertyValue), &parms);
    value = parms.PropertyValue;
    return parms.ReturnValue;
}

static UBOOL IsSurfaceProperty(UProperty* property)
{
    const UObjectProperty* const object = Cast<UObjectProperty>(property);
    return object && object->PropertyClass && object->PropertyClass->IsChildOf(USurface::StaticClass());
}

static UBOOL IsRangeProperty(UProperty* property)
{
    static UScriptStruct* const RangeStruct = static_cast<UScriptStruct*>(UObject::StaticFindObject(UScriptStruct::StaticClass(), UUIRoot::StaticClass(), TEXT("UIRangeData")));
    const UStructProperty* const structure = Cast<UStructProperty>(property);
    return structure && structure->Struct && structure->Struct->IsChildOf(RangeStruct);
}

// the script fills in a property that has a class the provider cannot read
static UBOOL ReadCustomProperty(UUIPropertyDataProvider* provider, UProperty* property, FUIProviderFieldValue& value, INT arrayIndex)
{
    FUIProviderFieldValue custom{};
    custom.PropertyTag = property->GetFName();
    custom.PropertyType = DATATYPE_MAX;
    if (!provider->eventGetCustomPropertyValue(custom, arrayIndex))
        return 0;
    if (custom.PropertyType == DATATYPE_MAX)
        custom.PropertyType = DATATYPE_Property;
    value = custom;
    return custom.HasValue();
}

static void ReadProperty(UProperty* property, UObject* object, FName tag, FUIProviderFieldValue& value, INT arrayIndex, DWORD portFlags)
{
    const BYTE* data = reinterpret_cast<const BYTE*>(object) + property->Offset;
    if (arrayIndex != -1)
        data += arrayIndex * property->ElementSize;
    value.PropertyTag = tag;
    value.PropertyType = DATATYPE_Property;
    if (IsSurfaceProperty(property))
        value.ImageValue = *reinterpret_cast<USurface* const*>(data);
    else if (IsRangeProperty(property)) {
        value.PropertyType = DATATYPE_RangeProperty;
        value.RangeValue = *reinterpret_cast<const FUIRangeData*>(data);
    } else {
        FString text;
        property->ExportTextItem(text, data, nullptr, object, portFlags);
        value.StringValue = text;
    }
}

// 822c1628
void UUIResourceDataProvider::GetElementCellTags(TArray<FName>& cellTags)
{
    cellTags.Empty();
    for (UProperty* property = Class->PropertyLink; property && property->GetOwnerClass() == Class; property = property->PropertyLinkNext)
        if (CanReadProperty(property))
            cellTags.AddItem(property->GetFName());
}

// 822c1718
UBOOL UUIResourceDataProvider::GetCellFieldType(FName cellTag, BYTE& cellFieldType)
{
    UProperty* const property = Class->FindField<UProperty, CLASS_IsAUProperty>(cellTag);
    if (!property)
        return 0;
    cellFieldType = Cast<UArrayProperty>(property) ? DATATYPE_Collection : IsRangeProperty(property) ? DATATYPE_RangeProperty : DATATYPE_Property;
    return 1;
}

// 822c1818
UBOOL UUIResourceDataProvider::GetCellFieldValue(FName cellTag, INT listIndex, FUIProviderFieldValue& value, INT arrayIndex)
{
    for (UProperty* property = Class->PropertyLink; property && property->GetOwnerClass() == Class; property = property->PropertyLinkNext) {
        if (property->GetFName() != cellTag)
            continue;
        if (!CanReadProperty(property))
            return ReadCustomProperty(this, property, value, arrayIndex);
        ReadProperty(property, this, cellTag, value, arrayIndex, 1);
        return 1;
    }
    return 0;
}

static void AddField(TArray<FUIDataProviderField>& fields, FName tag, BYTE type = DATATYPE_Property, UUIDataProvider* provider = nullptr)
{
    fields.AddItem(FUIDataProviderField(tag, type, provider));
}

// 822bd258
FUIDataProviderField::FUIDataProviderField(FName tag, BYTE type, UUIDataProvider* provider) : FieldTag(tag), FieldType(type)
{
    if (provider)
        FieldProviders.AddItem(provider);
}

// 822c1ba0
void UUIResourceDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    fields.Empty();
    for (UProperty* property = Class->PropertyLink; property && property->GetOwnerClass() == Class; property = property->PropertyLinkNext)
        if (CanReadProperty(property))
            AddField(fields, property->GetFName());
    Super::GetSupportedDataFields(fields);
}

// 822c1cc0
UBOOL UUIResourceDataProvider::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    const FName field(*fieldName, FNAME_Find);
    return field != NAME_None && GetCellFieldValue(field, -1, value, arrayIndex);
}

// 822bbf88
UBOOL UUIResourceDataProvider::GetDataStoreValue(const FString& markup, FUIProviderFieldValue& value) { return GetFieldValue(markup, value, -1); }

// 822c1de0
UBOOL UUIDynamicDataProvider::BindProviderInstance(UObject* dataSourceInstance)
{
    if (!dataSourceInstance->IsA(DataClass))
        return 0;
    DataSource = dataSourceInstance;
    ProcessEvent(FindFunctionChecked(ENGINE_ProviderInstanceBound), &dataSourceInstance);
    return 1;
}

// 822c1fd0
UBOOL UUIDynamicDataProvider::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    UProperty* const property = DataSource ? DataSource->Class->FindField<UProperty, CLASS_IsAUProperty>(*fieldName) : nullptr;
    if (!property)
        return 0;
    if (!CanReadProperty(property))
        return ReadCustomProperty(this, property, value, arrayIndex);
    ReadProperty(property, DataSource, FName(*fieldName), value, arrayIndex, static_cast<DWORD>(property->PropertyFlags & CPF_Edit));
    return 1;
}

// 822c2380
FString UUIDynamicDataProvider::GenerateFillerData(const FString& dataTag)
{
    UProperty* const property = DataSource->Class->FindField<UProperty, CLASS_IsAUProperty>(*dataTag);
    if (!property)
        return FString();
    if (!CanReadProperty(property))
        return eventGenerateFillerData(dataTag);
    if (IsSurfaceProperty(property))
        return TEXT("{IMAGE}");
    return Printf(TEXT("An example %s value"), *property->GetName());
}

// 822c15b8: the properties that are marked for widgets
void UUIDynamicDataProvider::GetBindableProperties(UClass* c, TArray<UProperty*>& properties)
{
    for (UProperty* property = c->PropertyLink; property; property = property->PropertyLinkNext)
        if (property->PropertyFlags & CPF_DataBinding)
            properties.AddUniqueItem(property);
}

// 822c1e98
static INT CompareByName(const UProperty* a, const UProperty* b) { return appStricmp(*a->GetName(), *b->GetName()); }

static void AddBindableFields(UClass* c, TArray<FUIDataProviderField>& fields)
{
    TArray<UProperty*> properties;
    if (c)
        UUIDynamicDataProvider::GetBindableProperties(c, properties);
    Sort(properties.GetData(), properties.Num(), CompareByName);
    for (INT i = 0; i < properties.Num(); i++)
        AddField(fields, properties(i)->GetFName());
}

// 822c24f8
void UUIDynamicDataProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddBindableFields(DataSource ? DataSource->Class : nullptr, fields);
}

// 822c3450
void USessionSettingsProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    AddBindableFields(!GIsGame ? nullptr : ProviderClient ? ProviderClient : ProviderClientMetaClass, fields);
}

// 822c26c8
UBOOL UUIDynamicDataProvider::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    if (!DataSource || !value.HasValue())
        return 0;
    UProperty* const property = DataSource->Class->FindField<UProperty, CLASS_IsAUProperty>(*fieldName);
    if (!property || !CanReadProperty(property))
        return 0;
    BYTE* data = reinterpret_cast<BYTE*>(DataSource) + property->Offset;
    if (arrayIndex != -1)
        data += arrayIndex * property->ElementSize;
    if (IsSurfaceProperty(property))
        *reinterpret_cast<USurface**>(data) = value.ImageValue;
    else if (IsRangeProperty(property))
        *reinterpret_cast<FUIRangeData*>(data) = value.RangeValue;
    else
        property->ImportText(*value.StringValue, data, 1, this);
    return 1;
}

// the fields the scene got while the game runs are apart from the ones it was saved with
static TArray<FUIProviderScriptFieldValue>& GetFields(UUIDynamicFieldProvider* provider)
{
    return GIsGame ? provider->RuntimeDataFields : provider->PersistentDataFields;
}

// 822c2960: gives the number of fields after it, not the index of the new one
UBOOL UUIDynamicFieldProvider::AddField(FName fieldName, INT* insertPosition)
{
    if (fieldName == NAME_None || FindFieldIndex(fieldName) != -1)
        return 0;
    TArray<FUIProviderScriptFieldValue>& fields = GetFields(this);
    FUIProviderScriptFieldValue& field = fields(fields.AddZeroed());
    field.PropertyTag = fieldName;
    field.PropertyType = DATATYPE_Property;
    if (insertPosition)
        *insertPosition = fields.Num();
    return 1;
}

// 822c2a48
void UUIDynamicFieldProvider::execAddField(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(fieldName);
    P_GET_OPTX_POINTER(INT, insertPosition);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = AddField(fieldName, insertPosition);
}

// 822c2d18
void UUIDynamicFieldProvider::execGetField(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(fieldName);
    P_GET_STRUCT_REF(FUIProviderScriptFieldValue, field);
    P_FINISH;
    FUIProviderFieldValue value{};
    const UBOOL found = GetFieldValue(fieldName.ToString(), value, -1);
    *static_cast<UBOOL*>(Result) = found;
    if (found)
        *field = value;
}

// 822c2f38
void UUIDynamicFieldProvider::execSetField(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(fieldName);
    P_GET_STRUCT_REF(FUIProviderScriptFieldValue, fieldValue);
    P_GET_UBOOL_OPTX(bChangeExistingOnly, 1);
    P_FINISH;
    const FUIProviderScriptFieldValue value = *fieldValue;
    if (!bChangeExistingOnly)
        AddField(fieldName, nullptr);
    *static_cast<UBOOL*>(Result) = SetFieldValue(fieldName.ToString(), value, -1);
}

// 822c3160
UBOOL UUIDynamicFieldProvider::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT arrayIndex)
{
    const INT index = fieldName.Len() ? FindFieldIndex(FName(*fieldName)) : -1;
    if (index == -1)
        return 0;
    static_cast<FUIProviderScriptFieldValue&>(value) = GetFields(this)(index);
    value.CustomStringNode = nullptr;
    return 1;
}

// 822c3230
UBOOL UUIDynamicFieldProvider::SetFieldValue(const FString& fieldName, const FUIProviderScriptFieldValue& value, INT arrayIndex)
{
    const INT index = fieldName.Len() ? FindFieldIndex(FName(*fieldName)) : -1;
    if (index == -1)
        return 0;
    GetFields(this)(index) = value;
    return 1;
}

// 822c32f8: the original hands the type of the field over as a number of providers, so every field comes out as a collection
void UUIDynamicFieldProvider::GetSupportedDataFields(TArray<FUIDataProviderField>& fields)
{
    const TArray<FUIProviderScriptFieldValue>& own = GetFields(this);
    for (INT i = 0; i < own.Num(); i++) {
        FUIDataProviderField field(own(i).PropertyTag, DATATYPE_ProviderCollection, nullptr);
        if (own(i).PropertyType)
            field.FieldProviders.AddZeroed(own(i).PropertyType);
        fields.AddItem(field);
    }
}

// 822c2b80
UBOOL UUIDynamicFieldProvider::RemoveField(FName fieldName)
{
    if (fieldName == NAME_None)
        return 0;
    const INT index = FindFieldIndex(fieldName);
    if (index == -1)
        return 0;
    GetFields(this).Remove(index);
    return 1;
}

// 822c2c20
INT UUIDynamicFieldProvider::FindFieldIndex(FName fieldName)
{
    const TArray<FUIProviderScriptFieldValue>& fields = GetFields(this);
    for (INT i = 0; i < fields.Num(); i++)
        if (fields(i).PropertyTag == fieldName)
            return i;
    return -1;
}

// 822c2c98
UBOOL UUIDynamicFieldProvider::ClearFields(UBOOL bReinitializeRuntimeFields)
{
    GetFields(this).Empty();
    if (GIsGame && bReinitializeRuntimeFields)
        InitializeRuntimeFields();
    return 1;
}
