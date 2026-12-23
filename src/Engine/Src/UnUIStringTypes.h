// what the files of the ui strings share: sizes of text, line breaks and the state of a string while it is laid out
#pragma once
#include "UnUI.h"

// where the next node goes while a string is laid out. Right is a position, not a width.
struct FStringFormatState {
    FRenderParameters* Parameters;
    FLOAT X, Y;
    FLOAT Right;
    FLOAT Height;
    FLOAT LineHeight;
    FLOAT StartX, StartY;
    FLOAT DefaultLineHeight;
};

void GetFontDefaultCharSize(const UFont& font, FLOAT& width, FLOAT& height);               // 82385ce8
void StringSize(FRenderParameters& parameters, const TCHAR* text);                         // 82385590
void ClipString(FRenderParameters& parameters, const TCHAR* text, FString& clipped, BYTE alignment); // 82385770
void WrapString(FRenderParameters& parameters, FLOAT firstLineX, const TCHAR* text, TArray<FWrappedStringElement>& lines); // 82385f80
INT FindWordBreak(const TCHAR* text, INT start);                                           // 8256da38
UBOOL ContainsMarkup(const FString& text, UBOOL bIgnoreMarkup);                            // 82385308
FUIStringNode* CreateStringNode(const FString& sourceText, const FUIProviderFieldValue& value); // 822be4a0
FArchive& operator<<(FArchive& ar, FUIStringNode* node);                                   // 82388cc8

// the second one also when the values cannot be compared
inline FLOAT Larger(FLOAT a, FLOAT b) { return a - b >= 0.f ? a : b; }

// the style of text for the current state
inline const UUIStyle_Text* GetTextStyle(const UUIString* string) { return Cast<UUIStyle_Text>(string->DefaultStringStyle->TextStyle.GetStyleData()); }
