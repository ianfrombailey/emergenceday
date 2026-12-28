// script natives of the widgets: they read their parameters and call the method.
#include "UnScript.h"
#include "UnUISubscriberNatives.h"
#include "UnUIWidgets.h"
#include "UnWorld.h"

// 82270d68, 82270e90, 82270880, 822707c0, 821c34a0, 821c35a0
PUBLISHER_NATIVES(UUICheckbox)
PUBLISHER_NATIVES(UUILabelButton)

// 82271a38, 82273c38, 82272288, 821c36f0, 82273d38, 82272d30
PUBLISHER_NATIVES(UUIEditBox)
PUBLISHER_NATIVES(UUIImage)
SUBSCRIBER_NATIVES(UUILabel)
PUBLISHER_NATIVES(UUIList)
SUBSCRIBER_REFRESH(UUINumericEditBox)
SUBSCRIBER_BOUND(UUINumericEditBox)
PUBLISHER_SAVE(UUINumericEditBox)
PUBLISHER_NATIVES(UUIProgressBar)
PUBLISHER_NATIVES(UUISlider)

// new coordinates are only taken when the script gives some
#define IMAGE_NATIVE(cls, native, setter, coordinates)                                                                 \
    void cls::native(FFrame& Stack, RESULT_DECL)                                                                       \
    {                                                                                                                  \
        P_GET_OBJECT(USurface, newImage);                                                                              \
        P_GET_OPTX(FTextureCoordinates, newCoordinates, {});                                                           \
        const UBOOL given = !(GRuntimeUCFlags & RUC_SkippedOptionalParm);                                              \
        P_FINISH;                                                                                                      \
        if (given)                                                                                                     \
            coordinates = newCoordinates;                                                                              \
        setter(newImage);                                                                                              \
    }

// 822d5f40
IMAGE_NATIVE(UUIButton, execSetImage, SetImage, Coordinates)
// 822d98c0
IMAGE_NATIVE(UUIPanel, execSetBackgroundImage, SetBackgroundImage, Coordinates)
// 822d6d68
IMAGE_NATIVE(UUICheckbox, execSetCheckImage, SetCheckImage, CheckCoordinates)
// 822d8b98
IMAGE_NATIVE(UUIEditBox, execSetBackgroundImage, SetBackgroundImage, Coordinates)
// 822d5348
IMAGE_NATIVE(UUIImage, execSetValue, SetImage, Coordinates)
// 822fc048
IMAGE_NATIVE(UUIComp_DrawImage, execSetImage, SetImage, ImageCoordinates)
// 822de390
IMAGE_NATIVE(UUIProgressBar, execSetOverlayImage, SetOverlayImage, OverlayCoordinates)
// 822de138
IMAGE_NATIVE(UUIProgressBar, execSetFillImage, SetFillImage, BarFillCoordinates)
// 822ddee0
IMAGE_NATIVE(UUIProgressBar, execSetBackgroundImage, SetBackgroundImage, BackgroundCoordinates)
// 822df610
IMAGE_NATIVE(UUISlider, execSetMarkerImage, SetMarkerImage, MarkerCoordinates)
// 822df3b8
IMAGE_NATIVE(UUISlider, execSetBarImage, SetBarImage, BarCoordinates)
IMAGE_NATIVE(UUISlider, execSetBackgroundImage, SetBackgroundImage, BackgroundCoordinates)

// 82268b30
void UUIObject::execSetPrivateBehavior(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(behavior);
    P_GET_UBOOL(value);
    P_FINISH;
    if (value)
        PrivateFlags |= behavior;
    else
        PrivateFlags &= ~behavior;
}

// 82268a88
void UUIObject::execIsPrivateBehaviorSet(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(behavior);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = PrivateFlags & behavior;
}

// 82268848
void UUIObject::execIsContainedBy(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIObject, testWidget);
    P_FINISH;
    UBOOL contained = 0;
    for (const UUIObject* owner = testWidget ? Owner : nullptr; owner && !contained; owner = owner->Owner)
        contained = owner == testWidget;
    *static_cast<UBOOL*>(Result) = contained;
}

// 8226e330
void UUISkin::execGetSkinSoundCues(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<FUISoundCue>, out_SoundCues, TArray<FUISoundCue>());
    P_FINISH;
    *out_SoundCues = SoundCues;
}

// 8226e0c8
void UUISkin::execRemoveUISoundCue(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(soundCueName);
    P_FINISH;
    UBOOL removed = 0;
    if (soundCueName == NAME_None) {
        *static_cast<UBOOL*>(Result) = 0;
        return;
    }
    for (INT i = 0; i < SoundCues.Num() && !removed; i++) {
        if (SoundCues(i).SoundName == soundCueName) {
            SoundCues.Remove(i);
            removed = 1;
        }
    }
    SoundCueMap.Remove(soundCueName);
    *static_cast<UBOOL*>(Result) = removed;
}

