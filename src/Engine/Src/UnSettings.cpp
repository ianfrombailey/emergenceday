// game settings, profile settings and the statistics a game writes: values with a type, found by their id or their name.
#include "Crt.h"
#include "EngineClasses.h"
#include "EngineEnums.h"
#include "UnClass.h"
#include "UnMemory.h"
#include "UnNames.h"

FSettingsData::FSettingsData(const FSettingsData& other) : FSettingsData() { *this = other; }

FSettingsData& FSettingsData::operator=(const FSettingsData& other)
{
    if (this == &other)
        return *this;
    if (other.Type == SDT_String)
        SetData(static_cast<const TCHAR*>(other.Value2));
    else if (other.Type == SDT_Blob)
        SetData(static_cast<DWORD>(other.Value1), static_cast<const BYTE*>(other.Value2));
    else {
        Empty();
        Type = other.Type;
        Value1 = other.Value1;
        Value2 = other.Value2;
    }
    return *this;
}

void FSettingsData::Empty()
{
    if (Type == SDT_String || Type == SDT_Blob)
        appFree(Value2);
    Type = SDT_Empty;
    Value1 = 0;
    Value2 = nullptr;
}

void FSettingsData::SetData(INT value)
{
    Empty();
    Value1 = value;
    Type = SDT_Int32;
}

// 64 bits go into the pointer's place, on the console they took both values
void FSettingsData::SetData(QWORD value)
{
    static_assert(sizeof(Value2) == sizeof(value));
    Empty();
    memcpy(&Value2, &value, sizeof(value));
    Type = SDT_Int64;
}

void FSettingsData::SetData(DOUBLE value)
{
    static_assert(sizeof(Value2) == sizeof(value));
    Empty();
    memcpy(&Value2, &value, sizeof(value));
    Type = SDT_Double;
}

void FSettingsData::SetData(FLOAT value)
{
    Empty();
    memcpy(&Value1, &value, sizeof(value));
    Type = SDT_Float;
}

// Value1 is the length without the terminator
void FSettingsData::SetData(const TCHAR* value)
{
    Empty();
    if (!value)
        return;
    Type = SDT_String;
    Value1 = appStrlen(value);
    TCHAR* copy = static_cast<TCHAR*>(appMalloc((Value1 + 1) * sizeof(TCHAR)));
    memcpy(copy, value, (Value1 + 1) * sizeof(TCHAR));
    Value2 = copy;
}

void FSettingsData::SetData(DWORD size, const BYTE* data)
{
    Empty();
    if (!size)
        return;
    Type = SDT_Blob;
    Value1 = static_cast<INT>(size);
    Value2 = appMalloc(size);
    memcpy(Value2, data, size);
}

FLOAT FSettingsData::GetFloat() const
{
    FLOAT value = 0.f;
    if (Type == SDT_Float)
        memcpy(&value, &Value1, sizeof(value));
    return value;
}

DOUBLE FSettingsData::GetDouble() const
{
    DOUBLE value = 0.0;
    if (Type == SDT_Double)
        memcpy(&value, &Value2, sizeof(value));
    return value;
}

FString FSettingsData::ToString() const
{
    switch (Type) {
    case SDT_Int32: return Printf(TEXT("%d"), GetInt());
    case SDT_String: return FString(GetString());
    case SDT_Double: return Printf(TEXT("%f"), GetDouble());
    case SDT_Float: return Printf(TEXT("%f"), static_cast<DOUBLE>(GetFloat()));
    default: return FString(TEXT(""));
    }
}

// keeps the type the value has. false for a type that has no text.
UBOOL FSettingsData::FromString(const FString& text)
{
    switch (Type) {
    case SDT_Int32: SetData(appAtoi(*text)); return 1;
    case SDT_String: SetData(*text); return 1;
    case SDT_Double: SetData(static_cast<DOUBLE>(CrtWtof(*text))); return 1;
    case SDT_Float: SetData(static_cast<FLOAT>(CrtWtof(*text))); return 1;
    default: return 0;
    }
}

template <class T> static T* FindId(TArray<T>& items, INT T::*idMember, INT id)
{
    for (INT i = 0; i < items.ArrayNum; i++)
        if (items(i).*idMember == id)
            return &items(i);
    return nullptr;
}

// the id that goes with a name
template <class T> static UBOOL FindIdOfName(TArray<T>& items, FName name, INT& id)
{
    for (INT i = 0; i < items.ArrayNum; i++) {
        if (items(i).Name == name) {
            id = items(i).Id;
            return 1;
        }
    }
    return 0;
}

