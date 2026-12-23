// the component that shows the text of a widget: its string, the space the text gets, and widgets that grow with their text.
#include "UnUIWidgets.h"

constexpr DWORD HORIZONTAL = UIORIENT_Horizontal, VERTICAL = UIORIENT_Vertical;

// 822f56f0
static FLOAT GetScreenValue(const FUIScreenValue_Position& position, DWORD index, DWORD face, BYTE outputType, UUIScreenObject* owner)
{
    FLOAT value = position.Value[index];
    if (!owner || outputType == EVALPOS_None)
        return value;
    FLOAT base, scale;
    GetFaceBase(owner, face, position.ScaleType[index], base, scale, 1);
    value = value * scale + base;
    if (outputType != EVALPOS_PixelViewport) {
        GetFaceBase(owner, face, outputType, base, scale, 1);
        value = (value - base) / scale;
    }
    return value;
}

// both are 0 while the text does not size the widget in that direction
static FLOAT GetPadding(const FAutoSizeData& data, DWORD index, UUIScreenObject* widget, BYTE outputType = EVALPOS_PixelOwner)
{
    return data.bAutoSizeEnabled ? GetScreenValue(data.Padding, index, index, outputType, widget) : 0.f;
}
static FLOAT GetExtentLimit(const FAutoSizeData& data, DWORD index, DWORD face, UUIScreenObject* widget, BYTE outputType = EVALPOS_PixelOwner)
{
    return data.bAutoSizeEnabled ? GetScreenValue(data.Extent, index, face, outputType, widget) : 0.f;
}

static FRenderParameters GetEmptyParameters()
{
    FRenderParameters parameters = {};
    parameters.Scaling.X = parameters.Scaling.Y = 1.f;
    parameters.TextAlignment[HORIZONTAL] = parameters.TextAlignment[VERTICAL] = UIALIGN_Default;
    return parameters;
}

// 822fc5b0
void UUIComp_DrawString::SetSubscriberOwner(const FScriptInterface& newOwner)
{
    SubscriberOwner = newOwner;
    if (ValueString)
        return;
    if (!StringClass)
        StringClass = UUIString::StaticClass();
    ValueString = static_cast<UUIString*>(UObject::StaticConstructObject(StringClass, Outer));
}

// 822fc668: the faces the size of the text depends on come before the face, which itself follows the text
UBOOL UUIComp_DrawString::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face)
{
    UUIObject* const widget = static_cast<UUIObject*>(Outer);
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
    if (face == UIFACE_Left) {
        if (AutoSizeParameters[HORIZONTAL].bAutoSizeEnabled) {
            if (!AutoSizeParameters[VERTICAL].bAutoSizeEnabled && WrapMode != CLIP_Wrap)
                result = AddDockingNode(dockingStack, UIFACE_Top) && AddDockingNode(dockingStack, UIFACE_Bottom);
            if (!docking.TargetWidget[UIFACE_Left] && docking.TargetWidget[UIFACE_Right])
                result = AddDockingNode(dockingStack, UIFACE_Right) && result;
        }
    } else if (face == UIFACE_Top) {
        if (WrapMode == CLIP_Wrap)
            result = AddDockingNode(dockingStack, UIFACE_Left) && AddDockingNode(dockingStack, UIFACE_Right);
        if (AutoSizeParameters[VERTICAL].bAutoSizeEnabled && !docking.TargetWidget[UIFACE_Top] && docking.TargetWidget[UIFACE_Bottom])
            result = AddDockingNode(dockingStack, UIFACE_Bottom) && result;
    } else if (!docking.TargetWidget[face]) {
        if (face == UIFACE_Right)
            result = AddDockingNode(dockingStack, UIFACE_Left) != 0;
        else if (face == UIFACE_Bottom)
            result = AddDockingNode(dockingStack, UIFACE_Top) != 0;
    }

    if (UUIObject* const target = docking.TargetWidget[face])
        result = target == docking.OwnerWidget || (target->AddDockingNode(dockingStack, docking.TargetFace[face]) && result);
    dockingStack.AddItem({widget, face});
    docking.bLinking[face] = 0;
    return result;
}

