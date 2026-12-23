// the widgets that show a value within a range: progress bar and slider.
#include "CoreEnums.h"
#include "Crt.h"
#include "UnKeyNames.h"
#include "UnUIWidgets.h"

// 822f5078: false when the value does not fit into the range
UBOOL FUIRangeData::SetCurrentValue(FLOAT value)
{
    if (MinValue < MaxValue)
        value = std::clamp(value, MinValue, MaxValue);
    if (bIntRange)
        value = std::floor(value + 0.5f);
    if (value < MinValue || value > MaxValue)
        return 0;
    CurrentValue = value;
    return 1;
}

static FLOAT GetRangePart(const FUIRangeData& range)
{
    const FLOAT value = range.GetCurrentValue();
    return range.MinValue < range.MaxValue ? (value - range.MinValue) / (range.MaxValue - range.MinValue) : value;
}

// true when the value is another one now
static UBOOL ChangeRangeValue(FUIRangeData& range, FLOAT value, UBOOL isPart)
{
    const FLOAT before = range.GetCurrentValue();
    if (isPart == 1) {
        value = value < 0.f ? 0.f : value < 1.f ? value : 1.f;
        value = (range.MaxValue - range.MinValue) * value + range.MinValue;
    }
    range.SetCurrentValue(value);
    return std::fabs(before - range.GetCurrentValue()) > 0.0001;
}

template <class T>
static UBOOL RefreshRange(T* widget, FUIDataStoreBinding& binding, FUIRangeData& range)
{
    if (!binding.ResolveMarkup(GetSubscriber(widget)))
        return 0;
    FUIProviderFieldValue value = {};
    if (!binding.GetBindingValue(value) || value.StringValue.Len() <= 0)
        return 0;
    if (value.PropertyType == DATATYPE_RangeProperty)
        range = value.RangeValue;
    else
        widget->SetValue(CrtWtof(*value.StringValue), 0);
    return 1;
}

template <class T>
static UBOOL SaveRange(T* widget, FUIDataStoreBinding& binding, const FUIRangeData& range, TArray<UUIDataStore*>& boundDataStores)
{
    FUIProviderScriptFieldValue value = {};
    value.PropertyType = DATATYPE_RangeProperty;
    value.StringValue = Printf(TEXT("%f"), range.GetCurrentValue());
    widget->GetBoundDataStores(boundDataStores);
    return binding.SetBindingValue(value);
}

static void ResolveImageStyle(UUIObject* widget, UUIStyle* style, UUITexture*& image, const FUIStyleReference& reference)
{
    UUIStyle_Image* const data = Cast<UUIStyle_Image>(style->GetStyleForState(widget->GetCurrentState(-1)));
    if (!data)
        return;
    if (!image)
        SetWidgetImage(widget, image, nullptr, reference);
    if (image)
        image->ImageStyleData.InitializeStyle(data);
}

// 822de4f0
UBOOL UUIProgressBar::SetValue(FLOAT newValue, UBOOL bPercentageValue)
{
    const UBOOL changed = ChangeRangeValue(ProgressBarValue, newValue, bPercentageValue);
    if (changed)
        NotifyValueChanged(-1);
    return changed;
}

// 822de5d0
FLOAT UUIProgressBar::GetValue(UBOOL bPercentageValue) { return bPercentageValue ? GetRangePart(ProgressBarValue) : ProgressBarValue.GetCurrentValue(); }

// 822df1c8
void UUIProgressBar::SetBackgroundImage(USurface* newImage) { SetWidgetImage(this, Background, newImage, PrimaryStyle); }

// 822de040
void UUIProgressBar::SetFillImage(USurface* newImage) { SetWidgetImage(this, BarFill, newImage, FillStyle); }

// 822de298
void UUIProgressBar::SetOverlayImage(USurface* newImage) { SetWidgetImage(this, Overlay, newImage, OverlayStyle); }

