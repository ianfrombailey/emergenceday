// the looks of widgets for each of their states.
#include "EngineClasses.h"
#include "UnClass.h"

void UUIStyle::ReloadStyle(UObject* style, UObject* archetype)
{
    style->Modify(1);
    FReloadObjectArc arc;
    arc.ArIsSaving = 1;
    arc.SerializeObject(style);
    style->SetArchetype(archetype);
    arc.ArIsLoading = 1;
    arc.SerializeObject(style);
}

UUIStyle_Data* UUIStyle::GetStyleForState(UUIState* state) const
{
    // the map of an archetype holds the templates of the states
    UUIState* key = state;
    while (key && !key->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
        key = Cast<UUIState>(key->ObjectArchetype); // 82363110
    UUIStyle_Data* const* found = nullptr;
    for (; key && key->Class == state->Class && !found; key = Cast<UUIState>(key->ObjectArchetype))
        found = StateDataMap.Find(key);
    if (found && *found)
        return *found;

    const UUIStyle* archetype = Cast<UUIStyle>(ObjectArchetype);
    if (!archetype || IsTemplate(archetype, RF_ClassDefaultObject | RF_ArchetypeObject))
        return nullptr;
    return archetype->GetStyleForState(state);
}

// 82361560: 1 when the reference has a style of its own that lies in the owner
static UBOOL IsCustomStyle(const FStyleDataReference& reference)
{
    const UUIStyle_Data* custom = reference.CustomStyleData;
    if (!custom)
        return 0;
    const UUIStyle* outer = Cast<UUIStyle>(custom->Outer);
    if (!outer)
        outer = Cast<UUIStyle>(custom->Outer->Outer);
    return outer == reference.OwnerStyle;
}

template <class T>
static void UpdateCustomStyle(UUIStyle* style, UUIStyle_Combo* combo, FStyleDataReference& reference, const FStyleDataReference& archetypeReference)
{
    T* const archetype = Cast<T>(archetypeReference.CustomStyleData);
    if (IsCustomStyle(reference)) {
        T* const custom = Cast<T>(reference.CustomStyleData);
        if (custom->ObjectArchetype != archetype)
            style->ReloadStyle(custom, archetype);
        return;
    }
    T* const custom = static_cast<T*>(
        UObject::StaticConstructObject(T::StaticClass(), combo, NAME_None, RF_Public | RF_Transactional, archetype));
    custom->Modify(1);
    custom->bEnabled = 0;
    combo->Modify(1);
    reference.OwnerStyle = style;
    reference.CustomStyleData = custom;
}

void UUIStyle::PostLoad()
{
    Super::PostLoad();
    if (HasAnyFlags(RF_ClassDefaultObject))
        return;
    for (INT i = 0; i < StateDataMap.Num(); i++) {
        UUIState* const state = StateDataMap.Pairs(i).Key;
        UUIStyle_Data* const data = StateDataMap.Pairs(i).Value;
        const UUIStyle* const archetype = static_cast<UUIStyle*>(ObjectArchetype);
        if (archetype == UUIStyle::StaticClass()->GetDefaultObject())
            continue;
        UUIStyle_Data* const parent = archetype->GetStyleForState(state);
        if (!parent)
            continue;
        if (!parent->HasAnyFlags(RF_ClassDefaultObject) && parent != data->ObjectArchetype)
            ReloadStyle(data, parent);
        if (UUIStyle_Combo* const combo = Cast<UUIStyle_Combo>(data)) {
            const UUIStyle_Combo* const parentCombo = Cast<UUIStyle_Combo>(parent);
            UpdateCustomStyle<UUIStyle_Text>(this, combo, combo->TextStyle, parentCombo->TextStyle);
            UpdateCustomStyle<UUIStyle_Image>(this, combo, combo->ImageStyle, parentCombo->ImageStyle);
        }
    }
}
