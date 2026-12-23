// the scrollbar and the frame that scrolls what is in it.
#include "CoreEnums.h"
#include "UnKeyNames.h"
#include "UnUIWidgets.h"

// 822f55a0
FLOAT FUIScreenValue::GetValue(UUIScreenObject* owner, BYTE outputType) const
{
    if (!owner || outputType == EVALPOS_None)
        return Value;
    const DWORD face = Orientation == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Top;
    FLOAT base, scale;
    GetFaceBase(owner, face, ScaleType, base, scale, 1);
    FLOAT value = Value * scale + base;
    if (outputType != EVALPOS_PixelViewport) {
        GetFaceBase(owner, face, outputType, base, scale, 1);
        value = (value - base) / scale;
    }
    return value;
}

// 822f5610
void FUIScreenValue::SetValue(UUIScreenObject* owner, FLOAT newValue, BYTE inputType)
{
    if (!owner)
        return;
    if (ScaleType != inputType) {
        const DWORD face = Orientation == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Top;
        FLOAT base, scale;
        GetFaceBase(owner, face, inputType, base, scale, 1);
        newValue = scale * newValue + base;
        if (ScaleType != EVALPOS_PixelViewport) {
            GetFaceBase(owner, face, ScaleType, base, scale, 1);
            newValue = (newValue - base) / scale;
        }
    }
    if (Value == newValue)
        return;
    Value = newValue;
    owner->RequestSceneUpdate(0, 1, 0, 0);
}

// 822f5858
void SetFaceValue(FUIScreenValue_Bounds& bounds, UUIScreenObject* owner, FLOAT value, DWORD face, BYTE inputType)
{
    if (inputType != bounds.ScaleType[face]) {
        FLOAT base, scale;
        GetFaceBase(owner, face, inputType, base, scale, 0);
        value = scale * value + base;
        if (bounds.ScaleType[face] != EVALPOS_PixelViewport) {
            GetFaceBase(owner, face, bounds.ScaleType[face], base, scale, 0);
            value = (value - base) / scale;
        }
    }
    if (bounds.Value[face] != value)
        owner->RequestSceneUpdate(0, 1, 0, 0);
    bounds.Value[face] = value;
}

static UUISceneClient* GetSceneClient()
{
    UUIInteraction* const controller = GetUIController();
    return controller ? controller->SceneClient : nullptr;
}

static UUINumericEditBoxButton* CreateScrollButton(UUIScrollbar* scrollbar)
{
    UUINumericEditBoxButton* const button = Cast<UUINumericEditBoxButton>(scrollbar->CreateWidget(scrollbar, UUINumericEditBoxButton::StaticClass(), nullptr));
    scrollbar->InsertChild(button, -1, 1);
    return button;
}

// 822db350
void UUIScrollbar::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (!IncrementButton)
        IncrementButton = CreateScrollButton(this);
    if (!DecrementButton)
        DecrementButton = CreateScrollButton(this);
    if (!MarkerButton)
        MarkerButton = CreateScrollButton(this);
    SetupDocking(1);
    UUIObject::Initialize(scene, owner);
}

// 822dd450
void UUIScrollbar::SetBackgroundImage(USurface* newImage) { SetWidgetImage(this, Background, newImage, PrimaryStyle); }

// 822db498
void UUIScrollbar::Render_Widget(FCanvas* canvas)
{
    if (Background)
        Background->Render_Texture(canvas, GetImageParameters(this, BackgroundCoordinates));
}

// 822db570
void UUIScrollbar::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_Clicked);
}

// 822db5b0: a press beside the marker scrolls by one marker length
UBOOL UUIScrollbar::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action) && action == UIKEY_Clicked && event.EventType == IE_Pressed)
        ScrollPage();
    return UUIScreenObject::ProcessInputKey(event);
}

// 822db640
void UUIScrollbar::RefreshFormatting() { bInitializeMarker = 1; }

