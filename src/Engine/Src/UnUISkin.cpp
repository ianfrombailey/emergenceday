// skins: the styles, cursors and sounds the widgets look up by name.
#include "UnMap.h"
#include "UnMisc.h"
#include "UnUI.h"
#include "UnWorld.h"

// 82361f70
void FUIStyleDataContainer::InitializeStyle(UUIStyle_Data* styleData)
{
    bInitialized = 1;
    DrawColor = styleData->StyleColor;
    const UUIStyle_Text* text;
    const UUIStyle_Image* image;
    if (const UUIStyle_Combo* const combo = Cast<UUIStyle_Combo>(styleData)) {
        text = Cast<UUIStyle_Text>(combo->TextStyle.GetStyleData());
        image = Cast<UUIStyle_Image>(combo->ImageStyle.GetStyleData());
    } else {
        text = Cast<UUIStyle_Text>(styleData);
        image = Cast<UUIStyle_Image>(styleData);
    }

    if (text) {
        DrawFont = text->StyleFont;
        DrawColor = text->StyleColor;
        TextAttributes = text->Attributes;
        TextAlignment[0] = text->Alignment[0];
        TextAlignment[1] = text->Alignment[1];
    } else {
        DrawFont = nullptr;
        TextAttributes = {};
        TextAlignment[0] = TextAlignment[1] = 4;
    }
    if (image) {
        FallbackImage = image->DefaultImage;
        AtlasCoords = image->Coordinates;
        AdjustmentType[0] = image->AdjustmentType[0];
        AdjustmentType[1] = image->AdjustmentType[1];
    } else {
        FallbackImage = nullptr;
        AtlasCoords = {};
        AdjustmentType[0] = {};
        AdjustmentType[1] = {};
    }
}

static INT FindModifier(const TArray<FModifierData>& stack, const UUIStyle_Data* style)
{
    for (INT i = stack.Num() - 1; i >= 0; i--)
        if (stack(i).Style == style)
            return i;
    return -1;
}

// 82389c18
UBOOL FUIStringNodeModifier::AddStyle(UUIStyle_Data* style)
{
    if (!style || FindModifier(ModifierStack, style) != -1)
        return 0;
    ModifierStack(ModifierStack.AddZeroed()).Style = style;
    CustomStyleData.InitializeStyle(style);
    return 1;
}

// 82389cd0: takes the newest style off, whatever style is asked for. the first one stays.
UBOOL FUIStringNodeModifier::RemoveStyle(UUIStyle_Data* style)
{
    const INT count = ModifierStack.Num();
    if (count <= 0)
        return 0;
    const UUIStyle_Data* const newest = ModifierStack(count - 1).Style;
    if (!newest || count <= 1)
        return 0;
    const INT index = FindModifier(ModifierStack, newest);
    ModifierStack.Remove(index);
    if (index == count - 1) {
        const FModifierData& current = ModifierStack(ModifierStack.Num() - 1);
        CustomStyleData.InitializeStyle(current.Style);
        if (current.InlineFontStack.Num() > 0)
            CustomStyleData.DrawFont = current.InlineFontStack(current.InlineFontStack.Num() - 1);
    }
    return 1;
}

static UUISkin* GetArchetypeSkin(const UUISkin* skin) { return Cast<UUISkin>(skin->ObjectArchetype); }

// 8235f068
void UUISkin::Initialize()
{
    if (UUISkin* const archetype = GetArchetypeSkin(this))
        if (!archetype->HasAnyFlags(RF_ClassDefaultObject))
            archetype->Initialize();

    StyleLookupTable.Empty();
    StyleNameMap.Empty();
    SoundCueMap.Empty();
    GetLookupTables(StyleLookupTable, StyleNameMap, SoundCueMap);

    for (INT i = 0; i < CursorMap.Num(); i++) {
        const FUIMouseCursor& cursor = CursorMap.Pairs(i).Value;
        if (!cursor.Cursor)
            continue;
        UUIStyle* const* const style = StyleNameMap.Find(cursor.CursorStyle);
        if (!style || !*style)
            continue;
        if (UUIStyle_Image* const image = Cast<UUIStyle_Image>((*style)->GetStyleForStateByClass(UUIState_Enabled::StaticClass())))
            cursor.Cursor->ImageStyleData.InitializeStyle(image);
    }
    for (INT i = 0; i < Styles.Num(); i++)
        for (INT j = 0; j < Styles(i)->StateDataMap.Num(); j++) {
            UUIStyle_Data* const data = Styles(i)->StateDataMap.Pairs(j).Value;
            data->ResolveExternalReferences(this);
            data->ValidateStyleData();
        }
}

