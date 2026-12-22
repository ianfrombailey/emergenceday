// the settings and the texts of objects.
#include "UnConfig.h"
#include "UnMisc.h"
#include "UnSystem.h"

// 822b95a0
FString UClass::GetConfigName() const
{
    if (ClassConfigName == FName(NAME_Engine))
        return GEngineIni;
    if (ClassConfigName == FName(NAME_Editor))
        return GEditorIni;
    if (ClassConfigName == FName(NAME_Input))
        return GInputIni;
    if (ClassConfigName == FName(NAME_Game))
        return GGameIni;
    if (ClassConfigName == NAME_None)
        return TEXT("");
    return appGameConfigDir() + GGameName + ClassConfigName.ToString() + TEXT(".ini");
}

static UBOOL HasOwnConfig(const UObject* object)
{
    return object->Class->HasAnyClassFlags(CLASS_PerObjectConfig) && !object->HasAnyFlags(RF_ClassDefaultObject);
}

static FString PerObjectSection(const UObject* object)
{
    return Printf(TEXT("%s %s"), *object->GetName(), *object->Class->GetName());
}

FString UObject::GetConfigFile(const UObject* object)
{
    if (HasOwnConfig(object) && const_cast<UObject*>(object)->GetOutermost() != GObjTransientPkg && !object->Slot00())
        return appGameConfigDir() + GGameName + (object->Outer ? object->Outer->GetName() : FString(TEXT("None"))) + TEXT(".ini");
    return object->Class->GetConfigName();
}

// what LoadConfig does besides the object itself
constexpr DWORD LCPF_ReadParentSections = 1;
constexpr DWORD LCPF_PropagateToChildDefaultObjects = 2;
constexpr DWORD LCPF_PropagateToInstances = 4;
constexpr DWORD LCPF_ReloadComplete = 8;

// 822aad68
void UObject::LoadConfig(UClass* c, const TCHAR* file, DWORD propagation, UProperty* only)
{
    if (!c)
        c = Class;
    if (!c->HasAnyClassFlags(CLASS_Config))
        return;
    if (UClass* super = c->GetSuperClass()) {
        const UBOOL superHasConfig = super->HasAnyClassFlags(CLASS_Config);
        if (superHasConfig && propagation & LCPF_ReadParentSections) {
            LoadConfig(super, nullptr, propagation, only);
        } else if (propagation & LCPF_PropagateToChildDefaultObjects) {
            for (FObjectIterator it(UClass::StaticClass()); it; ++it) {
                UClass* child = static_cast<UClass*>(*it);
                if (child->IsChildOf(c))
                    child->GetDefaultObject()->LoadConfig(child, nullptr,
                        propagation & (LCPF_PropagateToInstances | LCPF_ReloadComplete), only);
            }
            return;
        } else if (propagation & LCPF_PropagateToInstances) {
            // below the first class with a config every subclass is reached this way
            for (FObjectIterator it; it; ++it)
                if (superHasConfig ? it->IsA(c) : it->Class == c)
                    it->LoadConfig(it->Class, nullptr, propagation & LCPF_ReloadComplete, only);
        }
    }
    if (propagation & (LCPF_PropagateToChildDefaultObjects | LCPF_PropagateToInstances))
        return;

    const FString name = file ? FString(file) : GetConfigFile(this);
    const UBOOL own = HasOwnConfig(this);
    FString section;
    if (own)
        section = PerObjectSection(this);
    for (UProperty* property = c->ConfigLink; property; property = property->ConfigLinkNext) {
        if (only && only != property)
            continue;
        if (!own)
            section = (property->PropertyFlags & CPF_GlobalConfig ? property->GetOwnerClass() : c)->GetPathName();
        const FString key = property->GetName();
        BYTE* value = property->ValuePtr(reinterpret_cast<BYTE*>(this));

        if (property->IsA(UArrayProperty::StaticClass())) {
            const UArrayProperty* array = static_cast<UArrayProperty*>(property);
            TArray<FString> list;
            if (const FConfigSection* lines = GConfig->GetSectionPrivate(*section, 0, 1, *name))
                lines->MultiFind(key, list);
            if (!list.Num())
                continue;
            array->DestroyValue(value);
            FArray& elements = *reinterpret_cast<FArray*>(value);
            const INT size = array->Inner->ElementSize;
            const INT first = elements.Add(list.Num(), size, 8);
            memset(static_cast<BYTE*>(elements.Data) + first * size, 0, list.Num() * size);
            // the last line comes first in the list
            for (INT i = list.Num() - 1, to = 0; i >= 0; i--, to++)
                array->Inner->ImportText(*list(i), static_cast<BYTE*>(elements.Data) + to * size, 0, this);
        } else if (!property->IsA(UMapProperty::StaticClass())) { // maps are looked up and then left alone
            for (INT i = 0; i < property->ArrayDim; i++) {
                const FString element = property->ArrayDim == 1 ? key : Printf(TEXT("%s[%i]"), *key, i);
                FString text;
                if (GConfig->GetString(*section, *element, text, *name))
                    property->ImportText(*text, value + i * property->ElementSize, 0, this);
            }
        }
    }
    if (propagation & LCPF_ReloadComplete)
        PostReloadConfig(only);
}

