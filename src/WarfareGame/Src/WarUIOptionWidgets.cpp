// the widgets of the menus with arrows at their sides, and the ones that fade, frame or align what is in them.
#include "EngineEnums.h"
#include "EngineNames.h"
#include "UnCanvas.h"
#include "UnClient.h"
#include "CoreEnums.h"
#include "UnKeyNames.h"
#include "UnMisc.h"
#include "UnUI.h"
#include "UnUIInterfaces.h"
#include "../../Engine/Src/UnUIWidgets.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include <cmath>

namespace {

constexpr FLOAT ArrowSize = 32.f;

IUIListElementProvider* GetProvider(const FScriptInterface& provider)
{
    return provider.Object ? static_cast<IUIListElementProvider*>(provider.Interface) : nullptr;
}

// the state an arrow is drawn in
UClass* GetArrowState(UUIObject* widget, UBOOL bUsable)
{
    if (!bUsable)
        return UUIState_Disabled::StaticClass();
    return widget->HasActiveStateOfClass(UUIState_Focused::StaticClass(), 0) ? UUIState_Focused::StaticClass() : UUIState_Enabled::StaticClass();
}

void ResolveArrowStyle(UUIObject* widget, UUITexture*& image, UClass* state, const FUIStyleReference& reference)
{
    UUIStyle_Image* const data =
        state && reference.ResolvedStyle ? Cast<UUIStyle_Image>(reference.ResolvedStyle->GetStyleForStateByClass(state)) : nullptr;
    if (!image)
        image = CreateWidgetImage(widget);
    if (data)
        image->ImageStyleData.InitializeStyle(data);
}

// draws the arrows outside of the left and the right side, in the middle of the height
void RenderArrows(UUIObject* widget, FCanvas* canvas, UUITexture* left, UUITexture* right, const FTextureCoordinates& coordinates)
{
    FRenderParameters parameters = GetImageParameters(widget, coordinates);
    parameters.DrawY += (parameters.DrawYL - ArrowSize) * 0.5f;
    parameters.DrawXL = parameters.DrawYL = ArrowSize;
    if (left) {
        parameters.DrawX = widget->RenderBounds[UIFACE_Left] - ArrowSize;
        left->Render_Texture(canvas, parameters);
    }
    if (right) {
        parameters.DrawX = widget->RenderBounds[UIFACE_Right];
        right->Render_Texture(canvas, parameters);
    }
}

FLOAT GetNudge(const FUIRangeData& range)
{
    return range.NudgeValue != 0.f ? range.NudgeValue : static_cast<FLOAT>((range.MaxValue - range.MinValue) * 0.01);
}

// 82183e58
void UpdateSliderCaption(UUITextSlider* slider)
{
    if (!slider->CaptionRenderComponent)
        return;
    const FLOAT value = slider->SliderValue.GetCurrentValue();
    slider->CaptionRenderComponent->SetValue(
        slider->SliderValue.bIntRange ? Printf(TEXT("%i"), static_cast<INT>(value)) : Printf(TEXT("%.2f"), value));
    slider->CaptionRenderComponent->ReapplyFormatting();
}

void UpdateSliderArrows(UUITextSlider* slider)
{
    const FUIRangeData& range = slider->SliderValue;
    const UBOOL usable = (range.MaxValue - range.MinValue) / GetNudge(range) > 1.f;
    slider->LeftArrowState = GetArrowState(slider, usable);
    slider->ResolveStyles(0);
    slider->RightArrowState = GetArrowState(slider, usable);
    slider->ResolveStyles(0);
}

// 82184720: the text at the foot of the menu
void ShowDescription(const FString& location)
{
    UUIInteraction* const controller = GetUIController();
    if (!controller || !controller->SceneClient)
        return;
    UUIScene* const bar = controller->SceneClient->FindSceneByTag(FName(TEXT("ButtonBar")), nullptr);
    UUIObject* const label = bar ? bar->FindChild(FName(TEXT("lblDescription")), 1) : nullptr;
    if (!label)
        return;
    FString markup;
    if (location.Len() > 0)
        markup = Printf(TEXT("<Strings:WarfareGame.%s>"), *location);
    label->SetDataStoreMarkup(markup);
}

} // namespace

