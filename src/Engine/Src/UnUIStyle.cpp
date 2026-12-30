// the looks of widgets for each of their states.
#include "EngineClasses.h"
#include "EngineNames.h"
#include "UnClass.h"
#include "UnMap.h"
#include "UnUI.h"
#include "UnWorld.h"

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

template <class T>
static void UpdateCustomStyle(UUIStyle* style, UUIStyle_Combo* combo, FStyleDataReference& reference, const FStyleDataReference& archetypeReference)
{
    T* const archetype = Cast<T>(archetypeReference.CustomStyleData);
    if (reference.IsCustomStyle()) {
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

static UBOOL IsZero(const FGuid& id) { return !id.A && !id.B && !id.C && !id.D; }
static UBOOL IsSame(const FGuid& a, const FGuid& b) { return a.A == b.A && a.B == b.B && a.C == b.C && a.D == b.D; }

// the style that style data belongs to. the data of a combo lies in the combo.
static UUIStyle* GetOwnerStyle(const UUIStyle_Data* data)
{
    UUIStyle* const style = Cast<UUIStyle>(data->Outer);
    return style ? style : Cast<UUIStyle>(data->Outer->Outer);
}

// 823601c0
void UUIStyle::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < StateDataMap.Num(); i++) {
        AddReferencedObject(objects, StateDataMap.Pairs(i).Key);
        AddReferencedObject(objects, StateDataMap.Pairs(i).Value);
    }
}

// 823608c0
UUIStyle_Data* UUIStyle::GetStyleForStateByClass(UClass* stateClass)
{
    for (INT i = 0; i < StateDataMap.Num(); i++)
        if (StateDataMap.Pairs(i).Key->Class == stateClass) {
            if (StateDataMap.Pairs(i).Value)
                return StateDataMap.Pairs(i).Value;
            break;
        }
    UUIStyle* const archetype = Cast<UUIStyle>(ObjectArchetype);
    return archetype ? archetype->GetStyleForStateByClass(stateClass) : nullptr;
}

// 82360978: the data of the state's template, made after that of the archetype when there is none
UUIStyle_Data* UUIStyle::AddNewState(UUIState* state)
{
    while (state && !state->HasAnyFlags(RF_ClassDefaultObject | RF_ArchetypeObject))
        state = Cast<UUIState>(state->ObjectArchetype);
    if (!state)
        return nullptr;
    if (UUIStyle_Data* const data = StateDataMap.FindRef(state))
        return data;

    UUIStyle_Data* const parent = GetStyleForState(state);
    FName name;
    QWORD flags = RF_Public | RF_Transactional;
    if (parent) {
        if (!parent->HasAnyFlags(RF_ClassDefaultObject))
            name = parent->GetFName();
        flags |= parent->ObjectFlags;
    }
    UUIStyle_Data* const data = static_cast<UUIStyle_Data*>(StaticConstructObject(StyleDataClass, this, name, flags, parent));
    if (data) {
        Modify(1);
        data->Created(state);
        StateDataMap.Set(state, data);
        data->bEnabled = 1;
    }
    return data;
}

// 82360b80: for a state only when the data is this style's own
UBOOL UUIStyle::IsDirty(UUIState* state) const
{
    if (const UUIStyle_Data* const data = state ? GetStyleForState(state) : nullptr) {
        for (INT i = 0; i < StateDataMap.Num(); i++)
            if (StateDataMap.Pairs(i).Value == data)
                return data->IsDirty();
        return 0;
    }
    for (INT i = 0; i < StateDataMap.Num(); i++)
        if (StateDataMap.Pairs(i).Value && StateDataMap.Pairs(i).Value->IsDirty())
            return 1;
    return 0;
}

// 82360c98
UBOOL UUIStyle::IsReferencingStyle(const UUIStyle* style) const
{
    if (style == this)
        return 1;
    for (INT i = 0; i < StateDataMap.Num(); i++)
        if (StateDataMap.Pairs(i).Value && StateDataMap.Pairs(i).Value->IsReferencingStyle(style))
            return 1;
    return 0;
}

