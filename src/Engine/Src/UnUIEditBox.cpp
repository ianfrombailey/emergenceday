// the edit box, the numeric edit box with its two buttons, and what both let the player type.
#include "CoreEnums.h"
#include "Crt.h"
#include "UnKeyNames.h"
#include "UnUIWidgets.h"

// 822e34d0
static UBOOL IsLetter(TCHAR c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xff) || (c >= 'a' && c <= 'z') || c == 0x9f || c == 0x8c || c == 0x9c;
}

// what the c library calls punctuation in latin 1
static UBOOL IsPunctuation(TCHAR c)
{
    if (c > 0xff)
        return 0;
    return (c >= '!' && c <= '/') || (c >= ':' && c <= '@') || (c >= '[' && c <= '`') || (c >= '{' && c <= '~') || (c >= 0xa1 && c <= 0xbf) || c == 0xd7 || c == 0xf7;
}

// 8232ae18: digits with at most one point, a minus only in front
static UBOOL IsNumeric(const FString& text)
{
    if (!text.Len())
        return 0;
    UBOOL hasPoint = 0;
    for (INT i = 0; i < text.Len(); i++) {
        const TCHAR c = (*text)[i];
        if (c == '.') {
            if (hasPoint)
                return 0;
            hasPoint = 1;
        } else if ((c < '0' || c > '9') && (c != '-' || i > 0)) {
            return 0;
        }
    }
    return 1;
}

// the submit events of the widget and of the states it is in, each with the text
static void GetSubmitEvents(UUIScreenObject* widget, TArray<UUIEvent*>& events)
{
    UClass* const eventClass = UUIEvent_SubmitTextData::StaticClass();
    if (widget->EventProvider && widget->EventProvider->EventContainer)
        widget->EventProvider->EventContainer->GetUIEvents(events, eventClass);
    for (INT i = 0; i < widget->StateStack.Num(); i++)
        if (widget->StateStack(i)->StateSequence)
            widget->StateStack(i)->StateSequence->GetUIEvents(events, eventClass);
}

static UBOOL ActivateSubmitEvent(UUIEvent_SubmitTextData* event, UUIScreenObject* widget, INT playerIndex, const FString& text)
{
    event->Value = text;
    UUISequence* const sequence = Cast<UUISequence>(event->ParentSequence);
    UUIScreenObject* owner = sequence ? sequence->GetOwner() : nullptr;
    if (!owner)
        owner = widget;
    return event->ConditionalActivateUIEvent(playerIndex, owner, widget, 0, nullptr);
}

// 822d7498
void UUIEditBox::PostEditChangeChain(FEditPropertyChain& chain)
{
    const auto refreshSize = [this] {
        if (HasAutoSizing(StringRenderComponent) || StringRenderComponent->WrapMode != CLIP_Normal)
            RefreshPosition();
    };
    if (IsMemberChange(chain, TEXT("DataSource"))) {
        if (RefreshSubscriberValue(-1))
            refreshSize();
        if (!DataSource.MarkupString.Len() && InitialValue.Len()) {
            SetValue(InitialValue, -1);
            refreshSize();
        }
    } else if (chain.Size > 0 && IsPropertyNamed(chain.Tail->Property, TEXT("StringRenderComponent")) && StringRenderComponent) {
        StringRenderComponent->SetSubscriberOwner(GetSubscriber(this));
        StringRenderComponent->SetStringStyle(GetTextStyle());
        StringRenderComponent->ResolveCaretStyle(GetCurrentState(-1));
        StringRenderComponent->ReapplyFormatting();
    }
    UUIScreenObject::PostEditChangeChain(chain);
}

// 822d7770
void UUIEditBox::PostEditChange(UProperty* property)
{
    if (IsPropertyNamed(property, TEXT("InitialValue")) && StringRenderComponent && !DataSource.MarkupString.Len()) {
        SetValue(InitialValue, -1);
        if (HasAutoSizing(StringRenderComponent) || StringRenderComponent->WrapMode != CLIP_Normal)
            RefreshPosition();
    }
    UUIObject::PostEditChange(property);
}

// 822d78a8
UBOOL UUIEditBox::SetResourceProperty(UProperty* property, UObject*& resource)
{
    if (property->Outer != UUIEditBox::StaticClass() || !IsPropertyNamed(property, TEXT("EditBoxBackground")))
        return 0;
    SetBackgroundImage(Cast<USurface>(resource));
    return 1;
}

