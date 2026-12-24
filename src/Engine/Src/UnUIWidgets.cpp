// the simple widgets: label, image, button, label button, checkbox, panel and container, and the image a component draws.
#include "CoreEnums.h"
#include "UnKeyNames.h"
#include "UnUIWidgets.h"

UBOOL IsPropertyNamed(const UProperty* property, const TCHAR* name) { return property && property->GetFName() == FName(name); }

UBOOL IsMemberChange(const FEditPropertyChain& chain, const TCHAR* member) { return chain.Size > 0 && IsPropertyNamed(chain.Head->Property, member); }

UBOOL HasAutoSizing(const UUIComp_DrawString* text)
{
    return text->AutoSizeParameters[UIORIENT_Horizontal].bAutoSizeEnabled || text->AutoSizeParameters[UIORIENT_Vertical].bAutoSizeEnabled;
}

void PlayWidgetSound(FName soundCueName, INT playerIndex)
{
    if (UUIInteraction* controller = GetUIController())
        controller->PlayUISound(soundCueName, playerIndex);
}

void ActivateWidgetEvent(UUIScreenObject* widget, UClass* eventClass, INT playerIndex, UObject* activator)
{
    widget->ActivateEventByClass(playerIndex, eventClass, activator, 0, TArray<INT>(), nullptr);
}

// the surface goes to the member of that class with that name
template <class T>
static UBOOL IsMemberOf(const UProperty* property, const TCHAR* name)
{
    return property->Outer == T::StaticClass() && IsPropertyNamed(property, name);
}

static void SetWidgetImage(UUIObject* widget, UUITexture*& image, USurface* surface, UUIStyle_Image* style)
{
    if (!image) {
        image = CreateWidgetImage(widget);
        if (style)
            image->ImageStyleData.InitializeStyle(style);
    }
    image->ImageTexture = surface;
}

static void RenderWidgetImage(const UUIObject* widget, FCanvas* canvas, UUITexture* image, const FTextureCoordinates& coordinates)
{
    if (image)
        image->Render_Texture(canvas, GetImageParameters(widget, coordinates));
}

// 822fc1b8
void UUIComp_DrawImage::SetImage(USurface* newImage)
{
    if (!ImageRef)
        ImageRef = CreateWidgetImage(this);
    ImageRef->ImageTexture = newImage;
}

// 822fc248: without a style of its own the image has the primary style of the widget it is in
UBOOL UUIComp_DrawImage::NotifyResolveStyle(UUISkin* activeSkin, UBOOL bClearExisting, UUIState* state, FName styleProperty)
{
    if (styleProperty != NAME_None && styleProperty != FName(TEXT("ImageStyle")))
        return 0;
    if (!ImageRef)
        SetImage(nullptr);
    if (!ImageRef)
        return 0;
    UUIObject* const widget = static_cast<UUIObject*>(Outer);
    if (!state)
        state = widget->GetCurrentState(-1);

    FUIStyleReference* style = &ImageStyle;
    const FSTYLE_ID& id = ImageStyle.AssignedStyleID;
    if (!id.A && !id.B && !id.C && !id.D && ImageStyle.GetStyleTag(activeSkin) == NAME_None)
        style = &widget->PrimaryStyle;
    else if (bClearExisting == 1 && !(widget->PrivateFlags & PRIVATE_ManagedStyle))
        ImageStyle.ResolvedStyle = nullptr;
    if (activeSkin && (!style->ResolvedStyle || style->ResolvedStyle->Outer != activeSkin))
        style->ResolveStyle(activeSkin);

    UUIStyle_Data* const data = style->ResolvedStyle->GetStyleForState(state);
    UUIStyle_Image* image = Cast<UUIStyle_Image>(data);
    if (!image)
        if (const UUIStyle_Combo* combo = Cast<UUIStyle_Combo>(data))
            image = Cast<UUIStyle_Image>(combo->ImageStyle.GetStyleData());
    if (image)
        ImageRef->ImageStyleData.InitializeStyle(image);
    return 1;
}

