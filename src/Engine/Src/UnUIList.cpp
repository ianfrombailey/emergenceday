// a list: the elements it takes from a data store, the one that is selected, the keys that move it and its scrollbar.
#include "CoreEnums.h"
#include "Crt.h"
#include "UnKeyNames.h"
#include "UnUIWidgets.h"

namespace {

IUIListElementProvider* GetProvider(const UUIList* list)
{
    return list->DataProvider.Object ? static_cast<IUIListElementProvider*>(list->DataProvider.Interface) : nullptr;
}

UBOOL IsAnyPropertyNamed(const UProperty* property, std::initializer_list<const TCHAR*> names)
{
    for (const TCHAR* name : names)
        if (IsPropertyNamed(property, name))
            return 1;
    return 0;
}

// the list changed: its scrollbar and its text are made again, and the index is put back in range
void RefreshElements(UUIList* list)
{
    list->bInitializeScrollbars = 1;
    if (list->CellDataComponent)
        list->CellDataComponent->ReapplyFormatting();
    list->SetIndex(list->Index, 1, 0);
}

} // namespace

// 8233e288
INT UUIList::GetItemCount() { return Items.Num(); }

// 8233e290
TArray<INT> UUIList::GetSelectedItems() const { return SelectedIndices; }

// 8233e350
INT UUIList::AddElement(INT element, INT insertIndex)
{
    const INT index = CellDataComponent->InsertElement(insertIndex, element);
    if (index < 0 || index >= Items.Num())
        return -1;
    Items.InsertItem(element, index);
    RefreshElements(this);
    return index;
}

// 8233e450
INT UUIList::AddElements(const TArray<INT>& elements, INT insertIndex)
{
    if (insertIndex < 0 || insertIndex >= Items.Num())
        insertIndex = Items.Num();
    INT added = 0;
    for (INT i = 0; i < elements.Num(); i++) {
        const INT index = CellDataComponent->InsertElement(insertIndex, elements(i));
        if (index < 0 || index > Items.Num())
            continue;
        Items.InsertItem(elements(i), insertIndex);
        insertIndex++;
        added++;
    }
    if (added > 0)
        RefreshElements(this);
    return added;
}

// 8233e5a0
INT UUIList::RemoveElement(INT element) { return RemoveElementAtIndex(FindItemIndex(element)); }

// 8233e5f0
INT UUIList::RemoveElementAtIndex(INT elementIndex)
{
    const INT index = CellDataComponent->RemoveElement(elementIndex);
    if (index < 0 || index >= Items.Num())
        return -1;
    Items.Remove(index);
    bInitializeScrollbars = 1;
    if (CellDataComponent)
        CellDataComponent->ReapplyFormatting();
    for (INT i = SelectedIndices.Num() - 1; i >= 0; i--)
        if (SelectedIndices(i) == index)
            SelectedIndices.Remove(i);
    SetIndex(Index, 1, 0);
    return elementIndex;
}

// 8233e6d8
INT UUIList::RemoveElements(const TArray<INT>& elements)
{
    INT removed = 0;
    for (INT i = 0; Items.Num() > 0 && i < elements.Num(); i++) {
        INT index = Items.FindItem(elements(i));
        while (index != -1 && RemoveElementAtIndex(index) != -1) {
            removed++;
            index = Items.FindItem(elements(i));
        }
    }
    if (removed > 0)
        SetIndex(Index, 1, 0);
    return removed;
}

// 8233e800
void UUIList::RemoveAllElements()
{
    const TArray<INT> elements(Items);
    RemoveElements(elements);
}

// 8233e858
UBOOL UUIList::MoveElementByValue(INT element, INT moveCount) { return MoveElement(FindItemIndex(element), moveCount); }

// 8233e8b8
UBOOL UUIList::MoveElement(INT elementIndex, INT moveCount)
{
    if (elementIndex < 0 || elementIndex >= Items.Num() || !moveCount)
        return 0;
    const INT newIndex = elementIndex + moveCount;
    if (newIndex < 0 || newIndex >= Items.Num())
        return 0;
    if (moveCount == 1 || moveCount == -1)
        return SwapElementsByIndex(elementIndex, newIndex);
    const INT element = Items(elementIndex);
    RemoveElementAtIndex(elementIndex);
    AddElement(element, newIndex);
    if (elementIndex == Index)
        SetIndex(newIndex, 1, 0);
    return 1;
}