// 82360d38
UBOOL UUIStyle::IsDefaultStyle() const
{
    static const FName image(TEXT("DefaultImageStyle")), text(TEXT("DefaultTextStyle")), combo(TEXT("DefaultComboStyle"));
    return StyleTag == image || StyleTag == text || StyleTag == combo;
}

// 82360e30
UBOOL UUIStyle_Data::IsDirty() const { return bDirty; }

// 82360e40
void UUIStyle_Data::SetDirtiness(UBOOL bIsDirty) { bDirty = bIsDirty; }

// 82360e50
UBOOL UUIStyle_Data::MatchesStyleData(UUIStyle_Data* other) const
{
    return !other || other == this ||
           (other->StyleColor.R == StyleColor.R && other->StyleColor.G == StyleColor.G && other->StyleColor.B == StyleColor.B &&
            other->StyleColor.A == StyleColor.A);
}

// 82360eb0: the text is only looked at when the color differs, as in the image style. that is how the console does it.
UBOOL UUIStyle_Text::MatchesStyleData(UUIStyle_Data* other) const
{
    const UBOOL matches = UUIStyle_Data::MatchesStyleData(other);
    const UUIStyle_Text* const text = Cast<UUIStyle_Text>(other);
    if (matches || !text || text == this)
        return matches;
    return text->StyleFont == StyleFont && memcmp(&text->Attributes, &Attributes, sizeof(Attributes)) == 0 &&
           text->Alignment[0] == Alignment[0] && text->Alignment[1] == Alignment[1];
}

// 82360f80
void UUIStyle_Text::ValidateStyleData()
{
    if (!StyleFont)
        StyleFont = GEngine->TinyFont;
    if (!StyleFont)
        StyleFont = GEngine->SmallFont;
    if (!StyleFont)
        StyleFont = GEngine->MediumFont;
    if (!StyleFont)
        StyleFont = GEngine->LargeFont;
}

// 822f6c40
UBOOL FUIImageAdjustmentData::Matches(const FUIImageAdjustmentData& other) const
{
    for (INT i = 0; i < 2; i++)
        if (ProtectedRegion.Value[i] != other.ProtectedRegion.Value[i] || ProtectedRegion.ScaleType[i] != other.ProtectedRegion.ScaleType[i])
            return 0;
    return AdjustmentType == other.AdjustmentType && Alignment == other.Alignment;
}

// 82360fd0
UBOOL UUIStyle_Image::MatchesStyleData(UUIStyle_Data* other) const
{
    const UBOOL matches = UUIStyle_Data::MatchesStyleData(other);
    const UUIStyle_Image* const image = Cast<UUIStyle_Image>(other);
    if (matches || !image || image == this)
        return matches;
    return image->DefaultImage == DefaultImage && image->AdjustmentType[0].Matches(AdjustmentType[0]) &&
           image->AdjustmentType[1].Matches(AdjustmentType[1]);
}

// 82361078: starts with the default styles of the skin
void UUIStyle_Combo::Created(UUIState* addedToState)
{
    UUISkin* const skin = Cast<UUISkin>(GetOwnerStyle(this)->Outer);
    if (!TextStyle.GetStyleData()) {
        TextStyle.SourceStyleID = skin->StyleNameMap.FindRef(FName(TEXT("DefaultTextStyle")))->StyleID;
        TextStyle.SourceState = addedToState;
    }
    if (!ImageStyle.GetStyleData()) {
        ImageStyle.SourceStyleID = skin->StyleNameMap.FindRef(FName(TEXT("DefaultImageStyle")))->StyleID;
        ImageStyle.SourceState = addedToState;
    }
    ResolveExternalReferences(skin);
}

// 823611b0
void UUIStyle_Combo::ResolveExternalReferences(UUISkin* activeSkin)
{
    TextStyle.SourceStyle = activeSkin->StyleLookupTable.FindRef(TextStyle.SourceStyleID);
    ImageStyle.SourceStyle = activeSkin->StyleLookupTable.FindRef(ImageStyle.SourceStyleID);
}

