// the cells of a list: which fields its columns show, the text of every element, and drawing them.
#include "CoreEnums.h"
#include "Crt.h"
#include "UnCanvas.h"
#include "UnUIStringTypes.h"
#include "UnUIWidgets.h"

namespace {

constexpr INT NumCellStates = 3;

// a cell without a list, its styles hold text and image
template <class T>
T MakeCell()
{
    T cell = T();
    for (FUIStyleReference& style : cell.CellStyle)
        style.RequiredStyleClass = UUIStyle_Combo::StaticClass();
    return cell;
}

UUIList* GetList(const UUIComp_ListPresenter* presenter) { return static_cast<UUIList*>(presenter->Outer); }

IUIListElementProvider* GetProvider(const UUIList* list)
{
    return list->DataProvider.Object ? static_cast<IUIListElementProvider*>(list->DataProvider.Interface) : nullptr;
}

IUIListElementCellProvider* GetCellProvider(const FScriptInterface& provider)
{
    return provider.Object ? static_cast<IUIListElementCellProvider*>(provider.Interface) : nullptr;
}

FRenderParameters MakeParameters()
{
    FRenderParameters parameters = {};
    parameters.Scaling.X = parameters.Scaling.Y = 1.f;
    parameters.TextAlignment[UIORIENT_Horizontal] = parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
    return parameters;
}

// a field shown by its name, for a list that has no values yet
FUIProviderFieldValue MakeFieldNameValue(FName field)
{
    FUIProviderFieldValue value = FUIProviderFieldValue();
    value.PropertyTag = field;
    value.StringValue = field.ToString();
    return value;
}

} // namespace

void FUIListElementCell::CreateValueString()
{
    if (!ValueString)
        ValueString = static_cast<UUIListString*>(UObject::StaticConstructObject(UUIListString::StaticClass(), OwnerList));
}

void FUIListElementCell::BindTo(void* container, UUIList* list)
{
    ContainerElement = container;
    OwnerList = list;
    CreateValueString();
}

// 823418c8: a cell without a style of its own takes the one the list has for the state
void FUIListElementCell::ResolveStyle(INT state)
{
    FUIStyleReference& reference = CellStyle[state];
    UUIStyle* const previous = reference.ResolvedStyle;
    UBOOL changed = 0;
    reference.ResolvedStyle = nullptr;
    if (!reference.GetResolvedStyle(OwnerList->OwnerScene->SceneClient->ActiveSkin, &changed)) {
        UUIStyle* const style = OwnerList->GlobalCellStyle[state].ResolvedStyle;
        reference.SetStyle(style);
        reference.AssignedStyleID = {};
        changed = style != previous;
    }
    if (changed && state == CellState)
        ApplyStyle();
}

// 823419a8
void FUIListElementCell::ApplyStyle()
{
    const UUIStyle* const style = CellStyle[CellState].ResolvedStyle;
    const INT element = ContainerElement ? static_cast<FUIListItem*>(ContainerElement)->DataSource.DataSourceIndex : -1;
    UUIState* const state = OwnerList->GetElementState(element);
    UUIStyle_Combo* const data = style ? Cast<UUIStyle_Combo>(style->GetStyleForState(state)) : nullptr;
    if (data && ValueString)
        ValueString->SetStringStyle(data);
}

// 82341770
void FUIListElementCell::SetValue(const FUIListItemDataBinding& source, FName field)
{
    IUIListElementCellProvider* const provider = GetCellProvider(source.DataSourceProvider);
    if (provider && ValueString && field != NAME_None) {
        FUIProviderFieldValue value = FUIProviderFieldValue();
        UBOOL hasValue = 1;
        if (OwnerList->ShouldDisplayDataBindings())
            value = MakeFieldNameValue(field);
        else
            hasValue = provider->GetCellFieldValue(field, source.DataSourceIndex, value, -1);
        if (hasValue)
            if (FUIStringNode* node = CreateStringNode(field.ToString(), value))
                ValueString->SetValue(node);
    }
    ApplyStyle();
}

