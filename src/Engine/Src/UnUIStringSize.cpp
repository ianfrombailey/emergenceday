// measures text, cuts it to a width and breaks it into lines
#include "UnUIStringTypes.h"

constexpr TCHAR MissingCharacter = 0x7f;

TCHAR UFont::RemapChar(TCHAR character) const
{
    if (IsRemapped) {
        const WORD* const index = CharRemap.Find(static_cast<WORD>(character));
        return index ? static_cast<TCHAR>(*index) : MissingCharacter;
    }
    return character < Characters.Num() && Characters(character).VSize ? character : MissingCharacter;
}

void UFont::GetCharSize(TCHAR character, FLOAT& width, FLOAT& height) const
{
    width = height = 0.f;
    const INT index = RemapChar(character);
    if (index >= Characters.Num())
        return;
    const FFontCharacter& data = Characters(index);
    if (data.TextureIndex < Textures.Num() && Textures(data.TextureIndex)) {
        width = static_cast<FLOAT>(data.USize);
        height = static_cast<FLOAT>(data.VSize);
    }
}

// 82385ce8
void GetFontDefaultCharSize(const UFont& font, FLOAT& width, FLOAT& height)
{
    font.GetCharSize('\n', width, height);
    if (width == 0.f)
        font.GetCharSize('A', width, height);
}

static FLOAT GetFontLineHeight(const UFont& font)
{
    FLOAT width, height;
    font.GetCharSize('0', width, height);
    if (width == 0.f)
        font.GetCharSize('A', width, height);
    return height;
}

// 823867f8
FLOAT UUIString::GetDefaultLineHeight()
{
    const UUIStyle_Text* const style = GetTextStyle(this);
    return style && style->StyleFont ? GetFontLineHeight(*style->StyleFont) : 0.f;
}

// 82385590
void StringSize(FRenderParameters& parameters, const TCHAR* text)
{
    parameters.DrawXL = parameters.DrawYL = 0.f;
    const UFont* const font = parameters.DrawFont;
    if (!font)
        return;
    for (; *text; text++) {
        FLOAT width, height;
        font->GetCharSize(*text, width, height);
        if (text[1])
            width += font->Kerning;
        parameters.DrawXL += parameters.Scaling.X * width;
        parameters.DrawYL = Larger(parameters.DrawYL, parameters.Scaling.Y * height);
    }
}

// 82385770: with right alignment the end of the text is kept
void ClipString(FRenderParameters& parameters, const TCHAR* text, FString& clipped, BYTE alignment)
{
    if (!*text)
        return;
    const UBOOL fromEnd = alignment != UIALIGN_Left && alignment != UIALIGN_Center;
    const UFont& font = *parameters.DrawFont;
    FLOAT lineHeight = GetFontLineHeight(font) * parameters.Scaling.Y;
    const FLOAT space = parameters.DrawXL - parameters.DrawX;
    parameters.DrawXL = parameters.DrawYL = 0.f;
    clipped = FString();

    const INT length = appStrlen(text);
    FLOAT used = 0.f;
    for (INT i = 0; i < length; i++) {
        const INT index = fromEnd ? length - 1 - i : i;
        FLOAT width, height;
        font.GetCharSize(text[index], width, height);
        if (space < width + used)
            break;
        // from the end the console also looks at the character in front of the text, which is not part of it
        if (i + 1 < length || fromEnd)
            width += font.Kerning;
        used += parameters.Scaling.X * width;
        lineHeight = Larger(lineHeight, parameters.Scaling.Y * height);
        clipped.AppendChar(text[index]);
    }
    if (alignment == UIALIGN_Right && clipped.Len() > 0) {
        FString turned;
        for (INT i = clipped.Len() - 1; i >= 0; i--)
            turned.AppendChar((*clipped)[i]);
        clipped = turned;
    }
    parameters.DrawXL = used;
    parameters.DrawYL = lineHeight;
}

