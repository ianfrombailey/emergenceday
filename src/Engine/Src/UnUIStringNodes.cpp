// the pieces a ui string is made of: text, images, and parents that stand for nested markup or wrapped text
#include "UnUIStringTypes.h"
#include "UnCanvas.h"
#include "UnClass.h"
#include "UnMisc.h"

// 822ba218
FUIStringNode::FUIStringNode(const TCHAR* sourceText) : NodeDataStore(nullptr), ParentNode(nullptr), SourceText(sourceText), bForceWrap(0)
{
    Extent.X = Extent.Y = 0.f;
    Scaling.X = Scaling.Y = 1.f;
}

// 82388d48
const TCHAR* FUIStringNode::GetValue(UBOOL bProcessed) const { return !bProcessed && SourceText.Len() > 0 ? *SourceText : nullptr; }

// 82388cc8
FArchive& operator<<(FArchive& ar, FUIStringNode* node)
{
    SerializeObject(ar, node->NodeDataStore) << node->SourceText << node->Extent << node->Scaling;
    node->Serialize(ar);
    return ar;
}

static FUIStyleDataContainer GetEmptyStyle()
{
    FUIStyleDataContainer style = {};
    style.TextAlignment[UIORIENT_Horizontal] = style.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
    for (FUIImageAdjustmentData& adjustment : style.AdjustmentType)
        adjustment.ProtectedRegion.ScaleType[0] = adjustment.ProtectedRegion.ScaleType[1] = EVALPOS_None;
    return style;
}

// 822ba2f8
FUIStringNode_Text::FUIStringNode_Text(const TCHAR* sourceText) : FUIStringNode(sourceText), NodeStyleParameters(GetEmptyStyle()) {}

// 82388e60
FUIStringNode_Text::FUIStringNode_Text(const FUIStringNode_FormattedNodeParent& parent)
    : FUIStringNode(*parent.SourceText), RenderedText(parent.RenderedText), NodeStyleParameters(parent.NodeStyleParameters)
{
    NodeDataStore = parent.NodeDataStore;
    ParentNode = parent.ParentNode;
    Scaling = parent.Scaling;
    bForceWrap = parent.bForceWrap;
}

// 82388d90
FUIStringNode_FormattedNodeParent::FUIStringNode_FormattedNodeParent(FUIStringNode_Text& node) : FUIStringNode_Text(*node.SourceText)
{
    SetRenderedText(*node.RenderedText);
    NodeStyleParameters = *node.GetNodeStyleData();
    NodeDataStore = node.NodeDataStore;
    ParentNode = node.ParentNode;
    Scaling = node.Scaling;
    bForceWrap = node.bForceWrap;
}

// 823891f8: a backslash only protects the character after it
void FUIStringNode_Text::SetRenderedText(const TCHAR* text)
{
    if (!appStricmp(*RenderedText, text))
        return;
    FString shown;
    UBOOL escaped = 0;
    for (; text && *text; text++) {
        if (!escaped && *text == '\\') {
            escaped = 1;
            continue;
        }
        escaped = 0;
        shown.AppendChar(*text);
    }
    if (escaped)
        shown.AppendChar('\\');
    RenderedText = shown;
}

// 82389080
void FUIStringNode_Text::InitializeStyle(const FUIStyleDataContainer& style) { NodeStyleParameters = style; }

// 82389008
void FUIStringNode_Text::InitializeStyle(UUIStyle_Data* style)
{
    UUIStyle_Text* text = Cast<UUIStyle_Text>(style);
    if (!text)
        if (const UUIStyle_Combo* const combo = Cast<UUIStyle_Combo>(style))
            text = Cast<UUIStyle_Text>(combo->TextStyle.GetStyleData());
    if (text)
        NodeStyleParameters.InitializeStyle(text);
}