// 82181910
INT UUIOptionButton::GetOptionCount() const
{
    IUIListElementProvider* const provider = GetProvider(DataProvider);
    return provider ? provider->GetElementCount(FieldName) : 0;
}

// 82181968
UBOOL UUIOptionButton::GetOptionText(INT index, FString& text) const
{
    IUIListElementProvider* const provider = GetProvider(DataProvider);
    if (!provider)
        return 0;
    const FScriptInterface element = provider->GetElementCellValueProvider(FieldName, index);
    if (!element.Object || !element.Interface)
        return 0;
    FUIProviderFieldValue value = {};
    if (!static_cast<IUIListElementCellProvider*>(element.Interface)->GetCellFieldValue(FieldName, index, value, -1))
        return 0;
    text = value.StringValue;
    return 1;
}

UBOOL UUIOptionButton::HasPreviousOption() const { return bWrapOptions ? GetOptionCount() > 1 : CurrentIndex > 0; }

// 82182b10
UBOOL UUIOptionButton::HasNextOption() const { return bWrapOptions ? GetOptionCount() > 1 : CurrentIndex < GetOptionCount() - 1; }

void UUIOptionButton::UpdateLeftArrow()
{
    LeftArrowState = GetArrowState(this, HasPreviousOption());
    ResolveStyles(0);
}

void UUIOptionButton::UpdateRightArrow()
{
    RightArrowState = GetArrowState(this, HasNextOption());
    ResolveStyles(0);
}

// 82181a70: finds the list of the options, and the one that the data store has now
void UUIOptionButton::ResolveOptions()
{
    if (!OptionDataSource.ResolveMarkup(GetSubscriber(this)))
        return;
    UUIDataStore* const store = OptionDataSource.ResolvedDataStore;
    DataProvider = store->ResolveListElementProvider(OptionDataSource.DataStoreField.ToString());
    if (!GetProvider(DataProvider))
        return;
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex;
    if (!store->ParseDataStoreReference(OptionDataSource.DataStoreField.ToString(), owner, field, arrayIndex))
        return;
    FieldName = FName(*field);
    FUIProviderFieldValue value = {};
    if (!owner->GetDataStoreValue(field, value) || !value.HasValue())
        return;
    const INT count = GetOptionCount();
    for (INT i = 0; i < count; i++) {
        FString text;
        if (GetOptionText(i, text) && text == value.StringValue) {
            CurrentIndex = i;
            break;
        }
    }
}

// 82182c98
void UUIOptionButton::NotifyOptionChanged(INT previousIndex, INT playerIndex)
{
    if (!GIsGame)
        return;
    UClass* const eventClass = UUIEvent_OptionChanged::StaticClass();
    TArray<UUIEvent*> events;
    if (EventProvider && EventProvider->EventContainer)
        EventProvider->EventContainer->GetUIEvents(events, eventClass);
    for (INT i = 0; i < StateStack.Num(); i++)
        if (StateStack(i)->StateSequence)
            StateStack(i)->StateSequence->GetUIEvents(events, eventClass);
    for (INT i = 0; i < events.Num(); i++) {
        UUIEvent_OptionChanged* const event = static_cast<UUIEvent_OptionChanged*>(events(i));
        event->PreviousIndex = previousIndex;
        event->CurrentIndex = CurrentIndex;
        UUISequence* const sequence = Cast<UUISequence>(event->ParentSequence);
        UUIScreenObject* owner = sequence ? sequence->GetOwner() : nullptr;
        if (!owner)
            owner = this;
        event->ConditionalActivateUIEvent(playerIndex, owner, this, 0, nullptr);
    }
}