// 822d7988
void UUIEditBox::Initialize(UUIScene* scene, UUIObject* owner)
{
    if (StringRenderComponent)
        StringRenderComponent->SetSubscriberOwner(GetSubscriber(this));
    UUIObject::Initialize(scene, owner);
}

// 822d79e8
void UUIEditBox::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIScreenObject::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_SubmitText);
    keyNames.AddItem(UIKEY_Char);
    keyNames.AddItem(UIKEY_Backspace);
    keyNames.AddItem(UIKEY_DeleteCharacter);
    keyNames.AddItem(UIKEY_MoveCursorLeft);
    keyNames.AddItem(UIKEY_MoveCursorRight);
    keyNames.AddItem(UIKEY_MoveCursorToLineStart);
    keyNames.AddItem(UIKEY_MoveCursorToLineEnd);
}

// 822d7a98
UBOOL UUIEditBox::AddDockingNode(TArray<FUIDockingNode>& dockingStack, BYTE face)
{
    return StringRenderComponent ? StringRenderComponent->AddDockingNode(dockingStack, face) : UUIObject::AddDockingNode(dockingStack, face);
}

// 822d7ab0
void UUIEditBox::ResolveFacePosition(BYTE face)
{
    DockTargets.ResolveFacePosition(this, face);
    if (StringRenderComponent)
        StringRenderComponent->ResolveFacePosition(face);
}

// 822e0ed0
void UUIEditBox::Render_Widget(FCanvas* canvas)
{
    if (EditBoxBackground)
        EditBoxBackground->Render_Texture(canvas, GetImageParameters(this, Coordinates));
    if (StringRenderComponent)
        StringRenderComponent->Render_String(canvas);
}

// 822d7b08
void UUIEditBox::OnStyleResolved(UUIStyle* style, FName styleProperty, INT arrayIndex, UBOOL bChanged)
{
    if (styleProperty != FName(TEXT("PrimaryStyle")))
        return;
    if (!EditBoxBackground)
        SetBackgroundImage(nullptr);
    if (UUIStyle_Image* data = GetBackgroundStyle())
        EditBoxBackground->ImageStyleData.InitializeStyle(data);
    if (StringRenderComponent) {
        StringRenderComponent->SetStringStyle(GetTextStyle());
        StringRenderComponent->ResolveCaretStyle(GetCurrentState(-1));
        StringRenderComponent->ReapplyFormatting();
    }
}

// 822d7c50: the character after the caret
UBOOL UUIEditBox::DeleteCharacter(INT playerIndex)
{
    if (!StringRenderComponent)
        return 0;
    const FString& text = StringRenderComponent->UserText;
    const INT position = StringRenderComponent->StringCaret.CaretPosition;
    if (position >= text.Len())
        return 0;
    if (position == text.Len() - 1)
        SetValue(text.Left(position), playerIndex);
    else
        SetValue(text.Left(position) + text.Mid(position + 1), playerIndex);
    return 1;
}

// 822d7d58
UBOOL UUIEditBox::ProcessInputKey(const FInputEventParameters& event)
{
    if ((event.EventType == IE_Pressed || event.EventType == IE_Repeat) && ProcessControlKey(event))
        return 1;
    return UUIScreenObject::ProcessInputKey(event);
}

// 822d7dd0
UBOOL UUIEditBox::ProcessControlKey(const FInputEventParameters& event)
{
    FName action;
    if (!StringRenderComponent || !TranslateKey(event, action))
        return 0;
    const FString& text = StringRenderComponent->UserText;
    const INT position = StringRenderComponent->StringCaret.CaretPosition;
    const auto byWord = [this] {
        const UUIScene* const scene = GetScene();
        return scene && scene->IsControlDown();
    };
    INT newPosition;
    if (action == UIKEY_Char)
        return 1;
    if (action == UIKEY_Backspace) {
        if (position > 0) {
            StringRenderComponent->SetCaretPosition(position - 1);
            DeleteCharacter(event.PlayerIndex);
        }
        return 1;
    }
    if (action == UIKEY_DeleteCharacter) {
        DeleteCharacter(event.PlayerIndex);
        return 1;
    }
    if (action == UIKEY_SubmitText) {
        NotifySubmitText(event.PlayerIndex);
        return 1;
    }
    if (action == UIKEY_MoveCursorLeft) {
        if (position <= 0)
            return 1;
        newPosition = byWord() ? FindPreviousWord(-1) : position - 1;
    } else if (action == UIKEY_MoveCursorRight) {
        if (position >= text.Len())
            return 1;
        newPosition = byWord() ? FindNextWord(-1) : position + 1;
    } else if (action == UIKEY_MoveCursorToLineStart) {
        newPosition = 0;
    } else if (action == UIKEY_MoveCursorToLineEnd) {
        newPosition = text.Len();
    } else {
        return 0;
    }
    StringRenderComponent->SetCaretPosition(newPosition);
    StringRenderComponent->SetValue(text);
    return 1;
}