// 822db650
void UUIScrollbar::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty == FName(TEXT("PrimaryStyle"))) {
        UUIStyle_Image* const data = Cast<UUIStyle_Image>(style->GetStyleForState(GetCurrentState(-1)));
        if (!data)
            return;
        if (!Background)
            SetBackgroundImage(nullptr);
        if (Background)
            Background->ImageStyleData.InitializeStyle(data);
        return;
    }
    UUINumericEditBoxButton* button;
    if (styleProperty == FName(TEXT("IncrementStyle")))
        button = IncrementButton;
    else if (styleProperty == FName(TEXT("DecrementStyle")))
        button = DecrementButton;
    else if (styleProperty == FName(TEXT("MarkerStyle")))
        button = MarkerButton;
    else
        return;
    button->SetWidgetStyle(style, FName(TEXT("PrimaryStyle")));
}

// 822db000: the pixels between the two end buttons
FLOAT UUIScrollbar::GetScrollZoneExtent()
{
    const BYTE nearFace = ScrollbarOrientation == UIORIENT_Vertical ? UIFACE_Top : UIFACE_Left;
    const BYTE farFace = ScrollbarOrientation == UIORIENT_Vertical ? UIFACE_Bottom : UIFACE_Right;
    const FLOAT nearPosition = GetPosition(nearFace, EVALPOS_PixelViewport, 0);
    const FLOAT extent = GetPosition(farFace, EVALPOS_PixelViewport, 0) - nearPosition;
    return std::max(extent - ButtonsExtent.GetValue(this, EVALPOS_PixelViewport) * 2.f, 0.f);
}

// 822db850: as much of the way as the marker can go before it meets an end button
INT UUIScrollbar::LimitMarkerMovement(INT pixels)
{
    if (!pixels)
        return 0;
    const UBOOL vertical = ScrollbarOrientation != UIORIENT_Horizontal;
    const BYTE nearFace = vertical ? UIFACE_Top : UIFACE_Left;
    const BYTE farFace = vertical ? UIFACE_Bottom : UIFACE_Right;
    if (pixels > 0) {
        const INT marker = static_cast<INT>(MarkerButton->GetPosition(farFace, EVALPOS_PixelViewport, 0));
        const INT limit = static_cast<INT>(IncrementButton->GetPosition(nearFace, EVALPOS_PixelViewport, 0));
        return marker + pixels < limit ? pixels : limit - marker;
    }
    const INT marker = static_cast<INT>(MarkerButton->GetPosition(nearFace, EVALPOS_PixelViewport, 0));
    const INT limit = static_cast<INT>(DecrementButton->GetPosition(farFace, EVALPOS_PixelViewport, 0));
    return marker + pixels > limit ? pixels : limit - marker;
}

// 822dbf88: moves the marker, and tells about every nudge it has passed. what is left of a nudge waits for the next movement.
void UUIScrollbar::ScrollMarker(INT pixels)
{
    const INT moved = LimitMarkerMovement(pixels);
    const UBOOL vertical = ScrollbarOrientation != UIORIENT_Horizontal;
    const BYTE nearFace = vertical ? UIFACE_Top : UIFACE_Left;
    const BYTE farFace = vertical ? UIFACE_Bottom : UIFACE_Right;
    MarkerButton->SetPosition(MarkerButton->RenderBounds[nearFace] + moved, nearFace, EVALPOS_PixelViewport, 0);
    MarkerButton->SetPosition(MarkerButton->RenderBounds[farFace] + moved, farFace, EVALPOS_PixelViewport, 0);

    const INT buttonExtent = static_cast<INT>(ButtonsExtent.GetValue(this, EVALPOS_PixelViewport));
    const INT zoneStart = static_cast<INT>(static_cast<FLOAT>(buttonExtent) + GetPosition(nearFace, EVALPOS_PixelViewport, 0));
    const INT zoneEnd = static_cast<INT>(GetPosition(farFace, EVALPOS_PixelViewport, 0) - static_cast<FLOAT>(buttonExtent));
    const UBOOL atStart = static_cast<INT>(MarkerButton->GetPosition(nearFace, EVALPOS_PixelViewport, 0)) <= zoneStart;
    const UBOOL atEnd = zoneEnd <= static_cast<INT>(MarkerButton->GetPosition(farFace, EVALPOS_PixelViewport, 0));

    MousePositionDelta += moved;
    const FLOAT distance = std::fabs(static_cast<FLOAT>(MousePositionDelta));
    if (distance >= static_cast<FLOAT>(NudgeValue)) {
        FLOAT nudges = std::floor(distance / static_cast<FLOAT>(NudgeValue));
        if (MousePositionDelta < 0)
            nudges = -nudges;
        if (IsDelegateSet(__OnScrollActivity__Delegate)) {
            struct {
                FLOAT PositionChange;
                BITFIELD bPositionMaxed : 1;
                BITFIELD : 0;
                UBOOL ReturnValue;
            } parameters = {};
            parameters.PositionChange = nudges;
            parameters.bPositionMaxed = atStart || atEnd;
            ProcessDelegate(ENGINE_OnScrollActivity, &__OnScrollActivity__Delegate, &parameters);
        }
        MousePositionDelta -= static_cast<INT>(static_cast<FLOAT>(NudgeValue) * nudges);
    }
    if (moved != pixels)
        MousePositionDelta = 0;
}

