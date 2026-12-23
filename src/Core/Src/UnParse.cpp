#include "UnParse.h"

#include "UnClass.h"

static UBOOL IsBlank(TCHAR c) { return c == ' ' || c == '\t'; }

// calls add for each character of the next word
template <class F>
static void ScanToken(const TCHAR** stream, UBOOL useEscape, F add)
{
    const TCHAR*& p = *stream;
    while (IsBlank(*p))
        p++;
    if (*p == '"') {
        p++;
        while (*p && *p != '"') {
            TCHAR c = *p++;
            if (c == '\\' && useEscape) {
                c = *p++;
                if (!c)
                    break;
            }
            if (!add(c))
                break;
        }
        if (*p == '"')
            p++;
    } else
        for (; *p && !IsBlank(*p); p++)
            add(*p);
}

UBOOL ParseToken(const TCHAR** stream, TCHAR* result, INT maxLength, UBOOL useEscape)
{
    INT length = 0;
    ScanToken(stream, useEscape, [&](TCHAR c) {
        if (length + 1 < maxLength)
            result[length++] = c;
        return length + 1 < maxLength;
    });
    result[length] = 0;
    return length != 0;
}

UBOOL ParseToken(const TCHAR** stream, FString& result, UBOOL useEscape)
{
    result.Empty();
    ScanToken(stream, useEscape, [&](TCHAR c) {
        result.AppendChar(c);
        return true;
    });
    return result.Len() > 0;
}

FString ParseToken(const TCHAR** stream, UBOOL)
{
    TCHAR text[1024];
    return ParseToken(stream, text, 1024, 0) ? FString(text) : FString();
}

UBOOL Parse(const TCHAR* stream, const TCHAR* match, FString& value)
{
    TCHAR text[4096];
    if (!Parse(stream, match, text, 4096))
        return 0;
    value = text;
    return 1;
}

UBOOL ParseUBOOL(const TCHAR* stream, const TCHAR* match, UBOOL& value)
{
    TCHAR text[16];
    if (!Parse(stream, match, text, 16))
        return 0;
    value = !appStricmp(text, TEXT("On")) || !appStricmp(text, TEXT("True")) || !appStricmp(text, GTrueText) || !appStricmp(text, TEXT("1"));
    return 1;
}

INT ParseIntoArray(const FString& text, TArray<FString>& parts, const TCHAR* separator, UBOOL cullEmpty)
{
    parts.Empty();
    const TCHAR* rest = *text;
    const INT length = appStrlen(separator);
    while (const TCHAR* found = appStrstr(rest, separator)) {
        parts.AddItem(FString(static_cast<INT>(found - rest), rest));
        rest = found + length;
    }
    parts.AddItem(FString(rest));
    if (cullEmpty)
        for (INT i = parts.Num() - 1; i >= 0; i--)
            if (!parts(i).Len())
                parts.Remove(i);
    return parts.Num();
}

UBOOL FindNamedObject(UClass* type, UObject*& object, UObject* outer, const TCHAR* name)
{
    UObject* found = nullptr;
    if (appStricmp(name, TEXT("NONE"))) {
        found = UObject::StaticFindObject(type, outer, name);
        if (!found)
            return 0;
    }
    object = found;
    return 1;
}