// 8233e9a8
UBOOL UUIList::SwapElementsByValue(INT elementA, INT elementB) { return SwapElementsByIndex(FindItemIndex(elementA), FindItemIndex(elementB)); }

// 8233ea10
UBOOL UUIList::SwapElementsByIndex(INT indexA, INT indexB)
{
    if (indexA < 0 || indexA >= Items.Num() || indexB < 0 || indexB >= Items.Num())
        return 0;
    if (CellDataComponent && !CellDataComponent->SwapElements(indexA, indexB))
        return 0;
    if (indexA != indexB)
        std::swap(Items(indexA), Items(indexB));
    if (Index == indexA)
        SetIndex(indexB, 1, 0);
    return 1;
}

// 8233eae0
INT UUIList::FindItemIndex(INT element) { return Items.FindItem(element); }

// 8233eb20: the elements that show move along so that the index is one of them
UBOOL UUIList::SetIndex(INT newIndex, UBOOL bClampValue, UBOOL bSkipNotification)
{
    const INT itemCount = GetItemCount();
    if (bClampValue)
        newIndex = itemCount > 0 ? std::clamp(newIndex, 0, itemCount - 1) : -1;
    else if (newIndex < 0 || newIndex >= Items.Num())
        newIndex = -1;
    if (newIndex != -1 && !CanSelectElement(newIndex))
        return 0;

    const INT previousIndex = Index;
    Index = newIndex;
    if (newIndex < 0 || MaxVisibleItems <= 0)
        SetTopIndex(newIndex, 1);
    else if (newIndex < TopIndex)
        SetTopIndex(newIndex, bClampValue);
    else if (newIndex >= TopIndex + MaxVisibleItems)
        SetTopIndex(newIndex - MaxVisibleItems + 1, bClampValue);
    else if (TopIndex > 0 && TopIndex + MaxVisibleItems > itemCount)
        SetTopIndex(itemCount - MaxVisibleItems - 1, bClampValue);
    else if (TopIndex == -1)
        SetTopIndex(0, bClampValue);

    const UBOOL changed = newIndex != previousIndex;
    if (changed && !bSkipNotification) {
        NotifyIndexChanged(previousIndex, GetBestPlayerIndex());
        SetElementSelected(previousIndex, 0);
        SetElementSelected(Index, 1);
    }
    return changed;
}

// 8233ecd0
UBOOL UUIList::SetTopIndex(INT newTopIndex, UBOOL bClampValue)
{
    const INT itemCount = GetItemCount();
    if (bClampValue && (newTopIndex < 0 || newTopIndex >= Items.Num()))
        newTopIndex = itemCount > 0 ? std::clamp(newTopIndex, 0, itemCount - 1) : 0;
    const INT previousTopIndex = TopIndex;
    TopIndex = newTopIndex;
    if (newTopIndex + MaxVisibleItems > itemCount)
        TopIndex = std::max(itemCount - MaxVisibleItems, 0);
    if (TopIndex == previousTopIndex)
        return 0;
    if (const INT count = GetItemCount(); count > 0)
        VerticalScrollbar->SetMarkerPosition(static_cast<FLOAT>(TopIndex) / static_cast<FLOAT>(count));
    return 1;
}