// 8226dd80
void UUISkin::execGetAvailableStyles(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<UUIStyle*>, out_Styles, TArray<UUIStyle*>());
    P_GET_UBOOL_OPTX(bIncludeInheritedStyles, 1);
    P_FINISH;
    out_Styles->Empty();
    for (INT i = 0; i < StyleLookupTable.Num(); i++) {
        UUIStyle* const style = StyleLookupTable.Pairs(i).Value;
        if (bIncludeInheritedStyles || style->Outer == this)
            out_Styles->AddUniqueItem(style);
    }
}

// 822745b0
void UUITexture::execHasValidStyleData(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UBOOL*>(Result) = ImageStyleData.bInitialized;
}

// 82274508
void UUITexture::execSetImageStyle(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIStyle_Image, newImageStyle);
    P_FINISH;
    if (newImageStyle)
        ImageStyleData.InitializeStyle(newImageStyle);
}

static UUIScreenObject* GetSequenceOwner(const USequenceObject* object)
{
    UUISequence* const sequence = Cast<UUISequence>(object->ParentSequence);
    return sequence ? sequence->GetOwner() : nullptr;
}

static UUIScene* GetSequenceOwnerScene(const USequenceObject* object)
{
    UUIScreenObject* const owner = GetSequenceOwner(object);
    return owner ? owner->GetScene() : nullptr;
}

// 82277490
void UUIAction::execGetOwner(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UUIScreenObject**>(Result) = GetSequenceOwner(this);
}

void UUIEvent::execGetOwner(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UUIScreenObject**>(Result) = GetSequenceOwner(this);
}

// 82274b60
void UUIAction::execGetOwnerScene(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UUIScene**>(Result) = GetSequenceOwnerScene(this);
}

void UUIEvent::execGetOwnerScene(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<UUIScene**>(Result) = GetSequenceOwnerScene(this);
}

// 822748a0
void UUISequence::execRemoveSequenceObjects(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<USequenceObject*>, objectsToRemove, TArray<USequenceObject*>());
    P_FINISH;
    RemoveSequenceObjects(*objectsToRemove);
}

// 822747f8
void UUISequence::execRemoveSequenceObject(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(USequenceObject, objectToRemove);
    P_FINISH;
    RemoveSequenceObject(objectToRemove);
}

// 822746b0
void UUISequence::execGetUIEvents(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(TArray<UUIEvent*>, out_Events, TArray<UUIEvent*>());
    P_GET_OPTX(UClass*, limitClass, nullptr);
    P_FINISH;
    GetUIEvents(*out_Events, limitClass);
}

// 822697c8
void UUIState::execIsActiveForPlayer(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(playerIndex);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = (PlayerIndexMask & (1 << playerIndex)) != 0;
}

// 82266370: a scene of the class's own look
void UUIInteraction::execCreateScene(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, sceneClass);
    P_GET_NAME_OPTX(sceneTag, NAME_None);
    P_FINISH;
    UUIScene* const archetype = static_cast<UUIScene*>((sceneClass ? sceneClass : UUIScene::StaticClass())->GetDefaultObject());
    *static_cast<UUIScene**>(Result) = SceneClient->CreateScene(archetype, UObject::GObjTransientPkg, sceneTag);
}

// 82266250
void UUIInteraction::execCreateTransientWidget(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, widgetClass);
    P_GET_NAME(widgetTag);
    P_GET_OPTX(UUIObject*, owner, nullptr);
    P_FINISH;
    *static_cast<UUIObject**>(Result) = SceneClient->CreateTransientWidget(widgetClass, widgetTag, owner);
}

// 822f0688
void UUIInteraction::execGetDataStoreClient(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    const UUIInteraction* const controller = GetUIController();
    *static_cast<UDataStoreClient**>(Result) = controller ? controller->DataStoreManager : nullptr;
}

// 822f05a8
void UUIInteraction::execGetPlayerControllerId(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(playerIndex);
    P_FINISH;
    *static_cast<INT*>(Result) = GEngine && playerIndex >= 0 && playerIndex < GEngine->GamePlayers.Num() ? GEngine->GamePlayers(playerIndex)->ControllerId : -1;
}

// 822f04a8
void UUIInteraction::execGetPlayerIndex(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT(controllerId);
    P_FINISH;
    *static_cast<INT*>(Result) = GetPlayerIndex(controllerId);
}

// 822c9b78
void UUIInteraction::execGetPlayerCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GEngine->GamePlayers.Num();
}

// 8226b090
void UUIComp_DrawImage::execNotifyResolveStyle(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUISkin, activeSkin);
    P_GET_UBOOL(bClearExistingValue);
    P_GET_OPTX(UUIState*, currentMenuState, nullptr);
    P_GET_NAME_OPTX(stylePropertyName, NAME_None);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = NotifyResolveStyle(activeSkin, bClearExistingValue, currentMenuState, stylePropertyName);
}