// 822dc910
void UUIScrollbar::SetMarkerSize(FLOAT sizePercentage)
{
    MarkerSizePercent = std::clamp(sizePercentage, 0.f, 1.f);
    bInitializeMarker = 1;
    RequestSceneUpdate(0, 1, 0, 0);
}

// 822dc968
void UUIScrollbar::SetMarkerPosition(FLOAT positionPercentage)
{
    MarkerPosPercent = std::clamp(positionPercentage, 0.f, 1.f);
    bInitializeMarker = 1;
    RequestSceneUpdate(0, 1, 0, 0);
    MousePositionDelta = 0;
}

// 822dc9f0
void UUIScrollbar::SetNudgeSizePixels(INT nudgePixels)
{
    NudgeValue = std::max(nudgePixels, 0);
    const FLOAT extent = GetScrollZoneExtent();
    NudgePercent = extent > 0.f ? static_cast<FLOAT>(NudgeValue) / extent : static_cast<FLOAT>(NudgeValue);
}

// 822dca78: puts the marker at its part of the scroll zone and keeps its size
void UUIScrollbar::UpdateMarkerPosition()
{
    const INT extent = static_cast<INT>(GetScrollZoneExtent());
    const UBOOL vertical = ScrollbarOrientation == UIORIENT_Vertical;
    const BYTE nearFace = vertical ? UIFACE_Top : UIFACE_Left;
    const BYTE farFace = vertical ? UIFACE_Bottom : UIFACE_Right;
    const FLOAT zoneStart = GetPosition(nearFace, EVALPOS_PixelViewport, 1) + ButtonsExtent.GetValue(this, EVALPOS_PixelViewport);
    const FLOAT markerEnd = MarkerButton->GetPosition(farFace, EVALPOS_PixelViewport, 1);
    const FLOAT markerStart = MarkerButton->GetPosition(nearFace, EVALPOS_PixelViewport, 1);
    const FLOAT position = MarkerPosPercent * static_cast<FLOAT>(extent) + zoneStart;
    MarkerButton->SetPosition(position, nearFace, EVALPOS_PixelViewport, 1);
    MarkerButton->SetPosition(markerEnd - markerStart + position, farFace, EVALPOS_PixelViewport, 1);
}

// 822dcf10
void UUIScrollbar::UpdateMarkerSize()
{
    const FLOAT size = MarkerSizePercent * GetScrollZoneExtent();
    const UBOOL vertical = ScrollbarOrientation == UIORIENT_Vertical;
    MarkerButton->SetPosition(MarkerButton->GetPosition(vertical ? UIFACE_Top : UIFACE_Left, EVALPOS_PixelViewport, 1) + size,
        vertical ? UIFACE_Bottom : UIFACE_Right, EVALPOS_PixelViewport, 1);
}

// 822dd030: the marker follows the mouse while the mouse is over it
void UUIScrollbar::DragMarker()
{
    const UUISceneClient* const client = GetSceneClient();
    if (!client)
        return;
    const FUIScreenValue_Position last = MousePosition;
    SetMousePosition(client->MousePosition);

    INT change;
    if (ScrollbarOrientation == UIORIENT_Horizontal) {
        if (last.Value[UIORIENT_Horizontal] <= static_cast<FLOAT>(static_cast<INT>(MarkerButton->GetPosition(UIFACE_Left, EVALPOS_PixelViewport, 1)))
            || last.Value[UIORIENT_Horizontal] >= static_cast<FLOAT>(static_cast<INT>(MarkerButton->GetPosition(UIFACE_Right, EVALPOS_PixelViewport, 1))))
            return;
        change = static_cast<INT>(MousePosition.Value[UIORIENT_Horizontal] - last.Value[UIORIENT_Horizontal]);
    } else {
        if (last.Value[UIORIENT_Vertical] >= MarkerButton->RenderBounds[UIFACE_Bottom] || last.Value[UIORIENT_Vertical] <= MarkerButton->RenderBounds[UIFACE_Top])
            return;
        change = static_cast<INT>(MousePosition.Value[UIORIENT_Vertical] - last.Value[UIORIENT_Vertical]);
    }
    if (change)
        ScrollMarker(change);
}