// 8233ede8: a step to the next element that can be selected. at the end of a line or of the list it goes on at the
// other side when the list wraps. in the direction of linked cells there is nothing to select, the list scrolls.
UBOOL UUIList::NavigateIndex(UBOOL bIncrement, UBOOL bFullPage, UBOOL bHorizontal)
{
    const INT itemCount = GetItemCount();
    const INT columnCount = GetTotalColumnCount();
    const INT lineLength = bHorizontal ? columnCount : GetTotalRowCount();
    const INT direction = bIncrement ? 1 : -1;
    INT step = (bFullPage ? MaxVisibleItems : 1) * direction;
    if (lineLength <= 0 || !step || itemCount < 2)
        return 0;

    if (CellLinkType == (bHorizontal ? LINKED_Columns : LINKED_Rows)) {
        if (!bHorizontal)
            SetTopIndex(TopIndex + columnCount * direction, 1);
        return 1;
    }

    const INT lastIndex = bIncrement ? itemCount - 1 : 0;
    const INT lastInLine = bIncrement ? lineLength - 1 : 0;
    const UBOOL isOneLine = CellLinkType == (bHorizontal ? LINKED_Rows : LINKED_Columns);
    INT newIndex = Index;
    for (;;) {
        const UBOOL isAtEnd = isOneLine ? newIndex == lastIndex : newIndex % lineLength == lastInLine;
        newIndex += step;
        if (isAtEnd) {
            if (WrapType == LISTWRAP_None || WrapType == LISTWRAP_MAX)
                return 0;
            newIndex = ((bIncrement ? -1 : itemCount) + step) % itemCount;
        }
        if (newIndex == Index || newIndex < 0 || newIndex >= Items.Num())
            return 0;
        if (CanSelectElement(newIndex))
            break;
        step = direction;
    }
    SetIndex(newIndex, 1, 0);
    return 1;
}

// 8233f0b8: a disabled element cannot be selected
void UUIList::SetElementSelected(INT elementIndex, UBOOL bSelected)
{
    bSelected = bSelected && CanSelectElement(elementIndex);
    if (!CellDataComponent || elementIndex < 0 || elementIndex >= Items.Num() || elementIndex >= CellDataComponent->ListItems.Num())
        return;
    TArray<FUIListElementCell>& cells = CellDataComponent->ListItems(elementIndex).Cells;
    if (cells.Num() <= 0)
        return;
    const BYTE state = bSelected ? ELEMENT_Selected : ELEMENT_Normal;
    for (INT i = 0; i < cells.Num(); i++) {
        if (cells(i).CellState != state) {
            cells(i).CellState = state;
            cells(i).ApplyStyle();
        }
    }
    CellDataComponent->ReapplyFormatting();
    if (bSelected) {
        SelectedIndices.AddItem(elementIndex);
    } else {
        for (INT i = SelectedIndices.Num() - 1; i >= 0; i--)
            if (SelectedIndices(i) == elementIndex)
                SelectedIndices.Remove(i);
    }
    RequestSceneUpdate(0, 1, 0, 0);
}

// 8233f1f0
void UUIList::NotifyIndexChanged(INT previousIndex, INT playerIndex)
{
    if (!GIsGame)
        return;
    TArray<UUIEvent*> events;
    UClass* const eventClass = UUIEvent_ListIndexChanged::StaticClass();
    if (EventProvider && EventProvider->EventContainer)
        EventProvider->EventContainer->GetUIEvents(events, eventClass);
    for (INT i = 0; i < StateStack.Num(); i++)
        if (StateStack(i)->StateSequence)
            StateStack(i)->StateSequence->GetUIEvents(events, eventClass);
    for (INT i = 0; i < events.Num(); i++) {
        auto* const event = static_cast<UUIEvent_ListIndexChanged*>(events(i));
        event->PreviousIndex = previousIndex;
        event->CurrentIndex = Index;
        UUISequence* const sequence = Cast<UUISequence>(event->ParentSequence);
        UUIScreenObject* owner = sequence ? sequence->GetOwner() : nullptr;
        event->ConditionalActivateUIEvent(playerIndex, owner ? owner : this, this, 0, nullptr);
    }
}

// 8233f370
void UUIList::NotifySubmitSelection(INT playerIndex)
{
    if (!GIsGame || MaxVisibleItems <= 0 || Index < 0 || Index >= Items.Num())
        return;
    if (IsDelegateSet(__OnSubmitSelection__Delegate)) {
        struct {
            UUIList* Sender;
            INT PlayerIndex;
        } parameters = {this, playerIndex};
        ProcessDelegate(ENGINE_OnSubmitSelection, &__OnSubmitSelection__Delegate, &parameters);
    }
    if (!IsElementEnabled(Index)) {
        PlayWidgetSound(SubmitDataFailedCue, playerIndex);
        return;
    }
    PlayWidgetSound(SubmitDataSuccessCue, playerIndex);
    ActivateEventByClass(playerIndex, UUIEvent_SubmitListData::StaticClass(), this, 1, TArray<INT>(), nullptr);
}