template <class T> static FName FindNameOfId(TArray<T>& items, INT id)
{
    const T* item = FindId(items, &T::Id, id);
    return item ? item->Name : FName();
}

// settings with a list of values ----------------------------------------------------------------------------------------

// 822f9018
void USettings::SetStringSettingValue(INT stringSettingId, INT valueIndex, UBOOL bShouldAutoAdd)
{
    UBOOL found = 0;
    for (INT i = 0; i < LocalizedSettings.ArrayNum; i++) {
        if (LocalizedSettings(i).Id == stringSettingId) {
            found = 1;
            LocalizedSettings(i).ValueIndex = valueIndex;
        }
    }
    if (!found && bShouldAutoAdd == 1) {
        const INT index = LocalizedSettings.AddZeroed();
        LocalizedSettings(index).Id = stringSettingId;
        LocalizedSettings(index).ValueIndex = valueIndex;
    }
}

// 822f90c0
UBOOL USettings::GetStringSettingValue(INT stringSettingId, INT& valueIndex)
{
    const FLocalizedStringSetting* setting = FindId(LocalizedSettings, &FLocalizedStringSetting::Id, stringSettingId);
    if (setting)
        valueIndex = setting->ValueIndex;
    return setting != nullptr;
}

// 822f9118
UBOOL USettings::GetStringSettingValueNames(INT stringSettingId, TArray<FName>& values)
{
    const FLocalizedStringSettingMetaData* mapping = FindId(LocalizedSettingsMappings, &FLocalizedStringSettingMetaData::Id, stringSettingId);
    if (!mapping)
        return 0;
    for (INT i = 0; i < mapping->ValueMappings.ArrayNum; i++)
        values.AddItem(mapping->ValueMappings(i).Name);
    return 1;
}

// 822f9270
void USettings::SetStringSettingValueByName(FName stringSettingName, INT valueIndex, UBOOL bShouldAutoAdd)
{
    INT id;
    if (GetStringSettingId(stringSettingName, id))
        SetStringSettingValue(id, valueIndex, bShouldAutoAdd);
}

// 822f92d0
UBOOL USettings::GetStringSettingValueByName(FName stringSettingName, INT& valueIndex)
{
    INT id;
    return GetStringSettingId(stringSettingName, id) ? GetStringSettingValue(id, valueIndex) : 0;
}

// 822f9348
UBOOL USettings::GetStringSettingId(FName stringSettingName, INT& stringSettingId)
{
    return FindIdOfName(LocalizedSettingsMappings, stringSettingName, stringSettingId);
}

// 822f93b8
FName USettings::GetStringSettingName(INT stringSettingId) { return FindNameOfId(LocalizedSettingsMappings, stringSettingId); }

// 822f9428
FName USettings::GetStringSettingValueName(INT stringSettingId, INT valueIndex)
{
    for (INT i = 0; i < LocalizedSettingsMappings.ArrayNum; i++)
        if (LocalizedSettingsMappings(i).Id == stringSettingId)
            for (INT j = 0; j < LocalizedSettingsMappings(i).ValueMappings.ArrayNum; j++)
                if (LocalizedSettingsMappings(i).ValueMappings(j).Id == valueIndex)
                    return LocalizedSettingsMappings(i).ValueMappings(j).Name;
    return FName();
}

// 822f94d8
UBOOL USettings::IsWildcardStringSetting(INT stringSettingId)
{
    for (INT i = 0; i < LocalizedSettingsMappings.ArrayNum; i++) {
        if (LocalizedSettingsMappings(i).Id != stringSettingId)
            continue;
        // the original only looks at the setting with the index of the mapping, it does not search
        INT value = -1;
        if (i < LocalizedSettings.ArrayNum && LocalizedSettings(i).Id == stringSettingId)
            value = LocalizedSettings(i).ValueIndex;
        for (INT j = 0; j < LocalizedSettingsMappings(i).ValueMappings.ArrayNum; j++)
            if (LocalizedSettingsMappings(i).ValueMappings(j).Id == value)
                return LocalizedSettingsMappings(i).ValueMappings(j).bIsWildcard;
    }
    return 0;
}

// 822f95b8
FName USettings::GetStringSettingValueNameByName(FName stringSettingName)
{
    INT id;
    if (GetStringSettingId(stringSettingName, id))
        if (const FLocalizedStringSetting* setting = FindId(LocalizedSettings, &FLocalizedStringSetting::Id, id))
            return GetStringSettingValueName(id, setting->ValueIndex);
    return FName();
}