// 8235f290: what this skin has goes over what its archetype has
void UUISkin::GetLookupTables(TMap<FGuid, UUIStyle*>& stylesById, TMap<FName, UUIStyle*>& stylesByTag, TMap<FName, USoundCue*>& sounds)
{
    if (UUISkin* const archetype = GetArchetypeSkin(this))
        archetype->GetLookupTables(stylesById, stylesByTag, sounds);
    for (INT i = 0; i < Styles.Num(); i++) {
        stylesById.Set(Styles(i)->StyleID, Styles(i));
        stylesByTag.Set(Styles(i)->StyleTag, Styles(i));
    }
    for (INT i = 0; i < SoundCues.Num(); i++)
        if (SoundCues(i).SoundName != NAME_None)
            sounds.Set(SoundCues(i).SoundName, SoundCues(i).SoundToPlay);
}

// 8235eb68
FName UUISkin::GetDataStoreID() const { return FName(TEXT("Styles")); }

// 8235f420
UUITexture* UUISkin::GetCursorResource(FName cursorName)
{
    if (cursorName == NAME_None)
        return nullptr;
    if (const FUIMouseCursor* const cursor = CursorMap.Find(cursorName))
        return cursor->Cursor;
    UUISkin* const archetype = GetArchetypeSkin(this);
    return archetype && !archetype->HasAnyFlags(RF_ClassDefaultObject) ? archetype->GetCursorResource(cursorName) : nullptr;
}

// 822c9798: the one of the default objects, for when no game runs
UUIInteraction* GetDefaultUIController()
{
    UObject* client = GEngine->GameViewportClientClass->GetDefaultObject();
    if (!client)
        client = UGameViewportClient::StaticClass()->GetDefaultObject();
    UObject* controller = static_cast<UGameViewportClient*>(client)->UIControllerClass->GetDefaultObject();
    if (!controller)
        controller = UUIInteraction::StaticClass()->GetDefaultObject();
    return static_cast<UUIInteraction*>(controller);
}

// 8235f530: only names the game has in its list are taken
UBOOL UUISkin::AddUISoundCue(FName soundCueName, USoundCue* soundToPlay)
{
    if (soundCueName == NAME_None)
        return 0;
    const UUIInteraction* controller = GetUIController();
    if (!controller)
        controller = GetDefaultUIController();
    if (!controller || controller->UISoundCueNames.FindItem(soundCueName) == -1)
        return 0;

    Modify(0);
    INT index = 0;
    while (index < SoundCues.Num() && !(SoundCues(index).SoundName == soundCueName))
        index++;
    if (index == SoundCues.Num()) {
        SoundCues.AddZeroed();
        SoundCues(index).SoundName = soundCueName;
    }
    SoundCues(index).SoundToPlay = soundToPlay;
    SoundCueMap.Set(soundCueName, soundToPlay);
    return 1;
}

// 8235f688
UBOOL UUISkin::GetUISoundCue(FName soundCueName, USoundCue*& out_UISoundCue)
{
    if (soundCueName == NAME_None)
        return 0;
    USoundCue* const* const sound = SoundCueMap.Find(soundCueName);
    if (!sound)
        return 0;
    out_UISoundCue = *sound;
    return 1;
}

// every style has data for the enabled state
static void InitializeStyleData(UUIStyle* style, UClass* styleClass)
{
    style->StyleDataClass = styleClass;
    style->StateDataMap.Empty();
    if (!style->GetStyleForStateByClass(UUIState_Enabled::StaticClass()))
        style->AddNewState(static_cast<UUIState*>(UUIState_Enabled::StaticClass()->GetDefaultObject()));
}

// 8235f738
UUIStyle* UUISkin::CreateStyle(UClass* styleClass, FName styleTag, UUIStyle* archetype, UBOOL bAddToSkin)
{
    if (!styleClass || !styleClass->IsChildOf(UUIStyle_Data::StaticClass()))
        return nullptr;
    UUIStyle* const style = static_cast<UUIStyle*>(StaticConstructObject(
        UUIStyle::StaticClass(), this, styleTag, RF_Public | RF_Transactional | RF_PerObjectLocalized, archetype));
    static_cast<FGuid&>(style->StyleID) = appCreateGuid();
    style->StyleTag = styleTag;
    InitializeStyleData(style, styleClass);
    return !bAddToSkin || AddStyle(style) ? style : nullptr;
}