// 82389098: a node that was wrapped onto a new line does not count one space at its end
void FUIStringNode_Text::CalculateExtent(FLOAT)
{
    if (!NodeStyleParameters.DrawFont)
        return;
    FRenderParameters parameters = {};
    parameters.Scaling = Scaling;
    parameters.DrawFont = NodeStyleParameters.DrawFont;
    parameters.TextAlignment[UIORIENT_Horizontal] = parameters.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
    const UBOOL endsInSpace = bForceWrap && RenderedText.Right(1) == TEXT(" ");
    const FString text = endsInSpace ? RenderedText.Left(RenderedText.Len() - 1) : RenderedText;
    StringSize(parameters, *text);
    Extent.X = parameters.DrawXL;
    Extent.Y = parameters.DrawYL;
}

// 823892c8
const TCHAR* FUIStringNode_Text::GetValue(UBOOL bProcessed) const
{
    const FString& text = bProcessed ? RenderedText : SourceText;
    return text.Len() > 0 ? *text : nullptr;
}

// 82389340
void FUIStringNode_Text::Render_Node(FCanvas* canvas, const FRenderParameters& parameters)
{
    if (!NodeStyleParameters.DrawFont)
        return;
    UFont* const font = parameters.DrawFont ? parameters.DrawFont : NodeStyleParameters.DrawFont;
    BYTE alignment = parameters.TextAlignment[UIORIENT_Vertical];
    if (alignment == UIALIGN_Default)
        alignment = NodeStyleParameters.TextAlignment[UIORIENT_Vertical];
    FLOAT y = parameters.DrawY;
    if (alignment == UIALIGN_Center)
        y += parameters.DrawYL * 0.5f - Extent.Y * 0.5f;
    else if (alignment == UIALIGN_Right)
        y += parameters.DrawYL - Extent.Y;
    DrawString(canvas, parameters.DrawX, y, *RenderedText, font, NodeStyleParameters.DrawColor);
}

// 82388ff8
void FUIStringNode_Text::AddReferencedObjects(UObject* owner, TArray<UObject*>& objects) { owner->AddReferencedObject(objects, NodeStyleParameters.DrawFont); }

// 822ba368
void FUIStringNode_Text::Serialize(FArchive& ar) {
    SerializeObject(ar << RenderedText, NodeStyleParameters.DrawFont);
    SerializeObject(ar, NodeStyleParameters.FallbackImage);
}

FUIStringNode_Image::FUIStringNode_Image(const TCHAR* sourceText) : FUIStringNode(sourceText), RenderedImage(nullptr) { ForcedExtent.X = ForcedExtent.Y = 0.f; }

// 82389568
void FUIStringNode_Image::InitializeStyle(const FUIStyleDataContainer& style)
{
    if (RenderedImage)
        RenderedImage->ImageStyleData = style;
}

// 823894e0
void FUIStringNode_Image::InitializeStyle(UUIStyle_Data* style)
{
    if (!RenderedImage)
        return;
    UUIStyle_Image* image = Cast<UUIStyle_Image>(style);
    if (!image)
        if (const UUIStyle_Combo* const combo = Cast<UUIStyle_Combo>(style))
            image = Cast<UUIStyle_Image>(combo->ImageStyle.GetStyleData());
    if (image)
        RenderedImage->ImageStyleData.InitializeStyle(image);
}

// 82389588: an image is as high as a line of text when nothing else is asked for
void FUIStringNode_Image::CalculateExtent(FLOAT defaultLineHeight)
{
    if (!RenderedImage)
        return;
    RenderedImage->CalculateExtent(Extent);
    if (ForcedExtent.X != 0.f)
        Extent.X = ForcedExtent.X;
    Extent.Y = ForcedExtent.Y == 0.f ? defaultLineHeight : ForcedExtent.Y;
    Extent.X *= Scaling.X;
    Extent.Y *= Scaling.Y;
}

// 82389638
void FUIStringNode_Image::Render_Node(FCanvas* canvas, const FRenderParameters& parameters)
{
    if (RenderedImage)
        RenderedImage->Render_Texture(canvas, parameters);
}