// 822fc448
void UUIComp_DrawImage::RenderComponent(FCanvas* canvas, FRenderParameters parameters)
{
    if (!ImageRef || !canvas)
        return;
    parameters.DrawCoords = ImageCoordinates;
    ImageRef->Render_Texture(canvas, parameters);
}

// 822fc4d0
UBOOL UUIComp_DrawImage::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (!IsMemberOf<UUIComp_DrawImage>(property, TEXT("ImageRef")))
        return 0;
    SetImage(Cast<USurface>(resource));
    return 1;
}

// 822d47b8
void UUILabel::Initialize(UUIScene* scene, UUIObject* owner)
{
    StringRenderComponent->SetSubscriberOwner(GetSubscriber(this));
    if (LabelBackground) {
        INT i = 0;
        while (i < StyleSubscribers.Num() && StyleSubscribers(i).Object != LabelBackground)
            i++;
        if (i == StyleSubscribers.Num())
            StyleSubscribers.AddItem({LabelBackground, static_cast<IUIStyleResolver*>(LabelBackground)});
    }
    Super::Initialize(scene, owner);
}

// 822d4858
UBOOL UUILabel::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face) { return StringRenderComponent->AddDockingNode(dockingStack, face); }

// 822d4860
void UUILabel::SetValue(const FString& newText)
{
    if (StringRenderComponent->GetValue(0) != newText)
        StringRenderComponent->SetValue(newText);
}

// 822d48f8
void UUILabel::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    StringRenderComponent->ResolveFacePosition(face);
}

// 822d4948
void UUILabel::Render_Widget(FCanvas* canvas)
{
    if (LabelBackground)
        LabelBackground->RenderComponent(canvas, GetImageParameters(this, FTextureCoordinates()));
    StringRenderComponent->Render_String(canvas);
}

// 822d4a38
void UUILabel::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    UUIStyle_Combo* const data = GetWidgetStyleData<UUIStyle_Combo>(this, PrimaryStyle.ResolvedStyle);
    if (data && StringRenderComponent)
        StringRenderComponent->SetStringStyle(data);
}

// 822d4b28
void UUILabel::RefreshFormatting()
{
    if (StringRenderComponent)
        StringRenderComponent->ReapplyFormatting();
}

// 822d8648
void UUILabel::RefreshPosition()
{
    UUIScreenObject::RefreshPosition();
    RefreshFormatting();
}

static void SetComponentAlignment(UUIComp_DrawString* text, BYTE horizontal, BYTE vertical)
{
    if (horizontal != UIALIGN_MAX)
        text->TextAlignmentHorizontal = horizontal;
    if (vertical != UIALIGN_MAX)
        text->TextAlignmentVertical = vertical;
}

// 822d4b50
void UUILabel::SetTextAlignment(BYTE horizontal, BYTE vertical) { SetComponentAlignment(StringRenderComponent, horizontal, vertical); }

// 822d4b80
void UUILabel::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, DataSource, markupText, bindingIndex); }

// 822d4bf8
FString UUILabel::GetDataStoreBinding(INT bindingIndex) const { return DataSource.MarkupString; }

// 822d4c30
UBOOL UUILabel::RefreshSubscriberValue(INT bindingIndex)
{
    if (StringRenderComponent) {
        StringRenderComponent->SetValue(DataSource.MarkupString);
        StringRenderComponent->ReapplyFormatting();
    }
    return 1;
}

// 822d4c98
void UUILabel::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores)
{
    if (StringRenderComponent)
        StringRenderComponent->GetResolvedDataStores(boundDataStores);
}

// 822d4cc0
void UUILabel::ClearBoundDataStores() { DetachFromBoundDataStores(this); }