// 82341a38
void FUIListElementCellTemplate::CopyTo(const FUIListItemDataBinding& source, FUIListElementCell& cell) const
{
    for (INT i = 0; i < NumCellStates; i++)
        cell.CellStyle[i] = CellStyle[i];
    memcpy(cell.Padding, Padding, sizeof(Padding));
    memcpy(cell.Scaling, Scaling, sizeof(Scaling));
    cell.SetValue(source, CellDataField);
}

// 82341b70
void FUIListElementCellTemplate::SetField(const FScriptInterface& schemaProvider, FName field)
{
    if (GetCellProvider(schemaProvider) && ValueString && field != NAME_None) {
        CellDataField = field;
        if (FUIStringNode* node = CreateStringNode(field.ToString(), MakeFieldNameValue(field)))
            ValueString->SetValue(node);
    }
    for (INT i = 0; i < NumCellStates; i++)
        ResolveStyle(i);
}

// 822ff8e8: columns that are missing before this one are added without a field
UBOOL UUIComp_ListPresenter::SetCellField(FName field, INT column)
{
    if (field == NAME_None || column < -1)
        return 0;
    TArray<FUIListElementCellTemplate>& cells = ElementSchema.Cells;
    if (column == -1)
        column = cells.Num();
    while (cells.Num() <= column)
        cells.AddItem(MakeCell<FUIListElementCellTemplate>());
    cells(column).CellDataField = field;
    return 1;
}

// 822ff9d0
UBOOL UUIComp_ListPresenter::InsertCellField(INT column, FName field)
{
    if (field == NAME_None || column < 0 || column > ElementSchema.Cells.Num())
        return 0;
    FUIListElementCellTemplate cell = MakeCell<FUIListElementCellTemplate>();
    cell.CellDataField = field;
    ElementSchema.Cells.InsertItem(cell, column);
    return 1;
}

// 822ffa90
UBOOL UUIComp_ListPresenter::RemoveCellField(FName field)
{
    INT removed = 0;
    for (INT i = ElementSchema.Cells.Num() - 1; i >= 0; i--) {
        if (ElementSchema.Cells(i).CellDataField == field) {
            ElementSchema.Cells.Remove(i);
            removed++;
        }
    }
    return removed > 0;
}

// 822ffb28
UBOOL UUIComp_ListPresenter::RemoveCell(INT column)
{
    if (column < 0 || column >= ElementSchema.Cells.Num())
        return 0;
    ElementSchema.Cells.Remove(column);
    return 1;
}

// 822ffb78: one column for each field of the provider when the list names none. the editor drops fields that are gone.
void UUIComp_ListPresenter::RefreshSchema()
{
    UUIList* const list = GetList(this);
    TArray<FUIListElementCellTemplate>& cells = ElementSchema.Cells;
    IUIListElementProvider* const provider = GetProvider(list);
    if (!provider) {
        cells.Empty();
        return;
    }
    const FScriptInterface schemaProvider = provider->GetElementCellSchemaProvider(list->DataSource.DataStoreField);
    IUIListElementCellProvider* const schema = GetCellProvider(schemaProvider);
    if (!schema)
        return;

    TArray<FName> fields;
    schema->GetElementCellTags(fields);
    if (!GIsGame)
        for (INT i = cells.Num() - 1; i >= 0; i--)
            if (fields.FindItem(cells(i).CellDataField) == -1)
                cells.Remove(i);
    if (!cells.Num()) {
        cells.Empty(fields.Num());
        cells.AddZeroed(fields.Num());
        for (INT i = 0; i < fields.Num(); i++)
            cells(i).CellDataField = fields(i);
    }
    for (INT i = 0; i < cells.Num(); i++) {
        cells(i).OwnerList = list;
        cells(i).CreateValueString();
        cells(i).SetField(schemaProvider, cells(i).CellDataField);
    }
}

