// the dynamic array and the string.
#pragma once

#include <new>
#include <cstdarg>
#include <cstring>
#include <utility>

#include "UnMemory.h"

// an array of elements of a size given with each call
struct FArray {
    void* Data = nullptr;
    INT ArrayNum = 0;
    INT ArrayMax = 0;

    INT Num() const { return ArrayNum; }

    void Realloc(INT elementSize, DWORD alignment);
    // adds room for count elements and returns the index of the first
    INT Add(INT count, INT elementSize, DWORD alignment);
    void Remove(INT index, INT count, INT elementSize, DWORD alignment);
};

template <class T>
struct TArray : FArray {
    TArray() = default;
    TArray(const TArray& other) { CopyFrom(other); }
    TArray(TArray&& other) noexcept { Swap(other); }
    ~TArray() { Free(); }
    TArray& operator=(const TArray& other)
    {
        if (this != &other) {
            Free();
            CopyFrom(other);
        }
        return *this;
    }
    TArray& operator=(TArray&& other) noexcept
    {
        Swap(other);
        return *this;
    }

    T* GetData() { return static_cast<T*>(Data); }
    const T* GetData() const { return static_cast<const T*>(Data); }
    T& operator()(INT i) { return GetData()[i]; }
    const T& operator()(INT i) const { return GetData()[i]; }

    // new elements start zeroed
    INT AddZeroed(INT count = 1)
    {
        const INT index = FArray::Add(count, sizeof(T), DEFAULT_ALIGNMENT);
        memset(static_cast<void*>(GetData() + index), 0, count * sizeof(T));
        return index;
    }
    INT AddItem(const T& item)
    {
        T copy(item);
        const INT index = FArray::Add(1, sizeof(T), DEFAULT_ALIGNMENT);
        new (GetData() + index) T(std::move(copy));
        return index;
    }
    void Remove(INT index, INT count = 1)
    {
        for (INT i = index; i < index + count; i++)
            GetData()[i].~T();
        FArray::Remove(index, count, sizeof(T), DEFAULT_ALIGNMENT);
    }
    // removes everything and leaves room for slack elements
    void Empty(INT slack = 0)
    {
        for (INT i = 0; i < ArrayNum; i++)
            GetData()[i].~T();
        ArrayNum = 0;
        if (ArrayMax != slack) {
            ArrayMax = slack;
            Realloc(sizeof(T), DEFAULT_ALIGNMENT);
        }
    }

private:
    void Swap(TArray& other)
    {
        std::swap(Data, other.Data);
        std::swap(ArrayNum, other.ArrayNum);
        std::swap(ArrayMax, other.ArrayMax);
    }
    void Free()
    {
        for (INT i = 0; i < ArrayNum; i++)
            GetData()[i].~T();
        if (Data)
            appFree(Data);
        Data = nullptr;
        ArrayNum = ArrayMax = 0;
    }
    void CopyFrom(const TArray& other)
    {
        ArrayMax = other.ArrayNum;
        Realloc(sizeof(T), DEFAULT_ALIGNMENT);
        for (INT i = 0; i < other.ArrayNum; i++)
            new (GetData() + i) T(other(i));
        ArrayNum = other.ArrayNum;
    }
};

TCHAR appToUpper(TCHAR c);
TCHAR appToLower(TCHAR c);
INT appStrlen(const TCHAR* s);
INT appStrcmp(const TCHAR* a, const TCHAR* b);
// ignores the case of a to z
INT appStricmp(const TCHAR* a, const TCHAR* b);
const TCHAR* appStrstr(const TCHAR* s, const TCHAR* find);

// characters with their terminator, or an empty array for an empty string
struct FString : TArray<TCHAR> {
    FString() = default;
    FString(const TCHAR* s);
    // at most count characters of s
    FString(INT count, const TCHAR* s);
    FString& operator=(const TCHAR* s);

    const TCHAR* operator*() const { return ArrayNum ? GetData() : TEXT(""); }
    INT Len() const { return ArrayNum ? ArrayNum - 1 : 0; }

    FString& operator+=(const TCHAR* s);
    FString operator+(const TCHAR* s) const;
    FString Left(INT count) const;
    FString Right(INT count) const;
    FString Mid(INT start, INT count = INT32_MAX) const;
    FString Caps() const;
    FString Locs() const;
    FString Reverse() const;
    // the index of the first find, or -1
    INT InStr(const TCHAR* find, UBOOL ignoreCase = 0) const;
};