// 82182e18
void UUIOptionButton::SetCurrentIndex(INT index)
{
    if (index < 0 || index >= GetOptionCount())
        return;
    const INT previousIndex = CurrentIndex;
    CurrentIndex = index;
    FString text;
    if (!GetOptionText(index, text))
        return;
    SetDataStoreBinding(text, -1);
    TArray<INT> players;
    GetInputMaskPlayers(players);
    NotifyOptionChanged(previousIndex, players.Num() == 1 ? players(0) : 0);
}

// 821817f8
void UUIOptionButton::Initialize(UUIScene* scene, UUIObject* owner)
{
    UUILabelButton::Initialize(scene, owner);
    ResolveOptions();
    UpdateRightArrow();
    UpdateLeftArrow();
}

// 82181ec8
void UUIOptionButton::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_Clicked);
    keyNames.AddItem(UIKEY_MoveSelectionRight);
    keyNames.AddItem(UIKEY_MoveSelectionLeft);
}

// 82181f28
void UUIOptionButton::Render_Widget(FCanvas* canvas)
{
    UUIButton::Render_Widget(canvas);
    if (StringRenderComponent)
        StringRenderComponent->Render_String(canvas);
    canvas->PushRelativeTransform(GenerateTransformMatrix());
    RenderArrows(this, canvas, LeftArrowTexture, RightArrowTexture, Coordinates);
    canvas->Flush();
    canvas->PopTransform();
}

// 82182118
UBOOL UUIOptionButton::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (!TranslateKey(event, action))
        return UUIButton::ProcessInputKey(event);
    const UBOOL left = action == UIKEY_MoveSelectionLeft && HasPreviousOption();
    const UBOOL right = action == UIKEY_MoveSelectionRight && HasNextOption();
    if (!left && !right)
        return UUIButton::ProcessInputKey(event);

    if (event.EventType == IE_Pressed) {
        (left ? LeftArrowState : RightArrowState) = UUIState_Pressed::StaticClass();
        ResolveStyles(0);
    } else if (event.EventType == IE_Released || event.EventType == IE_Repeat) {
        if (GetProvider(DataProvider)) {
            const INT count = GetOptionCount();
            if (left) {
                if (CurrentIndex > 0)
                    SetCurrentIndex(CurrentIndex - 1);
                else if (count > 1 && bWrapOptions)
                    SetCurrentIndex(count - 1);
            } else if (CurrentIndex < count - 1) {
                SetCurrentIndex(CurrentIndex + 1);
            } else if (count > 1 && bWrapOptions) {
                SetCurrentIndex(0);
            }
        }
        PlayWidgetSound(left ? DecrementCue : IncrementCue, event.PlayerIndex);
        ActivateWidgetEvent(this, UUIEvent_OnClick::StaticClass(), event.PlayerIndex, this);
        UpdateLeftArrow();
        UpdateRightArrow();
    } else {
        return UUIButton::ProcessInputKey(event);
    }
    UUILabelButton::RefreshSubscriberValue(-1);
    return 1;
}

// 821826e0
void UUIOptionButton::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    UUILabelButton::OnStyleResolved(style, styleProperty, arrayIndex, bChanged);
    if (styleProperty == FName(TEXT("LeftArrowStyle")))
        ResolveArrowStyle(this, LeftArrowTexture, LeftArrowState, LeftArrowStyle);
    if (styleProperty == FName(TEXT("RightArrowStyle")))
        ResolveArrowStyle(this, RightArrowTexture, RightArrowState, RightArrowStyle);
}

// 821828e0
UBOOL UUIOptionButton::GainFocus(UUIObject* focusedChild, INT playerIndex)
{
    const UBOOL result = UUIScreenObject::GainFocus(focusedChild, playerIndex);
    UpdateRightArrow();
    UpdateLeftArrow();
    return result;
}

// 821829f8
UBOOL UUIOptionButton::LoseFocus(UUIObject* focusedChild, INT playerIndex)
{
    const UBOOL result = UUIScreenObject::LoseFocus(focusedChild, playerIndex);
    UpdateRightArrow();
    UpdateLeftArrow();
    return result;
}

