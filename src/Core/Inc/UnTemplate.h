// the dynamic array and the string.
#pragma once

#include <new>
#include <cstdarg>
#include <cstring>
#include <utility>

#include "UnMemory.h"

// asks a constructor to leave its memory alone, for members of objects that already hold their defaults
enum ENoInit { NoInit };

// the next multiple of alignment, a power of two
inline INT Align(INT value, INT alignment) { return (value + alignment - 1) & ~(alignment - 1); }

// an array of elements of a size given with each call
struct FArray {
    void* Data;
    INT ArrayNum;
    INT ArrayMax;

    FArray() : Data(nullptr), ArrayNum(0), ArrayMax(0) {}
    FArray(ENoInit) {}

    INT Num() const { return ArrayNum; }

    void Realloc(INT elementSize, DWORD alignment);
    // adds room for count elements and returns the index of the first
    INT Add(INT count, INT elementSize, DWORD alignment);
    // makes room for count elements before the one at index
    void Insert(INT index, INT count, INT elementSize, DWORD alignment); // 821946a0
    void Remove(INT index, INT count, INT elementSize, DWORD alignment);
};

// 82493f08: mixes two hashes
inline DWORD HashCombine(DWORD c, DWORD a)
{
    DWORD b = 0x9e3779b9;
    c = (c - a) ^ a >> 13;
    b = (b - c - a) ^ c << 8;
    a = (a - b - c) ^ b >> 13;
    c = (c - b - a) ^ a >> 12;
    b = (b - c - a) ^ c << 16;
    a = (a - b - c) ^ b >> 5;
    c = (c - b - a) ^ a >> 3;
    b = (b - c - a) ^ c << 10;
    return (a - b - c) ^ b >> 15;
}