// the cells keep the address of their item, and the items move with their array
static void BindCells(TArray<FUIListItem>& items)
{
    for (INT i = 0; i < items.Num(); i++)
        for (INT j = 0; j < items(i).Cells.Num(); j++)
            items(i).Cells(j).ContainerElement = &items(i);
}

// 822ffe90
INT UUIComp_ListPresenter::InsertElement(INT index, INT element)
{
    UUIList* const list = GetList(this);
    IUIListElementProvider* const provider = GetProvider(list);
    if (!provider)
        return index;
    if (index < 0 || index >= ListItems.Num())
        index = ListItems.Num();

    FUIListItem newItem = FUIListItem();
    newItem.DataSource.DataSourceTag = list->DataSource.DataStoreField;
    newItem.DataSource.DataSourceProvider = provider->GetElementCellValueProvider(newItem.DataSource.DataSourceTag, element);
    if (!newItem.DataSource.DataSourceProvider.Object)
        newItem.DataSource.DataSourceProvider.Interface = nullptr;
    newItem.DataSource.DataSourceIndex = element;
    ListItems.InsertItem(newItem, index);
    BindCells(ListItems);

    FUIListItem& item = ListItems(index);
    item.Cells.Empty(ElementSchema.Cells.Num());
    for (INT i = 0; i < ElementSchema.Cells.Num(); i++) {
        FUIListElementCell& cell = item.Cells(item.Cells.AddItem(MakeCell<FUIListElementCell>()));
        cell.BindTo(&item, list);
        ElementSchema.Cells(i).CopyTo(newItem.DataSource, cell);
    }
    ReapplyFormatting();
    return index;
}

// 823000f0
INT UUIComp_ListPresenter::RemoveElement(INT index)
{
    if (index < 0 || index >= ListItems.Num())
        return -1;
    ListItems.Remove(index);
    BindCells(ListItems);
    ReapplyFormatting();
    return index;
}

// 82300160
UBOOL UUIComp_ListPresenter::SwapElements(INT indexA, INT indexB)
{
    if (indexA < 0 || indexA >= ListItems.Num() || indexB < 0 || indexB >= ListItems.Num())
        return 0;
    if (indexA != indexB)
        std::swap(ListItems(indexA), ListItems(indexB));
    BindCells(ListItems);
    return 1;
}

// 823001d0: an element the provider turned off is drawn like a disabled widget
UBOOL UUIComp_ListPresenter::GetElementState(INT index, UClass*& stateClass)
{
    if (index < 0 || index >= ListItems.Num())
        return 0;
    const FUIListItemDataBinding& source = ListItems(index).DataSource;
    if (GetProvider(GetList(this))->IsElementEnabled(source.DataSourceTag, source.DataSourceIndex))
        return 0;
    stateClass = UUIState_Disabled::StaticClass();
    return 1;
}

// 82300278: the style of a column in one state, for the schema and all elements
UBOOL UUIComp_ListPresenter::SetCellStyle(UUIStyle* style, INT state, INT column)
{
    if (column < 0 || column >= ElementSchema.Cells.Num() || static_cast<DWORD>(state) >= NumCellStates)
        return 0;
    UBOOL changed = 0;
    for (INT i = -1; i < ListItems.Num(); i++) {
        FUIStyleReference& reference = i < 0 ? ElementSchema.Cells(column).CellStyle[state] : ListItems(i).Cells(column).CellStyle[state];
        if (!style) {
            changed = reference.SetStyle(nullptr) || changed;
        } else if (style->StyleID.A || style->StyleID.B || style->StyleID.C || style->StyleID.D) {
            changed = reference.SetStyle(style) || changed;
            if (GetList(this)->PrivateFlags & PRIVATE_ManagedStyle)
                reference.AssignedStyleID = {};
            else
                Modify(changed);
        }
    }
    if (changed) {
        ElementSchema.Cells(column).ResolveStyle(state);
        for (INT i = 0; i < ListItems.Num(); i++)
            ListItems(i).Cells(column).ResolveStyle(state);
    }
    return changed;
}