// 82181c68
void UUIOptionButton::SetDataStoreBinding(const FString& markupText, INT bindingIndex)
{
    if (CaptionDataSource.MarkupString != markupText) {
        Modify(0);
        CaptionDataSource.MarkupString = markupText;
    }
    // also when it is the same: the text saved with the menu has not reached the string yet
    UUILabelButton::RefreshSubscriberValue(bindingIndex);
}

// 82181cd0
UBOOL UUIOptionButton::RefreshSubscriberValue(INT bindingIndex)
{
    ResolveOptions();
    FString text;
    if (GetOptionText(CurrentIndex, text))
        SetDataStoreBinding(text, -1);
    UpdateRightArrow();
    UpdateLeftArrow();
    return 1;
}

// 82181e58
void UUIOptionButton::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores)
{
    if (StringRenderComponent)
        StringRenderComponent->GetResolvedDataStores(boundDataStores);
    AddBoundDataStore(OptionDataSource, boundDataStores);
}

// 82182b78
UBOOL UUIOptionButton::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    AddBoundDataStore(OptionDataSource, boundDataStores);
    if (!OptionDataSource.ResolvedDataStore)
        return 0;
    UUIDataProvider* owner = nullptr;
    FString field;
    INT arrayIndex = -1;
    OptionDataSource.ResolvedDataStore->ParseDataStoreReference(OptionDataSource.DataStoreField.ToString(), owner, field, arrayIndex);
    FString text;
    if (!owner || !GetOptionText(CurrentIndex, text))
        return 0;
    FUIProviderScriptFieldValue value = {};
    value.StringValue = text;
    return owner->SetDataStoreValue(FieldName.ToString(), value);
}

// 82183478: goes round at both ends
UBOOL UUITextSlider::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (!TranslateKey(event, action))
        return UUISlider::ProcessInputKey(event);
    const UBOOL increment = action == UIKEY_IncrementSliderValue;
    if (!increment && action != UIKEY_DecrementSliderValue)
        return UUISlider::ProcessInputKey(event);
    if (event.EventType != IE_Pressed && event.EventType != IE_Repeat)
        return 1;
    const FLOAT previous = SliderValue.GetCurrentValue();
    FLOAT value = increment ? previous + GetNudge(SliderValue) : previous - GetNudge(SliderValue);
    if (increment && value > SliderValue.MaxValue)
        value = SliderValue.MinValue;
    else if (!increment && value < SliderValue.MinValue)
        value = SliderValue.MaxValue;
    SliderValue.SetCurrentValue(value);
    if (std::fabs(previous - SliderValue.GetCurrentValue()) > 0.0001) {
        PlayWidgetSound(increment ? IncrementCue : DecrementCue, event.PlayerIndex);
        NotifyValueChanged(event.PlayerIndex);
    }
    return 1;
}

// 821836e8
void UUITextSlider::Render_Widget(FCanvas* canvas)
{
    canvas->PushRelativeTransform(GenerateTransformMatrix());
    CaptionRenderComponent->Render_String(canvas);
    RenderArrows(this, canvas, LeftArrowTexture, RightArrowTexture, {});
    canvas->Flush();
    canvas->PopTransform();
}

// 82183878
void UUITextSlider::NotifyValueChanged(INT playerIndex)
{
    UUISlider::NotifyValueChanged(-1);
    if (!bInitialized)
        return;
    UpdateSliderCaption(this);
    UpdateSliderArrows(this);
}

// 82183a08
UBOOL UUITextSlider::RefreshSubscriberValue(INT bindingIndex)
{
    const UBOOL result = UUISlider::RefreshSubscriberValue(bindingIndex);
    if (bInitialized) {
        UpdateSliderCaption(this);
        UpdateSliderArrows(this);
    }
    return result;
}