// 822de630: a vertical bar fills from the bottom
void UUIProgressBar::Render_Widget(FCanvas* canvas)
{
    if (Background)
        Background->Render_Texture(canvas, GetImageParameters(this, BackgroundCoordinates));
    if (BarFill) {
        FRenderParameters parameters = GetImageParameters(this, BarFillCoordinates);
        const UBOOL vertical = ProgressBarOrientation != UIORIENT_Horizontal;
        const FLOAT extent = GetRangePart(ProgressBarValue) * (vertical ? parameters.DrawYL : parameters.DrawXL);
        if (vertical) {
            parameters.DrawY = (parameters.DrawYL + parameters.DrawY) - extent;
            parameters.DrawYL = extent;
        } else {
            parameters.DrawXL = extent;
        }
        BarFill->Render_Texture(canvas, parameters);
    }
    if (Overlay && bDrawOverlay)
        Overlay->Render_Texture(canvas, GetImageParameters(this, OverlayCoordinates));
}

// 822de860
void UUIProgressBar::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty == FName(TEXT("PrimaryStyle")))
        ResolveImageStyle(this, style, Background, PrimaryStyle);
    else if (styleProperty == FName(TEXT("FillStyle")))
        ResolveImageStyle(this, style, BarFill, FillStyle);
    else if (styleProperty == FName(TEXT("OverlayStyle")))
        ResolveImageStyle(this, style, Overlay, OverlayStyle);
}

// 822deab0
UBOOL UUIProgressBar::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (IsPropertyNamed(property, TEXT("Background")))
        SetBackgroundImage(Cast<USurface>(resource));
    else if (IsPropertyNamed(property, TEXT("BarFill")))
        SetFillImage(Cast<USurface>(resource));
    else if (IsPropertyNamed(property, TEXT("Overlay")))
        SetOverlayImage(Cast<USurface>(resource));
    else
        return 0;
    return 1;
}

// 822dec18
void UUIProgressBar::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("DataSource")))
        RefreshSubscriberValue(-1);
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822ded10
void UUIProgressBar::NotifyValueChanged(INT playerIndex) { CallValueChanged(this, playerIndex, UUIEvent_ProgressBarValueChanged::StaticClass()); }

// 822dedd0
void UUIProgressBar::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, DataSource, markupText, bindingIndex); }

// 822dee48
FString UUIProgressBar::GetDataStoreBinding(INT bindingIndex) const { return DataSource.MarkupString; }

// 822dee80
UBOOL UUIProgressBar::RefreshSubscriberValue(INT bindingIndex) { return RefreshRange(this, DataSource, ProgressBarValue); }

// 822def80
void UUIProgressBar::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { AddBoundDataStore(DataSource, boundDataStores); }

// 822defa0
void UUIProgressBar::ClearBoundDataStores() { ClearBinding(this, DataSource); }

// 822df0f0
UBOOL UUIProgressBar::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    return SaveRange(this, DataSource, ProgressBarValue, boundDataStores);
}

void UUISlider::SetBackgroundImage(USurface* newImage) { SetWidgetImage(this, Background, newImage, PrimaryStyle); }

// 822df2c0
void UUISlider::SetBarImage(USurface* newImage) { SetWidgetImage(this, SliderBar, newImage, BarStyle); }

// 822df518
void UUISlider::SetMarkerImage(USurface* newImage) { SetWidgetImage(this, Marker, newImage, MarkerStyle); }

// 822df770
UBOOL UUISlider::SetValue(FLOAT newValue, UBOOL bPercentageValue) { return ChangeRangeValue(SliderValue, newValue, bPercentageValue); }

FLOAT UUISlider::GetValue(UBOOL bPercentageValue) { return bPercentageValue ? GetRangePart(SliderValue) : SliderValue.GetCurrentValue(); }