// 82300460
void UUIComp_ListPresenter::ResolveCellStyles(INT state)
{
    for (INT i = 0; i < ElementSchema.Cells.Num(); i++)
        if (ElementSchema.Cells(i).OwnerList)
            ElementSchema.Cells(i).ResolveStyle(state);
    for (INT i = 0; i < ListItems.Num(); i++)
        for (INT j = 0; j < ListItems(i).Cells.Num(); j++)
            ListItems(i).Cells(j).ResolveStyle(state);
    ReapplyFormatting();
}

// 82300540
void UUIComp_ListPresenter::ApplyCellStyles(INT state)
{
    for (INT i = 0; i < ElementSchema.Cells.Num(); i++)
        if (ElementSchema.Cells(i).OwnerList && ElementSchema.Cells(i).CellState == state)
            ElementSchema.Cells(i).ApplyStyle();
    for (INT i = 0; i < ListItems.Num(); i++)
        for (INT j = 0; j < ListItems(i).Cells.Num(); j++)
            if (ListItems(i).Cells(j).CellState == state)
                ListItems(i).Cells(j).ApplyStyle();
    ReapplyFormatting();
}

// 82300630
void UUIComp_ListPresenter::ReapplyFormatting()
{
    bReapplyFormatting = 1;
    GetList(this)->RequestSceneUpdate(0, 1, 0, 0);
}

// 82300668: known only when all faces of the list are
UBOOL UUIComp_ListPresenter::GetRenderRegion(FRenderParameters& parameters)
{
    const UUIList* const list = GetList(this);
    for (BYTE resolved : list->DockTargets.bResolved)
        if (!resolved)
            return 0;
    parameters.DrawX = list->RenderBounds[UIFACE_Left];
    parameters.DrawY = list->RenderBounds[UIFACE_Top];
    parameters.DrawXL = list->RenderBounds[UIFACE_Right] - list->RenderBounds[UIFACE_Left];
    parameters.DrawYL = list->RenderBounds[UIFACE_Bottom] - list->RenderBounds[UIFACE_Top];
    return 1;
}

// 823006d0
void UUIComp_ListPresenter::UpdateMaxVisibleItems(const FRenderParameters& parameters)
{
    UUIList* const list = GetList(this);
    const auto countFitting = [list](FLOAT space, const FUIScreenValue& cellSize) {
        const FLOAT size = cellSize.GetValue(list, EVALPOS_PixelViewport);
        return size > 0.f ? static_cast<INT>(std::floor(space / size)) : 0;
    };
    if (list->CellLinkType == LINKED_Rows)
        list->MaxVisibleItems = countFitting(parameters.DrawXL, list->ColumnWidth);
    else if (list->CellLinkType == LINKED_Columns)
        list->MaxVisibleItems = countFitting(parameters.DrawYL, list->RowHeight);
    else
        list->MaxVisibleItems = list->RowCount * list->ColumnCount;
}

// 823007b8
void UUIComp_ListPresenter::FormatItems(FRenderParameters& parameters)
{
    const UUIList* const list = GetList(this);
    bReapplyFormatting = 0;
    UpdateMaxVisibleItems(parameters);
    for (INT i = list->TopIndex; i < list->TopIndex + list->MaxVisibleItems; i++) {
        if (i < 0 || i >= ListItems.Num())
            return;
        FormatItem(i, parameters);
    }
}