// 8233f4c0
UUIState* UUIList::GetElementState(INT elementIndex)
{
    UUIState* const current = GetCurrentState(-1);
    UClass* stateClass = nullptr;
    if (CellDataComponent && CellDataComponent->GetElementState(elementIndex, stateClass) && stateClass)
        for (INT i = 0; i < InactiveStates.Num(); i++)
            if (InactiveStates(i)->IsA(stateClass))
                return InactiveStates(i);
    return current;
}

// 8233f5d0
UBOOL UUIList::IsElementEnabled(INT elementIndex)
{
    IUIListElementProvider* const provider = GetProvider(this);
    if (!provider || elementIndex < 0 || elementIndex >= Items.Num())
        return 1;
    return provider->IsElementEnabled(DataSource.DataStoreField, Items(elementIndex));
}

// 8233f648
UBOOL UUIList::CanSelectElement(INT elementIndex)
{
    return elementIndex >= 0 && elementIndex < Items.Num() && (bAllowDisabledItemSelection || IsElementEnabled(elementIndex));
}

// 8233f6c0
FScriptInterface UUIList::ResolveDataProvider()
{
    if (!DataSource.ResolveMarkup(GetSubscriber(this)))
        return {nullptr, nullptr};
    return DataSource.ResolvedDataStore->ResolveListElementProvider(DataSource.DataStoreField.ToString());
}

// 8233f770
UBOOL UUIList::RefreshDataProvider(UBOOL bForce)
{
    if (!GetProvider(this) || bForce) {
        DataProvider = ResolveDataProvider();
        if (CellDataComponent)
            CellDataComponent->RefreshSchema();
    }
    RemoveAllElements();
    return GetProvider(this) ? PopulateList() : 0;
}

// 8233f868: one element to look at when the bindings are shown and there are none
UBOOL UUIList::PopulateList()
{
    IUIListElementProvider* const provider = GetProvider(this);
    if (!provider)
        return 0;
    TArray<INT> elements;
    if (provider->GetListElements(DataSource.DataStoreField, elements) && !elements.Num() && ShouldDisplayDataBindings())
        elements.AddItem(0);
    AddElements(elements, -1);
    return 1;
}

// 8233f960
void UUIList::SetDataStoreBinding(const FString& markupText, INT bindingIndex)
{
    // unlike the other widgets, a list only reads its store again when the markup is new
    if (DataSource.MarkupString != markupText)
        SetBindingMarkup(this, DataSource, markupText, bindingIndex);
}

// 8233f9d0
FString UUIList::GetDataStoreBinding(INT bindingIndex) const { return DataSource.MarkupString; }

// 8233fa08: the elements the store has a selection of. they are looked up by element, not by where they are in the list.
UBOOL UUIList::RefreshSubscriberValue(INT bindingIndex)
{
    if (!RefreshDataProvider(1) || !DataSource.ResolvedDataStore)
        return 0;
    FUIProviderFieldValue value = FUIProviderFieldValue();
    if (!DataSource.GetBindingValue(value) || value.ArrayValue.Num() <= 0)
        return 0;
    for (INT i = 0; i < Items.Num(); i++)
        SetElementSelected(Items(i), value.ArrayValue.FindItem(Items(i)) != -1);
    return 1;
}

// 8233fb30
void UUIList::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { AddBoundDataStore(DataSource, boundDataStores); }

// 8233fb50
void UUIList::ClearBoundDataStores() { ClearBinding(this, DataSource); }

// 8233fca0
UBOOL UUIList::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    FUIProviderFieldValue value = FUIProviderFieldValue();
    value.PropertyType = DATATYPE_Collection;
    value.ArrayValue = GetSelectedItems();
    GetBoundDataStores(boundDataStores);
    return DataSource.SetBindingValue(value);
}

// 8233fd50
UBOOL UUIList::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face)
{
    return CellDataComponent ? CellDataComponent->AddDockingNode(dockingStack, face) : UUIObject::AddDockingNode(dockingStack, face);
}