// 822d80d8
UBOOL UUIEditBox::ProcessInputChar(INT playerIndex, TCHAR character)
{
    constexpr TCHAR CTRL_C = 0x03, CTRL_V = 0x16, CTRL_X = 0x18;
    if (!StringRenderComponent || bReadOnly)
        return 0;
    const FString& text = StringRenderComponent->UserText;
    if (MaxCharacters && text.Len() >= MaxCharacters)
        return 0;
    const INT position = StringRenderComponent->StringCaret.CaretPosition;
    if (IsValidCharacter(character)) {
        const TCHAR typed[2] = {character, 0};
        SetValue(position == text.Len() ? text + typed : text.Left(position) + typed + text.Mid(position), playerIndex);
        StringRenderComponent->SetCaretPosition(StringRenderComponent->StringCaret.CaretPosition + 1);
        return 1;
    }
    // the console has no clipboard: nothing is copied and an empty text is pasted
    switch (character) {
    case CTRL_C:
        return 1;
    case CTRL_V:
        SetValue(position == text.Len() ? text : text.Left(position) + text.Mid(position), playerIndex);
        return 1;
    case CTRL_X:
        SetValue(FString(TEXT("")), playerIndex);
        return 1;
    }
    return 0;
}

// 822d83b8
UBOOL UUIEditBox::IsValidCharacter(TCHAR character) const
{
    switch (CharacterSet) {
    case CHARSET_All:
        return character >= 0x20 && character != 0x7f;
    case CHARSET_NoSpecial:
        return !IsPunctuation(character);
    case CHARSET_AlphaOnly:
        return IsLetter(character);
    case CHARSET_NumericOnly:
        return (character >= '0' && character <= '9') || character == '.' || character == '-' || character == '+';
    }
    return 0;
}

// 822d84b0: where the letters, or what is between them, before the position start. -1 is the caret.
INT UUIEditBox::FindPreviousWord(INT position)
{
    if (!StringRenderComponent)
        return 0;
    const FString& text = StringRenderComponent->UserText;
    if (position == -1)
        position = StringRenderComponent->StringCaret.CaretPosition;
    if (position <= 0 || !text.Len())
        return 0;
    const UBOOL isLetter = IsLetter((*text)[position - 1]);
    for (; position > 0; position--)
        if (IsLetter((*text)[position - 1]) != isLetter)
            return position;
    return 0;
}

// 822d8570
INT UUIEditBox::FindNextWord(INT position)
{
    if (!StringRenderComponent)
        return 0;
    const FString& text = StringRenderComponent->UserText;
    if (position == -1)
        position = StringRenderComponent->StringCaret.CaretPosition;
    if (position < 0 || position >= text.Len())
        return text.Len();
    const UBOOL isLetter = IsLetter((*text)[position]);
    while (position < text.Len() && IsLetter((*text)[position]) == isLetter)
        position++;
    return position;
}

// 822d8688
void UUIEditBox::RefreshFormatting()
{
    if (StringRenderComponent)
        StringRenderComponent->ReapplyFormatting();
}

void UUIEditBox::RefreshPosition()
{
    UUIScreenObject::RefreshPosition();
    RefreshFormatting();
}

void CallValueChanged(UUIObject* widget, INT playerIndex, UClass* eventClass)
{
    if (IsDelegateSet(widget->__OnValueChanged__Delegate)) {
        struct {
            UUIObject* Sender;
            INT PlayerIndex;
        } parameters = {widget, widget->GetBestPlayerIndex()};
        widget->ProcessDelegate(ENGINE_OnValueChanged, &widget->__OnValueChanged__Delegate, &parameters);
    }
    if (playerIndex == -1)
        playerIndex = widget->GetBestPlayerIndex();
    ActivateWidgetEvent(widget, eventClass, playerIndex, widget);
}