// 822fc9e0: formats the text when the face that gives it its space is known, then sizes the widget to it
void UUIComp_DrawString::ResolveFacePosition(BYTE face)
{
    if (!bReapplyFormatting || !ValueString)
        return;
    UUIObject* const widget = static_cast<UUIObject*>(Outer);
    FUIScreenValue_Bounds& position = widget->Position;
    const FAutoSizeData& width = AutoSizeParameters[HORIZONTAL];
    const FAutoSizeData& height = AutoSizeParameters[VERTICAL];
    ValueString->StringClipMode = WrapMode;
    ValueString->StringClipAlignment = ClipAlignment;

    FRenderParameters parameters = GetEmptyParameters();
    if ((face == UIFACE_Top || face == UIFACE_Bottom) && height.bAutoSizeEnabled && GetFormattingParameters(face, parameters)) {
        ApplyFormatting(parameters, bIgnoreMarkup);
        position.ScaleType[UIFACE_Bottom] = EVALPOS_PixelOwner;
        position.Value[UIFACE_Bottom] = ValueString->StringExtent.Y;
        const FLOAT topPadding = GetPadding(height, 0, widget);
        const FLOAT bottomPadding = GetPadding(height, 1, widget, position.ScaleType[UIFACE_Bottom]);
        position.Value[UIFACE_Bottom] = position.Value[UIFACE_Bottom] + bottomPadding + topPadding;

        FLOAT smallest = GetExtentLimit(height, 0, UIFACE_Bottom, widget);
        FLOAT largest = GetExtentLimit(height, 1, UIFACE_Bottom, widget);
        FLOAT extent = GetFaceExtent(position, widget, 1, EVALPOS_PixelViewport);
        if (extent > largest)
            SetFaceValue(position, widget, largest, UIFACE_Bottom, EVALPOS_PixelOwner);
        else if (extent < smallest)
            SetFaceValue(position, widget, smallest, UIFACE_Bottom, EVALPOS_PixelOwner);

        if (face == UIFACE_Bottom) {
            // the bottom stays, the widget grows to the top
            const INT lines = ValueString->Nodes.Num();
            const FLOAT lastLine = lines ? static_cast<const FUIStringNode*>(ValueString->Nodes(lines - 1))->Extent.Y : 0.f;
            position.ScaleType[UIFACE_Top] = EVALPOS_PixelViewport;
            position.Value[UIFACE_Top] = widget->RenderBounds[UIFACE_Bottom] - (ValueString->StringExtent.Y + lastLine);
            const FLOAT padding = GetPadding(height, 0, widget) + GetPadding(height, 1, widget);
            SetFaceValue(position, widget, GetFaceValue(position, widget, UIFACE_Top, EVALPOS_PixelViewport) - padding, UIFACE_Top, EVALPOS_PixelViewport);

            smallest = GetExtentLimit(height, 0, UIFACE_Top, widget);
            largest = GetExtentLimit(height, 1, UIFACE_Top, widget);
            extent = GetFaceExtent(position, widget, 1, EVALPOS_PixelViewport);
            const FLOAT top = GetFaceValue(position, widget, UIFACE_Top, EVALPOS_PixelViewport);
            if (extent > largest)
                SetFaceValue(position, widget, (extent - largest) + top, UIFACE_Top, EVALPOS_PixelViewport);
            else if (extent < smallest)
                SetFaceValue(position, widget, top - (smallest - extent), UIFACE_Top, EVALPOS_PixelViewport);
        }
    }

    parameters = GetEmptyParameters();
    if (!width.bAutoSizeEnabled) {
        if (WrapMode != CLIP_Wrap && GetFormattingParameters(face, parameters))
            ApplyFormatting(parameters, bIgnoreMarkup);
        return;
    }
    if ((face != UIFACE_Left && face != UIFACE_Right) || !GetFormattingParameters(face, parameters))
        return;
    ApplyFormatting(parameters, bIgnoreMarkup);

    // the height of wrapped text follows from the new width
    const auto formatAgain = [&](BYTE nextFace) {
        if (!height.bAutoSizeEnabled || WrapMode != CLIP_Wrap)
            return;
        ReapplyFormatting();
        ResolveFacePosition(nextFace);
    };
    UUIObject* const* const targets = widget->DockTargets.TargetWidget;
    if (targets[face] && face == UIFACE_Right) {
        // the right side stays, the widget grows to the left
        FVector2D origin = {};
        widget->GetViewportOrigin(origin);
        position.ScaleType[UIFACE_Left] = EVALPOS_PixelViewport;
        position.Value[UIFACE_Left] = widget->RenderBounds[UIFACE_Right] - ValueString->StringExtent.X - origin.X;
        const FLOAT padding = GetPadding(width, 0, widget) + GetPadding(width, 1, widget);
        SetFaceValue(position, widget, GetFaceValue(position, widget, UIFACE_Left, EVALPOS_PixelViewport) - padding, UIFACE_Left, EVALPOS_PixelViewport);

        const FLOAT smallest = GetExtentLimit(width, 0, UIFACE_Left, widget);
        const FLOAT largest = GetExtentLimit(width, 1, UIFACE_Left, widget);
        const FLOAT extent = GetFaceExtent(position, widget, 0, EVALPOS_PixelViewport);
        const FLOAT left = GetFaceValue(position, widget, UIFACE_Left, EVALPOS_PixelViewport);
        if (extent > largest)
            SetFaceValue(position, widget, (extent - largest) + left, UIFACE_Left, EVALPOS_PixelViewport);
        else if (extent < smallest)
            SetFaceValue(position, widget, left - (smallest - extent), UIFACE_Left, EVALPOS_PixelViewport);
        formatAgain(targets[UIFACE_Top] ? UIFACE_Top : UIFACE_Bottom);
        return;
    }
    if (!targets[face] && (face != UIFACE_Left || targets[UIFACE_Right]))
        return;

    position.ScaleType[UIFACE_Right] = EVALPOS_PixelOwner;
    position.Value[UIFACE_Right] = ValueString->StringExtent.X;
    const FLOAT rightPadding = GetPadding(width, 1, widget);
    const FLOAT leftPadding = GetPadding(width, 0, widget, position.ScaleType[UIFACE_Right]);
    position.Value[UIFACE_Right] = position.Value[UIFACE_Right] + leftPadding + rightPadding;

    const FLOAT smallest = GetExtentLimit(width, 0, UIFACE_Right, widget);
    const FLOAT largest = GetExtentLimit(width, 1, UIFACE_Right, widget);
    const FLOAT extent = GetFaceExtent(position, widget, 0, EVALPOS_PixelViewport);
    if (extent > largest)
        SetFaceValue(position, widget, largest, UIFACE_Right, EVALPOS_PixelOwner);
    else if (extent < smallest)
        SetFaceValue(position, widget, smallest, UIFACE_Right, EVALPOS_PixelOwner);
    formatAgain(targets[UIFACE_Bottom] ? UIFACE_Bottom : UIFACE_Top);
}

