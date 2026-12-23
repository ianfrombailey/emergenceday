// takes words and values out of console commands and command lines.
#pragma once

#include "UnObjBase.h"
#include "UnInit.h"
#include "UnMisc.h"

// the next word, or a text in quotes, with at most maxLength - 1 characters. 0 when it is empty.
// with useEscape a backslash in quotes takes the next character as it is.
UBOOL ParseToken(const TCHAR** stream, TCHAR* result, INT maxLength, UBOOL useEscape);  // 8232e220
UBOOL ParseToken(const TCHAR** stream, FString& result, UBOOL useEscape);               // 8232e380
FString ParseToken(const TCHAR** stream, UBOOL useEscape);                              // 8232e4f0
UBOOL Parse(const TCHAR* stream, const TCHAR* match, FString& value);                   // 8232dde8
// On, True, the localized word for true and 1 are true, anything else is false
UBOOL ParseUBOOL(const TCHAR* stream, const TCHAR* match, UBOOL& value);                // 8232df88
// cuts a text at every separator. cullEmpty leaves the empty parts out.
INT ParseIntoArray(const FString& text, TArray<FString>& parts, const TCHAR* separator, UBOOL cullEmpty); // 8232aee8

// the object of this name, null for "None". 0 when there is no such object.
UBOOL FindNamedObject(UClass* type, UObject*& object, UObject* outer, const TCHAR* name); // 8232de68

// 822b8388, 822b83f0: the same for the name after a word like "outer="
template <class T>
UBOOL ParseObject(const TCHAR* stream, const TCHAR* match, T*& object, UObject* outer)
{
    TCHAR name[1024];
    UObject* found = nullptr;
    if (!Parse(stream, match, name, 1024) || !FindNamedObject(T::StaticClass(), found, outer, name))
        return 0;
    object = static_cast<T*>(found);
    return 1;
}