template <class T>
struct TArray : FArray {
    TArray() = default;
    TArray(ENoInit) : FArray(NoInit) {}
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
    // -1 when it is not in the array
    INT FindItem(const T& item) const
    {
        for (INT i = 0; i < ArrayNum; i++)
            if ((*this)(i) == item)
                return i;
        return -1;
    }
    void InsertItem(const T& item, INT index)
    {
        FArray::Insert(index, 1, sizeof(T), DEFAULT_ALIGNMENT);
        new (GetData() + index) T(item);
    }
    INT AddUniqueItem(const T& item)
    {
        const INT index = FindItem(item);
        return index == -1 ? AddItem(item) : index;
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
    // gives back the room that is not used
    void Shrink()
    {
        if (ArrayMax != ArrayNum) {
            ArrayMax = ArrayNum;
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
// ignores the case and stops after count characters
INT appStrnicmp(const TCHAR* a, const TCHAR* b, INT count);
const TCHAR* appStrstr(const TCHAR* s, const TCHAR* find);

// characters with their terminator, or an empty array for an empty string
struct FString : TArray<TCHAR> {
    FString() = default;
    FString(ENoInit) : TArray<TCHAR>(NoInit) {}
    FString(const TCHAR* s);
    // at most count characters of s
    FString(INT count, const TCHAR* s);
    FString& operator=(const TCHAR* s);

    const TCHAR* operator*() const { return ArrayNum ? GetData() : TEXT(""); }
    INT Len() const { return ArrayNum ? ArrayNum - 1 : 0; }

    FString& operator+=(const TCHAR* s);
    // adds one character. the terminator adds nothing.
    FString& AppendChar(TCHAR c); // 82334e90
    // puts a backslash before each quote that has none
    FString ReplaceQuotesWithEscapedQuotes() const; // 8232b358
    FString operator+(const TCHAR* s) const;
    FString operator+(const FString& s) const { return *this + *s; }
    // ignores the case
    UBOOL operator==(const FString& other) const;
    UBOOL operator!=(const FString& other) const { return !(*this == other); }
    FString Replace(const TCHAR* from, const TCHAR* to) const;
    // takes one quote away at each end
    FString TrimQuotes() const;
    FString Left(INT count) const;
    FString Right(INT count) const;
    FString Mid(INT start, INT count = INT32_MAX) const;
    FString Caps() const;
    FString Locs() const;
    FString Reverse() const;
    // where find starts, or -1
    INT InStr(const TCHAR* find, UBOOL fromRight = 0, UBOOL ignoreCase = 0) const;
    // the parts in front of and behind separator. nothing changes when it is not there.
    UBOOL Split(const FString& separator, FString* left, FString* right, UBOOL fromRight = 0) const; // 822c87a0
};

// a set that takes and gives back single elements. it walks from the newest to the oldest.
// the key needs a GetTypeHash.
template <class T> class TDynamicSet {
    struct FNode {
        T Key;
        FNode** HashLink; // what points at this node in its bucket
        FNode* HashNext;
        FNode** Link; // what points at this node in the list
        FNode* Next;
    };

public:
    TDynamicSet() = default;
    TDynamicSet(const TDynamicSet&) = delete;
    TDynamicSet& operator=(const TDynamicSet&) = delete;
    ~TDynamicSet()
    {
        while (First)
            RemoveNode(First);
        delete[] Hash;
    }

    INT Num() const { return NumNodes; }
    UBOOL Contains(const T& key) const { return FindNode(key) != nullptr; }
    void Add(const T& key)
    {
        if (!Hash)
            Rehash();
        FNode* node = new FNode{key, nullptr, nullptr, &First, First};
        if (First)
            First->Link = &node->Next;
        First = node;
        NumNodes++;
        AddToHash(Hash, node);
        ConditionalRehash();
    }
    void Remove(const T& key)
    {
        if (FNode* node = FindNode(key)) {
            RemoveNode(node);
            ConditionalRehash();
        }
    }
    template <class F> void ForEach(F&& f) const
    {
        for (FNode* node = First; node; node = node->Next)
            f(node->Key);
    }

private:
    FNode* FindNode(const T& key) const
    {
        if (Hash)
            for (FNode* node = Hash[GetTypeHash(key) & (HashSize - 1)]; node; node = node->HashNext)
                if (node->Key == key)
                    return node;
        return nullptr;
    }
    void AddToHash(FNode** hash, FNode* node)
    {
        FNode*& bucket = hash[GetTypeHash(node->Key) & (HashSize - 1)];
        node->HashLink = &bucket;
        node->HashNext = bucket;
        if (bucket)
            bucket->HashLink = &node->HashNext;
        bucket = node;
    }
    void RemoveNode(FNode* node)
    {
        *node->Link = node->Next;
        if (node->Next)
            node->Next->Link = node->Link;
        *node->HashLink = node->HashNext;
        if (node->HashNext)
            node->HashNext->HashLink = node->HashLink;
        NumNodes--;
        delete node;
    }
    // half as many buckets as elements, and never fewer than eight
    void ConditionalRehash()
    {
        INT size = 1;
        while (size < NumNodes / 2 + 8)
            size <<= 1;
        if (size != HashSize) {
            HashSize = size;
            Rehash();
        }
    }
    void Rehash()
    {
        FNode** hash = new FNode*[HashSize]();
        for (FNode* node = First; node; node = node->Next)
            AddToHash(hash, node);
        delete[] Hash;
        Hash = hash;
    }

    FNode* First = nullptr;
    INT NumNodes = 0;
    FNode** Hash = nullptr;
    INT HashSize = 8;
};

// 8232b480
FString Printf(const TCHAR* format, ...);

// sorts by compare(a, b), which is above 0 when b goes first. equal elements can change places.
template <class T, class Compare>
void Sort(T* first, INT count, Compare compare)
{
    struct FStack {
        T* Min;
        T* Max;
    };
    if (count < 2)
        return;
    FStack recursion[32] = { { first, first + count - 1 } };
    for (FStack* top = recursion; top >= recursion; top--) {
        FStack current = *top;
        for (;;) {
            const INT length = static_cast<INT>(current.Max - current.Min) + 1;
            if (length <= 8) {
                // the last few are picked out one by one
                while (current.Max > current.Min) {
                    T* max = current.Min;
                    for (T* item = current.Min + 1; item <= current.Max; item++)
                        if (compare(*item, *max) > 0)
                            max = item;
                    std::swap(*max, *current.Max--);
                }
                break;
            }
            std::swap(current.Min[length / 2], current.Min[0]);
            T* low = current.Min;
            T* high = current.Max + 1;
            for (;;) {
                while (++low <= current.Max && compare(*low, *current.Min) <= 0) {}
                while (--high > current.Min && compare(*high, *current.Min) >= 0) {}
                if (low > high)
                    break;
                std::swap(*low, *high);
            }
            std::swap(*current.Min, *high);
            // the longer half waits
            if (high - 1 - current.Min >= current.Max - low) {
                if (current.Min + 1 < high)
                    *top++ = { current.Min, high - 1 };
                if (current.Max <= low)
                    break;
                current.Min = low;
            } else {
                if (current.Max > low)
                    *top++ = { low, current.Max };
                if (current.Min + 1 >= high)
                    break;
                current.Max = high - 1;
            }
        }
    }
}

// an array of pointers that owns what they point to
template <class T>
struct TIndirectArray {
    TArray<T*> Items;

    TIndirectArray() = default;
    TIndirectArray(ENoInit) : Items(NoInit) {}
    TIndirectArray(const TIndirectArray&) = delete;
    TIndirectArray& operator=(const TIndirectArray&) = delete;
    ~TIndirectArray() { Empty(); }

    INT Num() const { return Items.Num(); }
    T& operator()(INT index) { return *Items(index); }
    const T& operator()(INT index) const { return *Items(index); }
    T& Add() { return *Items(Items.AddItem(new T())); }
    void Remove(INT index, INT count = 1)
    {
        for (INT i = index; i < index + count; i++)
            delete Items(i);
        Items.Remove(index, count);
    }
    void Empty(INT slack = 0)
    {
        for (INT i = 0; i < Items.Num(); i++)
            delete Items(i);
        Items.Empty(slack);
    }
};

// counts the references to an object with AddRef and Release
template <class T>
struct TRefCountPtr {
    T* Reference;

    TRefCountPtr() : Reference(nullptr) {}
    TRefCountPtr(ENoInit) {}
    TRefCountPtr(T* reference) : Reference(reference)
    {
        if (Reference)
            Reference->AddRef();
    }
    TRefCountPtr(const TRefCountPtr& other) : TRefCountPtr(other.Reference) {}
    ~TRefCountPtr()
    {
        if (Reference)
            Reference->Release();
    }
    TRefCountPtr& operator=(const TRefCountPtr& other) { return *this = other.Reference; }
    TRefCountPtr& operator=(T* reference) // 821e83c0
    {
        T* old = Reference;
        Reference = reference;
        if (Reference)
            Reference->AddRef();
        if (old)
            old->Release();
        return *this;
    }
    T* operator->() const { return Reference; }
    operator T*() const { return Reference; }
};