// 822fd6b0: the space for the text once the face is known, 0 while it cannot be told
UBOOL UUIComp_DrawString::GetFormattingParameters(BYTE face, FRenderParameters& parameters)
{
    UUIObject* const widget = static_cast<UUIObject*>(Outer);
    const FAutoSizeData& width = AutoSizeParameters[HORIZONTAL];
    const FAutoSizeData& height = AutoSizeParameters[VERTICAL];
    const FLOAT left = GetPadding(width, 0, widget), right = GetPadding(width, 1, widget);
    const FLOAT top = GetPadding(height, 0, widget), bottom = GetPadding(height, 1, widget);
    const auto valueOf = [&](DWORD side) { return GetFaceValue(widget->Position, widget, side, EVALPOS_PixelViewport); };

    UBOOL result = 0;
    if (face == UIFACE_Top || face == UIFACE_Bottom) {
        const FLOAT startX = valueOf(UIFACE_Left) + left;
        const FLOAT endX = valueOf(UIFACE_Right) - right;
        const FLOAT startY = height.bAutoSizeEnabled ? 0.f : valueOf(UIFACE_Top) + top;
        const FLOAT endY = height.bAutoSizeEnabled ? 0.f : valueOf(UIFACE_Bottom) - bottom;
        parameters.DrawX = startX;
        parameters.DrawY = startY;
        parameters.DrawXL = endX - startX;
        parameters.DrawYL = endY - startY;
        result = 1;
    }

    if (!width.bAutoSizeEnabled) {
        if (WrapMode == CLIP_Wrap || widget->NumResolvedFaces() != UIFACE_MAX)
            return result;
        parameters.DrawX = widget->RenderBounds[UIFACE_Left];
        parameters.DrawY = widget->RenderBounds[UIFACE_Top];
        parameters.DrawXL = widget->RenderBounds[UIFACE_Right] - widget->RenderBounds[UIFACE_Left];
        parameters.DrawYL = widget->RenderBounds[UIFACE_Bottom] - widget->RenderBounds[UIFACE_Top];
        return 1;
    }
    if (face != UIFACE_Left && face != UIFACE_Right)
        return result;

    // with the left side known the text may go to the end of the screen
    const FLOAT startX = valueOf(UIFACE_Left) + left;
    const FLOAT startY = valueOf(UIFACE_Top) + top;
    FLOAT extent = valueOf(UIFACE_Right) - right;
    const FLOAT endY = valueOf(UIFACE_Bottom) - bottom;
    if (face == UIFACE_Left) {
        FVector2D size;
        if (!widget->GetScene()->GetViewportSize(size))
            size = {800.f, 600.f};
        extent = size.X - startX;
    }
    parameters.DrawX = startX;
    parameters.DrawY = startY;
    parameters.DrawXL = extent - left - right;
    parameters.DrawYL = endY - startY;

    const FLOAT smallest = GetExtentLimit(width, 0, UIFACE_Left, widget, EVALPOS_PixelViewport);
    const FLOAT largest = GetExtentLimit(width, 1, UIFACE_Left, widget);
    if (parameters.DrawXL > largest)
        parameters.DrawXL = largest - left - right;
    else if (parameters.DrawXL < smallest)
        parameters.DrawXL = smallest - left - right;
    return 1;
}