// 822f9680
UBOOL USettings::SetStringSettingValueFromStringByName(FName stringSettingName, FString& newValue)
{
    const FName value(*newValue, FNAME_Add);
    for (INT i = 0; i < LocalizedSettingsMappings.ArrayNum; i++) {
        const FLocalizedStringSettingMetaData& mapping = LocalizedSettingsMappings(i);
        if (mapping.Name != stringSettingName)
            continue;
        for (INT j = 0; j < mapping.ValueMappings.ArrayNum; j++) {
            if (mapping.ValueMappings(j).Name != value)
                continue;
            if (FLocalizedStringSetting* setting = FindId(LocalizedSettings, &FLocalizedStringSetting::Id, mapping.Id)) {
                setting->ValueIndex = mapping.ValueMappings(j).Id;
                return 1;
            }
        }
    }
    return 0;
}

// 822f9da0
void USettings::UpdateStringSettings(TArray<FLocalizedStringSetting>& settings, UBOOL bShouldAddIfMissing)
{
    for (INT i = 0; i < settings.ArrayNum; i++) {
        FLocalizedStringSetting* setting = FindId(LocalizedSettings, &FLocalizedStringSetting::Id, settings(i).Id);
        if (!setting && bShouldAddIfMissing)
            setting = &LocalizedSettings(LocalizedSettings.AddZeroed());
        if (setting)
            *setting = settings(i);
    }
}

// properties ------------------------------------------------------------------------------------------------------------

// 822f97d0
UBOOL USettings::GetPropertyId(FName propertyName, INT& propertyId) { return FindIdOfName(PropertyMappings, propertyName, propertyId); }

// 822f9840
FName USettings::GetPropertyName(INT propertyId) { return FindNameOfId(PropertyMappings, propertyId); }

// 822f98b0
FString USettings::GetPropertyAsString(INT propertyId)
{
    const FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    return property ? property->Data.ToString() : FString();
}

// 822f9938
FString USettings::GetPropertyAsStringByName(FName propertyName)
{
    INT id;
    if (GetPropertyId(propertyName, id))
        if (const FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, id))
            return property->Data.ToString();
    return FString();
}

// 822f99f8
UBOOL USettings::SetPropertyFromStringByName(FName propertyName, FString& newValue)
{
    INT id;
    if (GetPropertyId(propertyName, id))
        if (FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, id))
            return property->Data.FromString(newValue);
    return 0;
}

// 822f9aa0
void USettings::SetFloatProperty(INT propertyId, FLOAT value)
{
    FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    if (property && property->Data.Type == SDT_Float)
        property->Data.SetData(value);
}

// 822f9af0
UBOOL USettings::GetFloatProperty(INT propertyId, FLOAT& value)
{
    const FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    if (!property || property->Data.Type != SDT_Float)
        return 0;
    value = property->Data.GetFloat();
    return 1;
}

// 822f9b70
void USettings::SetIntProperty(INT propertyId, INT value)
{
    FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    if (property && property->Data.Type == SDT_Int32)
        property->Data.SetData(value);
}

// 822f9bc8
UBOOL USettings::GetIntProperty(INT propertyId, INT& value)
{
    const FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    if (!property || property->Data.Type != SDT_Int32)
        return 0;
    value = property->Data.GetInt();
    return 1;
}

// 822f9c40
void USettings::SetStringProperty(INT propertyId, const FString& value)
{
    FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    if (property && property->Data.Type == SDT_String)
        property->Data.SetData(*value);
}

// 822f9cb0
UBOOL USettings::GetStringProperty(INT propertyId, FString& value)
{
    const FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    if (!property || property->Data.Type != SDT_String)
        return 0;
    value = property->Data.GetString();
    return 1;
}

// 822f9d58
BYTE USettings::GetPropertyType(INT propertyId)
{
    const FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, propertyId);
    return property ? property->Data.Type : static_cast<BYTE>(SDT_Empty);
}

// 822f9e90
void USettings::UpdateProperties(TArray<FSettingsProperty>& props, UBOOL bShouldAddIfMissing)
{
    for (INT i = 0; i < props.ArrayNum; i++) {
        FSettingsProperty* property = FindId(Properties, &FSettingsProperty::PropertyId, props(i).PropertyId);
        if (!property && bShouldAddIfMissing)
            property = &Properties(Properties.AddZeroed());
        if (property)
            *property = props(i);
    }
}

// profile settings ------------------------------------------------------------------------------------------------------