// 82300868: a linked cell without a size gets that of the list. the parameters move on to the next element.
void UUIComp_ListPresenter::FormatItem(INT index, FRenderParameters& parameters)
{
    if (index < 0 || index >= ListItems.Num())
        return;
    UUIList* const list = GetList(this);
    TArray<FUIListElementCell>& cells = ListItems(index).Cells;
    if (cells.Num() <= 0)
        return;

    FRenderParameters cellParameters = parameters;
    const FLOAT columnWidth = list->ColumnWidth.GetValue(list, EVALPOS_PixelViewport);
    const FLOAT rowHeight = list->RowHeight.GetValue(list, EVALPOS_PixelViewport);
    FLOAT width = list->CellLinkType == LINKED_None || list->CellLinkType == LINKED_Rows ? columnWidth : 0.f;
    FLOAT height = list->CellLinkType == LINKED_None || list->CellLinkType == LINKED_Columns ? rowHeight : 0.f;
    const auto getCellSize = [&](INT cell, FLOAT defaultSize) {
        FUIScreenValue& cellSize = ElementSchema.Cells(cell).CellSize;
        const FLOAT size = cellSize.GetValue(list, EVALPOS_PixelViewport);
        if (size != 0.f)
            return size;
        cellSize.SetValue(list, defaultSize, EVALPOS_PixelViewport);
        return defaultSize;
    };
    for (INT i = 0; i < cells.Num(); i++) {
        if (list->CellLinkType == LINKED_Rows)
            height = getCellSize(i, rowHeight);
        else if (list->CellLinkType == LINKED_Columns)
            width = getCellSize(i, columnWidth);
        cellParameters.DrawXL = width;
        cellParameters.DrawYL = height;
        if (cells(i).ValueString)
            cells(i).ValueString->FormatString(cellParameters, 0);
        cellParameters.DrawY = parameters.DrawY;
        if (cellParameters.DrawX + cellParameters.DrawXL - parameters.DrawX > parameters.DrawXL + 0.0001)
            break;
    }
    parameters.DrawY += height;
}

// 82300a78: the extents of the parameters are the right and the bottom edge here
void UUIComp_ListPresenter::RenderItems(FCanvas* canvas)
{
    UUIList* const list = GetList(this);
    FRenderParameters parameters = MakeParameters();
    parameters.DrawX = list->RenderBounds[UIFACE_Left];
    parameters.DrawY = list->RenderBounds[UIFACE_Top];
    parameters.DrawXL = list->RenderBounds[UIFACE_Right];
    if (const UUIScrollbar* scrollbar = list->VerticalScrollbar)
        parameters.DrawXL -= scrollbar->bHidden ? 0.f : scrollbar->RenderBounds[UIFACE_Right] - scrollbar->RenderBounds[UIFACE_Left];
    parameters.DrawYL = list->RenderBounds[UIFACE_Bottom];

    const INT itemCount = list->GetItemCount();
    for (INT i = list->TopIndex; i < list->TopIndex + list->MaxVisibleItems; i++) {
        const INT index = list->WrapType == LISTWRAP_Smooth ? i % itemCount : i;
        if (index < 0 || index >= ListItems.Num())
            return;
        RenderItem(canvas, index, parameters);
    }
}