// 822fdfa0
void UUIComp_DrawString::SetStringStyle(UUIStyle_Combo* style)
{
    if (ValueString && (ValueString->SetStringStyle(style) || ValueString->StringClipMode != WrapMode || ValueString->StringClipAlignment != ClipAlignment))
        ReapplyFormatting();
}

// where the text starts and how much room it has. start and end are the sides without the padding.
static void AlignText(BYTE alignment, FLOAT side, FLOAT start, FLOAT end, FLOAT textExtent, FLOAT& position, FLOAT& extent)
{
    const FLOAT room = end - start;
    FLOAT textStart = 0.f, textRoom = 0.f;
    if (alignment == UIALIGN_Left) {
        textStart = start;
        textRoom = room;
    } else if (alignment == UIALIGN_Center) {
        textStart = (room * 0.5f - textExtent * 0.5f) + side;
        textRoom = textExtent;
    } else if (alignment == UIALIGN_Right) {
        textStart = end - textExtent;
        textRoom = end - textStart;
    }
    position = start - textStart < 0.f ? textStart : start;
    extent = textRoom - room < 0.f ? textRoom : room;
}

// 822fe018
void UUIComp_DrawString::Render_String(FCanvas* canvas)
{
    if (!ValueString)
        return;
    UUIObject* const widget = static_cast<UUIObject*>(Outer);
    if (ValueString->Nodes.Num() && ValueString->StringExtent.X == 0.f && ValueString->StringExtent.Y == 0.f) {
        ReapplyFormatting();
        return;
    }

    const UUIStyle_Text* const style = Cast<UUIStyle_Text>(ValueString->DefaultStringStyle->TextStyle.GetStyleData());
    const FAutoSizeData& width = AutoSizeParameters[HORIZONTAL];
    const FAutoSizeData& height = AutoSizeParameters[VERTICAL];
    const FLOAT* const bounds = widget->RenderBounds;
    const FLOAT left = bounds[UIFACE_Left] + GetPadding(width, 0, widget), right = bounds[UIFACE_Right] - GetPadding(width, 1, widget);
    const FLOAT top = bounds[UIFACE_Top] + GetPadding(height, 0, widget), bottom = bounds[UIFACE_Bottom] - GetPadding(height, 1, widget);

    FRenderParameters parameters = GetEmptyParameters();
    parameters.TextAlignment[HORIZONTAL] = TextAlignmentHorizontal == UIALIGN_Default ? style->Alignment[HORIZONTAL] : TextAlignmentHorizontal;
    parameters.TextAlignment[VERTICAL] = TextAlignmentVertical == UIALIGN_Default ? style->Alignment[VERTICAL] : TextAlignmentVertical;
    AlignText(parameters.TextAlignment[HORIZONTAL], bounds[UIFACE_Left], left, right, ValueString->StringExtent.X, parameters.DrawX, parameters.DrawXL);
    AlignText(parameters.TextAlignment[VERTICAL], bounds[UIFACE_Top], top, bottom, ValueString->StringExtent.Y, parameters.DrawY, parameters.DrawYL);
    InternalRender_String(canvas, parameters);
}