// 822d86b0
void UUIEditBox::NotifyValueChanged(INT playerIndex) { CallValueChanged(this, playerIndex, UUIEvent_TextValueChanged::StaticClass()); }

// 822d8770: the delegate or one of the events can have the text cleared
void UUIEditBox::NotifySubmitText(INT playerIndex)
{
    if (playerIndex == -1)
        playerIndex = GetBestPlayerIndex();
    UBOOL clearValue = 0;
    if (IsDelegateSet(__OnSubmitText__Delegate)) {
        struct {
            UUIEditBox* Sender;
            INT PlayerIndex;
            UBOOL ReturnValue;
        } parameters = {this, playerIndex, 0};
        ProcessDelegate(ENGINE_OnSubmitText, &__OnSubmitText__Delegate, &parameters);
        clearValue = parameters.ReturnValue;
    }
    TArray<UUIEvent*> events;
    GetSubmitEvents(this, events);
    for (INT i = 0; i < events.Num(); i++) {
        UUIEvent_SubmitTextData* const event = static_cast<UUIEvent_SubmitTextData*>(events(i));
        if (ActivateSubmitEvent(event, this, playerIndex, StringRenderComponent->UserText) && event->bClearValue)
            clearValue = 1;
    }
    if (clearValue)
        SetValue(FString(TEXT("")), playerIndex);
}

// 822d8a50
UUIStyle_Combo* UUIEditBox::GetTextStyle() { return GetWidgetStyleData<UUIStyle_Combo>(this, PrimaryStyle.ResolvedStyle); }

UUIStyle_Image* UUIEditBox::GetBackgroundStyle()
{
    const UUIStyle_Combo* const data = GetTextStyle();
    return data ? Cast<UUIStyle_Image>(data->ImageStyle.GetStyleData()) : nullptr;
}

// 822d8d08
void UUIEditBox::SetBackgroundImage(USurface* newImage)
{
    if (!EditBoxBackground) {
        EditBoxBackground = CreateWidgetImage(this);
        if (UUIStyle_Image* data = GetBackgroundStyle())
            EditBoxBackground->ImageStyleData.InitializeStyle(data);
    }
    EditBoxBackground->ImageTexture = newImage;
}

// 822d8dc8
void UUIEditBox::SetValue(const FString& newText, INT playerIndex)
{
    if (!StringRenderComponent)
        return;
    const FString before = StringRenderComponent->GetValue(1);
    StringRenderComponent->SetValue(newText);
    if (StringRenderComponent->GetValue(1) != before)
        NotifyValueChanged(playerIndex);
}

// 822d8e80
void UUIEditBox::SetDataStoreBinding(const FString& markupText, INT bindingIndex) { SetBindingMarkup(this, DataSource, markupText, bindingIndex); }

// 822d8ef0
FString UUIEditBox::GetDataStoreBinding(INT bindingIndex) const { return DataSource.MarkupString; }

// 822d8f28: never reports a change, the caller does not lay out again
UBOOL UUIEditBox::RefreshSubscriberValue(INT bindingIndex)
{
    if (StringRenderComponent)
        StringRenderComponent->SetValue(DataSource.MarkupString);
    return 0;
}

// 822d8f70
void UUIEditBox::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores)
{
    AddBoundDataStore(DataSource, boundDataStores);
    if (StringRenderComponent)
        StringRenderComponent->GetResolvedDataStores(boundDataStores);
}

// 822d8fe0
void UUIEditBox::ClearBoundDataStores() { ClearBinding(this, DataSource); }

// 822d9130
UBOOL UUIEditBox::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    FUIProviderScriptFieldValue value = {};
    value.StringValue = StringRenderComponent ? StringRenderComponent->GetValue(1) : InitialValue;
    GetBoundDataStores(boundDataStores);
    return DataSource.SetBindingValue(value);
}

static void SetButtonPlace(UUINumericEditBox* editBox, UUIObject* button, FLOAT top, FLOAT height)
{
    SetFaceValue(button->Position, editBox, 0.75f, UIFACE_Left, EVALPOS_PercentageOwner);
    SetFaceValue(button->Position, editBox, 0.25f, UIFACE_Right, EVALPOS_PercentageOwner);
    SetFaceValue(button->Position, editBox, top, UIFACE_Top, EVALPOS_PercentageOwner);
    SetFaceValue(button->Position, editBox, height, UIFACE_Bottom, EVALPOS_PercentageOwner);
}