// 82271858
void UUIEditBox::execGetValue(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL_OPTX(bReturnUserText, 1);
    P_FINISH;
    *static_cast<FString*>(Result) = StringRenderComponent ? StringRenderComponent->GetValue(1) : InitialValue;
}

// 822721a8
void UUILabel::execSetTextAlignment(FFrame& Stack, RESULT_DECL)
{
    P_GET_BYTE(horizontal);
    P_GET_BYTE(vertical);
    P_FINISH;
    SetTextAlignment(horizontal, vertical);
}

// 82270b38
void UUILabelButton::execSetCaption(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(newText);
    P_FINISH;
    if (StringRenderComponent && StringRenderComponent->GetValue(0) != newText)
        StringRenderComponent->SetValue(newText);
}

// 822728c8
void UUIList::execGetCurrentItem(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = Index >= 0 && Index < Items.Num() ? Items(Index) : -1;
}

// 82272830
void UUIList::execGetSelectedItems(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<TArray<INT>*>(Result) = SelectedIndices;
}

// the size of a cell, when the cells of a row or column share it. without one the list's own size counts.
static const FUIScreenValue* FindCellSize(const UUIList* list, BYTE linkType, INT index)
{
    const UUIComp_ListPresenter* const cells = list->CellLinkType == linkType ? list->CellDataComponent : nullptr;
    return cells && index >= 0 && index < cells->ElementSchema.Cells.Num() ? &cells->ElementSchema.Cells(index).CellSize : nullptr;
}

// 82272730
void UUIList::execGetRowHeight(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_OPTX(rowIndex, -1);
    P_FINISH;
    const FUIScreenValue* const size = FindCellSize(this, LINKED_Rows, rowIndex);
    *static_cast<FLOAT*>(Result) = (size ? *size : RowHeight).GetValue(this, EVALPOS_PixelViewport);
}

// 82272630
void UUIList::execGetColumnWidth(FFrame& Stack, RESULT_DECL)
{
    P_GET_INT_OPTX(columnIndex, -1);
    P_FINISH;
    const FUIScreenValue* const size = FindCellSize(this, LINKED_Columns, columnIndex);
    *static_cast<FLOAT*>(Result) = (size ? *size : ColumnWidth).GetValue(this, EVALPOS_PixelViewport);
}

// 82272560
void UUIList::execGetColumnCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetTotalColumnCount();
}

// 822724a0
void UUIList::execGetRowCount(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<INT*>(Result) = GetTotalRowCount();
}

// the linked cells of the presenter are the columns or the rows, the other direction is what fits
INT UUIList::GetTotalColumnCount() const
{
    if (!CellDataComponent)
        return ColumnCount;
    const UUIList* const list = static_cast<const UUIList*>(CellDataComponent->Outer);
    switch (list->CellLinkType) {
    case LINKED_None:
        return list->ColumnCount;
    case LINKED_Rows:
        return list->MaxVisibleItems;
    case LINKED_Columns:
        return CellDataComponent->ElementSchema.Cells.Num();
    }
    return 0;
}

INT UUIList::GetTotalRowCount() const
{
    if (!CellDataComponent)
        return RowCount;
    const UUIList* const list = static_cast<const UUIList*>(CellDataComponent->Outer);
    switch (list->CellLinkType) {
    case LINKED_None:
        return list->RowCount;
    case LINKED_Rows:
        return CellDataComponent->ElementSchema.Cells.Num();
    case LINKED_Columns:
        return list->MaxVisibleItems;
    }
    return 0;
}

// 82271f18
void UUINumericEditBox::execGetNumericValue(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = NumericValue.GetCurrentValue();
}

// 8226d908
void UUIDataStore_PlayerSettings::execGetPlayerOwner(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<ULocalPlayer**>(Result) =
        GEngine && PlayerIndex >= 0 && PlayerIndex < GEngine->GamePlayers.Num() ? GEngine->GamePlayers(PlayerIndex) : nullptr;
}

// 8226ec10
void UUIDynamicDataProvider::execUnbindProviderInstance(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    if (UObject* source = DataSource) {
        DataSource = nullptr;
        ProcessEvent(FindFunctionChecked(ENGINE_ProviderInstanceUnbound), &source);
    }
    *static_cast<UBOOL*>(Result) = 1;
}

// 8226fd08
void USessionSettingsProvider::execUnbindProviderClient(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    if (UClass* client = ProviderClient) {
        ProviderClient = nullptr;
        ProcessEvent(FindFunctionChecked(ENGINE_ProviderClientUnbound), &client);
    }
    *static_cast<UBOOL*>(Result) = 1;
}
