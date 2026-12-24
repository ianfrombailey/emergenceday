// the numbers of the things on the screen that can be picked.
#include "UnHitProxies.h"
#include "EngineClasses.h"
#include "UnClass.h"
#include "UnLinker.h"

namespace {

TArray<HHitProxy*> GHitProxies; // 82c0d9d0
TArray<INT> GFreeHitProxyIds;   // 82c0d9dc

} // namespace

// 82563ba0
HHitProxy::HHitProxy(INT order) : Order(order)
{
    if (GFreeHitProxyIds.Num()) {
        Id = GFreeHitProxyIds(GFreeHitProxyIds.Num() - 1);
        GFreeHitProxyIds.Remove(GFreeHitProxyIds.Num() - 1);
        GHitProxies(Id) = this;
    } else
        Id = GHitProxies.AddItem(this);
}
// 82563cb8
HHitProxy::~HHitProxy()
{
    GFreeHitProxyIds.AddItem(Id);
    GHitProxies(Id) = nullptr;
}

// 8242cdb8
void HActor::Serialize(FArchive& ar) { SerializeObject(ar, Actor); }
// 824cbd20
void HActorComplex::Serialize(FArchive& ar)
{
    SerializeObject(ar, Actor);
    ar << Description << Index;
}