// 822e0c68: one button above the other at the right end
void UUINumericEditBox::Initialize(UUIScene* scene, UUIObject* owner)
{
    IncrementButton = static_cast<UUINumericEditBoxButton*>(UObject::StaticConstructObject(UUINumericEditBoxButton::StaticClass(), this));
    DecrementButton = static_cast<UUINumericEditBoxButton*>(UObject::StaticConstructObject(UUINumericEditBoxButton::StaticClass(), this));
    InsertChild(IncrementButton, -1, 1);
    InsertChild(DecrementButton, -1, 1);
    UUIEditBox::Initialize(scene, owner);
    SetButtonPlace(this, IncrementButton, 0.f, 0.45f);
    SetButtonPlace(this, DecrementButton, 0.55f, 0.45f);
    IncButton_Position = IncrementButton->Position;
    DecButton_Position = DecrementButton->Position;
    ApplyTypedValue();
}

// 822e0fd0
void UUINumericEditBox::GetSupportedUIActionKeyNames(TArray<FName>& keyNames)
{
    UUIEditBox::GetSupportedUIActionKeyNames(keyNames);
    keyNames.AddItem(UIKEY_IncrementNumericValue);
    keyNames.AddItem(UIKEY_DecrementNumericValue);
}

// 822e1020
void UUINumericEditBox::ResolveFacePosition(BYTE face)
{
    UUIEditBox::ResolveFacePosition(face);
    IncrementButton->Position = IncButton_Position;
    DecrementButton->Position = DecButton_Position;
}

// 822e10d8
UBOOL UUINumericEditBox::IsValidCharacter(TCHAR character) const { return UUIEditBox::IsValidCharacter(character); }

// 822e10e0
void UUINumericEditBox::PostEditChange(UProperty* property) { UUIEditBox::PostEditChange(property); }

// 822e10e8
void UUINumericEditBox::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("IncButton_Position")) || IsMemberChange(chain, TEXT("DecButton_Position")))
        RefreshPosition();
    UUIEditBox::PostEditChangeChain(chain);
}

// 822e11f0: the keys press the two buttons
UBOOL UUINumericEditBox::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action)) {
        const UBOOL increment = action == UIKEY_IncrementNumericValue;
        UUINumericEditBoxButton* const button = increment ? IncrementButton : DecrementButton;
        if (increment || action == UIKEY_DecrementNumericValue) {
            if (event.EventType == IE_Pressed) {
                button->ActivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
                if (increment)
                    IncrementValue(button, -1);
                else
                    DecrementValue(button, -1);
                return 1;
            }
            if (event.EventType == IE_Released) {
                ActivateWidgetEvent(button, UUIEvent_OnClick::StaticClass(), event.PlayerIndex, this);
                button->DeactivateStateByClass(UUIState_Pressed::StaticClass(), event.PlayerIndex);
                SetFocus(button, 0);
                return 1;
            }
        }
    }
    return UUIEditBox::ProcessInputKey(event);
}

// 822e1468
void UUINumericEditBox::NotifySubmitText(INT playerIndex)
{
    if (!ApplyTypedValue())
        return;
    TArray<UUIEvent*> events;
    GetSubmitEvents(this, events);
    for (INT i = 0; i < events.Num(); i++) {
        if (playerIndex == -1)
            playerIndex = GetBestPlayerIndex();
        ActivateSubmitEvent(static_cast<UUIEvent_SubmitTextData*>(events(i)), this, playerIndex, StringRenderComponent->ValueString->GetValue(1));
    }
    StringRenderComponent->UserText = StringRenderComponent->ValueString->GetValue(1);
    StringRenderComponent->SetCaretPosition(StringRenderComponent->UserText.Len());
}

// 822e17a0: false when the text is not a number
UBOOL UUINumericEditBox::ApplyTypedValue()
{
    const FString text = StringRenderComponent->ValueString->GetValue(1);
    if (!IsNumeric(text))
        return 0;
    const FLOAT value = CrtWtof(*text);
    if (NumericValue.GetCurrentValue() != value) {
        NumericValue.SetCurrentValue(value);
        SetNumericValue(NumericValue.GetCurrentValue());
    }
    return 1;
}

