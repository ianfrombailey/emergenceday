// the text of an edit box: only the part around the caret is shown, and the caret is an image node of its own
#include "UnUIStringTypes.h"
#include "UnUIWidgets.h"
#include "UnWorld.h"

static UUIState* GetNewestState(const UUIScreenObject* widget)
{
    for (INT i = widget->StateStack.Num() - 1; i >= 0; i--)
        if (widget->StateStack(i))
            return widget->StateStack(i);
    return nullptr;
}

// 823889a0: empties the nodes in front of the first visible character and finds where the caret goes
void UUIEditboxString::AdjustNodes(FStringFormatState& state)
{
    if (state.Parameters->DrawYL == 0.f)
        state.Parameters->DrawYL = GetDefaultLineHeight();
    UUIComp_DrawStringEditbox* const component = static_cast<UUIEditBox*>(Outer)->StringRenderComponent;
    if (!component)
        return;
    state.Right -= component->StringCaret.CaretWidth;
    state.Parameters->DrawFont = GetTextStyle(this)->StyleFont;
    const FLOAT hidden = component->GetHiddenTextWidth(*state.Parameters);
    const FLOAT caret = component->GetTextWidthBeforeCaret(*state.Parameters);

    FLOAT x = 0.f, offset = 0.f;
    INT i = 0;
    for (; i < Nodes.Num() && x < hidden; i++) {
        FUIStringNode* const node = Nodes(i);
        const FLOAT end = node->Extent.X + x;
        if (end <= hidden) {
            node->Extent.X = 0.f;
            if (node->IsTextNode())
                static_cast<FUIStringNode_Text*>(node)->SetRenderedText(TEXT(""));
        } else if (node->IsTextNode() && !node->IsFormattedParent()) {
            FUIStringNode_Text* const text = static_cast<FUIStringNode_Text*>(node);
            FRenderParameters parameters = *state.Parameters;
            parameters.DrawX = 0.f;
            parameters.DrawXL = end - hidden;
            FString visible;
            ClipString(parameters, *text->RenderedText, visible, StringClipAlignment);
            text->SetRenderedText(*visible);
            text->Extent.X = parameters.DrawXL;
            break;
        } else {
            node->Extent.X = 0.f;
        }
        x = end;
    }
    for (; i < Nodes.Num() && x < caret; i++) {
        const FLOAT end = Nodes(i)->Extent.X + x;
        if (!(end < caret) && Nodes(i)->IsTextNode()) {
            offset = caret - x;
            break;
        }
        x = end;
    }
    component->CaretOffset = offset;
    if (component->CaretNode)
        component->CaretNode->CalculateExtent(state.DefaultLineHeight);
}

// 822fecb0
void UUIComp_DrawStringEditbox::AddReferencedObjects(TArray<UObject*>& objects)
{
    Super::AddReferencedObjects(objects);
    if (CaretNode)
        AddReferencedObject(objects, static_cast<FUIStringNode_Image*>(CaretNode)->RenderedImage);
}

// 822fecd0
void UUIComp_DrawStringEditbox::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (CaretNode && !ar.ArIsPersistent)
        ar << CaretNode;
}

// 822fed28
void UUIComp_DrawStringEditbox::FinishDestroy()
{
    delete CaretNode;
    CaretNode = nullptr;
    Super::FinishDestroy();
}

// 822fed90
void UUIComp_DrawStringEditbox::SetSubscriberOwner(const FScriptInterface& newOwner)
{
    Super::SetSubscriberOwner(newOwner);
    CreateCaretNode();
}

// 822fedc8
void UUIComp_DrawStringEditbox::ReapplyFormatting()
{
    bRecalculateFirstCharacter = 1;
    bReapplyFormatting = 1;
    static_cast<UUIObject*>(Outer)->RequestSceneUpdate(0, 1, 0, 0);
}

// 822fee08
void UUIComp_DrawStringEditbox::ApplyFormatting(FRenderParameters& parameters, UBOOL ignoreMarkup)
{
    if (bRecalculateFirstCharacter) {
        bRecalculateFirstCharacter = 0;
        CalculateFirstVisibleCharacter();
    }
    Super::ApplyFormatting(parameters, ignoreMarkup);
}

// 822fee70
void UUIComp_DrawStringEditbox::InternalRender_String(FCanvas* canvas, FRenderParameters& parameters)
{
    Super::InternalRender_String(canvas, parameters);
    if (!CaretNode || !StringCaret.bDisplayCaret)
        return;
    parameters.DrawX += CaretOffset;
    parameters.DrawXL = StringCaret.CaretWidth;
    parameters.ImageExtent = CaretNode->Extent;
    CaretNode->Render_Node(canvas, parameters);
}

// 822fef10
FString UUIComp_DrawStringEditbox::GetValue(UBOOL bReturnProcessedText) { return bReturnProcessedText ? UserText : Super::GetValue(0); }

// 822fef58: 1 when the caret moved
INT UUIComp_DrawStringEditbox::SetCaretPosition(INT position)
{
    const INT last = StringCaret.CaretPosition;
    const INT length = UserText.Len();
    StringCaret.CaretPosition = position < 0 ? 0 : position < length ? position : length;
    if (StringCaret.CaretPosition == last)
        return 0;
    ReapplyFormatting();
    return 1;
}

