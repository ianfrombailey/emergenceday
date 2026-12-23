// a ui string: parses text with markup into nodes, lays them out in lines and draws them
#include "UnUIMarkup.h"
#include "UnUIStringTypes.h"

// widths may be off by this much before a node counts as too wide
constexpr DOUBLE WidthTolerance = 0.0001;

// 82389a70
FUIStringNodeModifier::FUIStringNodeModifier(UUIStyle_Data* style, UUIState* menuState) : CustomStyleData{}, CurrentMenuState(menuState)
{
    CustomStyleData.TextAlignment[UIORIENT_Horizontal] = CustomStyleData.TextAlignment[UIORIENT_Vertical] = UIALIGN_Default;
    for (FUIImageAdjustmentData& adjustment : CustomStyleData.AdjustmentType)
        adjustment.AdjustmentType = 0;
    AddStyle(style);
}

// 82388210
void UUIString::ClearNodes()
{
    for (INT i = 0; i < Nodes.Num(); i++)
        delete Nodes(i);
    Nodes.Empty();
}

// 823853d0
void UUIString::AddReferencedObjects(TArray<UObject*>& objects)
{
    Super::AddReferencedObjects(objects);
    for (INT i = 0; i < Nodes.Num(); i++)
        Nodes(i)->AddReferencedObjects(this, objects);
}

// 82385438
void UUIString::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (!ar.ArIsPersistent)
        for (INT i = 0; i < Nodes.Num(); i++)
            ar << Nodes(i);
}

// 823854a0
void UUIString::FinishDestroy()
{
    ClearNodes();
    Super::FinishDestroy();
}

// 82386b98: the newest state of the widget
UUIState* UUIString::GetStringState()
{
    const TArray<UUIState*>& states = static_cast<UUIScreenObject*>(Outer)->StateStack;
    for (INT i = states.Num() - 1; i >= 0; i--)
        if (states(i))
            return states(i);
    return nullptr;
}

// 823854e8: with a single player in control of the widget the data stores of that player count
UUIDataStore* UUIString::ResolveDataStore(FName tag)
{
    UUIScreenObject* const owner = static_cast<UUIScreenObject*>(Outer);
    UUIScene* const scene = owner->GetScene();
    if (!scene)
        return nullptr;
    TArray<INT> players;
    owner->GetInputMaskPlayers(players);
    return scene->ResolveDataStore(tag, players.Num() == 1 ? owner->GetPlayerOwner(players(0)) : nullptr);
}

// 82386ac0
UBOOL UUIString::SetStringStyle(UUIStyle_Combo* style)
{
    if (!style || (DefaultStringStyle->MatchesStyleData(style) && !DefaultStringStyle->IsDirty()))
        return 0;
    DefaultStringStyle->TextStyle = style->TextStyle;
    DefaultStringStyle->ImageStyle = style->ImageStyle;
    RefreshNodeStyles();
    return 1;
}

// 82386be8
void UUIString::RefreshNodeStyles()
{
    FUIStringNodeModifier modifier(DefaultStringStyle, GetStringState());
    for (INT i = 0; i < Nodes.Num(); i++) {
        FUIStringNode* const node = Nodes(i);
        if (node->IsTextNode() && static_cast<FUIStringNode_Text*>(node)->IsModifierNode()) {
            FUIMarkupChunk chunk;
            const TCHAR* text = *node->SourceText;
            chunk.ProcessChunk(text, 0);
            FString tag, path;
            if (chunk.GetDataStoreMarkup(tag, path))
                if (UUIDataStore* const dataStore = ResolveDataStore(FName(*tag)))
                    dataStore->ParseStringModifier(path, modifier);
        }
        node->InitializeStyle(modifier.CustomStyleData);
    }
}

// 82388c60
void UUIString::SetValue(FUIStringNode* node)
{
    ClearNodes();
    Nodes.InsertItem(node, 0);
}

// 82388028
UBOOL UUIString::SetValue(const FString& inputString, UBOOL bIgnoreMarkup)
{
    ClearNodes();
    return inputString.Len() == 0 ? 1 : ParseString(inputString, bIgnoreMarkup, Nodes);
}

static UBOOL IsChildOf(const FUIStringNode* node, const FUIStringNode* parent)
{
    for (const FUIStringNode* n = node->ParentNode; n; n = n->ParentNode)
        if (n == parent)
            return 1;
    return 0;
}