// a profile setting that has both a mapping of the given type and a value
static FSettingsData* FindProfileValue(UOnlineProfileSettings* profile, INT id, FOnlineProfileSettingMetaData*& mapping)
{
    mapping = FindId(profile->ProfileMappings, &FOnlineProfileSettingMetaData::Id, id);
    if (mapping)
        for (INT i = 0; i < profile->ProfileSettings.ArrayNum; i++)
            if (profile->ProfileSettings(i).ProfileSetting.PropertyId == id)
                return &profile->ProfileSettings(i).ProfileSetting.Data;
    return nullptr;
}

// 823634c0
UBOOL UOnlineProfileSettings::GetProfileSettingId(FName profileSettingName, INT& profileSettingId)
{
    return FindIdOfName(ProfileMappings, profileSettingName, profileSettingId);
}

// 82363520
FName UOnlineProfileSettings::GetProfileSettingName(INT profileSettingId) { return FindNameOfId(ProfileMappings, profileSettingId); }

// 82363578
UBOOL UOnlineProfileSettings::IsProfileSettingIdMapped(INT profileSettingId)
{
    const FOnlineProfileSettingMetaData* mapping = FindId(ProfileMappings, &FOnlineProfileSettingMetaData::Id, profileSettingId);
    return mapping && mapping->MappingType == VMT_IdMapped;
}

// 823635c0
UBOOL UOnlineProfileSettings::GetProfileSettingValue(INT profileSettingId, FString& value)
{
    FOnlineProfileSettingMetaData* mapping;
    const FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data)
        return 0;
    if (mapping->MappingType != VMT_IdMapped) {
        value = data->ToString();
        return 1;
    }
    const FIdToStringMapping* name = FindId(mapping->ValueMappings, &FIdToStringMapping::Id, data->GetInt());
    if (name)
        value = name->Name.ToString();
    return name != nullptr;
}

// 82363838
FName UOnlineProfileSettings::GetProfileSettingValueName(INT profileSettingId)
{
    FOnlineProfileSettingMetaData* mapping;
    const FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    return data && mapping->MappingType == VMT_IdMapped ? FindNameOfId(mapping->ValueMappings, data->GetInt()) : FName();
}

// 82363920
UBOOL UOnlineProfileSettings::GetProfileSettingValues(INT profileSettingId, TArray<FName>& values)
{
    const FOnlineProfileSettingMetaData* mapping = FindId(ProfileMappings, &FOnlineProfileSettingMetaData::Id, profileSettingId);
    if (!mapping || mapping->MappingType != VMT_IdMapped)
        return 0;
    for (INT i = 0; i < mapping->ValueMappings.ArrayNum; i++)
        values.AddItem(mapping->ValueMappings(i).Name);
    return 1;
}

// 82363a60
UBOOL UOnlineProfileSettings::GetProfileSettingValueByName(FName profileSettingName, FString& value)
{
    INT id;
    return GetProfileSettingId(profileSettingName, id) ? GetProfileSettingValue(id, value) : 0;
}

// 82363ad8
UBOOL UOnlineProfileSettings::SetProfileSettingValueByName(FName profileSettingName, FString& newValue)
{
    INT id;
    return GetProfileSettingId(profileSettingName, id) ? SetProfileSettingValue(id, newValue) : 0;
}

// 82363b50
UBOOL UOnlineProfileSettings::SetProfileSettingValue(INT profileSettingId, FString& newValue)
{
    FOnlineProfileSettingMetaData* mapping;
    FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data)
        return 0;
    if (mapping->MappingType != VMT_IdMapped) {
        data->FromString(newValue);
        return 1;
    }
    INT id;
    if (!FindIdOfName(mapping->ValueMappings, FName(*newValue, FNAME_Add), id))
        return 0;
    data->SetData(id);
    return 1;
}

// 82363ce0
UBOOL UOnlineProfileSettings::GetProfileSettingValueId(INT profileSettingId, INT& valueId)
{
    FOnlineProfileSettingMetaData* mapping;
    const FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data || mapping->MappingType != VMT_IdMapped)
        return 0;
    valueId = data->GetInt();
    return 1;
}

// 82363d90
UBOOL UOnlineProfileSettings::GetProfileSettingValueInt(INT profileSettingId, INT& value)
{
    FOnlineProfileSettingMetaData* mapping;
    const FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data || mapping->MappingType != VMT_StringValue)
        return 0;
    value = data->GetInt();
    return 1;
}

// 82363e40
UBOOL UOnlineProfileSettings::GetProfileSettingValueFloat(INT profileSettingId, FLOAT& value)
{
    FOnlineProfileSettingMetaData* mapping;
    const FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data || mapping->MappingType != VMT_StringValue)
        return 0;
    value = data->GetFloat();
    return 1;
}