// 822ad268
void UObject::SaveConfig(QWORD flags, const TCHAR* file)
{
    if (!Class->HasAnyClassFlags(CLASS_Config))
        return;
    DWORD propagation = 0;
    const FString name = file ? FString(file) : GetConfigFile(this);
    const UBOOL own = HasOwnConfig(this);
    FString section;
    if (own)
        section = PerObjectSection(this);
    for (UProperty* property = Class->ConfigLink; property; property = property->ConfigLinkNext) {
        if ((property->PropertyFlags & flags) != flags)
            continue;
        UClass* sectionClass = Class;
        if (property->PropertyFlags & CPF_GlobalConfig) {
            propagation |= LCPF_PropagateToChildDefaultObjects;
            sectionClass = property->GetOwnerClass();
            if (sectionClass != Class)
                propagation |= LCPF_ReadParentSections;
        }
        if (!own)
            section = sectionClass->GetPathName();
        const FString key = property->GetName();
        const BYTE* value = property->ValuePtr(reinterpret_cast<BYTE*>(this));

        if (property->IsA(UArrayProperty::StaticClass())) {
            const UProperty* inner = static_cast<UArrayProperty*>(property)->Inner;
            FConfigSection* lines = GConfig->GetSectionPrivate(*section, 1, 0, *name);
            lines->Remove(key);
            const FArray& elements = *reinterpret_cast<const FArray*>(value);
            for (INT i = 0; i < elements.ArrayNum; i++) {
                const BYTE* element = static_cast<const BYTE*>(elements.Data) + i * inner->ElementSize;
                FString text;
                inner->ExportTextItem(text, element, element, this, 0);
                lines->AddPair(key, text);
            }
        } else if (property->IsA(UMapProperty::StaticClass())) {
            GConfig->GetSectionPrivate(*section, 1, 0, *name)->Remove(key);
        } else {
            const BYTE* data = reinterpret_cast<const BYTE*>(this);
            for (INT i = 0; i < property->ArrayDim; i++) {
                FString text;
                property->ExportElement(i, text, data, data, this, 0);
                GConfig->SetString(*section, *(property->ArrayDim == 1 ? key : Printf(TEXT("%s[%i]"), *key, i)), *text, *name);
            }
        }
    }
    GConfig->Flush(0);
    Class->GetDefaultObject()->LoadConfig(nullptr, *name, propagation);
}

static void LoadLocalizedStruct(const UStruct* type, const TCHAR* package, const TCHAR* section, const TCHAR* prefix,
    UObject* parent, BYTE* data);

// 822ab968: takes all lines of the key, or without any the lines key[0], key[1] and so on
static void LoadLocalizedArray(const UArrayProperty* array, const TCHAR* package, const TCHAR* section, const TCHAR* key,
    UObject* parent, BYTE* data)
{
    FConfigSection* lines = nullptr;
    for (INT i = 0; i < GSys->LocalizationPaths.Num() && !lines; i++) {
        lines = GConfig->GetSectionPrivate(section, 0, 1, *LocalizationFile(i, GLanguage, package));
        if (!lines)
            lines = GConfig->GetSectionPrivate(section, 0, 1, *LocalizationFile(i, TEXT("INT"), package));
    }
    if (!lines)
        return;

    FArray& elements = *reinterpret_cast<FArray*>(data);
    const INT size = array->Inner->ElementSize;
    TArray<FString> list;
    lines->MultiFind(key, list);
    const auto import = [&](INT index, const FString& text) {
        if (index >= elements.ArrayNum) {
            const INT count = index + 1 - elements.ArrayNum;
            const INT first = elements.Add(count, size, 8);
            memset(static_cast<BYTE*>(elements.Data) + first * size, 0, count * size);
        }
        array->Inner->ImportText(*text, static_cast<BYTE*>(elements.Data) + index * size, PPF_LocalizedOnly, parent);
    };
    if (list.Num() > 0) {
        for (INT i = list.Num() - 1, to = 0; i >= 0; i--, to++)
            import(to, list(i));
        return;
    }
    // elements that have no line keep what they hold
    const INT count = elements.ArrayNum;
    const FString* found;
    INT i = 0;
    do {
        found = lines->Find(Printf(TEXT("%s[%i]"), key, i));
        if (found)
            import(i, *found);
        i++;
    } while (found || i < count);
}