// 82388088: the text of a parent stands for that of its children, the first node after them is left out as well
FString UUIString::GetValue(UBOOL bReturnProcessedText)
{
    FString value;
    for (INT i = 0; i < Nodes.Num(); i++) {
        const FUIStringNode* const node = Nodes(i);
        const UBOOL isNested = node->IsNestedMarkupParent();
        if (isNested && bReturnProcessedText)
            continue;
        if (const TCHAR* const text = node->GetValue(bReturnProcessedText))
            value += text;
        if (isNested || node->IsFormattedParent())
            do
                i++;
            while (i < Nodes.Num() && IsChildOf(Nodes(i), node));
    }
    return value;
}

// 823882d8: 1 when there is at least one node
UBOOL UUIString::ParseString(const FString& text, UBOOL bIgnoreMarkup, TArray<FUIStringNode*>& nodes, FUIStringNodeModifier* modifier)
{
    FUIStringParser parser(text, bIgnoreMarkup);
    FUIStringNodeModifier ownModifier(DefaultStringStyle, GetStringState());
    if (!modifier)
        modifier = &ownModifier;

    UBOOL result = 0;
    for (INT i = 0; i < parser.Chunks.Num(); i++) {
        const FUITextChunk* const chunk = parser.Chunks(i);
        if (!chunk->IsMarkup()) {
            FUIProviderFieldValue value{};
            value.StringValue = chunk->Text;
            if (FUIStringNode* const node = CreateStringNode(chunk->Text, value)) {
                node->InitializeStyle(modifier->CustomStyleData);
                nodes.AddItem(node);
                result = 1;
            }
            continue;
        }

        FString tag, path;
        if (!chunk->GetDataStoreMarkup(tag, path))
            continue;
        UUIDataStore* const dataStore = ResolveDataStore(FName(*tag));
        if (!dataStore)
            continue;

        FUIStringNode* node;
        FUIProviderFieldValue value{};
        if (dataStore->GetDataStoreValue(path, value)) {
            node = CreateStringNode(chunk->Text, value);
            node->NodeDataStore = dataStore;
            TArray<FUIStringNode*> children;
            FUIStringNode_Text* const textNode = node->IsTextNode() ? static_cast<FUIStringNode_Text*>(node) : nullptr;
            if (textNode && ContainsMarkup(textNode->RenderedText, bIgnoreMarkup) && ParseString(textNode->RenderedText, bIgnoreMarkup, children, modifier)) {
                // the value has markup of its own
                FUIStringNode* const parent = new FUIStringNode_NestedMarkupParent(*chunk->Text);
                parent->NodeDataStore = dataStore;
                nodes.AddItem(parent);
                for (INT j = 0; j < children.Num(); j++) {
                    if (!children(j)->ParentNode)
                        children(j)->ParentNode = parent;
                    nodes.AddItem(children(j));
                }
                delete node;
                result = 1;
                continue;
            }
        } else if (dataStore->ParseStringModifier(path, *modifier)) {
            node = new FUIStringNode_Text(*chunk->Text);
            node->NodeDataStore = dataStore;
        } else {
            // an unknown field keeps its place but shows nothing
            FUIProviderFieldValue unknown{};
            unknown.PropertyType = DATATYPE_Property;
            unknown.StringValue = chunk->Text;
            node = CreateStringNode(chunk->Text, unknown);
            node->NodeDataStore = dataStore;
            if (node->IsTextNode())
                static_cast<FUIStringNode_Text*>(node)->SetRenderedText(TEXT(""));
        }
        node->InitializeStyle(modifier->CustomStyleData);
        nodes.AddItem(node);
        result = 1;
    }
    return result;
}

// 82386e28: takes back what the last layout did
void UUIString::UnwrapNodes()
{
    for (INT i = 0; i < Nodes.Num(); i++) {
        FUIStringNode* const node = Nodes(i);
        node->bForceWrap = 0;
        if (!node->IsFormattedParent())
            continue;
        while (i + 1 < Nodes.Num() && IsChildOf(Nodes(i + 1), node)) {
            FUIStringNode* const child = Nodes(i + 1);
            Nodes.Remove(i + 1);
            delete child;
        }
        Nodes(i) = new FUIStringNode_Text(*static_cast<FUIStringNode_FormattedNodeParent*>(node));
        delete node;
    }
}

// a node for a part of the text of node
static FUIStringNode_Text* CreateChild(FUIStringNode_Text* node, FUIStringNode* parent)
{
    FUIStringNode_Text* const child = new FUIStringNode_Text(TEXT(""));
    *child->GetNodeStyleData() = *node->GetNodeStyleData();
    child->ParentNode = parent;
    child->Scaling = node->Scaling;
    child->bForceWrap = 0;
    return child;
}