// 822d4dd8
void UUILabel::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("DataSource"))) {
        if (RefreshSubscriberValue(-1)
            && (HasAutoSizing(StringRenderComponent) || (StringRenderComponent->WrapMode != CLIP_Normal && StringRenderComponent->WrapMode != CLIP_None)))
            RefreshPosition();
    } else if (chain.Size > 0 && IsPropertyNamed(chain.Tail->Property, TEXT("LabelBackground"))) {
        if (LabelBackground) {
            const FScriptInterface background = {LabelBackground, static_cast<IUIStyleResolver*>(LabelBackground)};
            for (INT i = 0; i < StyleSubscribers.Num(); i++)
                if (StyleSubscribers(i).Object == background.Object && StyleSubscribers(i).Interface == background.Interface)
                    return UUIScreenObject::PostEditChangeChain(chain);
            StyleSubscribers.AddItem(background);
        } else {
            for (INT i = StyleSubscribers.Num() - 1; i >= 0; i--)
                if (StyleSubscribers(i).Object && StyleSubscribers(i).Object->IsA(UUIComp_DrawImage::StaticClass()))
                    StyleSubscribers.Remove(i);
        }
    }
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822d54b8
void UUIImage::SetImage(USurface* newImage) { ::SetWidgetImage(this, Image, newImage, PrimaryStyle); }

// 822d5070
UBOOL UUIImage::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (!IsMemberOf<UUIImage>(property, TEXT("Image")))
        return 0;
    SetImage(Cast<USurface>(resource));
    return 1;
}

// 822d5150
void UUIImage::Render_Widget(FCanvas* canvas) { RenderWidgetImage(this, canvas, Image, Coordinates); }

// 822d5228
void UUIImage::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    UUIStyle_Image* const data = GetWidgetStyleData<UUIStyle_Image>(this, PrimaryStyle.ResolvedStyle);
    if (!data)
        return;
    if (!Image)
        SetImage(nullptr);
    Image->ImageStyleData.InitializeStyle(data);
}

// 822d5340
void UUIImage::RefreshPosition() { UUIScreenObject::RefreshPosition(); }

// 822d55b0
void UUIImage::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, ImageDataSource, markupText, bindingIndex); }

// 822d6f90
FString UUIImage::GetDataStoreBinding(INT bindingIndex) const { return ImageDataSource.MarkupString; }

// 822d5620
UBOOL UUIImage::RefreshSubscriberValue(INT bindingIndex)
{
    if (!ImageDataSource.ResolveMarkup(GetSubscriber(this)))
        return 0;
    FUIProviderFieldValue value = {};
    if (!ImageDataSource.GetBindingValue(value) || !value.ImageValue)
        return 0;
    SetImage(value.ImageValue);
    return 1;
}

// 822d7178
void UUIImage::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { AddBoundDataStore(ImageDataSource, boundDataStores); }

// 822d56d8
void UUIImage::ClearBoundDataStores() { ClearBinding(this, ImageDataSource); }

// 822d5828
UBOOL UUIImage::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    FUIProviderScriptFieldValue value = {};
    value.ImageValue = Image->ImageTexture;
    GetBoundDataStores(boundDataStores);
    return ImageDataSource.SetBindingValue(value);
}

// 822d58b0: an image picked by hand replaces the data store
void UUIImage::PostEditChange(UProperty* property)
{
    if (IsPropertyNamed(property, TEXT("Image")) && Image) {
        SetDataStoreBinding(FString(TEXT("")), -1);
        SetImage(Image->ImageTexture);
    }
    UUIObject::PostEditChange(property);
}

// 822d59d0
void UUIImage::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("ImageDataSource")))
        RefreshSubscriberValue(-1);
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822d5e80
void UUIButton::SetImage(USurface* newImage) { ::SetWidgetImage(this, ButtonBackground, newImage, GetBackgroundStyle()); }

// 822d60b0
UUIStyle_Image* UUIButton::GetBackgroundStyle() { return GetWidgetStyleData<UUIStyle_Image>(this, PrimaryStyle.ResolvedStyle); }

// 822d5ac0
UBOOL UUIButton::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (!IsMemberOf<UUIButton>(property, TEXT("ButtonBackground")))
        return 0;
    SetImage(Cast<USurface>(resource));
    return 1;
}

// 822db570
void UUIButton::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_Clicked);
}