// 822fe4c0
void UUIComp_DrawString::InternalRender_String(FCanvas* canvas, FRenderParameters& parameters)
{
    if (ValueString)
        ValueString->Render_String(canvas, parameters);
}

// 822fe4d8
void UUIComp_DrawString::NotifyDataStoresChanged(TArray<UUIDataStore*> detached, TArray<UUIDataStore*> attached)
{
    if (!SubscriberOwner.Object || !SubscriberOwner.Interface)
        return;
    for (INT i = 0; i < detached.Num(); i++)
        detached(i)->eventSubscriberDetached(SubscriberOwner);
    for (INT i = 0; i < attached.Num(); i++)
        attached(i)->eventSubscriberAttached(SubscriberOwner);
}

// 822fe6f0
void UUIComp_DrawString::GetResolvedDataStores(TArray<UUIDataStore*>& dataStores)
{
    if (!ValueString)
        return;
    for (INT i = 0; i < ValueString->Nodes.Num(); i++)
        if (UUIDataStore* const dataStore = static_cast<const FUIStringNode*>(ValueString->Nodes(i))->NodeDataStore)
            dataStores.AddUniqueItem(dataStore);
}

// 822fe760
FString UUIComp_DrawString::GetValue(UBOOL bReturnProcessedText) { return ValueString ? ValueString->GetValue(bReturnProcessedText) : FString(TEXT("")); }

// 822fe808
void UUIComp_DrawString::SetValue(const FString& newText)
{
    if (!ValueString)
        return;
    TArray<UUIDataStore*> before, after;
    GetResolvedDataStores(before);
    ValueString->SetValue(newText, bIgnoreMarkup);
    GetResolvedDataStores(after);
    NotifyDataStoresChanged(before, after);
    ReapplyFormatting();
}

// 822fe8f8
void UUIComp_DrawString::RefreshValue() { SetValue(GetValue(0)); }

// 822fe988
void UUIComp_DrawString::ReapplyFormatting()
{
    bReapplyFormatting = 1;
    static_cast<UUIObject*>(Outer)->RequestSceneUpdate(0, 1, 0, 0);
}

// 822fe9c0
void UUIComp_DrawString::ApplyFormatting(FRenderParameters& parameters, UBOOL ignoreMarkup)
{
    bReapplyFormatting = 0;
    if (ValueString)
        ValueString->FormatString(parameters, ignoreMarkup);
}

// 822fe9e8
void UUIComp_DrawString::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("AutoSizeParameters"))) {
        ReapplyFormatting();
        static_cast<UUIObject*>(Outer)->RequestSceneUpdate(1, 1, 1, 0);
    }
    PostEditChange(chain.ActivePropertyNode->Property);
}

// 822feb08
void UUIComp_DrawString::PostEditChange(UProperty* property)
{
    if (IsPropertyNamed(property, TEXT("WrapMode")) || IsPropertyNamed(property, TEXT("ClipAlignment")) || IsPropertyNamed(property, TEXT("bIgnoreMarkup"))) {
        ReapplyFormatting();
        static_cast<UUIObject*>(Outer)->RequestSceneUpdate(1, 1, 1, 0);
    } else if (IsPropertyNamed(property, TEXT("bRefreshString"))) {
        bRefreshString = 0;
        RefreshValue();
    }
    UUIComponent::PostEditChange(property);
}