// 8233fd68
void UUIList::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    if (CellDataComponent && CellDataComponent->bReapplyFormatting) {
        FRenderParameters parameters = {};
        parameters.Scaling.X = parameters.Scaling.Y = 1.f;
        parameters.TextAlignment[UIORIENT_Horizontal] = parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
        if (CellDataComponent->GetRenderRegion(parameters))
            CellDataComponent->FormatItems(parameters);
    }
    if (bInitializeScrollbars && NumResolvedFaces() == 4)
        SetupScrollbar();
}

// 8233fe88
void UUIList::Render_Widget(FCanvas* canvas)
{
    if (CellDataComponent)
        CellDataComponent->RenderItems(canvas);
}

// 8233feb0
void UUIList::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (!CellDataComponent || static_cast<DWORD>(arrayIndex) >= 3)
        return;
    if (styleProperty == FName(TEXT("GlobalCellStyle"))) {
        if (bChanged)
            CellDataComponent->ResolveCellStyles(arrayIndex);
        else
            CellDataComponent->ApplyCellStyles(arrayIndex);
    } else if (styleProperty == FName(TEXT("ItemOverlayStyle")) && CellDataComponent->ListItemOverlay[arrayIndex]) {
        if (UUIStyle_Image* data = GetWidgetStyleData<UUIStyle_Image>(this, ItemOverlayStyle[arrayIndex].ResolvedStyle))
            CellDataComponent->ListItemOverlay[arrayIndex]->ImageStyleData.InitializeStyle(data);
    }
}

// 82340040
void UUIList::ToggleStyleDirtiness(UBOOL bDirty, UUIState* state)
{
    UUIObject::ToggleStyleDirtiness(bDirty, state);
    if (!CellDataComponent)
        return;
    if (!state)
        state = GetCurrentState(-1);
    TArray<FUIListElementCellTemplate>& cells = CellDataComponent->ElementSchema.Cells;
    for (INT i = 0; i < cells.Num(); i++)
        for (const FUIStyleReference& reference : cells(i).CellStyle)
            if (state && reference.ResolvedStyle)
                if (UUIStyle_Data* data = reference.ResolvedStyle->GetStyleForState(state))
                    data->SetDirtiness(bDirty);
}

// 82340148
UBOOL UUIList::UsesStyle(UUIStyle* style)
{
    if (UUIObject::UsesStyle(style))
        return 1;
    if (!CellDataComponent)
        return 0;
    const TArray<FUIListElementCellTemplate>& cells = CellDataComponent->ElementSchema.Cells;
    for (INT i = 0; i < cells.Num(); i++) {
        for (const FUIStyleReference& reference : cells(i).CellStyle) {
            const UUIStyle* used = reference.ResolvedStyle;
            if (!used)
                used = reference.FindStyle(static_cast<UUISkin*>(style->Outer));
            if (used && used->IsReferencingStyle(style))
                return 1;
        }
    }
    return 0;
}

// 82340208: in the game only when the scenes show their debug text
UBOOL UUIList::ShouldDisplayDataBindings() const
{
    if (!GIsGame)
        return bDisplayDataBindings;
    return bDisplayDataBindings && static_cast<UGameUISceneClient*>(GetDefaultUIController()->SceneClientClass->GetDefaultObject())->bRenderDebugInfo;
}

// 82340270
void UUIList::Initialize(UUIScene* scene, UUIObject* owner)
{
    UUIObject::Initialize(scene, owner);
    bDisplayDataBindings = 0;
    if (!VerticalScrollbar) {
        VerticalScrollbar = Cast<UUIScrollbar>(CreateWidget(this, UUIScrollbar::StaticClass(), nullptr));
        VerticalScrollbar->ScrollbarOrientation = UIORIENT_Vertical;
        InsertChild(VerticalScrollbar, -1, 1);
    }
}