// 822d5ba0
void UUIButton::Render_Widget(FCanvas* canvas) { RenderWidgetImage(this, canvas, ButtonBackground, Coordinates); }

// 822d5c78
void UUIButton::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    if (!ButtonBackground)
        SetImage(nullptr);
    if (ButtonBackground)
        if (UUIStyle_Image* data = GetBackgroundStyle())
            ButtonBackground->ImageStyleData.InitializeStyle(data);
}

// 822d5d40
UBOOL UUIButton::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action) && action == UIKEY_Clicked) {
        if (event.EventType == IE_Pressed) {
            ActivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
            return 1;
        }
        if (event.EventType == IE_Released) {
            PlayWidgetSound(ClickedCue, event.PlayerIndex);
            ActivateWidgetEvent(this, UUIEvent_OnClick::StaticClass(), event.PlayerIndex, this);
            DeactivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
            return 1;
        }
    }
    return UUIScreenObject::ProcessInputKey(event);
}

// 822d7490
UBOOL UUIToggleButton::ProcessInputKey(const FInputEventParameters& event) { return UUIButton::ProcessInputKey(event); }

// 822d6138
void UUILabelButton::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("CaptionDataSource")) && RefreshSubscriberValue(-1)
        && (HasAutoSizing(StringRenderComponent) || StringRenderComponent->WrapMode != CLIP_Normal))
        RefreshPosition();
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822ded08
void UUILabelButton::PostEditChange(UProperty* property) { UUIObject::PostEditChange(property); }

// 822d6270
void UUILabelButton::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (StringRenderComponent)
        StringRenderComponent->SetSubscriberOwner(GetSubscriber(this));
    UUIObject::Initialize(scene, owner);
}

// 822d62d0
UBOOL UUILabelButton::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face)
{
    return StringRenderComponent ? StringRenderComponent->AddDockingNode(dockingStack, face) : UUIObject::AddDockingNode(dockingStack, face);
}

// 822d62e8
void UUILabelButton::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    if (StringRenderComponent)
        StringRenderComponent->ResolveFacePosition(face);
}

// 822d6340
void UUILabelButton::Render_Widget(FCanvas* canvas)
{
    UUIButton::Render_Widget(canvas);
    if (StringRenderComponent)
        StringRenderComponent->Render_String(canvas);
}

// 822d6390
void UUILabelButton::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    UUIButton::OnStyleResolved(style, styleProperty, arrayIndex, bChanged);
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    UUIStyle_Combo* const data = Cast<UUIStyle_Combo>(style->GetStyleForState(GetCurrentState(-1)));
    if (data && StringRenderComponent)
        StringRenderComponent->SetStringStyle(data);
}

// 822d6478
void UUILabelButton::RefreshFormatting()
{
    if (StringRenderComponent)
        StringRenderComponent->ReapplyFormatting();
}

void UUILabelButton::RefreshPosition()
{
    UUIScreenObject::RefreshPosition();
    RefreshFormatting();
}

// 822d8ad8: the button's style holds an image and a text style
UUIStyle_Image* UUILabelButton::GetBackgroundStyle()
{
    const UUIStyle_Combo* const data = GetWidgetStyleData<UUIStyle_Combo>(this, PrimaryStyle.ResolvedStyle);
    return data ? Cast<UUIStyle_Image>(data->ImageStyle.GetStyleData()) : nullptr;
}

// 822d64a0
UUIStyle_Text* UUILabelButton::GetCaptionStyle()
{
    const UUIStyle_Combo* const data = GetWidgetStyleData<UUIStyle_Combo>(this, PrimaryStyle.ResolvedStyle);
    return data ? Cast<UUIStyle_Text>(data->TextStyle.GetStyleData()) : nullptr;
}

// 822d6858
void UUILabelButton::SetTextAlignment(BYTE horizontal, BYTE vertical) { SetComponentAlignment(StringRenderComponent, horizontal, vertical); }

// 822d6560
void UUILabelButton::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, CaptionDataSource, markupText, bindingIndex); }