void UUIScrollbar::SetMousePosition(const FIntPoint& position)
{
    MousePosition.Value[UIORIENT_Horizontal] = static_cast<FLOAT>(position.X);
    MousePosition.Value[UIORIENT_Vertical] = static_cast<FLOAT>(position.Y);
    MousePosition.ScaleType[UIORIENT_Horizontal] = MousePosition.ScaleType[UIORIENT_Vertical] = EVALPOS_PixelViewport;
}

// 822dd340
void UUIScrollbar::ScrollPage()
{
    const UUISceneClient* const client = GetSceneClient();
    if (!client)
        return;
    const UBOOL vertical = ScrollbarOrientation != UIORIENT_Horizontal;
    const FLOAT mouse = static_cast<FLOAT>(vertical ? client->MousePosition.Y : client->MousePosition.X);
    const FLOAT markerStart = MarkerButton->RenderBounds[vertical ? UIFACE_Top : UIFACE_Left];
    const INT length = static_cast<INT>(MarkerButton->RenderBounds[vertical ? UIFACE_Bottom : UIFACE_Right] - markerStart);
    ScrollMarker(mouse < markerStart ? -length : length);
}

// 822dd548
void UUIScrollbar::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    if (!bInitializeMarker || NumResolvedFaces() != UIFACE_MAX)
        return;
    bInitializeMarker = 0;
    UpdateMarkerPosition();
    UpdateMarkerSize();
    const FLOAT nudge = std::floor(NudgePercent * GetScrollZoneExtent());
    NudgeValue = static_cast<INT>(nudge == 0.f ? 1.f : nudge);
}

// docks a face that is not docked yet, or every face when everything is laid out again
static void DockFace(UUIObject* widget, UBOOL always, BYTE face, UUIObject* target, BYTE targetFace, FLOAT padding)
{
    if (always || !widget->DockTargets.TargetWidget[face])
        widget->SetDockTarget(face, target, targetFace, padding);
}

// 822dd608: the bar sits on the inside of its owner's right or bottom face, with a button at each end
void UUIScrollbar::SetupDocking(UBOOL bAlways)
{
    UUIObject* const owner = Cast<UUIObject>(Outer);
    if (!owner)
        return;
    const FLOAT width = BarWidth.GetValue(this, EVALPOS_PixelViewport);
    const FLOAT buttons = ButtonsExtent.GetValue(this, EVALPOS_PixelViewport);
    const FLOAT corner = bAddCornerPadding ? width : 0.f;
    if (ScrollbarOrientation == UIORIENT_Vertical) {
        DockFace(this, bAlways, UIFACE_Left, owner, UIFACE_Right, -width);
        DockFace(this, bAlways, UIFACE_Top, owner, UIFACE_Top, 0.f);
        DockFace(this, bAlways, UIFACE_Right, owner, UIFACE_Right, 0.f);
        DockFace(this, bAlways || DockTargets.DockPadding[UIFACE_Bottom] != -corner, UIFACE_Bottom, owner, UIFACE_Bottom, -corner);

        DockFace(DecrementButton, bAlways, UIFACE_Left, this, UIFACE_Left, 0.f);
        DockFace(DecrementButton, bAlways, UIFACE_Top, this, UIFACE_Top, 0.f);
        DockFace(DecrementButton, bAlways, UIFACE_Right, this, UIFACE_Right, 0.f);
        DockFace(DecrementButton, bAlways, UIFACE_Bottom, this, UIFACE_Top, buttons);

        DockFace(IncrementButton, bAlways, UIFACE_Left, this, UIFACE_Left, 0.f);
        DockFace(IncrementButton, bAlways, UIFACE_Top, this, UIFACE_Bottom, -buttons);
    } else {
        DockFace(this, bAlways, UIFACE_Left, owner, UIFACE_Left, 0.f);
        DockFace(this, bAlways, UIFACE_Top, owner, UIFACE_Bottom, -width);
        DockFace(this, bAlways || DockTargets.DockPadding[UIFACE_Right] != -corner, UIFACE_Right, owner, UIFACE_Right, -corner);
        DockFace(this, bAlways, UIFACE_Bottom, owner, UIFACE_Bottom, 0.f);

        DockFace(DecrementButton, bAlways, UIFACE_Left, this, UIFACE_Left, 0.f);
        DockFace(DecrementButton, bAlways, UIFACE_Top, this, UIFACE_Top, 0.f);
        DockFace(DecrementButton, bAlways, UIFACE_Right, this, UIFACE_Left, buttons);
        DockFace(DecrementButton, bAlways, UIFACE_Bottom, this, UIFACE_Bottom, 0.f);

        DockFace(IncrementButton, bAlways, UIFACE_Left, this, UIFACE_Right, -buttons);
        DockFace(IncrementButton, bAlways, UIFACE_Top, this, UIFACE_Top, 0.f);
    }
    DockFace(IncrementButton, bAlways, UIFACE_Right, this, UIFACE_Right, 0.f);
    DockFace(IncrementButton, bAlways, UIFACE_Bottom, this, UIFACE_Bottom, 0.f);
}

