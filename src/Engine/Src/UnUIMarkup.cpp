// splits the text of widgets into plain text and markup.
#include "UnUIMarkup.h"
#include "UnUIStringTypes.h"

// 82337280: a backslash hides the character after it
static const TCHAR* FindCharacter(const TCHAR* text, TCHAR character)
{
    if (!text)
        return nullptr;
    UBOOL bEscaped = 0;
    for (; *text; text++) {
        if (bEscaped)
            bEscaped = 0;
        else if (*text == '\\')
            bEscaped = 1;
        else if (*text == character)
            return text;
    }
    return nullptr;
}

// character 2 starts an inline value and 3 ends it, whether markup counts or not
constexpr TCHAR InlineStart = 2;
constexpr TCHAR InlineEnd = 3;

// 823372e0
static const TCHAR* FindMarkupStart(const TCHAR* text, UBOOL bIgnoreMarkup)
{
    const TCHAR* const tag = bIgnoreMarkup == 1 ? nullptr : FindCharacter(text, '<');
    const TCHAR* const value = FindCharacter(text, InlineStart);
    return tag && (!value || tag <= value) ? tag : value;
}

// 82337358
UBOOL FUITextChunk::ProcessChunk(const TCHAR*& text, UBOOL bIgnoreMarkup)
{
    const TCHAR* const end = FindMarkupStart(text, bIgnoreMarkup ? 1 : 0);
    if (end) {
        Text = FString(static_cast<INT>(end - text), text);
        text = end;
    } else {
        Text = text;
        text += appStrlen(text);
    }
    return 1;
}

// 823375d8
UBOOL FUIMarkupChunk::ProcessChunk(const TCHAR*& text, UBOOL bIgnoreMarkup)
{
    TCHAR last = InlineEnd;
    if (*text != InlineStart) {
        if (bIgnoreMarkup)
            return 0;
        last = '>';
    }
    const TCHAR* const end = FindCharacter(text, last);
    if (!end)
        return 0;
    Text = FString(static_cast<INT>(end + 1 - text), text);
    text = end + 1;
    SplitMarkup();
    return 1;
}

// 823374a8: without a colon it is the name of a modifier, and that goes into the tag alone
void FUIMarkupChunk::SplitMarkup()
{
    if (!Text.Len())
        return;
    const TCHAR* const start = *Text + 1;
    if (const TCHAR* const colon = FindCharacter(start, ':')) {
        DataStoreTag = FString(static_cast<INT>(colon - start), start);
        DataStorePath = FString(appStrlen(colon + 1) - 1, colon + 1);
    } else
        DataStoreTag = FString(Text.Len() - 2, start);
}

// 82337698
UBOOL FUIMarkupChunk::GetDataStoreMarkup(FString& dataStoreTag, FString& path) const
{
    if (!DataStoreTag.Len() || !DataStorePath.Len())
        return 0;
    dataStoreTag = DataStoreTag;
    path = DataStorePath;
    return 1;
}

// 82337728
FUITextChunk* FUIStringParser::CreateChunk() const
{
    if (!Current || !*Current)
        return nullptr;
    if (*Current == InlineStart || (!IgnoreMarkup && *Current == '<'))
        return new FUIMarkupChunk;
    return new FUITextChunk;
}

// 82337828: stops at markup that has no end
FUIStringParser::FUIStringParser(const FString& text, UBOOL bIgnoreMarkup) : Current(*text), IgnoreMarkup(bIgnoreMarkup)
{
    while (FUITextChunk* const chunk = CreateChunk()) {
        if (!chunk->ProcessChunk(Current, IgnoreMarkup)) {
            delete chunk;
            return;
        }
        Chunks.AddItem(chunk);
    }
}

// 82555230
FUIStringParser::~FUIStringParser()
{
    for (INT i = 0; i < Chunks.Num(); i++)
        delete Chunks(i);
}

// 82385308
UBOOL ContainsMarkup(const FString& text, UBOOL bIgnoreMarkup)
{
    const TCHAR* const start = FindMarkupStart(*text, bIgnoreMarkup);
    return start && FindCharacter(start, bIgnoreMarkup ? InlineEnd : '>');
}

// 823893f0: text of the form <...> that shows nothing because it only changes the style of what follows
UBOOL FUIStringNode_Text::IsModifierNode() const
{
    if (SourceText.Len() == 0 || RenderedText.Len() > 0)
        return 0;
    const TCHAR* const start = FindMarkupStart(*SourceText, 0);
    return start && FindCharacter(start, '>');
}
