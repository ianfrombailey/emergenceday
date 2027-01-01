// the dynamic array and the string.
#include "UnTemplate.h"

#include "Crt.h"

#include <cstring>

// 82170408
void FArray::Realloc(INT elementSize, DWORD alignment)
{
    if (Data || ArrayMax)
        Data = appRealloc(Data, ArrayMax * elementSize, alignment);
}

// 82170398
INT FArray::Add(INT count, INT elementSize, DWORD alignment)
{
    const INT index = ArrayNum;
    ArrayNum += count;
    if (ArrayNum > ArrayMax) {
        // port: a large array made in one go takes its own size, a third more in one piece is hard to find late in a session
        const bool isWhole = !ArrayMax && count > 1 && static_cast<size_t>(count) * elementSize >= 0x10000;
        ArrayMax = isWhole ? ArrayNum : ArrayNum + 3 * ArrayNum / 8 + 32;
        Realloc(elementSize, alignment);
    }
    return index;
}

// 8232ad68
void FArray::Insert(INT index, INT count, INT elementSize, DWORD alignment)
{
    const INT old = Add(count, elementSize, alignment);
    BYTE* data = static_cast<BYTE*>(Data);
    memmove(data + static_cast<size_t>(index + count) * elementSize, data + static_cast<size_t>(index) * elementSize,
            static_cast<size_t>(old - index) * elementSize);
}

void FArray::Remove(INT index, INT count, INT elementSize, DWORD alignment)
{
    if (count) {
        BYTE* data = static_cast<BYTE*>(Data);
        memmove(data + static_cast<size_t>(index) * elementSize, data + static_cast<size_t>(index + count) * elementSize,
                static_cast<size_t>(ArrayNum - index - count) * elementSize);
    }
    ArrayNum -= count;
    // gives memory back once there is a lot of slack
    const INT slack = ArrayMax - ArrayNum;
    if ((3 * ArrayNum < 2 * ArrayMax || slack * elementSize >= 0x4000) && (slack > 64 || ArrayNum == 0)) {
        ArrayMax = ArrayNum;
        Realloc(elementSize, alignment);
    }
}

// 82213ea0: windows latin characters
TCHAR appToUpper(TCHAR c)
{
    if (c == 0xff)
        return 0x9f;
    if (c == 0x9c)
        return 0x8c;
    if (c == 0xf0 || c == 0xf7)
        return c;
    return (c >= 'a' && c <= 'z') || (c >= 0xe0 && c <= 0xfe) ? c - 0x20 : c;
}

// 82318230
TCHAR appToLower(TCHAR c)
{
    if (c == 0x9f)
        return 0xff;
    if (c == 0x8c)
        return 0x9c;
    if (c == 0xd0)
        return c;
    return (c >= 'A' && c <= 'Z') || (c >= 0xc0 && c <= 0xde) ? c + 0x20 : c;
}

// 828d05e0
INT appStrlen(const TCHAR* s)
{
    INT length = 0;
    while (s[length])
        length++;
    return length;
}

// 828d1c58
INT appStrcmp(const TCHAR* a, const TCHAR* b)
{
    while (*a && *a == *b)
        a++, b++;
    return *a < *b ? -1 : *a > *b;
}

// 828d0320
INT appStricmp(const TCHAR* a, const TCHAR* b)
{
    const auto lower = [](TCHAR c) { return c >= 'A' && c <= 'Z' ? c + 0x20 : c; };
    while (*a && lower(*a) == lower(*b))
        a++, b++;
    return lower(*a) - lower(*b);
}

// 828d1ca0
const TCHAR* appStrstr(const TCHAR* s, const TCHAR* find)
{
    if (!*find)
        return s;
    for (; *s; s++) {
        INT i = 0;
        while (find[i] && s[i] == find[i])
            i++;
        if (!find[i])
            return s;
    }
    return nullptr;
}

// 821704f8
FString::FString(const TCHAR* s)
{
    ArrayNum = ArrayMax = *s ? appStrlen(s) + 1 : 0;
    Realloc(sizeof(TCHAR), DEFAULT_ALIGNMENT);
    if (ArrayNum)
        memcpy(Data, s, ArrayNum * sizeof(TCHAR));
}

// 821beee8
FString::FString(INT count, const TCHAR* s)
{
    ArrayNum = ArrayMax = count ? count + 1 : 0;
    Realloc(sizeof(TCHAR), DEFAULT_ALIGNMENT);
    if (!ArrayNum)
        return;
    INT i = 0;
    for (; i < count && s[i]; i++)
        GetData()[i] = s[i];
    memset(GetData() + i, 0, (ArrayNum - i) * sizeof(TCHAR));
}

// 821708a0
FString& FString::operator=(const TCHAR* s)
{
    if (GetData() == s)
        return *this;
    ArrayNum = ArrayMax = *s ? appStrlen(s) + 1 : 0;
    Realloc(sizeof(TCHAR), DEFAULT_ALIGNMENT);
    if (ArrayNum)
        memcpy(Data, s, ArrayNum * sizeof(TCHAR));
    return *this;
}