// 82183ba0
void UUITextSlider::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty == FName(TEXT("PrimaryStyle"))) {
        UUIStyle_Combo* const data = GetWidgetStyleData<UUIStyle_Combo>(this, PrimaryStyle.ResolvedStyle);
        if (data && CaptionRenderComponent)
            CaptionRenderComponent->SetStringStyle(data);
    } else if (styleProperty == FName(TEXT("LeftArrowStyle"))) {
        ResolveArrowStyle(this, LeftArrowTexture, LeftArrowState, LeftArrowStyle);
    } else if (styleProperty == FName(TEXT("RightArrowStyle"))) {
        ResolveArrowStyle(this, RightArrowTexture, RightArrowState, RightArrowStyle);
    }
}

// 82182f20: the old image goes out as the new one comes in
void UUIFadeImage::Render_Widget(FCanvas* canvas)
{
    if (!Image)
        return;
    const FRenderParameters parameters = GetImageParameters(this, Coordinates);
    const FLOAT alpha = canvas->AlphaModulate;
    if (OldImage && OldImage->ImageTexture) {
        const FLOAT t = (GWorld->GetWorldInfo()->RealTimeSeconds - StartFadeTime) / FadeTime;
        FLOAT fade = 1.f;
        if (t < 1.f) {
            fade = t * t * (3.f - 2.f * t);
            canvas->AlphaModulate = (1.f - fade) * alpha;
            OldImage->Render_Texture(canvas, parameters);
        } else {
            OldImage->ImageTexture = nullptr;
        }
        canvas->AlphaModulate = fade * alpha;
    }
    Image->Render_Texture(canvas, parameters);
    canvas->AlphaModulate = alpha;
}

// 82183118: the first image is there at once
void UUIFadeImage::SetDataStoreBinding(const FString& markupText, INT bindingIndex)
{
    if (ImageDataSource.MarkupString != markupText) {
        Modify(0);
        ImageDataSource.MarkupString = markupText;
        StartFadeTime = bDataStoreSet ? GWorld->GetWorldInfo()->RealTimeSeconds : 0.f;
        bDataStoreSet = 1;
    }
    RefreshSubscriberValue(bindingIndex);
}

// 821831c8
UBOOL UUIFadeImage::RefreshSubscriberValue(INT bindingIndex)
{
    if (!ImageDataSource.ResolveMarkup(GetSubscriber(this)))
        return 0;
    FUIProviderFieldValue value = {};
    if (!ImageDataSource.GetBindingValue(value) || !value.ImageValue)
        return 0;
    if (Image)
        SetWidgetImage(this, OldImage, Image->ImageTexture, PrimaryStyle);
    SetWidgetImage(this, Image, value.ImageValue, PrimaryStyle);
    return 1;
}

// 82183fa0: makes the container as wide as its widest widget, and all of them as wide as that
void UUIHackyAutosizeContainer::Render_Widget(FCanvas* canvas)
{
    if (Justification != UIALIGN_Left && Justification != UIALIGN_Right)
        Justification = UIALIGN_Right;
    UUIObject* widest = nullptr;
    FLOAT width = 0.f;
    for (INT i = 0; i < Children.Num(); i++) {
        const FLOAT childWidth = Children(i)->RenderBounds[UIFACE_Right] - Children(i)->RenderBounds[UIFACE_Left];
        if (!widest || childWidth > width) {
            widest = Children(i);
            width = childWidth;
        }
    }
    if (width < MinimumWidth)
        width = MinimumWidth;
    if (!widest)
        return;

    FLOAT left;
    FLOAT right;
    if (Justification == UIALIGN_Left) {
        left = widest->RenderBounds[UIFACE_Left];
        right = left + width;
        SetPosition(right, UIFACE_Right, EVALPOS_PixelViewport, 0);
    } else {
        right = widest->RenderBounds[UIFACE_Right];
        left = right - width;
        const BYTE type = Position.ScaleType[UIFACE_Right];
        const UBOOL fromOwner = type == EVALPOS_PixelOwner || type == EVALPOS_PercentageOwner;
        const UBOOL fromScene = type == EVALPOS_PixelScene || type == EVALPOS_PercentageScene;
        FLOAT base = 0.f;
        FLOAT scale = 1.f;
        UUIScreenObject* container = fromOwner ? GetParent() : nullptr;
        if (!container && (fromOwner || fromScene))
            container = GetScene();
        if (container) {
            base = GetPosition(UIFACE_Left, EVALPOS_PixelViewport, 1);
            if (type != EVALPOS_PixelOwner && type != EVALPOS_PixelScene)
                scale = GetFaceExtent(container->Position, container, 0, EVALPOS_PixelViewport);
        } else if (fromOwner || fromScene || type == EVALPOS_PercentageViewport) {
            FVector2D size;
            scale = GetViewportSize(size) ? size.X : 800.f;
        }
        FVector2D origin;
        if (!GetViewportOrigin(origin))
            origin.X = origin.Y = 0.f;
        const FLOAT position = Position.Value[UIFACE_Right] * scale + (origin.X + base);
        SetPosition(left, UIFACE_Left, EVALPOS_PixelViewport, 0);
        SetPosition(position, UIFACE_Right, EVALPOS_PixelViewport, 0);
    }
    for (INT i = 0; i < Children.Num(); i++) {
        Children(i)->RenderBounds[UIFACE_Right] = right;
        Children(i)->RenderBounds[UIFACE_Left] = left;
    }
}