// 82386f90: gives every node its size and puts them in lines. text that is too wide is wrapped, cut, or cut with dots at the end.
void UUIString::FormatString(FRenderParameters& parameters, UBOOL)
{
    FStringFormatState state;
    state.DefaultLineHeight = GetDefaultLineHeight();
    state.Parameters = &parameters;
    state.X = state.StartX = parameters.DrawX;
    state.Y = state.StartY = parameters.DrawY;
    state.Right = parameters.DrawX + parameters.DrawXL;
    state.Height = parameters.DrawYL;
    state.LineHeight = 0.f;
    StringExtent.X = StringExtent.Y = 0.f;

    UnwrapNodes();
    for (INT i = 0; i < Nodes.Num(); i++)
        Nodes(i)->CalculateExtent(state.DefaultLineHeight);
    AdjustNodes(state);

    INT i = 0;
    for (; i < Nodes.Num(); i++) {
        FUIStringNode* const node = Nodes(i);
        if (!(node->Extent.X > 0.f))
            continue;
        const UBOOL tooWide = state.Right + WidthTolerance < state.X + node->Extent.X;

        if (!node->IsTextNode()) {
            if (tooWide && StringClipMode == CLIP_Wrap) {
                state.X = state.StartX + node->Extent.X;
                state.Y += node->Extent.Y;
                state.LineHeight = node->Extent.Y;
                continue;
            }
            state.X += node->Extent.X;
            if (tooWide && StringClipMode == CLIP_Normal)
                break;
            state.LineHeight = Larger(node->Extent.Y, state.LineHeight);
            if (tooWide && StringClipMode == CLIP_Ellipsis)
                break;
            continue;
        }

        FUIStringNode_Text* const textNode = static_cast<FUIStringNode_Text*>(node);
        const FUIStyleDataContainer& style = *textNode->GetNodeStyleData();
        if (tooWide || node->bForceWrap || textNode->RenderedText.InStr(TEXT("\n")) != -1) {
            parameters.DrawX = state.StartX;
            parameters.DrawXL = state.Right;
            parameters.DrawY = parameters.DrawYL = 0.f;
            parameters.Scaling = node->Scaling;
            parameters.DrawFont = style.DrawFont;

            if (StringClipMode == CLIP_Wrap && node->bForceWrap) {
                state.X = state.StartX + node->Extent.X;
                state.Y += state.LineHeight;
                state.LineHeight = node->Extent.Y;
                StringExtent.X = Larger(StringExtent.X, node->Extent.X);
                continue;
            }
            if (StringClipMode == CLIP_Wrap) {
                TArray<FWrappedStringElement> lines;
                WrapString(parameters, state.X, *textNode->RenderedText, lines);
                StringExtent.X = Larger(StringExtent.X, state.X - state.StartX);
                if (!lines.Num())
                    continue;
                FUIStringNode* const parent = new FUIStringNode_FormattedNodeParent(*textNode);
                parent->CalculateExtent(state.DefaultLineHeight);
                Nodes(i) = parent;
                for (INT line = 0; line < lines.Num(); line++) {
                    const FVector2D& extent = lines(line).LineExtent;
                    // an empty first line only says that the text starts in the next one
                    const UBOOL startsInNextLine = line == 0 && lines(line).Value.Len() == 0 && extent.X == 0.f;
                    if (!startsInNextLine) {
                        FUIStringNode_Text* const child = CreateChild(textNode, parent);
                        child->Extent = extent;
                        child->bForceWrap = line > 0;
                        child->SetRenderedText(*lines(line).Value);
                        Nodes.InsertItem(child, ++i);
                    }
                    StringExtent.X = Larger(StringExtent.X, extent.X);
                    if (line == 0) {
                        if (!startsInNextLine)
                            state.LineHeight = Larger(state.LineHeight, extent.Y);
                        state.Y += state.LineHeight;
                        if (startsInNextLine)
                            state.LineHeight = extent.Y;
                        state.X = state.StartX;
                    } else {
                        if (line < lines.Num() - 1)
                            state.Y += state.LineHeight;
                        state.LineHeight = extent.Y;
                    }
                    if (line < lines.Num() - 1)
                        continue;
                    if (line > 0)
                        state.X = state.StartX + extent.X;
                    else if (i < Nodes.Num() - 1)
                        Nodes(i + 1)->bForceWrap = 1;
                }
                delete node;
                continue;
            }

            if (tooWide && StringClipMode == CLIP_Ellipsis) {
                FUIStringNode* const parent = new FUIStringNode_FormattedNodeParent(*textNode);
                parent->CalculateExtent(state.DefaultLineHeight);
                Nodes(i) = parent;
                FUIStringNode_Text* const dots = CreateChild(textNode, parent);
                dots->SetRenderedText(TEXT("..."));
                dots->CalculateExtent(state.DefaultLineHeight);

                FUIStringNode_Text* const child = CreateChild(textNode, parent);
                FString clipped;
                parameters.DrawX = state.X;
                parameters.DrawXL -= dots->Extent.X;
                ClipString(parameters, *textNode->RenderedText, clipped, style.TextAlignment[UIORIENT_Horizontal]);
                child->SetRenderedText(*clipped);
                child->Extent.X = parameters.DrawXL;
                child->Extent.Y = parameters.DrawYL;
                Nodes.InsertItem(child, ++i);
                Nodes.InsertItem(dots, ++i);
                state.X = dots->Extent.X + state.X + child->Extent.X;
                state.LineHeight = Larger(Larger(child->Extent.Y, dots->Extent.Y), state.LineHeight);
                delete node;
                break;
            }
            if (tooWide && StringClipMode == CLIP_Normal) {
                FString clipped;
                parameters.DrawX = state.X;
                ClipString(parameters, *textNode->RenderedText, clipped, style.TextAlignment[UIORIENT_Horizontal]);
                textNode->SetRenderedText(*clipped);
                node->Extent.X = parameters.DrawXL;
                node->Extent.Y = parameters.DrawYL;
                state.X += node->Extent.X;
                state.LineHeight = Larger(node->Extent.Y, state.LineHeight);
                break;
            }
        }
        state.X += node->Extent.X;
        state.LineHeight = Larger(node->Extent.Y, state.LineHeight);
    }
    // what comes after the cut is not shown
    for (i++; i < Nodes.Num(); i++)
        Nodes(i)->Extent.X = Nodes(i)->Extent.Y = 0.f;

    parameters.DrawX = state.X;
    parameters.DrawY = state.LineHeight + state.Y;
    StringExtent.X = Larger(StringExtent.X, state.X - state.StartX);
    StringExtent.Y = parameters.DrawY;
}