// 822df828: where the marker starts in pixels. a marker without a size takes that of its image.
FLOAT UUISlider::GetMarkerPosition()
{
    if (Marker) {
        const FLOAT width = MarkerWidth.GetValue(this, EVALPOS_PixelViewport);
        const FLOAT height = MarkerHeight.GetValue(this, EVALPOS_PixelViewport);
        if (width == 0.f || height == 0.f) {
            FLOAT imageWidth, imageHeight;
            Marker->CalculateExtent(imageWidth, imageHeight);
            if (width == 0.f)
                MarkerWidth.SetValue(this, imageWidth, EVALPOS_PixelViewport);
            if (height == 0.f)
                MarkerHeight.SetValue(this, imageHeight, EVALPOS_PixelViewport);
        }
    }
    const FLOAT length = RenderBounds[UIFACE_Right] - RenderBounds[UIFACE_Left];
    const FLOAT part = GetRangePart(SliderValue);
    const FLOAT distance = (length - MarkerWidth.GetValue(this, EVALPOS_PixelViewport)) * part;
    return RenderBounds[SliderOrientation == UIORIENT_Horizontal ? UIFACE_Left : UIFACE_Bottom] + distance;
}

// 822df968: the part of the slider the mouse is at
UBOOL UUISlider::GetCursorPosition(FLOAT& part)
{
    const UUIInteraction* const controller = GetUIController();
    const UUISceneClient* const client = controller ? controller->SceneClient : nullptr;
    if (!client)
        return 0;
    const UBOOL vertical = SliderOrientation != UIORIENT_Horizontal;
    const FLOAT mouse = static_cast<FLOAT>(vertical ? client->MousePosition.Y : client->MousePosition.X);
    if (mouse < RenderBounds[vertical ? UIFACE_Top : UIFACE_Left] || mouse > RenderBounds[vertical ? UIFACE_Bottom : UIFACE_Right])
        return 0;
    const FLOAT markerWidth = MarkerWidth.GetValue(this, EVALPOS_PixelViewport);
    const FLOAT start = markerWidth * 0.5f + RenderBounds[UIFACE_Left];
    part = (static_cast<FLOAT>(client->MousePosition.X) - start) / ((RenderBounds[UIFACE_Right] - RenderBounds[UIFACE_Left]) - markerWidth);
    return 1;
}

// 822dfa88
void UUISlider::NotifyValueChanged(INT playerIndex) { CallValueChanged(this, playerIndex, UUIEvent_SliderValueChanged::StaticClass()); }

// 822deaa8
UBOOL UUISlider::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) { return UUIObject::AddDockingNode(dockingStack, face); }

// 822dfb48
void UUISlider::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, DataSource, markupText, bindingIndex); }

// 822dfbc0
FString UUISlider::GetDataStoreBinding(INT bindingIndex) const { return DataSource.MarkupString; }

// 822dfbf8
UBOOL UUISlider::RefreshSubscriberValue(INT bindingIndex) { return RefreshRange(this, DataSource, SliderValue); }

// 822dfd18
void UUISlider::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { AddBoundDataStore(DataSource, boundDataStores); }

// 822dfd38
void UUISlider::ClearBoundDataStores() { ClearBinding(this, DataSource); }

// 822dfe88
UBOOL UUISlider::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    return SaveRange(this, DataSource, SliderValue, boundDataStores);
}

// 822dff60
void UUISlider::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty == FName(TEXT("PrimaryStyle"))) {
        ResolveImageStyle(this, style, Background, PrimaryStyle);
    } else if (styleProperty == FName(TEXT("BarStyle"))) {
        ResolveImageStyle(this, style, SliderBar, BarStyle);
    } else if (styleProperty == FName(TEXT("MarkerStyle"))) {
        ResolveImageStyle(this, style, Marker, MarkerStyle);
    } else if (styleProperty == FName(TEXT("CaptionStyle"))) {
        UUIStyle_Combo* const data = Cast<UUIStyle_Combo>(style->GetStyleForState(GetCurrentState(-1)));
        if (data && CaptionRenderComponent)
            CaptionRenderComponent->SetStringStyle(data);
    }
}

// 822e0280
UBOOL UUISlider::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (IsPropertyNamed(property, TEXT("Background")))
        SetBackgroundImage(Cast<USurface>(resource));
    else if (IsPropertyNamed(property, TEXT("SliderBar")))
        SetBarImage(Cast<USurface>(resource));
    else if (IsPropertyNamed(property, TEXT("Marker")))
        SetMarkerImage(Cast<USurface>(resource));
    else
        return 0;
    return 1;
}