// 8235f8b8: a style of this skin in the place of one it has from its archetype
UUIStyle* UUISkin::ReplaceStyle(UUIStyle* style)
{
    if (!style)
        return nullptr;
    UClass* const styleClass = style->StyleDataClass;
    if (Cast<UUISkin>(style->Outer) == this || !styleClass || !styleClass->IsChildOf(UUIStyle_Data::StaticClass()))
        return nullptr;
    Modify(0);
    UUIStyle* const replacement = static_cast<UUIStyle*>(StaticConstructObject(
        UUIStyle::StaticClass(), this, style->StyleTag, RF_Public | RF_Transactional | RF_PerObjectLocalized, style));
    replacement->StyleName = style->StyleName;
    replacement->StyleID = style->StyleID;
    replacement->StyleTag = style->StyleTag;
    InitializeStyleData(replacement, styleClass);

    StyleNameMap.Remove(style->StyleTag);
    StyleLookupTable.Remove(style->StyleID);
    Styles.AddItem(replacement);
    StyleNameMap.Set(replacement->StyleTag, replacement);
    StyleLookupTable.Set(replacement->StyleID, replacement);
    return replacement;
}

// takes the style out of the tables, and puts the one of the archetype in its place when there is one
static void SwapStyle(UUISkin* skin, UUIStyle* style, UUIStyle* inherited)
{
    for (INT i = 0; i < skin->Styles.Num(); i++)
        if (skin->Styles(i) == style)
            skin->Styles.Remove(i--);
    skin->StyleNameMap.Remove(style->StyleTag);
    skin->StyleLookupTable.Remove(style->StyleID);
    if (inherited) {
        skin->Styles.AddUniqueItem(inherited);
        skin->StyleNameMap.Set(inherited->StyleTag, inherited);
        skin->StyleLookupTable.Set(inherited->StyleID, inherited);
    }
}

// 8235fa58
UBOOL UUISkin::DeleteStyle(UUIStyle* style)
{
    if (!style || style->IsDefaultStyle() || Cast<UUISkin>(style->Outer) != this)
        return 0;
    const UUISkin* const archetype = GetArchetypeSkin(this);
    if (!archetype)
        return 0;
    UUIStyle* const inherited = archetype->StyleNameMap.FindRef(style->StyleTag);
    Modify(0);
    SwapStyle(this, style, inherited);
    return 1;
}

// 8235ff90: the widgets that had the style get the inherited one
UBOOL UUICustomSkin::DeleteStyle(UUIStyle* style)
{
    if (!style || Cast<UUISkin>(style->Outer) != this)
        return 0;
    const UUISkin* const archetype = GetArchetypeSkin(this);
    if (!archetype)
        return 0;
    UUIStyle* const inherited = archetype->StyleNameMap.FindRef(style->StyleTag);
    if (!inherited)
        return 0;
    Modify(0);
    TArray<FGuid> widgets;
    for (INT i = 0; i < WidgetStyleMap.Num(); i++)
        if (WidgetStyleMap.Pairs(i).Value == style->StyleID)
            widgets.AddItem(WidgetStyleMap.Pairs(i).Key);
    for (INT i = 0; i < widgets.Num(); i++) {
        WidgetStyleMap.Remove(widgets(i));
        WidgetStyleMap.Set(widgets(i), inherited->StyleID);
    }
    SwapStyle(this, style, inherited);
    return 1;
}

// 8235fb60
UBOOL UUISkin::AddStyle(UUIStyle* style)
{
    if (Styles.FindItem(style) != -1 || style->StyleID == FGuid{})
        return 0;
    Modify(1);
    Styles.AddItem(style);
    StyleLookupTable.Set(style->StyleID, style);
    StyleNameMap.Set(style->StyleTag, style);
    return 1;
}

// 8235fc38: "/" ends the style before
UBOOL UUISkin::ParseStringModifier(const FString& modifier, FUIStringNodeModifier& node)
{
    if (!modifier.Len())
        return 0;
    if (!appStricmp(*modifier, TEXT("/"))) {
        node.RemoveStyle();
        return 1;
    }
    const FName styleTag(*modifier, FNAME_Find);
    if (styleTag == NAME_None)
        return 0;
    const UUIStyle* const* const style = StyleNameMap.Find(styleTag);
    if (!style || !*style)
        return 0;
    UUIStyle_Data* const data = (*style)->GetStyleForState(node.CurrentMenuState);
    if (!data)
        return 0;
    node.AddStyle(data);
    return 1;
}