// 82387a38
void UUIString::Render_String(FCanvas* canvas, FRenderParameters& parameters)
{
    if (!Nodes.Num())
        return;
    struct FLine {
        TArray<FUIStringNode*> Nodes;
        FVector2D Extent = {};
    };
    TArray<FLine> lines;
    lines.AddItem(FLine());
    FLOAT x = parameters.DrawX, y = parameters.DrawY;
    for (INT i = 0; i < Nodes.Num(); i++) {
        FUIStringNode* const node = Nodes(i);
        if (i > 0 && StringClipMode == CLIP_Wrap && node->bForceWrap) {
            y += lines(lines.Num() - 1).Extent.Y;
            if (node->Extent.Y + y - parameters.DrawY >= parameters.DrawYL + WidthTolerance)
                break;
            lines.AddItem(FLine());
            x = parameters.DrawX;
        }
        if (node->Extent.X > 0.f && node->Extent.Y > 0.f) {
            FLine& line = lines(lines.Num() - 1);
            line.Nodes.AddItem(node);
            x += node->Extent.X;
            line.Extent.X = Larger(line.Extent.X, x - parameters.DrawX);
            line.Extent.Y = Larger(line.Extent.Y, node->Extent.Y);
        }
    }

    const UUIStyle_Text* const style = GetTextStyle(this);
    FRenderParameters nodeParameters = parameters;
    for (INT i = 0; i < lines.Num(); i++) {
        const FLine& line = lines(i);
        if (!line.Nodes.Num())
            continue;
        BYTE alignment = parameters.TextAlignment[UIORIENT_Horizontal];
        if (alignment == UIALIGN_Default)
            alignment = style->Alignment[UIORIENT_Horizontal];
        if (alignment == UIALIGN_Left)
            nodeParameters.DrawX = parameters.DrawX;
        else if (alignment == UIALIGN_Center)
            nodeParameters.DrawX = parameters.DrawXL * 0.5f - line.Extent.X * 0.5f + parameters.DrawX;
        else if (alignment == UIALIGN_Right)
            nodeParameters.DrawX = parameters.DrawXL - line.Extent.X + parameters.DrawX;
        nodeParameters.DrawYL = line.Extent.Y == 0.f ? parameters.DrawYL / lines.Num() : line.Extent.Y;
        for (INT j = 0; j < line.Nodes.Num(); j++) {
            FUIStringNode* const node = line.Nodes(j);
            nodeParameters.DrawXL = node->Extent.X;
            nodeParameters.ImageExtent = node->Extent;
            node->Render_Node(canvas, nodeParameters);
            nodeParameters.DrawX += nodeParameters.DrawXL;
        }
        nodeParameters.DrawY += line.Extent.Y;
    }
}
