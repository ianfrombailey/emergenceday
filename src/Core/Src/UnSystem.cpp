#include "UnSystem.h"

IMPLEMENT_CLASS(USystem) // 82334b20

// a list of T in the class, with a property for its elements
template <class T>
static void AddList(USystem* system, const TCHAR* name, const void* member, const TCHAR* inner)
{
    UArrayProperty* list = UProperty::NewNative<UArrayProperty>(system->Class, name, OffsetIn(system, member), CPF_Config);
    void* memory = UObject::StaticAllocateObject(T::StaticClass(), list, FName(inner), RF_Public, nullptr, GError, nullptr, nullptr, nullptr);
    list->Inner = new (memory) T;
}

void USystem::StaticConstructor()
{
    const auto add = [this](auto* type, const TCHAR* name, const void* member) {
        UProperty::NewNative<std::remove_pointer_t<decltype(type)>>(Class, name, OffsetIn(this, member), CPF_Config);
    };
    add(static_cast<UIntProperty*>(nullptr), TEXT("PurgeCacheDays"), &PurgeCacheDays);
    add(static_cast<UFloatProperty*>(nullptr), TEXT("AsyncIOBandwidthLimit"), &AsyncIOBandwidthLimit);
    add(static_cast<UStrProperty*>(nullptr), TEXT("SavePath"), &SavePath);
    add(static_cast<UStrProperty*>(nullptr), TEXT("CachePath"), &CachePath);
    add(static_cast<UStrProperty*>(nullptr), TEXT("CacheExt"), &CacheExt);
    add(static_cast<UStrProperty*>(nullptr), TEXT("ScreenShotPath"), &ScreenShotPath);

    const TCHAR* const text = TEXT("StrProperty0");
    AddList<UStrProperty>(this, TEXT("Paths"), &Paths, text);
    AddList<UStrProperty>(this, TEXT("ScriptPaths"), &ScriptPaths, text);
    AddList<UStrProperty>(this, TEXT("FRScriptPaths"), &FRScriptPaths, text);
    AddList<UStrProperty>(this, TEXT("BakeMapPaths"), &BakeMapPaths, text);
    AddList<UStrProperty>(this, TEXT("RunBakedPaths"), &RunBakedPaths, text);
    AddList<UNameProperty>(this, TEXT("Suppress"), &Suppress, TEXT("NameProperty0"));
    AddList<UStrProperty>(this, TEXT("Extensions"), &Extensions, text);
    AddList<UStrProperty>(this, TEXT("LocalizationPaths"), &LocalizationPaths, text);
    AddList<UStrProperty>(this, TEXT("CutdownPaths"), &CutdownPaths, text);
}
