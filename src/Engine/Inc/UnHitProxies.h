// what stands for a thing on the screen that the mouse can hit: its number is drawn in place of its colour.
#pragma once

#include "ScriptTypes.h"

class AActor;
class FArchive;

// the kind of a hit proxy, with that of its base
struct HHitProxyType {
    const HHitProxyType* Parent;
    const TCHAR* Name;
};
#define DECLARE_HIT_PROXY(Type, Base)                                          \
    static const HHitProxyType* StaticType()                                   \
    {                                                                          \
        static const HHitProxyType type{Base::StaticType(), TEXT(#Type)};      \
        return &type;                                                          \
    }                                                                          \
    const HHitProxyType* GetType() const override { return StaticType(); }

class HHitProxy {
public:
    explicit HHitProxy(INT order = 0);
    HHitProxy(const HHitProxy&) = delete;
    HHitProxy& operator=(const HHitProxy&) = delete;
    virtual ~HHitProxy();                                                   // 0x00, 82563c68
    static const HHitProxyType* StaticType()                                // 8235e8c0
    {
        static const HHitProxyType type{nullptr, TEXT("HHitProxy")};
        return &type;
    }
    virtual const HHitProxyType* GetType() const { return StaticType(); }   // 0x04
    virtual void Serialize(FArchive& ar) {}                                 // 0x08

    UBOOL IsA(const HHitProxyType* type) const
    {
        for (const HHitProxyType* i = GetType(); i; i = i->Parent)
            if (i == type)
                return 1;
        return 0;
    }
    void AddRef() { RefCount++; }
    void Release()
    {
        if (!--RefCount)
            delete this;
    }

    INT RefCount = 0; // 0x04
    INT Order;        // 0x08, the proxies of volumes come behind all others
    INT Id;           // 0x0c
};

// 820fca94, an actor
class HActor final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HActor, HHitProxy) // 824025c0
    HActor(AActor* actor, INT order) : HHitProxy(order), Actor(actor) {}
    void Serialize(FArchive& ar) override;

    AActor* Actor; // 0x10
};
// 82119694, one of several parts of an actor
class HActorComplex final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HActorComplex, HHitProxy) // 824cbcb0
    HActorComplex(AActor* actor, const TCHAR* description, INT index) : Actor(actor), Description(description), Index(index) {}
    void Serialize(FArchive& ar) override;

    AActor* Actor;       // 0x10
    FString Description; // 0x14
    INT Index;           // 0x20
};

class FHitProxyConsumer {
public:
    virtual void AddHitProxy(HHitProxy* hitProxy) = 0; // 0x00
};