// 822ddbb8
UBOOL UUIScrollbar::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (!IsPropertyNamed(property, TEXT("Background")))
        return 0;
    SetBackgroundImage(Cast<USurface>(resource));
    return 1;
}

// 822ddc78
void UUIScrollbar::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("BarWidth"))) {
        SetupDocking(1);
    } else if (IsMemberChange(chain, TEXT("ButtonsExtent"))) {
        SetupDocking(1);
        bInitializeMarker = 1;
        RequestSceneUpdate(0, 1, 0, 0);
    }
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822dddc8
void UUIScrollbar::PostEditChange(UProperty* property)
{
    if (IsPropertyNamed(property, TEXT("ScrollbarOrientation")) || IsPropertyNamed(property, TEXT("bAddCornerPadding"))) {
        SetupDocking(1);
        bInitializeMarker = 1;
        RequestSceneUpdate(0, 1, 0, 0);
    }
    UUIObject::PostEditChange(property);
}

void UUIScrollbar::EnableCornerPadding(UBOOL bEnable)
{
    if (bAddCornerPadding == static_cast<DWORD>(bEnable))
        return;
    bAddCornerPadding = bEnable;
    SetupDocking(0);
}

// 82273a30
void UUIScrollbar::execDragScroll(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUINumericEditBoxButton, sender);
    P_GET_INT(playerIndex);
    P_FINISH;
    DragMarker();
}

// 82273920: a nudge that was not finished is taken back
void UUIScrollbar::execDragScrollEnd(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUINumericEditBoxButton, sender);
    P_GET_INT(playerIndex);
    P_FINISH;
    if (MousePositionDelta)
        ScrollMarker(-MousePositionDelta);
    SetMousePosition({0, 0});
}

// 822737c8
void UUIScrollbar::execDragScrollBegin(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUINumericEditBoxButton, sender);
    P_GET_INT(playerIndex);
    P_FINISH;
    if (const UUISceneClient* client = GetSceneClient())
        SetMousePosition(client->MousePosition);
}

// 822736c8
void UUIScrollbar::execScrollDecrement(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUINumericEditBoxButton, sender);
    P_GET_INT(playerIndex);
    P_FINISH;
    ScrollMarker(-static_cast<INT>(static_cast<FLOAT>(NudgeValue) * NudgeMultiplier));
}

// 822735d0
void UUIScrollbar::execScrollIncrement(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUINumericEditBoxButton, sender);
    P_GET_INT(playerIndex);
    P_FINISH;
    ScrollMarker(static_cast<INT>(static_cast<FLOAT>(NudgeValue) * NudgeMultiplier));
}

// 82273500
void UUIScrollbar::execEnableCornerPadding(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(flagValue);
    P_FINISH;
    EnableCornerPadding(flagValue);
}

// 82273368
void UUIScrollbar::execSetNudgeSizePercent(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(nudgePercentage);
    P_FINISH;
    NudgePercent = std::clamp(nudgePercentage, 0.f, 1.f);
    bInitializeMarker = 1;
    RequestSceneUpdate(0, 1, 0, 0);
}