// 823894d0
void FUIStringNode_Image::AddReferencedObjects(UObject* owner, TArray<UObject*>& objects) { owner->AddReferencedObject(objects, RenderedImage); }

// 822ba488
void FUIStringNode_Image::Serialize(FArchive& ar) { SerializeObject(ar, RenderedImage); }

// 82385128: the children take the space, not the parent
void FUIStringNode_NestedMarkupParent::CalculateExtent(FLOAT) { Extent.X = Extent.Y = 0.f; }
void FUIStringNode_FormattedNodeParent::CalculateExtent(FLOAT) { Extent.X = Extent.Y = 0.f; }

// 822be438
static UUITexture* CreateTexture(USurface* image)
{
    UUITexture* const texture = static_cast<UUITexture*>(UObject::StaticConstructObject(UUITexture::StaticClass(), UObject::GObjTransientPkg, NAME_None, RF_Transient));
    texture->ImageTexture = image;
    return texture;
}

// 822be4a0: the node that shows the value of a data store field
FUIStringNode* CreateStringNode(const FString& sourceText, const FUIProviderFieldValue& value)
{
    if (value.CustomStringNode)
        return value.CustomStringNode;
    if (sourceText.Len() == 0)
        return nullptr;
    if (value.PropertyType == DATATYPE_RangeProperty && value.RangeValue.HasValue()) {
        FUIStringNode_Text* const node = new FUIStringNode_Text(*sourceText);
        node->SetRenderedText(*Printf(TEXT("%f"), value.RangeValue.GetCurrentValue()));
        return node;
    }
    if (value.ImageValue) {
        UUITexture* const texture = CreateTexture(value.ImageValue);
        if (!texture)
            return nullptr;
        FUIStringNode_Image* const node = new FUIStringNode_Image(*sourceText);
        node->RenderedImage = texture;
        return node;
    }
    FUIStringNode_Text* const node = new FUIStringNode_Text(*sourceText);
    if (value.StringValue.Len() > 0)
        node->SetRenderedText(*value.StringValue);
    return node;
}

// a package that does not exist yet is made, so that the search never falls back to a loaded one
static UObject* FindImage(const TCHAR* path)
{
    UObject* package = nullptr;
    FString name(path);
    UObject::ResolveName(package, name, 1, 1);
    return package ? UObject::StaticFindObjectFast(USurface::StaticClass(), package, FName(*name), 0, 0, GIsAsyncLoading ? 0 : RF_AsyncLoading) : nullptr;
}

// 822beee0: the name is the path of a surface or a ui texture, with the size to show it at behind it: "path;XL=32;YL=16"
UBOOL UUIDataStore_Images::GetFieldValue(const FString& fieldName, FUIProviderFieldValue& value, INT)
{
    if (fieldName.Len() == 0)
        return 0;
    FString path, options;
    if (!fieldName.Split(TEXT(";"), &path, &options))
        path = fieldName;
    FVector2D extent;
    extent.X = extent.Y = 0.f;
    if (options.Len() > 0) {
        Parse(*fieldName, TEXT("XL="), extent.X);
        Parse(*fieldName, TEXT("YL="), extent.Y);
    }

    UUITexture* texture = nullptr;
    USurface* surface = static_cast<USurface*>(FindImage(*path));
    if (surface) {
        texture = CreateTexture(surface);
    } else {
        texture = static_cast<UUITexture*>(UObject::StaticFindObject(UUITexture::StaticClass(), ANY_PACKAGE, *path));
        if (!texture)
            return 0;
        surface = texture->ImageTexture;
        if (!surface)
            return 0;
    }
    FUIStringNode_Image* const node = new FUIStringNode_Image(*path);
    node->RenderedImage = texture;
    texture->ImageTexture = surface;
    node->ForcedExtent = extent;
    value.PropertyTag = surface->GetFName();
    value.PropertyType = DATATYPE_Property;
    value.CustomStringNode = node;
    value.ImageValue = surface;
    return 1;
}