FString UUILabelButton::GetDataStoreBinding(INT bindingIndex) const { return CaptionDataSource.MarkupString; }

// 822d65d0
UBOOL UUILabelButton::RefreshSubscriberValue(INT bindingIndex)
{
    if (StringRenderComponent) {
        StringRenderComponent->SetValue(CaptionDataSource.MarkupString);
        StringRenderComponent->ReapplyFormatting();
    }
    return 1;
}

// 822d6638
void UUILabelButton::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores)
{
    if (StringRenderComponent)
        StringRenderComponent->GetResolvedDataStores(boundDataStores);
}

// 822d6660
void UUILabelButton::ClearBoundDataStores() { DetachFromBoundDataStores(this); }

// 822d6778
UBOOL UUILabelButton::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    FUIProviderScriptFieldValue value = {};
    if (StringRenderComponent) {
        value.StringValue = StringRenderComponent->GetValue(1);
        GetBoundDataStores(boundDataStores);
    }
    AddBoundDataStore(CaptionDataSource, boundDataStores);
    return CaptionDataSource.SetBindingValue(value);
}

// 822d6888
UBOOL UUICheckbox::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (UUIButton::SetResourceProperty(property, resource))
        return 1;
    if (!IsMemberOf<UUICheckbox>(property, TEXT("CheckedImage")))
        return 0;
    SetCheckImage(Cast<USurface>(resource));
    return 1;
}

// 822d6970
void UUICheckbox::Render_Widget(FCanvas* canvas)
{
    UUIButton::Render_Widget(canvas);
    if (bIsChecked)
        RenderWidgetImage(this, canvas, CheckedImage, CheckCoordinates);
}

// 822d6a78
void UUICheckbox::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    UUIButton::OnStyleResolved(style, styleProperty, arrayIndex, bChanged);
    if (styleProperty != FName(TEXT("CheckStyle")))
        return;
    if (!CheckedImage)
        SetCheckImage(nullptr);
    if (UUIStyle_Image* data = GetWidgetStyleData<UUIStyle_Image>(this, CheckStyle.ResolvedStyle))
        CheckedImage->ImageStyleData.InitializeStyle(data);
}

// 822d6b88
UBOOL UUICheckbox::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action) && action == UIKEY_Clicked) {
        if (event.EventType == IE_Pressed) {
            ActivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
            return 1;
        }
        if (event.EventType == IE_Released) {
            ActivateWidgetEvent(this, UUIEvent_OnClick::StaticClass(), event.PlayerIndex, this);
            SetValue(!bIsChecked, event.PlayerIndex);
            DeactivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
            return 1;
        }
    }
    return UUIButton::ProcessInputKey(event);
}

// 822d6ca8
void UUICheckbox::SetCheckImage(USurface* newImage) { ::SetWidgetImage(this, CheckedImage, newImage, GetBackgroundStyle()); }

// 822d6ed8
void UUICheckbox::SetValue(UBOOL bShouldBeChecked, INT playerIndex)
{
    if (bIsChecked == static_cast<DWORD>(bShouldBeChecked))
        return;
    bIsChecked = bShouldBeChecked;
    TArray<INT> indices;
    indices.AddItem(bShouldBeChecked & 1);
    if (playerIndex == -1)
        playerIndex = GetBestPlayerIndex();
    ActivateEventByClass(playerIndex, UUIEvent_CheckValueChanged::StaticClass(), this, 0, indices, nullptr);
}

void UUICheckbox::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, ValueDataSource, markupText, bindingIndex); }

FString UUICheckbox::GetDataStoreBinding(INT bindingIndex) const { return ValueDataSource.MarkupString; }

// 822d6fc8
UBOOL UUICheckbox::RefreshSubscriberValue(INT bindingIndex)
{
    if (!ValueDataSource.ResolveMarkup(GetSubscriber(this)))
        return 0;
    FUIProviderFieldValue value = {};
    if (!ValueDataSource.GetBindingValue(value) || value.StringValue.Len() <= 0)
        return 0;
    const auto is = [&](const TCHAR* text) { return !appStricmp(*value.StringValue, text); };
    if (is(TEXT("1")) || is(TEXT("True")) || is(GTrueText))
        SetValue(1, -1);
    else if (is(TEXT("0")) || is(TEXT("False")) || is(GFalseText))
        SetValue(0, -1);
    else
        return 0;
    return 1;
}