// 822ac7c0
static void LoadLocalizedProperty(const UProperty* property, const TCHAR* package, const TCHAR* section, const TCHAR* key,
    UObject* parent, BYTE* data)
{
    if (property->Class == UStructProperty::StaticClass()) {
        LoadLocalizedStruct(static_cast<const UStructProperty*>(property)->Struct, package, section, key, parent, data);
    } else if (property->Class == UArrayProperty::StaticClass()) {
        LoadLocalizedArray(static_cast<const UArrayProperty*>(property), package, section, key, parent, data);
    } else {
        const FString text = Localize(section, key, package, nullptr, 1);
        if (text.Len() > 0)
            property->ImportText(*text, data, PPF_LocalizedOnly, parent);
    }
}

// 822ac278
static void LoadLocalizedStruct(const UStruct* type, const TCHAR* package, const TCHAR* section, const TCHAR* prefix,
    UObject* parent, BYTE* data)
{
    for (UProperty* property = type->PropertyLink; property; property = property->PropertyLinkNext) {
        if (!property->IsLocalized())
            continue;
        for (INT i = 0; i < property->ArrayDim; i++) {
            FString key;
            if (prefix)
                key = Printf(TEXT("%s."), prefix);
            key += property->ArrayDim < 2 ? *property->GetName() : *Printf(TEXT("%s[%d]"), *property->GetName(), i);
            LoadLocalizedProperty(property, package, section, *key, parent, data + property->Offset + i * property->ElementSize);
        }
    }
}

UBOOL UObject::GetLocalizationNames(UObject* object, FString& package, FString& section, FString& prefix)
{
    UClass* c = object->Class;
    if (!c->HasAnyClassFlags(CLASS_Localized))
        return 0;
    prefix = TEXT("");
    if (object->HasAnyFlags(RF_ClassDefaultObject) || !object->HasAnyFlags(RF_PerObjectLocalized)) {
        package = c->GetOutermost()->GetName();
        section = c->GetName();
        return 1;
    }
    const UBOOL transient = object->GetOutermost() == GObjTransientPkg;
    if (!c->HasAnyClassFlags(CLASS_PerObjectConfig)) {
        UClass* outerClass = object->Outer->Class;
        package = transient ? outerClass->GetOutermost()->GetName() : object->GetOutermost()->GetName();
        section = transient ? outerClass->GetName() : object->Outer->GetName();
        prefix = object->GetName();
        return 1;
    }
    static const UBOOL isWar = !appStricmp(GGameName, TEXT("War"));
    package = transient ? c->GetOutermost()->GetName() : object->GetOutermost()->GetName();
    if (transient || !isWar) {
        section = PerObjectSection(object);
    } else {
        section = object->Outer ? object->Outer->GetName() : FString(TEXT("None"));
        prefix = object->GetName();
    }
    return 1;
}

// 822ac8c0
void UObject::LoadLocalized(UObject* locBase, UBOOL loadHierarchy)
{
    if (!locBase)
        locBase = this;
    UClass* c = locBase->Class;
    if (!c->HasAnyClassFlags(CLASS_Localized))
        return;
    if (loadHierarchy == 1)
        LoadLocalized(locBase->ObjectArchetype, loadHierarchy);
    FString package, section, prefix;
    if (GetLocalizationNames(locBase, package, section, prefix))
        LoadLocalizedStruct(c, *package, *section, prefix.Len() > 0 ? *prefix : nullptr, this, reinterpret_cast<BYTE*>(this));
}
