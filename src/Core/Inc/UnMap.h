// the hash map. pairs stay in the order they were added.
#pragma once

#include "UnNames.h"

inline DWORD GetTypeHash(const FName& name) { return static_cast<DWORD>(name.Index); }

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
    TMap(const TMap& other) : Pairs(other.Pairs), Hash(nullptr), HashCount(other.HashCount) {}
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
