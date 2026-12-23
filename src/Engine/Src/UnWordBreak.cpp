// where text may be broken into lines. in east asian text a line may end after nearly every character,
// except where punctuation has to stay with its neighbour.
#include "UnUIStringTypes.h"
#include <iterator>

struct FBreakRule {
    WORD Character;
    BYTE NotAtLineStart;
    BYTE NotAtLineEnd;
};
static const FBreakRule BreakRules[] = {
    { 0x0021, 1, 0 }, { 0x0022, 1, 1 }, { 0x0024, 0, 1 }, { 0x0025, 1, 0 }, { 0x0027, 1, 1 }, { 0x0028, 0, 1 },
    { 0x0029, 1, 0 }, { 0x002e, 1, 1 }, { 0x002f, 1, 1 }, { 0x003a, 1, 0 }, { 0x003b, 1, 0 }, { 0x003f, 1, 0 },
    { 0x005b, 0, 1 }, { 0x005c, 0, 1 }, { 0x005d, 1, 0 }, { 0x007b, 0, 1 }, { 0x007d, 1, 0 }, { 0x00a3, 0, 1 },
    { 0x00a5, 0, 1 }, { 0x00a7, 0, 1 }, { 0x00b0, 1, 0 }, { 0x00b7, 1, 0 }, { 0x2013, 1, 0 }, { 0x2014, 1, 0 },
    { 0x2018, 0, 1 }, { 0x2019, 1, 1 }, { 0x201c, 0, 1 }, { 0x201d, 1, 0 }, { 0x2025, 1, 0 }, { 0x2026, 1, 0 },
    { 0x2027, 1, 0 }, { 0x2032, 1, 0 }, { 0x2033, 1, 0 }, { 0x2035, 0, 1 }, { 0x2103, 1, 0 }, { 0x2574, 1, 0 },
    { 0x266f, 0, 1 }, { 0x3001, 1, 0 }, { 0x3002, 1, 0 }, { 0x3005, 1, 0 }, { 0x3008, 0, 1 }, { 0x3009, 1, 0 },
    { 0x300a, 0, 1 }, { 0x300b, 1, 0 }, { 0x300c, 0, 1 }, { 0x300d, 1, 0 }, { 0x300e, 0, 1 }, { 0x300f, 1, 0 },
    { 0x3010, 0, 1 }, { 0x3011, 1, 0 }, { 0x3012, 0, 1 }, { 0x3014, 0, 1 }, { 0x3015, 1, 0 }, { 0x301d, 0, 1 },
    { 0x301e, 1, 0 }, { 0x301f, 1, 0 }, { 0x3041, 1, 0 }, { 0x3043, 1, 0 }, { 0x3045, 1, 0 }, { 0x3047, 1, 0 },
    { 0x3049, 1, 0 }, { 0x3063, 1, 0 }, { 0x3083, 1, 0 }, { 0x3085, 1, 0 }, { 0x3087, 1, 0 }, { 0x308e, 1, 0 },
    { 0x309b, 1, 0 }, { 0x309c, 1, 0 }, { 0x309d, 1, 0 }, { 0x309e, 1, 0 }, { 0x30a1, 1, 0 }, { 0x30a3, 1, 0 },
    { 0x30a5, 1, 0 }, { 0x30a7, 1, 0 }, { 0x30a9, 1, 0 }, { 0x30c3, 1, 0 }, { 0x30e3, 1, 0 }, { 0x30e5, 1, 0 },
    { 0x30e7, 1, 0 }, { 0x30ee, 1, 0 }, { 0x30f5, 1, 0 }, { 0x30f6, 1, 0 }, { 0x30fb, 1, 0 }, { 0x30fc, 1, 0 },
    { 0x30fd, 1, 0 }, { 0x30fe, 1, 0 }, { 0xfe50, 1, 0 }, { 0xfe51, 1, 0 }, { 0xfe52, 1, 0 }, { 0xfe54, 1, 0 },
    { 0xfe55, 1, 0 }, { 0xfe56, 1, 0 }, { 0xfe57, 1, 0 }, { 0xfe59, 0, 1 }, { 0xfe5a, 1, 0 }, { 0xfe5b, 0, 1 },
    { 0xfe5c, 1, 0 }, { 0xfe5d, 0, 1 }, { 0xfe5e, 1, 0 }, { 0xff01, 1, 0 }, { 0xff04, 0, 1 }, { 0xff05, 1, 0 },
    { 0xff08, 0, 1 }, { 0xff09, 1, 0 }, { 0xff0c, 1, 0 }, { 0xff0e, 1, 0 }, { 0xff1a, 1, 0 }, { 0xff1b, 1, 0 },
    { 0xff1f, 1, 0 }, { 0xff20, 0, 1 }, { 0xff3b, 0, 1 }, { 0xff3d, 1, 0 }, { 0xff5b, 0, 1 }, { 0xff5d, 1, 0 },
    { 0xffe0, 1, 1 }, { 0xffe1, 0, 1 }, { 0xffe5, 0, 1 }, { 0xffe6, 0, 1 }, { 0x0000, 0, 1 },
};

static const FBreakRule* FindBreakRule(TCHAR character)
{
    INT low = 0, high = static_cast<INT>(std::size(BreakRules)) - 1;
    while (low <= high) {
        const INT middle = (high - low) / 2 + low;
        if (BreakRules[middle].Character == character)
            return &BreakRules[middle];
        if (character < BreakRules[middle].Character)
            high = middle - 1;
        else
            low = middle + 1;
    }
    return nullptr;
}

// 82213d60
static UBOOL IsForbiddenAtLineStart(TCHAR character)
{
    const FBreakRule* const rule = FindBreakRule(character);
    return rule && rule->NotAtLineStart;
}

// 82213dc8
static UBOOL IsForbiddenAtLineEnd(TCHAR character)
{
    const FBreakRule* const rule = FindBreakRule(character);
    return rule && rule->NotAtLineEnd;
}

// 82213e30
static UBOOL IsEastAsian(TCHAR character)
{
    return (character >= 0x1100 && character <= 0x11ff) || (character >= 0x3000 && character <= 0xd7af) || (character >= 0xf900 && character <= 0xfaff)
        || (character >= 0xff00 && character <= 0xffdc);
}

// 822186e0
static UBOOL CanBreakBetween(TCHAR last, TCHAR next)
{
    const UBOOL allowed = next == '\t' || next == '\r' || next == ' ' || next == 0x3000 || IsEastAsian(next) || IsEastAsian(last) || last == '-';
    return allowed && !IsForbiddenAtLineStart(next) && !IsForbiddenAtLineEnd(last);
}

// 8256da38: the start of the word after the one at start. -1 at the end of the text.
INT FindWordBreak(const TCHAR* text, INT start)
{
    if (!text || start < 0 || !text[start])
        return -1;
    INT i = start + 1;
    while (text[i] && !CanBreakBetween(text[i - 1], text[i]))
        i++;
    while (text[i] == ' ' || text[i] == '\t')
        i++;
    return i;
}