// 82300be8: the overlay of the element's state, then its cells side by side, then a box around each when bindings are shown
void UUIComp_ListPresenter::RenderItem(FCanvas* canvas, INT index, FRenderParameters& parameters)
{
    if (index < 0 || index >= ListItems.Num())
        return;
    UUIList* const list = GetList(this);
    TArray<FUIListElementCell>& cells = ListItems(index).Cells;
    FRenderParameters cellParameters = parameters;
    const BYTE link = list->CellLinkType;
    FLOAT height = link == LINKED_None || link == LINKED_Columns ? list->RowHeight.GetValue(list, EVALPOS_PixelViewport) : 0.f;
    FLOAT width = link == LINKED_None || link == LINKED_Rows ? list->ColumnWidth.GetValue(list, EVALPOS_PixelViewport) : 0.f;

    if (cells.Num() > 0) {
        const BYTE state = cells(0).CellState;
        if (UUITexture* const overlay = ListItemOverlay[state]) {
            FRenderParameters overlayParameters = parameters;
            if (link == LINKED_None) {
                overlayParameters.DrawXL = width;
                overlayParameters.DrawYL = height;
            } else if (link == LINKED_Rows) {
                overlayParameters.DrawXL = width;
                overlayParameters.DrawYL -= overlayParameters.DrawY;
            } else if (link == LINKED_Columns) {
                overlayParameters.DrawXL -= overlayParameters.DrawX;
                overlayParameters.DrawYL = height;
            }
            overlayParameters.DrawCoords = ListItemOverlayCoordinates[state];
            overlay->Render_Texture(canvas, overlayParameters);
        }
    }

    const FLOAT top = cellParameters.DrawY;
    FLOAT left = cellParameters.DrawX;
    for (INT i = 0; i < cells.Num(); i++) {
        if (link == LINKED_Rows)
            height = ElementSchema.Cells(i).CellSize.GetValue(list, EVALPOS_PixelViewport);
        else if (link == LINKED_Columns)
            width = ElementSchema.Cells(i).CellSize.GetValue(list, EVALPOS_PixelViewport);
        cellParameters.DrawXL = width;
        cellParameters.DrawYL = height;
        const FLOAT right = left + width;
        if (cells(i).ValueString)
            cells(i).ValueString->Render_String(canvas, cellParameters);
        if (list->ShouldDisplayDataBindings())
            DrawBox2D(canvas, {left, top}, {right, top + height}, {0.f, 1.f, 1.f, 1.f});
        left = right;
        cellParameters.DrawX = left;
        if (right + width > parameters.DrawXL + 0.0001)
            break;
    }
    parameters.DrawY += cellParameters.DrawYL;
}

// 82300f70: a face that is not docked follows the opposite one
UBOOL UUIComp_ListPresenter::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face)
{
    UUIObject* const widget = GetList(this);
    FUIDockingSet& docking = widget->DockTargets;
    for (INT i = 0; i < dockingStack.Num(); i++)
        if (dockingStack(i).Widget == widget && dockingStack(i).Face == face)
            return 1;
    if (docking.bLinking[face]) {
        if (GIsGame) {
            UUIScene* const scene = widget->GetScene();
            scene->ProcessEvent(scene->FindFunctionChecked(ENGINE_LogDockingStack), nullptr);
        }
        return 0;
    }

    UBOOL result = 1;
    docking.bLinking[face] = 1;
    if (UUIObject* const target = docking.TargetWidget[face]) {
        if (target != docking.OwnerWidget)
            result = target->AddDockingNode(dockingStack, docking.TargetFace[face]) != 0;
    } else if (face == UIFACE_Right) {
        result = AddDockingNode(dockingStack, UIFACE_Left) != 0;
    } else if (face == UIFACE_Bottom) {
        result = AddDockingNode(dockingStack, UIFACE_Top) != 0;
    } else {
        const BYTE opposite = face < 4 ? (face + 2) % 4 : 4;
        if (docking.TargetWidget[opposite])
            result = AddDockingNode(dockingStack, opposite) != 0;
    }
    dockingStack.AddItem({widget, face});
    docking.bLinking[face] = 0;
    return result;
}

// 823011c0
void UUIComp_ListPresenter::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("ElementSchema")))
        GetList(this)->RefreshDataProvider(1);
    PostEditChange(chain.ActivePropertyNode->Property);
}

// 823012c0
void UUIComp_ListPresenter::PostEditChange(UProperty* property)
{
    if (property && IsPropertyNamed(property, TEXT("ListItemOverlay"))) {
        UUIList* const list = GetList(this);
        for (INT i = 0; i < NumCellStates; i++)
            if (ListItemOverlay[i])
                if (UUIStyle_Image* data = GetWidgetStyleData<UUIStyle_Image>(list, list->ItemOverlayStyle[i].ResolvedStyle))
                    ListItemOverlay[i]->ImageStyleData.InitializeStyle(data);
    }
    UObject::PostEditChange(property);
}