// 822fefe0
void UUIComp_DrawStringEditbox::SetValue(const FString& newText)
{
    const UBOOL changed = UserText != newText;
    UserText = newText;
    if (changed) {
        SetCaretPosition(StringCaret.CaretPosition);
        ReapplyFormatting();
    }
    Super::SetValue(newText);
}

// 822ff050: moves the visible part so that the caret is in it
void UUIComp_DrawStringEditbox::CalculateFirstVisibleCharacter()
{
    const INT caret = StringCaret.CaretPosition;
    if (FirstCharacterPosition >= caret) {
        FirstCharacterPosition = caret - 1 < 1 ? 0 : caret - 1;
        return;
    }
    const FLOAT* const bounds = static_cast<const UUIObject*>(Outer)->RenderBounds;
    FRenderParameters parameters = {};
    parameters.DrawX = bounds[UIFACE_Left];
    parameters.DrawY = bounds[UIFACE_Top];
    parameters.DrawXL = bounds[UIFACE_Right] - StringCaret.CaretWidth;
    parameters.DrawYL = bounds[UIFACE_Bottom];
    parameters.Scaling.X = parameters.Scaling.Y = 1.f;
    parameters.DrawFont = GetTextStyle(ValueString)->StyleFont;
    parameters.TextAlignment[UIORIENT_Horizontal] = parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
    FString visible;
    ClipString(parameters, *UserText.Left(caret), visible, ClipAlignment);
    if (visible.Len() < caret - FirstCharacterPosition)
        FirstCharacterPosition = caret - visible.Len();
}

// 822ff1c8
FLOAT UUIComp_DrawStringEditbox::GetHiddenTextWidth(FRenderParameters parameters) const
{
    StringSize(parameters, *UserText.Left(FirstCharacterPosition));
    return parameters.DrawXL;
}

// 822ff2a8: from the first visible character on
FLOAT UUIComp_DrawStringEditbox::GetTextWidthBeforeCaret(FRenderParameters parameters) const
{
    const INT length = UserText.Len(), caret = StringCaret.CaretPosition;
    const INT start = FirstCharacterPosition < 0 ? 0 : FirstCharacterPosition < length ? FirstCharacterPosition : length;
    const INT end = caret < start ? start : caret < length ? caret : length;
    StringSize(parameters, *UserText.Mid(start, end - start));
    return parameters.DrawXL;
}

// 822ff3c0
void UUIComp_DrawStringEditbox::CreateCaretNode()
{
    if (CaretNode)
        return;
    FString markup;
    if (!GetCaretMarkup(markup))
        return;
    UUIScene* const scene = static_cast<UUIObject*>(Outer)->GetScene();
    if (!scene)
        return;
    UUIDataStore* const images = scene->ResolveDataStore(NAME_Images);
    if (!images)
        return;
    FUIProviderFieldValue value{};
    if (!images->GetDataStoreValue(markup, value))
        return;
    if (FUIStringNode* const node = CreateStringNode(markup, value)) {
        node->NodeDataStore = images;
        CaretNode = node;
    }
}

// 822ff518: without a state the one of the widget is taken
void UUIComp_DrawStringEditbox::ResolveCaretStyle(UUIState* state)
{
    UUIObject* const widget = static_cast<UUIObject*>(Outer);
    if (!state)
        state = GetNewestState(widget);
    if (!state || StringCaret.CaretStyle == NAME_None)
        return;
    const UUISkin* const skin = widget->OwnerScene->SceneClient->ActiveSkin;
    if (!skin)
        return;
    const UUIStyle* const style = skin->StyleNameMap.FindRef(StringCaret.CaretStyle);
    if (!style)
        return;
    CreateCaretNode();
    if (!CaretNode)
        return;
    if (UUIStyle_Image* const image = Cast<UUIStyle_Image>(style->GetStyleForState(state)))
        CaretNode->InitializeStyle(image);
}

// 822ff620: the caret is an image of the image data store, drawn with a material of its own
UBOOL UUIComp_DrawStringEditbox::GetCaretMarkup(FString& markup)
{
    UMaterial* const material = StringCaret.bDisplayCaret && StringCaret.CaretType != UIPEN_MAX ? GEngine->DefaultUICaretMaterial : nullptr;
    if (!material)
        return 0;
    UTexture* const texture = static_cast<UGameUISceneClient*>(UGameUISceneClient::StaticClass()->GetDefaultObject())->DefaultUITexture[StringCaret.CaretType];
    if (!texture)
        return 0;
    if (!StringCaret.CaretMaterial) {
        UMaterialInstanceConstant* const instance
            = static_cast<UMaterialInstanceConstant*>(StaticConstructObject(UMaterialInstanceConstant::StaticClass(), GObjTransientPkg));
        instance->Parent = material;
        instance->InitResources();
        instance->SetTextureParameterValue(FName(TEXT("SourceTexture")), texture);
        StringCaret.CaretMaterial = instance;
    }
    markup = Printf(TEXT("%s;XL=%f"), *StringCaret.CaretMaterial->GetPathName(), StringCaret.CaretWidth);
    return 1;
}

// 822ff790
void UUIComp_DrawStringEditbox::PostEditChangeChain(FEditPropertyChain& chain)
{
    if (IsMemberChange(chain, TEXT("StringCaret"))) {
        UUIObject* const widget = static_cast<UUIObject*>(Outer);
        ResolveCaretStyle(GetNewestState(widget));
        ReapplyFormatting();
        widget->RefreshPosition();
    }
    Super::PostEditChangeChain(chain);
}