// 82183f50
UBOOL UUIWarLabelButton::GainFocus(UUIObject* focusedChild, INT playerIndex)
{
    const UBOOL result = UUIScreenObject::GainFocus(focusedChild, playerIndex);
    if (result)
        ShowDescription(DescriptionLocation);
    return result;
}

// 82184860
void UUIAction_SetDescription::Activated() { ShowDescription(DescriptionLocation); }

// 8218efe8
void UUIWarSafeRegionPanel::Render_Widget(FCanvas* canvas)
{
    if (!bShowBounds)
        return;
    const FLinearColor white = {1.f, 1.f, 1.f, 1.f};
    const FLOAT x = RenderBounds[UIFACE_Left];
    const FLOAT y = RenderBounds[UIFACE_Top];
    const FLOAT width = RenderBounds[UIFACE_Right] - x;
    const FLOAT height = RenderBounds[UIFACE_Bottom] - y;
    DrawTile(canvas, x, y, width, 1.f, 0.f, 0.f, 1.f, 1.f, white, nullptr, 1);
    DrawTile(canvas, x, y, 1.f, height, 0.f, 0.f, 1.f, 1.f, white, nullptr, 1);
    DrawTile(canvas, x, y + height, width, 1.f, 0.f, 0.f, 1.f, 1.f, white, nullptr, 1);
    DrawTile(canvas, x + width, y, 1.f, height, 0.f, 0.f, 1.f, 1.f, white, nullptr, 1);
}

// 8218f170: a wide screen can keep a region of 960 by 720 in its middle, sized with the screen's height
void UUIWarSafeRegionPanel::AlignPanel()
{
    FVector2D viewport;
    if (!OwnerScene->GetViewportSize(viewport))
        return;
    const UBOOL full = bUseFullRegionIn4x3 && (bForce4x3AspectRatio || viewport.X * 3.f == viewport.Y * 4.f);
    const FLOAT size = RegionPercentages(full ? 0 : RegionType);
    if (bForce4x3AspectRatio) {
        const FLOAT height = viewport.Y;
        const FLOAT width = height * 4.f / 3.f;
        const FLOAT x = static_cast<FLOAT>((viewport.X - width) * 0.5 + (1.0 - size) * 0.5 * width);
        const FLOAT y = static_cast<FLOAT>((1.0 - size) * 0.5 * height);
        SetPosition(x, y, size * width + x, size * height + y, EVALPOS_PixelViewport, 0, 0);
    } else {
        const FLOAT border = static_cast<FLOAT>((1.0 - size) * 0.5);
        SetPosition(border, border, size, size, EVALPOS_PercentageOwner, 0, 0);
    }
}

// 8218ee40
void UUIWarfareBorder::Render_Widget(FCanvas* canvas)
{
    for (INT i = 0; i < 4; i++) {
        if (CornerImage)
            CornerImage->Render_Texture(canvas, RenderParamCache[i]);
        if (TileImages[i])
            TileImages[i]->Render_Texture(canvas, RenderParamCache[4 + i]);
    }
}