// 82340310: the marker is as long as the part of the elements that shows, and a nudge moves one element
void UUIList::SetupScrollbar()
{
    bInitializeScrollbars = 0;
    const INT itemCount = GetItemCount();
    const INT rowCount = GetTotalRowCount();
    const auto setNudgePercent = [this](FLOAT percent) {
        VerticalScrollbar->NudgePercent = percent;
        VerticalScrollbar->bInitializeMarker = 1;
        VerticalScrollbar->RequestSceneUpdate(0, 1, 0, 0);
    };
    if (itemCount < 1 || rowCount < 1) {
        VerticalScrollbar->SetMarkerSize(1.f);
        setNudgePercent(0.f);
        VerticalScrollbar->SetMarkerPosition(0.f);
        VerticalScrollbar->bHidden = 1;
        return;
    }
    const FLOAT visiblePart = static_cast<FLOAT>(rowCount) / static_cast<FLOAT>(itemCount);
    VerticalScrollbar->SetMarkerSize(visiblePart);
    VerticalScrollbar->bHidden = !(visiblePart < 1.f);
    setNudgePercent(std::clamp(1.f / static_cast<FLOAT>(itemCount), 0.f, 1.f));
    VerticalScrollbar->SetMarkerPosition(static_cast<FLOAT>(TopIndex) / static_cast<FLOAT>(itemCount));
    VerticalScrollbar->EnableCornerPadding(0);
}

// 82340558
UBOOL UUIList::ScrollVertical(FLOAT positionChange, UBOOL bPositionMaxed)
{
    if (!bPositionMaxed)
        SetTopIndex(static_cast<INT>(std::floor(static_cast<FLOAT>(TopIndex) + positionChange + 0.5f)), 1);
    else
        SetTopIndex(positionChange >= 0.f ? GetItemCount() - GetTotalRowCount() : 0, 1);
    if (CellDataComponent)
        CellDataComponent->ReapplyFormatting();
    return 1;
}

// 82340690
void UUIList::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_SubmitListSelection);
    keyNames.AddItem(UIKEY_MoveSelectionUp);
    keyNames.AddItem(UIKEY_MoveSelectionDown);
    keyNames.AddItem(UIKEY_MoveSelectionLeft);
    keyNames.AddItem(UIKEY_MoveSelectionRight);
    keyNames.AddItem(UIKEY_SelectFirstElement);
    keyNames.AddItem(UIKEY_SelectLastElement);
    keyNames.AddItem(UIKEY_SelectAllItems);
    keyNames.AddItem(UIKEY_PageUp);
    keyNames.AddItem(UIKEY_PageDown);
    keyNames.AddItem(UIKEY_Clicked);
}

// 82340770
void UUIList::RefreshFormatting()
{
    if (CellDataComponent)
        CellDataComponent->ReapplyFormatting();
    bInitializeScrollbars = 1;
}

// 823407c0: script may take the key first. a move that cannot be made is left to the widgets around the list.
UBOOL UUIList::ProcessInputKey(const FInputEventParameters& event)
{
    if (CellDataComponent) {
        struct {
            FInputEventParameters EventParms;
            UBOOL ReturnValue;
        } parameters = {event, 0};
        CellDataComponent->ProcessEvent(CellDataComponent->FindFunctionChecked(ENGINE_OnProcessInputEvent), &parameters);
        if (parameters.ReturnValue)
            return 1;
    }

    FName action = NAME_None;
    if (!TranslateKey(event, action))
        return UUIScreenObject::ProcessInputKey(event);
    const BYTE type = event.EventType;
    const UBOOL isPress = type == IE_Pressed || type == IE_Repeat;

    if (action == UIKEY_Clicked) {
        if (type == IE_Pressed)
            ActivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
        else if (type == IE_Released)
            DeactivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
        else if (type != IE_Repeat)
            return UUIScreenObject::ProcessInputKey(event);
        return 1;
    }
    if (action == UIKEY_SubmitListSelection) {
        if (type == IE_Released)
            NotifySubmitSelection(event.PlayerIndex);
        return 1;
    }

    struct FMove {
        const FName& Action;
        UBOOL Increment, FullPage, Horizontal;
    };
    const FMove moves[] = {
        {UIKEY_MoveSelectionLeft, 0, 0, 1},
        {UIKEY_MoveSelectionRight, 1, 0, 1},
        {UIKEY_MoveSelectionUp, 0, 0, 0},
        {UIKEY_MoveSelectionDown, 1, 0, 0},
        {UIKEY_PageUp, 0, 1, 0},
        {UIKEY_PageDown, 1, 1, 0},
    };
    for (const FMove& move : moves) {
        if (!(action == move.Action))
            continue;
        if (!isPress)
            return 1;
        const INT previousIndex = Index;
        const UBOOL moved = NavigateIndex(move.Increment, move.FullPage, move.Horizontal);
        if (moved && Index != previousIndex)
            PlayWidgetSound(move.Increment ? IncrementIndexCue : DecrementIndexCue, event.PlayerIndex);
        return moved ? moved : UUIScreenObject::ProcessInputKey(event);
    }

    if (action == UIKEY_SelectFirstElement) {
        if (isPress && GetItemCount() > 1 && Index != 0) {
            SetIndex(0, 1, 0);
            PlayWidgetSound(DecrementIndexCue, event.PlayerIndex);
        }
        return 1;
    }
    if (action == UIKEY_SelectLastElement) {
        if (isPress && GetItemCount() > 1 && Index != GetItemCount() - 1) {
            SetIndex(GetItemCount() - 1, 1, 0);
            PlayWidgetSound(IncrementIndexCue, event.PlayerIndex);
        }
        return 1;
    }
    if (action == UIKEY_SelectAllItems && GetScene() && GetScene()->IsControlDown()) {
        if (isPress && bEnableMultiSelect)
            for (INT i = 0; i < GetItemCount(); i++)
                SetElementSelected(i, 1);
        return 1;
    }
    return UUIScreenObject::ProcessInputKey(event);
}