void UUICheckbox::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { AddBoundDataStore(ValueDataSource, boundDataStores); }

// 822d7198
void UUICheckbox::ClearBoundDataStores() { ClearBinding(this, ValueDataSource); }

// 822d72e8
UBOOL UUICheckbox::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    FUIProviderScriptFieldValue value = {};
    value.StringValue = bIsChecked ? GTrueText : GFalseText;
    GetBoundDataStores(boundDataStores);
    return ValueDataSource.SetBindingValue(value);
}

// 822d73a0
void UUICheckbox::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("ValueDataSource")))
        RefreshSubscriberValue(-1);
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822d9500
void UUIContainer::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    if (!AutoAlignment)
        return;
    UUIObject* const owner = static_cast<UUIObject*>(AutoAlignment->Outer);
    if (AutoAlignment->HorzAlignment != UIALIGN_Default && face == UIFACE_Right)
        AutoAlignment->AlignHorizontally(owner, AutoAlignment->HorzAlignment);
    if (AutoAlignment->VertAlignment != UIALIGN_Default && face == UIFACE_Bottom)
        AutoAlignment->AlignVertically(owner, AutoAlignment->VertAlignment);
}

// 822d9cf8
void UUIContainer::PostEditChangeChain(FEditPropertyChain& chain) { UUIScreenObject::PostEditChangeChain(chain); }

// 822d9590
UBOOL UUIPanel::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (!IsMemberOf<UUIPanel>(property, TEXT("PanelBackground")))
        return 0;
    SetBackgroundImage(Cast<USurface>(resource));
    return 1;
}

// 822d9670
void UUIPanel::Render_Widget(FCanvas* canvas) { RenderWidgetImage(this, canvas, PanelBackground, Coordinates); }

// 822d9748
void UUIPanel::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    if (!PanelBackground)
        SetBackgroundImage(nullptr);
    if (UUIStyle_Image* data = GetBackgroundStyle())
        PanelBackground->ImageStyleData.InitializeStyle(data);
}

// 822d9800
void UUIPanel::SetBackgroundImage(USurface* newImage) { ::SetWidgetImage(this, PanelBackground, newImage, GetBackgroundStyle()); }

UUIStyle_Image* UUIPanel::GetBackgroundStyle() { return GetWidgetStyleData<UUIStyle_Image>(this, PrimaryStyle.ResolvedStyle); }

// 822d9a30
void UUISafeRegionPanel::ResolveFacePosition(BYTE face)
{
    if (!NumResolvedFaces())
        AlignPanel();
    UUIContainer::ResolveFacePosition(face);
}

// 822d9aa0: as large as the region, in the middle of the owner
void UUISafeRegionPanel::AlignPanel()
{
    const FLOAT size = RegionPercentages(RegionType);
    const FLOAT border = static_cast<FLOAT>((1.0 - size) * 0.5);
    SetPosition(border, border, size, size, EVALPOS_PercentageOwner, 0, 0);
}

// 822d9af0
void UUISafeRegionPanel::PostEditChange(UProperty* property)
{
    AlignPanel();
    UUIObject::PostEditChange(property);
}

// 82389940
UBOOL FUIDataStoreBinding::GetBindingValue(FUIProviderFieldValue& value) const
{
    return ResolvedDataStore && DataStoreField != NAME_None && ResolvedDataStore->GetDataStoreValue(DataStoreField.ToString(), value);
}

// 823899d8
UBOOL FUIDataStoreBinding::SetBindingValue(const FUIProviderScriptFieldValue& value)
{
    return ResolvedDataStore && DataStoreField != NAME_None && ResolvedDataStore->SetDataStoreValue(DataStoreField.ToString(), value);
}