// 8218eed0
void UUIWarfareBorder::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    UUIStyle_Image* const data = GetWidgetStyleData<UUIStyle_Image>(this, PrimaryStyle.ResolvedStyle);
    if (!data)
        return;
    if (CornerImage)
        CornerImage->ImageStyleData.InitializeStyle(data);
    for (INT i = 0; i < 4; i++)
        if (TileImages[i])
            TileImages[i]->ImageStyleData.InitializeStyle(data);
}

// 8218ea78: places the corners, cut off where the box is too small, and the sides between them
void UUIWarfareBorder::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    const FLOAT left = RenderBounds[UIFACE_Left];
    const FLOAT top = RenderBounds[UIFACE_Top];
    const FLOAT right = RenderBounds[UIFACE_Right];
    const FLOAT bottom = RenderBounds[UIFACE_Bottom];
    const FLOAT width = right - left;
    const FLOAT height = bottom - top;

    FTextureCoordinates corners[4] = {CornerCoords[0], CornerCoords[1], CornerCoords[2], CornerCoords[3]};
    // keeps the start of a corner, or its end
    const auto keepStart = [](FLOAT& size, FLOAT room) {
        if (room < size)
            size = room;
    };
    const auto keepEnd = [](FLOAT& start, FLOAT& size, FLOAT room) {
        if (room < size) {
            start += size - room;
            size = room;
        }
    };
    const auto place = [this](INT index, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, const FTextureCoordinates& coordinates) {
        FRenderParameters& parameters = RenderParamCache[index];
        parameters = GetImageParameters(this, coordinates);
        parameters.DrawX = x;
        parameters.DrawY = y;
        parameters.DrawXL = sizeX;
        parameters.DrawYL = sizeY;
    };

    keepStart(corners[0].UL, width);
    keepStart(corners[0].VL, height);
    keepEnd(corners[1].U, corners[1].UL, width - corners[0].UL);
    keepStart(corners[1].VL, height);
    const FLOAT rightRoom = height - corners[1].VL;
    keepStart(corners[2].UL, width);
    // the room at the right is taken for the left corner too
    if (height - corners[0].VL < corners[2].VL) {
        const FLOAT cut = corners[2].VL - rightRoom;
        corners[2].V += cut;
        corners[2].VL -= cut;
    }
    keepEnd(corners[3].U, corners[3].UL, width - corners[2].UL);
    keepEnd(corners[3].V, corners[3].VL, rightRoom);
    place(0, left, top, corners[0].UL, corners[0].VL, corners[0]);
    place(1, right - corners[1].UL, top, corners[1].UL, corners[1].VL, corners[1]);
    place(2, left, bottom - corners[2].VL, corners[2].UL, corners[2].VL, corners[2]);
    place(3, right - corners[3].UL, bottom - corners[3].VL, corners[3].UL, corners[3].VL, corners[3]);

    const FLOAT topSize = width - corners[0].UL - corners[1].UL;
    const FLOAT bottomSize = width - corners[2].UL - corners[3].UL;
    const FLOAT leftSize = height - corners[0].VL - corners[2].VL;
    const FLOAT rightSize = rightRoom - corners[3].VL;
    FTextureCoordinates tile = TileCoords[0];
    keepStart(tile.UL, topSize);
    place(4, left + corners[0].UL, top, topSize, tile.VL, tile);
    tile = TileCoords[1];
    keepStart(tile.UL, bottomSize);
    // starts after the width of the right corner, which is that of the left one
    place(5, left + corners[3].UL, bottom - tile.VL, bottomSize, tile.VL, tile);
    tile = TileCoords[2];
    keepStart(tile.VL, leftSize);
    place(6, left, top + corners[0].VL, tile.UL, leftSize, tile);
    tile = TileCoords[3];
    place(7, right - tile.UL, top + corners[1].VL, tile.UL, rightSize, tile);
}