// 823611f8
void UUIStyle_Combo::ValidateStyleData()
{
    if (TextStyle.CustomStyleData)
        TextStyle.CustomStyleData->ValidateStyleData();
    if (ImageStyle.CustomStyleData)
        ImageStyle.CustomStyleData->ValidateStyleData();
}

// 82361258
UBOOL UUIStyle_Combo::MatchesStyleData(UUIStyle_Data* other) const
{
    const UBOOL matches = UUIStyle_Data::MatchesStyleData(other);
    const UUIStyle_Combo* const combo = Cast<UUIStyle_Combo>(other);
    if (!matches || !combo || combo == this)
        return matches;
    return combo->TextStyle.Matches(TextStyle) && combo->ImageStyle.Matches(ImageStyle);
}

// 823612e0
UBOOL UUIStyle_Combo::IsDirty() const { return bDirty || TextStyle.IsDirty() || ImageStyle.IsDirty(); }

// 82361340
void UUIStyle_Combo::SetDirtiness(UBOOL bIsDirty)
{
    bDirty = bIsDirty;
    TextStyle.GetStyleData()->SetDirtiness(bIsDirty);
    ImageStyle.GetStyleData()->SetDirtiness(bIsDirty);
}

// 823613b8
UBOOL UUIStyle_Combo::IsReferencingStyle(const UUIStyle* style) const
{
    const UUIStyle_Data* const image = ImageStyle.GetStyleData();
    const UUIStyle_Data* const text = TextStyle.GetStyleData();
    return image && text && (GetOwnerStyle(image) == style || GetOwnerStyle(text) == style);
}

// 82361560: 1 when the reference has a style of its own that lies in the owner
UBOOL FStyleDataReference::IsCustomStyle() const { return CustomStyleData && GetOwnerStyle(CustomStyleData) == OwnerStyle; }

// 823615d0
UUIStyle_Data* FStyleDataReference::GetStyleData() const
{
    if (IsCustomStyle() && CustomStyleData->bEnabled)
        return CustomStyleData;
    if (!SourceStyle || !SourceState)
        return nullptr;
    if (UUIStyle_Data* const data = SourceStyle->GetStyleForState(SourceState))
        return data;
    UUIStyle_Data* data = nullptr;
    SourceStyle->ProcessEvent(SourceStyle->FindFunctionChecked(ENGINE_GetDefaultStyle), &data);
    return data;
}

// 82361688
UBOOL FStyleDataReference::IsDirty() const
{
    if (IsCustomStyle() && CustomStyleData->bEnabled)
        return CustomStyleData->IsDirty();
    return SourceStyle && SourceState && SourceStyle->IsDirty(SourceState);
}

// 82361728
UBOOL FStyleDataReference::Matches(const FStyleDataReference& other) const
{
    if (SourceStyle != other.SourceStyle || SourceState != other.SourceState || !IsSame(SourceStyleID, other.SourceStyleID) ||
        CustomStyleData != other.CustomStyleData || OwnerStyle != other.OwnerStyle)
        return 0;
    const UUIStyle_Data* const data = GetStyleData();
    UUIStyle_Data* const otherData = other.GetStyleData();
    return data && data->MatchesStyleData(otherData);
}

UBOOL FUIStyleReference::IsAllowed(const UUIStyle* style) const
{
    return style && style->StyleDataClass && (!RequiredStyleClass || style->StyleDataClass->IsChildOf(RequiredStyleClass));
}

// 82361820
UBOOL FUIStyleReference::IsDefaultStyle(UUIStyle* style) const
{
    if (!style)
        return 0;
    UBOOL found;
    if (style->StyleTag == GetStyleTag(static_cast<UUISkin*>(style->Outer), &found))
        return 1;
    return !found && style->IsDefaultStyle();
}