void UUISlider::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("DataSource")))
        RefreshSubscriberValue(-1);
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822e03e8
void UUISlider::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (CaptionRenderComponent)
        CaptionRenderComponent->SetSubscriberOwner(GetSubscriber(this));
    UUIObject::Initialize(scene, owner);
}

// 822e0448
void UUISlider::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    if (CaptionRenderComponent)
        CaptionRenderComponent->ResolveFacePosition(face);
}

// 822e04a0
void UUISlider::Render_Widget(FCanvas* canvas)
{
    const UBOOL vertical = SliderOrientation != UIORIENT_Horizontal;
    if (Background)
        Background->Render_Texture(canvas, GetImageParameters(this, BackgroundCoordinates));
    if (SliderBar) {
        FRenderParameters parameters = GetImageParameters(this, BarCoordinates);
        (vertical ? parameters.ImageExtent.X : parameters.ImageExtent.Y) = BarSize.GetValue(this, EVALPOS_PixelViewport);
        SliderBar->Render_Texture(canvas, parameters);
    }
    if (Marker) {
        const FLOAT position = GetMarkerPosition();
        const FLOAT width = MarkerWidth.GetValue(this, EVALPOS_PixelViewport);
        const FLOAT height = MarkerHeight.GetValue(this, EVALPOS_PixelViewport);
        FRenderParameters parameters = GetImageParameters(this, MarkerCoordinates);
        if (vertical) {
            parameters.DrawY = height + position;
            parameters.DrawYL = height;
            parameters.ImageExtent.X = width;
        } else {
            parameters.DrawX = position;
            parameters.DrawXL = width;
            parameters.ImageExtent.Y = height;
        }
        Marker->Render_Texture(canvas, parameters);
    }
    if (CaptionRenderComponent && bRenderCaption)
        CaptionRenderComponent->Render_String(canvas);
}

// 822e0768
UBOOL UUISlider::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (!TranslateKey(event, action))
        return UUIScreenObject::ProcessInputKey(event);

    if (action == UIKEY_Clicked) {
        if (event.EventType == IE_Pressed) {
            ActivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
            FLOAT part;
            if (GetCursorPosition(part) && SetValue(part, 1))
                NotifyValueChanged(event.PlayerIndex);
        } else if (event.EventType == IE_Released) {
            DeactivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
        } else {
            return UUIScreenObject::ProcessInputKey(event);
        }
        return 1;
    }
    const UBOOL increment = action == UIKEY_IncrementSliderValue;
    if (!increment && action != UIKEY_DecrementSliderValue)
        return UUIScreenObject::ProcessInputKey(event);
    if (event.EventType != IE_Pressed && event.EventType != IE_Repeat)
        return 1;
    const FLOAT value = SliderValue.GetCurrentValue();
    FLOAT nudge = SliderValue.NudgeValue;
    if (nudge == 0.f)
        nudge = static_cast<FLOAT>((SliderValue.MaxValue - SliderValue.MinValue) * 0.01);
    if (SetValue(increment ? value + nudge : value - nudge, 0)) {
        PlayWidgetSound(increment ? IncrementCue : DecrementCue, event.PlayerIndex);
        NotifyValueChanged(event.PlayerIndex);
    }
    return 1;
}

// 822e0a88
UBOOL UUISlider::ProcessInputAxis(const FInputEventParameters& event)
{
    FName action;
    if (!TranslateKey(event, action) || action != UIKEY_DragSlider)
        return 0;
    FLOAT part;
    if (GetCursorPosition(part) && SetValue(part, 1))
        NotifyValueChanged(event.PlayerIndex);
    return 1;
}

// 822e0b30
void UUISlider::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_Clicked);
    keyNames.AddItem(UIKEY_DragSlider);
    keyNames.AddItem(UIKEY_DecrementSliderValue);
    keyNames.AddItem(UIKEY_IncrementSliderValue);
}