// 822731d0
void UUIScrollbar::execSetMarkerSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(sizePercentage);
    P_FINISH;
    SetMarkerSize(sizePercentage);
}

// 82273148
void UUIScrollbar::execGetScrollZoneWidth(FFrame& Stack, RESULT_DECL)
{
    P_FINISH;
    *static_cast<FLOAT*>(Result) = BarWidth.GetValue(this, EVALPOS_PixelViewport);
}

static UUIScrollbar* CreateFrameScrollbar(UUIScrollFrame* frame)
{
    UUIScrollbar* const scrollbar = Cast<UUIScrollbar>(frame->CreateWidget(frame, UUIScrollbar::StaticClass(), nullptr));
    frame->InsertChild(scrollbar, -1, 1);
    return scrollbar;
}

// 822d9b40
void UUIScrollFrame::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (!ScrollbarVertical)
        ScrollbarVertical = CreateFrameScrollbar(this);
    if (!ScrollbarHorizontal)
        ScrollbarHorizontal = CreateFrameScrollbar(this);
    ScrollbarVertical->ScrollbarOrientation = UIORIENT_Vertical;
    ScrollbarHorizontal->ScrollbarOrientation = UIORIENT_Horizontal;
    ScrollbarVertical->EnableCornerPadding(1);
    ScrollbarHorizontal->EnableCornerPadding(1);
    UUIObject::Initialize(scene, owner);
    ScrollbarVertical->bHidden = 1;
    ScrollbarHorizontal->bHidden = 1;
    bResolveRegion = 1;
}

// 822d9cb0
void UUIScrollFrame::ResolveFacePosition(BYTE face)
{
    UUIContainer::ResolveFacePosition(face);
    if (bResolveRegion)
        ResolveRegion();
}

// 822d9d00: the background covers the scroll region
void UUIScrollFrame::Render_Widget(FCanvas* canvas)
{
    FVector2D origin;
    if (!GetViewportOrigin(origin))
        origin.X = origin.Y = 0.f;
    FRenderParameters parameters = GetImageParameters(this, BackgroundCoordinates);
    parameters.DrawX = RegionExtent.Value[UIFACE_Left] + origin.X;
    parameters.DrawY = RegionExtent.Value[UIFACE_Top] + origin.Y;
    parameters.DrawXL = RegionExtent.Value[UIFACE_Right] - RegionExtent.Value[UIFACE_Left];
    parameters.DrawYL = RegionExtent.Value[UIFACE_Bottom] - RegionExtent.Value[UIFACE_Top];
    if (Background && bDisplayBackground)
        Background->Render_Texture(canvas, parameters);
}

static FLOAT GetVisibleBarWidth(UUIScrollbar* scrollbar) { return scrollbar->bHidden ? 0.f : scrollbar->BarWidth.GetValue(scrollbar, EVALPOS_PixelViewport); }

// 822d9e30: a green box around the client area, only in the editor
void UUIScrollFrame::PostRender_Widget(FCanvas* canvas)
{
    if (GIsGame)
        return;
    const FLOAT bottom = GetVisibleBarWidth(ScrollbarHorizontal);
    const FLOAT right = GetVisibleBarWidth(ScrollbarVertical);
    const FVector2D start = {RenderBounds[UIFACE_Left], RenderBounds[UIFACE_Top]};
    const FVector2D end = {RenderBounds[UIFACE_Right] - right, RenderBounds[UIFACE_Bottom] - bottom};
    DrawBox2D(canvas, start, end, FLinearColor{0.f, 1.f, 0.f, 1.f});
}

// 822d9f38: the scrollbars stay behind the other children
INT UUIScrollFrame::InsertChild(UUIObject* newChild, INT insertIndex, UBOOL bRenameExisting)
{
    if (newChild == ScrollbarHorizontal || newChild == ScrollbarVertical)
        insertIndex = -1;
    return UUIScreenObject::InsertChild(newChild, insertIndex, bRenameExisting);
}