// 82170720
FString& FString::operator+=(const TCHAR* s)
{
    if (!*s)
        return *this;
    // the new text goes over the old terminator
    const INT length = appStrlen(s), end = Len();
    Add(ArrayNum ? length : length + 1, sizeof(TCHAR), DEFAULT_ALIGNMENT);
    memcpy(GetData() + end, s, (length + 1) * sizeof(TCHAR));
    return *this;
}

// 821b8270
FString FString::operator+(const TCHAR* s) const
{
    FString result(*this);
    result += s;
    return result;
}

// 822b9280
FString FString::Left(INT count) const { return FString(count < 0 ? 0 : count < Len() ? count : Len(), **this); }

// 82214118
FString FString::Right(INT count) const { return FString(**this + Len() - (count < 0 ? 0 : count < Len() ? count : Len())); }

// 822c87a0
UBOOL FString::Split(const FString& separator, FString* left, FString* right, UBOOL fromRight) const
{
    const INT at = InStr(*separator, fromRight);
    if (at < 0)
        return 0;
    const FString text = *this;
    if (left)
        *left = text.Left(at);
    if (right)
        *right = text.Mid(at + separator.Len());
    return 1;
}

// 821bed20: start and count are unsigned here, so negative ones run to the end
FString FString::Mid(INT start, INT count) const
{
    const DWORD length = Len(), first = static_cast<DWORD>(start), end = first + static_cast<DWORD>(count);
    const DWORD from = first < length ? first : length;
    const DWORD to = end < from ? from : end < length ? end : length;
    return FString(static_cast<INT>(to - from), **this + from);
}

// 82318448
FString FString::Caps() const
{
    FString result(**this);
    for (INT i = 0; i < result.ArrayNum; i++)
        result(i) = appToUpper(result(i));
    return result;
}

// 823181b0
FString FString::Locs() const
{
    FString result(**this);
    for (INT i = 0; i < result.ArrayNum; i++)
        result(i) = appToLower(result(i));
    return result;
}

// 82334d40
FString FString::Reverse() const
{
    FString result;
    for (INT i = Len() - 1; i >= 0; i--)
        result += *Mid(i, 1);
    return result;
}

// 828d4f68
INT appStrnicmp(const TCHAR* a, const TCHAR* b, INT count)
{
    for (; count > 0; a++, b++, count--) {
        const INT difference = appToLower(*a) - appToLower(*b);
        if (difference || !*a)
            return difference;
    }
    return 0;
}

// 821bedd0
INT FString::InStr(const TCHAR* find, UBOOL fromRight, UBOOL ignoreCase) const
{
    if (ignoreCase)
        return Caps().InStr(*FString(find).Caps(), fromRight);
    const TCHAR* text = **this;
    if (!fromRight) {
        const TCHAR* found = appStrstr(text, find);
        return found ? static_cast<INT>(found - text) : -1;
    }
    const INT findLength = appStrlen(find);
    for (INT i = appStrlen(text) - findLength; i >= 0; i--) {
        INT j = 0;
        while (j < findLength && text[i + j] == find[j])
            j++;
        if (j == findLength)
            return i;
    }
    return -1;
}

FString Printf(const TCHAR* format, ...)
{
    TCHAR* buffer = nullptr;
    INT length = -1;
    for (INT size = 1024; length == -1; size *= 2) {
        buffer = static_cast<TCHAR*>(appRealloc(buffer, size * sizeof(TCHAR)));
        va_list args;
        va_start(args, format);
        length = CrtVsnwprintf(buffer, size - 1, format, args);
        va_end(args);
    }
    buffer[length] = 0;
    FString result(buffer);
    appFree(buffer);
    return result;
}

// 82334e90
FString& FString::AppendChar(TCHAR c)
{
    if (!c)
        return *this;
    const INT end = Len();
    AddZeroed(ArrayNum ? 1 : 2);
    (*this)(end) = c;
    return *this;
}

// 8232b358: quotes that have no backslash yet get one
FString FString::ReplaceQuotesWithEscapedQuotes() const
{
    FString result;
    bool escaped = false;
    for (const TCHAR* s = **this; *s; s++) {
        if (escaped)
            escaped = false;
        else if (*s == '\\')
            escaped = true;
        else if (*s == '"')
            result.AppendChar('\\');
        result.AppendChar(*s);
    }
    return result;
}

// 821707c0
UBOOL FString::operator==(const FString& other) const { return !appStricmp(**this, *other); }

// 8232b250
FString FString::Replace(const TCHAR* from, const TCHAR* to) const
{
    FString result;
    const TCHAR* rest = **this;
    while (const TCHAR* found = Len() ? appStrstr(rest, from) : nullptr) {
        result += *FString(static_cast<INT>(found - rest), rest);
        result += to;
        rest = found + appStrlen(from);
    }
    result += rest;
    return result;
}

FString FString::TrimQuotes() const
{
    const INT length = Len();
    INT count = length;
    const UBOOL first = length > 0 && GetData()[0] == '"';
    if (first)
        count--;
    if (length > 1 && GetData()[length - 1] == '"')
        count--;
    return Mid(first, count);
}