// 823618b8
UUIStyle* FUIStyleReference::GetResolvedStyle(UUISkin* skin, UBOOL* bChanged)
{
    const UUIStyle* const previous = ResolvedStyle;
    if (skin && (!previous || previous->Outer != skin))
        ResolveStyle(skin);
    if (bChanged)
        *bChanged = ResolvedStyle != previous;
    return ResolvedStyle;
}

// the assigned style, or the default one when the skin has no fitting style with that id
static UUIStyle* FindReferencedStyle(const FUIStyleReference& reference, UUISkin* skin, FSTYLE_ID& id, UBOOL& isAssigned)
{
    id = reference.AssignedStyleID;
    isAssigned = 1;
    const FName tag = reference.GetStyleTag(skin);
    UUIStyle* style = IsZero(id) ? nullptr : skin->StyleLookupTable.FindRef(id);
    if (!reference.IsAllowed(style) && tag != NAME_None) {
        isAssigned = 0;
        style = nullptr;
        id = skin->FindStyleID(tag);
    }
    if (!style && !IsZero(id))
        style = skin->StyleLookupTable.FindRef(id);
    return reference.IsAllowed(style) ? style : nullptr;
}

// 82361920: 0 without a skin or an id
UBOOL FUIStyleReference::ResolveStyle(UUISkin* skin)
{
    if (!skin)
        return 0;
    FSTYLE_ID id;
    UBOOL isAssigned;
    UUIStyle* const style = FindReferencedStyle(*this, skin, id, isAssigned);
    if (style && isAssigned && !IsDefaultStyle(style))
        AssignedStyleID = id;
    ResolvedStyle = style;
    return !IsZero(id);
}

// 82361b20
UUIStyle* FUIStyleReference::FindStyle(UUISkin* skin) const
{
    FSTYLE_ID id;
    UBOOL isAssigned;
    return skin ? FindReferencedStyle(*this, skin, id, isAssigned) : nullptr;
}

// 82361cb0: the tag of the default style when the skin has it, else that of the kind of data
FName FUIStyleReference::GetStyleTag(UUISkin* skin, UBOOL* bFound) const
{
    if (bFound)
        *bFound = 0;
    if (DefaultStyleTag != NAME_None && skin && skin->StyleNameMap.FindRef(DefaultStyleTag)) {
        if (bFound)
            *bFound = 1;
        return DefaultStyleTag;
    }
    if (RequiredStyleClass) {
        static const FName text(TEXT("DefaultTextStyle")), image(TEXT("DefaultImageStyle")), combo(TEXT("DefaultComboStyle"));
        if (RequiredStyleClass->IsChildOf(UUIStyle_Text::StaticClass()))
            return text;
        if (RequiredStyleClass->IsChildOf(UUIStyle_Image::StaticClass()))
            return image;
        if (RequiredStyleClass->IsChildOf(UUIStyle_Combo::StaticClass()))
            return combo;
    }
    return NAME_None;
}

// 82361e18: a default style is kept without its id
UBOOL FUIStyleReference::SetStyle(UUIStyle* style)
{
    if (!style) {
        if (!IsZero(AssignedStyleID))
            ResolvedStyle = nullptr;
        AssignedStyleID = {};
        return 1;
    }
    if (!IsAllowed(style))
        return 0;
    ResolvedStyle = style;
    if (IsDefaultStyle(style))
        AssignedStyleID = {};
    else
        AssignedStyleID = style->StyleID;
    return 1;
}

// 8235f388
FSTYLE_ID UUISkin::FindStyleID(FName styleTag) const
{
    const UUIStyle* const style = StyleNameMap.FindRef(styleTag);
    return style ? style->StyleID : FSTYLE_ID{};
}

// 8235fdb8
void UUISkin::AddReferencedObjects(TArray<UObject*>& objects)
{
    for (INT i = 0; i < StyleLookupTable.Num(); i++)
        AddReferencedObject(objects, StyleLookupTable.Pairs(i).Value);
}