// 822d9f80
void UUIScrollFrame::NotifyAddedChild(UUIScreenObject* widgetOwner, UUIObject* newChild)
{
    UUIScreenObject::NotifyAddedChild(widgetOwner, newChild);
    if (UUIScreenObject* parent = GetParent())
        parent->NotifyAddedChild(widgetOwner, newChild);
    if (newChild != ScrollbarHorizontal && newChild != ScrollbarVertical)
        bResolveRegion = 1;
}

// 822da000
void UUIScrollFrame::NotifyRemovedChild(UUIScreenObject* widgetOwner, UUIObject* oldChild)
{
    UUIScreenObject::NotifyRemovedChild(widgetOwner, oldChild);
    if (UUIScreenObject* parent = GetParent())
        parent->NotifyRemovedChild(widgetOwner, oldChild);
    bResolveRegion = 1;
}

// 822da068
void UUIScrollFrame::RefreshFormatting() { bResolveRegion = 1; }

// 822da078
UBOOL UUIScrollFrame::ProcessInputKey(const FInputEventParameters& event) { return UUIScreenObject::ProcessInputKey(event); }

// 822da080
void UUIScrollFrame::SetBackgroundImage(USurface* newImage) { SetWidgetImage(this, Background, newImage, PrimaryStyle); }

// 822da190
void UUIScrollFrame::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    UUIStyle_Image* const data = Cast<UUIStyle_Image>(style->GetStyleForState(GetCurrentState(-1)));
    if (!data)
        return;
    if (!Background)
        SetBackgroundImage(nullptr);
    if (Background)
        Background->ImageStyleData.InitializeStyle(data);
}

// 822da290: the region holds the frame and every child in it
void UUIScrollFrame::ResolveRegion()
{
    FLOAT left = GetFaceValue(Position, this, UIFACE_Left, EVALPOS_PixelViewport);
    FLOAT top = GetFaceValue(Position, this, UIFACE_Top, EVALPOS_PixelViewport);
    FLOAT right = GetFaceValue(Position, this, UIFACE_Right, EVALPOS_PixelViewport);
    FLOAT bottom = GetFaceValue(Position, this, UIFACE_Bottom, EVALPOS_PixelViewport);
    for (INT i = 0; i < Children.Num(); i++) {
        UUIObject* const child = Children(i);
        if (child == ScrollbarHorizontal || child == ScrollbarVertical)
            continue;
        left = std::min(left, GetFaceValue(child->Position, child, UIFACE_Left, EVALPOS_PixelViewport));
        top = std::min(top, GetFaceValue(child->Position, child, UIFACE_Top, EVALPOS_PixelViewport));
        right = std::max(right, GetFaceValue(child->Position, child, UIFACE_Right, EVALPOS_PixelViewport));
        bottom = std::max(bottom, GetFaceValue(child->Position, child, UIFACE_Bottom, EVALPOS_PixelViewport));
    }
    RegionExtent.Value[UIFACE_Left] = left;
    RegionExtent.Value[UIFACE_Top] = top;
    RegionExtent.Value[UIFACE_Right] = right;
    RegionExtent.Value[UIFACE_Bottom] = bottom;
    UpdateScrollbars();
    bResolveRegion = 0;
}

// 822da7e0: a bar shows when the region is longer than the frame. its marker has the size of the part that can be seen.
void UUIScrollFrame::UpdateScrollbars()
{
    const FLOAT regionWidth = GetFaceExtent(RegionExtent, this, 0, EVALPOS_PixelViewport);
    const FLOAT frameWidth = GetFaceExtent(Position, this, 0, EVALPOS_PixelViewport);
    const FLOAT regionHeight = GetFaceExtent(RegionExtent, this, 1, EVALPOS_PixelViewport);
    const FLOAT frameHeight = GetFaceExtent(Position, this, 1, EVALPOS_PixelViewport);
    const FLOAT hiddenLeft = GetFaceValue(Position, this, UIFACE_Left, EVALPOS_PixelViewport) - GetFaceValue(RegionExtent, this, UIFACE_Left, EVALPOS_PixelViewport);
    const FLOAT hiddenTop = GetFaceValue(Position, this, UIFACE_Top, EVALPOS_PixelViewport) - GetFaceValue(RegionExtent, this, UIFACE_Top, EVALPOS_PixelViewport);

    ScrollbarHorizontal->bHidden = regionWidth <= frameWidth;
    ScrollbarVertical->bHidden = regionHeight <= frameHeight;
    const FLOAT horizontalBar = GetVisibleBarWidth(ScrollbarHorizontal);
    const FLOAT verticalBar = GetVisibleBarWidth(ScrollbarVertical);
    const UBOOL horizontalShown = !ScrollbarHorizontal->bHidden;
    ScrollbarHorizontal->EnableCornerPadding(!ScrollbarVertical->bHidden);
    ScrollbarVertical->EnableCornerPadding(horizontalShown);

    ScrollbarHorizontal->SetNudgeSizePixels(1);
    ScrollbarHorizontal->SetMarkerSize((frameWidth - verticalBar) * (1.f / regionWidth));
    ScrollbarHorizontal->SetMarkerPosition(hiddenLeft * (1.f / regionWidth));
    ScrollbarVertical->SetNudgeSizePixels(1);
    ScrollbarVertical->SetMarkerSize((frameHeight - horizontalBar) * (1.f / regionHeight));
    ScrollbarVertical->SetMarkerPosition(hiddenTop * (1.f / regionHeight));
}