// 82363ef8
UBOOL UOnlineProfileSettings::SetProfileSettingValueId(INT profileSettingId, INT value)
{
    FOnlineProfileSettingMetaData* mapping;
    FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data || mapping->MappingType != VMT_IdMapped)
        return 0;
    data->SetData(value);
    return 1;
}

// 82363ff0
UBOOL UOnlineProfileSettings::SetProfileSettingValueInt(INT profileSettingId, INT value)
{
    FOnlineProfileSettingMetaData* mapping;
    FSettingsData* data = FindProfileValue(this, profileSettingId, mapping);
    if (!data || mapping->MappingType != VMT_StringValue)
        return 0;
    data->SetData(value);
    return 1;
}

// 823640e8
void UOnlineProfileSettings::SetToDefaults()
{
    ProfileSettings.Empty();
    for (INT i = 0; i < DefaultSettings.ArrayNum; i++) {
        const INT index = ProfileSettings.AddZeroed();
        ProfileSettings(index) = DefaultSettings(i);
    }
    AppendVersionToSettings();
}

// 823641f8
void UOnlineProfileSettings::AppendVersionToReadIds()
{
    if (ProfileSettingIds.FindItem(PSI_ProfileVersionNum) == -1)
        ProfileSettingIds.AddItem(PSI_ProfileVersionNum);
}

static FSettingsData* FindVersion(UOnlineProfileSettings* profile)
{
    for (INT i = 0; i < profile->ProfileSettings.ArrayNum; i++)
        if (profile->ProfileSettings(i).ProfileSetting.PropertyId == PSI_ProfileVersionNum)
            return &profile->ProfileSettings(i).ProfileSetting.Data;
    return nullptr;
}

// 823642b8
void UOnlineProfileSettings::AppendVersionToSettings()
{
    if (FindVersion(this))
        return;
    FOnlineProfileSetting& setting = ProfileSettings(ProfileSettings.AddZeroed());
    setting.Owner = OPPO_Game;
    setting.ProfileSetting.PropertyId = PSI_ProfileVersionNum;
    setting.ProfileSetting.Data.SetData(VersionNumber);
}

// 823643f0
INT UOnlineProfileSettings::GetVersionNumber()
{
    const FSettingsData* data = FindVersion(this);
    return data ? data->GetInt() : -1;
}

// 82364448
void UOnlineProfileSettings::SetDefaultVersionNumber()
{
    if (FSettingsData* data = FindVersion(this))
        data->SetData(VersionNumber);
}

// statistics ------------------------------------------------------------------------------------------------------------

// 82448f00
UBOOL UOnlineStatsWrite::GetStatId(FName statName, INT& statId) { return FindIdOfName(StatMappings, statName, statId); }

// 82448f60
FName UOnlineStatsWrite::GetStatName(INT statId) { return FindNameOfId(StatMappings, statId); }

static FSettingsData* FindStat(UOnlineStatsWrite* stats, INT id)
{
    FSettingsProperty* property = FindId(stats->Properties, &FSettingsProperty::PropertyId, id);
    return property ? &property->Data : nullptr;
}

// 82448fb8
void UOnlineStatsWrite::SetFloatStat(INT statId, FLOAT value)
{
    if (FSettingsData* stat = FindStat(this, statId))
        stat->SetData(value);
}

// 82449000
void UOnlineStatsWrite::SetIntStat(INT statId, INT value)
{
    if (FSettingsData* stat = FindStat(this, statId))
        stat->SetData(value);
}

// 82449050. only a double can be counted up, a float stays as it is.
void UOnlineStatsWrite::IncrementFloatStat(INT statId, FLOAT incBy)
{
    FSettingsData* stat = FindStat(this, statId);
    if (stat && stat->Type == SDT_Double)
        stat->SetData(stat->GetDouble() + incBy);
}

// 824490b0
void UOnlineStatsWrite::IncrementIntStat(INT statId, INT incBy)
{
    FSettingsData* stat = FindStat(this, statId);
    if (stat && stat->Type == SDT_Int32)
        stat->Value1 += incBy;
}

// 82449110
void UOnlineStatsWrite::DecrementFloatStat(INT statId, FLOAT decBy)
{
    FSettingsData* stat = FindStat(this, statId);
    if (stat && stat->Type == SDT_Double)
        stat->SetData(stat->GetDouble() - decBy);
}

// 82449170
void UOnlineStatsWrite::DecrementIntStat(INT statId, INT decBy)
{
    FSettingsData* stat = FindStat(this, statId);
    if (stat && stat->Type == SDT_Int32)
        stat->Value1 -= decBy;
}