static void AddLine(TArray<FWrappedStringElement>& lines, const FString& text, FLOAT width, FLOAT height)
{
    FWrappedStringElement line;
    line.Value = text;
    line.LineExtent.X = width;
    line.LineExtent.Y = height;
    lines.AddItem(line);
}

// 82385f80: breaks text at words, and inside a word that is wider than a whole line.
// the first line starts at firstLineX, behind what is already there.
void WrapString(FRenderParameters& parameters, FLOAT firstLineX, const TCHAR* text, TArray<FWrappedStringElement>& lines)
{
    if (!*text)
        return;
    const FLOAT left = parameters.DrawX, right = parameters.DrawXL;
    const FLOAT bottom = parameters.DrawYL == 0.f ? 3.4028234663852886e+38f : parameters.DrawY + parameters.DrawYL;
    const FLOAT lowest = bottom + 0.25f;
    const UFont& font = *parameters.DrawFont;
    FLOAT defaultWidth, defaultHeight;
    GetFontDefaultCharSize(font, defaultWidth, defaultHeight);
    defaultWidth *= parameters.Scaling.X;
    defaultHeight *= parameters.Scaling.Y;

    UBOOL behindOtherText = firstLineX != left;
    INT wordEnd = FindWordBreak(text, 0);
    INT lineStart = 0;
    while (text[lineStart]) {
        for (; text[lineStart] == '\n'; lineStart++) {
            if (parameters.DrawY + defaultHeight > lowest)
                return;
            AddLine(lines, TEXT(""), defaultWidth, defaultHeight);
            parameters.DrawY += defaultHeight;
            firstLineX = left;
            behindOtherText = 0;
        }

        // the words that fit. the height of a line also counts the first character that does not fit.
        INT end = lineStart, characters = 0;
        FLOAT x = firstLineX, height = 0.f, heightBefore = 0.f, lastWidth = 0.f;
        FLOAT lineWidth = 0.f, lineHeight = 0.f;
        UBOOL fits = 0;
        while (wordEnd != -1) {
            UBOOL newLine = 0, full = 0;
            for (INT i = end; i < wordEnd; i++) {
                if (text[i] == '\n') {
                    end = i;
                    newLine = 1;
                    break;
                }
                FLOAT charHeight;
                font.GetCharSize(text[i], lastWidth, charHeight);
                if (text[i + 1])
                    lastWidth += font.Kerning;
                x += parameters.Scaling.X * lastWidth;
                height = Larger(height, parameters.Scaling.Y * charHeight);
                if (x > right && text[i] != ' ' && text[i] != '\t') {
                    full = 1;
                    break;
                }
                heightBefore = height;
                characters++;
            }
            if (full)
                break;
            fits = 1;
            lineWidth = x - firstLineX;
            lineHeight = height;
            if (newLine)
                break;
            end = wordEnd;
            wordEnd = FindWordBreak(text, wordEnd);
        }
        if (parameters.DrawY + lineHeight > lowest)
            return;

        INT count = end - lineStart;
        if (!fits && behindOtherText) {
            // nothing fits behind the other text: go on in the next line
            AddLine(lines, TEXT(""), 0.f, defaultHeight);
            count = 0;
            parameters.DrawY += defaultHeight;
        } else if (!fits && !characters) {
            if (!text[lineStart])
                return;
            AddLine(lines, Printf(TEXT("%c"), text[lineStart]), x, height);
            lineStart++;
            parameters.DrawY += height;
        } else {
            if (!count) {
                count = characters;
                lineHeight = heightBefore;
                lineWidth = x - parameters.Scaling.X * lastWidth;
            }
            AddLine(lines, FString(text + lineStart).Left(count), lineWidth, lineHeight);
            parameters.DrawY += height;
        }
        firstLineX = left;
        behindOtherText = 0;
        lineStart += count;
        if (text[lineStart] == '\n')
            lineStart++;
    }
}
