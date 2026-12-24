// the hash map. pairs stay in the order they were added.
#pragma once

#include "UnNames.h"
#include "UnArchive.h"
#include "UnOutputDevice.h"

inline DWORD GetTypeHash(const FString& text) { return appStrihash(*text); }
inline DWORD GetTypeHash(const FName& name) { return static_cast<DWORD>(name.Index); }
DWORD GetTypeHash(const struct FGuid& guid); // 82363218
inline DWORD GetTypeHash(WORD value) { return value; }
inline DWORD GetTypeHash(INT value) { return static_cast<DWORD>(value); }

template <class K, class V>
struct TMap {
    struct FPair {
        INT HashNext;
        K Key;
        V Value;
    };

    TArray<FPair> Pairs;
    INT* Hash;
    INT HashCount;

    TMap() : Hash(nullptr), HashCount(MinHash) {}
    TMap(ENoInit) : Pairs(NoInit) {}
    TMap(const TMap& other) : Pairs(other.Pairs), Hash(nullptr), HashCount(other.HashCount)
    {
        if (Pairs.Num())
            Rehash();
    }
    ~TMap() { appFree(Hash); }
    TMap& operator=(const TMap& other)
    {
        if (this != &other) {
            Pairs = other.Pairs;
            HashCount = other.HashCount;
            Rehash();
        }
        return *this;
    }

    INT Num() const { return Pairs.Num(); }

    // replaces the value of the key or adds a pair
    V& Set(const K& key, const V& value)
    {
        if (!Hash)
            Rehash();
        if (V* found = Find(key)) {
            *found = value;
            return *found;
        }
        return Add(key, value);
    }

    V* Find(const K& key)
    {
        if (!Hash || Pairs.Num() <= 0)
            return nullptr;
        for (INT i = Hash[Bucket(key)]; i != -1; i = Pairs(i).HashNext)
            if (Pairs(i).Key == key)
                return &Pairs(i).Value;
        return nullptr;
    }
    const V* Find(const K& key) const { return const_cast<TMap*>(this)->Find(key); }
    V FindRef(const K& key) const
    {
        const V* found = Find(key);
        return found ? *found : V{};
    }

    // adds a pair even when the key is there
    V& AddPair(const K& key, const V& value)
    {
        if (!Hash)
            Rehash();
        return Add(key, value);
    }
    // all values of a key, the last added first
    void MultiFind(const K& key, TArray<V>& values) const
    {
        if (!Hash || Pairs.Num() <= 0)
            return;
        for (INT i = Hash[Bucket(key)]; i != -1; i = Pairs(i).HashNext)
            if (Pairs(i).Key == key)
                values.AddItem(Pairs(i).Value);
    }
    // adds the pair unless there is one like it
    V& AddUnique(const K& key, const V& value)
    {
        if (!Hash)
            Rehash();
        for (INT i = Hash[Bucket(key)]; i != -1; i = Pairs(i).HashNext)
            if (Pairs(i).Key == key && Pairs(i).Value == value)
                return Pairs(i).Value;
        return Add(key, value);
    }
    // these return how many pairs they removed
    INT Remove(const K& key)
    {
        return RemoveIf([&](const FPair& pair) { return pair.Key == key; });
    }
    INT RemovePair(const K& key, const V& value)
    {
        return RemoveIf([&](const FPair& pair) { return pair.Key == key && pair.Value == value; });
    }
    template <class Test> INT RemoveIf(Test test)
    {
        INT removed = 0;
        for (INT i = Pairs.Num() - 1; i >= 0; i--)
            if (test(Pairs(i))) {
                Pairs.Remove(i);
                removed++;
            }
        if (removed) {
            while ((Pairs.Num() + 4) * 2 < HashCount)
                HashCount /= 2;
            Rehash();
        }
        return removed;
    }

    void Dump(FOutputDevice& out);

    void Empty(INT slack = 0)
    {
        appFree(Hash);
        Hash = nullptr;
        Pairs.Empty(slack);
        HashCount = MinHash;
    }

    // 822ee270, 822ee5b0, 82362cc0
    void Serialize(FArchive& ar)
    {
        ar.CountBytes(Pairs.ArrayNum * sizeof(FPair), Pairs.ArrayMax * sizeof(FPair));
        INT count = Pairs.Num();
        ar << count;
        if (ar.ArIsLoading)
            Pairs.Empty(count);
        for (INT i = 0; i < count; i++) {
            if (ar.ArIsLoading)
                Pairs.AddItem({ -1, K{}, V{} });
            SerializeMember(ar, Pairs(i).Key);
            SerializeMember(ar, Pairs(i).Value);
        }
        if (!ar.ArIsLoading)
            return;
        if (!HashCount)
            HashCount = MinHash; // a map in memory of zeros has no size yet
        while (HashCount * 2 + 8 < Pairs.Num())
            HashCount *= 2;
        if (Pairs.Num()) {
            Rehash();
        } else {
            appFree(Hash);
            Hash = nullptr;
        }
    }

private:
    template <class T> static void SerializeMember(FArchive& ar, T*& object) { SerializeObject(ar, object); }
    template <class T> static void SerializeMember(FArchive& ar, T& value) { ar << value; }

    static constexpr INT MinHash = 8;

    DWORD Bucket(const K& key) const { return GetTypeHash(key) & (HashCount - 1); }

    V& Add(const K& key, const V& value)
    {
        const INT index = Pairs.AddItem({ Hash[Bucket(key)], key, value });
        Hash[Bucket(key)] = index;
        if (HashCount * 2 + 8 < Pairs.Num()) {
            HashCount *= 2;
            Rehash();
        }
        return Pairs(index).Value;
    }

    void Rehash()
    {
        if (!HashCount)
            HashCount = MinHash;
        appFree(Hash);
        Hash = static_cast<INT*>(appMalloc(HashCount * sizeof(INT)));
        for (INT i = 0; i < HashCount; i++)
            Hash[i] = -1;
        for (INT i = 0; i < Pairs.Num(); i++) {
            INT& head = Hash[Bucket(Pairs(i).Key)];
            Pairs(i).HashNext = head;
            head = i;
        }
    }
};

template <class K, class V>
FArchive& operator<<(FArchive& ar, TMap<K, V>& map)
{
    map.Serialize(ar);
    return ar;
}

template <class K, class V>
void TMap<K, V>::Dump(FOutputDevice& out)
{
    if (!Hash)
        Rehash();
    out.Logf(TEXT("TMapBase: %i items, %i hash slots"), Pairs.Num(), HashCount);
    for (INT i = 0; i < HashCount; i++) {
        INT length = 0;
        for (INT j = Hash[i]; j != -1; j = Pairs(j).HashNext)
            length++;
        out.Logf(TEXT("   Hash[%i] = %i"), i, length);
    }
}