static FLOAT GetNudge(const FUIRangeData& range)
{
    return range.NudgeValue == 0.f ? static_cast<FLOAT>((range.MaxValue - range.MinValue) * 0.01) : range.NudgeValue;
}

// 822e1838
void UUINumericEditBox::IncrementValue(UUINumericEditBoxButton* sender, INT playerIndex)
{
    const FLOAT value = NumericValue.GetCurrentValue();
    if (ApplyTypedValue() && value < NumericValue.MaxValue)
        SetNumericValue(GetNudge(NumericValue) + value);
    NotifySubmitText(playerIndex);
}

// 822e18e0
void UUINumericEditBox::DecrementValue(UUINumericEditBoxButton* sender, INT playerIndex)
{
    const FLOAT value = NumericValue.GetCurrentValue();
    if (ApplyTypedValue() && value > NumericValue.MinValue)
        SetNumericValue(value - GetNudge(NumericValue));
    NotifySubmitText(playerIndex);
}

// 822e1988
UBOOL UUINumericEditBox::SetNumericValue(FLOAT newValue)
{
    if (!NumericValue.SetCurrentValue(newValue))
        return 0;
    const FString format = FString(TEXT("%.")) + Printf(TEXT("%i"), DecimalPlaces) + TEXT("f");
    StringRenderComponent->ValueString->SetValue(Printf(*format, NumericValue.GetCurrentValue()), 1);
    StringRenderComponent->ReapplyFormatting();
    return 1;
}

// 822e1a88
UBOOL UUINumericEditBox::RefreshSubscriberValue(INT bindingIndex)
{
    if (!DataSource.ResolveMarkup(GetSubscriber(this)))
        return 0;
    FUIProviderFieldValue value = {};
    if (!DataSource.GetBindingValue(value) || value.StringValue.Len() <= 0)
        return 0;
    if (value.PropertyType == DATATYPE_RangeProperty) {
        NumericValue = value.RangeValue;
        SetNumericValue(NumericValue.GetCurrentValue());
        return 1;
    }
    SetValue(value.StringValue, -1);
    return ApplyTypedValue();
}

// 822e1ba8
void UUINumericEditBox::GetBoundDataStores(TArray<UUIDataStore*>& boundDataStores) { AddBoundDataStore(DataSource, boundDataStores); }

// 822e1bc8
UBOOL UUINumericEditBox::SaveSubscriberValue(TArray<UUIDataStore*>& boundDataStores, INT bindingIndex)
{
    FUIProviderScriptFieldValue value = {};
    value.PropertyType = DATATYPE_RangeProperty;
    value.StringValue = StringRenderComponent ? StringRenderComponent->GetValue(1) : InitialValue;
    GetBoundDataStores(boundDataStores);
    return DataSource.SetBindingValue(value);
}

static void CallButtonDelegate(UUINumericEditBoxButton* button, FName name, FScriptDelegate& delegate, INT playerIndex)
{
    if (!IsDelegateSet(delegate))
        return;
    struct {
        UUINumericEditBoxButton* Sender;
        INT PlayerIndex;
    } parameters = {button, playerIndex};
    button->ProcessDelegate(name, &delegate, &parameters);
}

// 822e1400
UBOOL UUINumericEditBoxButton::ProcessInputAxis(const FInputEventParameters& event)
{
    CallButtonDelegate(this, ENGINE_OnButtonDragged, __OnButtonDragged__Delegate, event.PlayerIndex);
    return 1;
}

// 822e1cb8
UBOOL UUINumericEditBoxButton::ProcessInputKey(const FInputEventParameters& event)
{
    FName action;
    if (TranslateKey(event, action) && action == UIKEY_Clicked) {
        if (event.EventType == IE_Pressed)
            CallButtonDelegate(this, ENGINE_OnButtonClicked, __OnButtonClicked__Delegate, event.PlayerIndex);
        else if (event.EventType == IE_Released)
            CallButtonDelegate(this, ENGINE_OnButtonReleased, __OnButtonReleased__Delegate, event.PlayerIndex);
    }
    return UUIButton::ProcessInputKey(event);
}

// 822e1db0
void UUINumericEditBoxButton::Render_Widget(FCanvas* canvas) { UUIButton::Render_Widget(canvas); }