// 82340f28: the cell under a point, and the border of a cell that is within five pixels of it
UBOOL UUIList::CalculateHitCell(const FVector2D& point, FCellHitDetectionInfo& hit)
{
    if (!(RenderBounds[UIFACE_Left] <= point.X && point.X <= RenderBounds[UIFACE_Right] && RenderBounds[UIFACE_Top] <= point.Y
            && point.Y <= RenderBounds[UIFACE_Bottom]))
        return 0;
    hit = {-1, -1, -1, -1};
    const auto findCell = [this](FLOAT position, FLOAT end, INT count, BYTE link, const FUIScreenValue& size, INT& hitCell, INT& resizeCell) {
        for (INT i = 0; i < count && hitCell == -1 && resizeCell == -1; i++) {
            const UBOOL isLinked = CellLinkType == link && CellDataComponent && i < CellDataComponent->ElementSchema.Cells.Num();
            end += (isLinked ? CellDataComponent->ElementSchema.Cells(i).CellSize : size).GetValue(this, EVALPOS_PixelViewport);
            if (position <= end)
                hitCell = i;
            if (std::abs(position - end) <= 5.f)
                resizeCell = i;
        }
    };
    findCell(point.X, RenderBounds[UIFACE_Left], GetTotalColumnCount(), LINKED_Columns, ColumnWidth, hit.HitColumn, hit.ResizeColumn);
    findCell(point.Y, RenderBounds[UIFACE_Top], GetTotalRowCount(), LINKED_Rows, RowHeight, hit.HitRow, hit.ResizeRow);
    return 1;
}

// 82341238
void UUIList::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (chain.Size > 0 && chain.Head->Property) {
        const UProperty* const property = chain.Head->Property;
        if (IsPropertyNamed(property, TEXT("DataSource"))) {
            RefreshDataProvider(1);
        } else if (IsAnyPropertyNamed(property, {TEXT("RowHeight"), TEXT("ColumnWidth"), TEXT("CellSpacing"), TEXT("CellPadding")})) {
            RefreshDataProvider(0);
            if (CellDataComponent)
                CellDataComponent->ReapplyFormatting();
        }
    }
    UUIScreenObject::PostEditChangeChain(chain);
}

// 82341428
void UUIList::PostEditChange(UProperty* property)
{
    if (CellDataComponent && property) {
        if (IsAnyPropertyNamed(property, {TEXT("ColumnCount"), TEXT("RowCount"), TEXT("CellLinkType"), TEXT("WrapType")})) {
            RefreshDataProvider(0);
            CellDataComponent->ReapplyFormatting();
        } else if (IsPropertyNamed(property, TEXT("bDisplayDataBindings"))) {
            RefreshDataProvider(0);
        } else if (IsPropertyNamed(property, TEXT("bEnableVerticalScrollbar")) && VerticalScrollbar) {
            VerticalScrollbar->bHidden = !bEnableVerticalScrollbar;
        }
    }
    UUIObject::PostEditChange(property);
}