// 822daca8: moves the children and the region under the frame
void UUIScrollFrame::ScrollRegion(FLOAT positionChange, BYTE orientation, UBOOL bPositionMaxed)
{
    const FLOAT distance = GetScrollDistance(orientation, positionChange, bPositionMaxed);
    const DWORD nearFace = orientation == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Top;
    const DWORD farFace = nearFace + 2;
    for (INT i = 0; i < Children.Num(); i++) {
        UUIObject* const child = Children(i);
        if (child != ScrollbarHorizontal && child != ScrollbarVertical)
            SetFaceValue(child->Position, child, GetFaceValue(child->Position, child, nearFace, EVALPOS_PixelViewport) - distance, nearFace, EVALPOS_PixelViewport);
    }
    SetFaceValue(RegionExtent, this, GetFaceValue(RegionExtent, this, nearFace, EVALPOS_PixelViewport) - distance, nearFace, EVALPOS_PixelViewport);
    SetFaceValue(RegionExtent, this, GetFaceValue(RegionExtent, this, farFace, EVALPOS_PixelViewport) - distance, farFace, EVALPOS_PixelViewport);
}

// 822dae28: the pixels of the region for a way of the marker. at the end of the bar it is all that is left.
FLOAT UUIScrollFrame::GetScrollDistance(BYTE orientation, FLOAT positionChange, UBOOL bPositionMaxed)
{
    const UBOOL vertical = orientation != UIORIENT_Horizontal;
    const DWORD nearFace = vertical ? UIFACE_Top : UIFACE_Left;
    UUIScrollbar* const scrollbar = vertical ? ScrollbarVertical : ScrollbarHorizontal;
    UUIScrollbar* const other = vertical ? ScrollbarHorizontal : ScrollbarVertical;
    if (!bPositionMaxed)
        return GetFaceExtent(RegionExtent, this, vertical, EVALPOS_PixelViewport) / scrollbar->GetScrollZoneExtent() * positionChange;
    if (positionChange <= 0.f)
        return GetFaceValue(RegionExtent, this, nearFace, EVALPOS_PixelViewport) - GetFaceValue(Position, this, nearFace, EVALPOS_PixelViewport);
    const FLOAT otherBar = GetVisibleBarWidth(other);
    return GetFaceValue(RegionExtent, this, nearFace + 2, EVALPOS_PixelViewport) - GetFaceValue(Position, this, nearFace + 2, EVALPOS_PixelViewport) + otherBar;
}

// 822714f8
void UUIScrollFrame::execScrollVertical(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(positionChange);
    P_GET_UBOOL_OPTX(bPositionMaxed, 0);
    P_FINISH;
    ScrollRegion(positionChange, UIORIENT_Vertical, bPositionMaxed);
    *static_cast<UBOOL*>(Result) = 0;
}

// 822713f0
void UUIScrollFrame::execScrollHorizontal(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(positionChange);
    P_GET_UBOOL_OPTX(bPositionMaxed, 0);
    P_FINISH;
    ScrollRegion(positionChange, UIORIENT_Horizontal, bPositionMaxed);
    *static_cast<UBOOL*>(Result) = 0;
}

// 82271350
void UUIScrollFrame::execOnChildRepositioned(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UUIScreenObject, sender);
    P_FINISH;
    bResolveRegion = 1;
}
