// the manager of all decals in the world.
#include "EngineClasses.h"
#include "UnClass.h"

// 824f2358: one policy of every kind there is
void UDecalManager::Init()
{
    LifetimePolicies.Empty();
    for (FObjectIterator it(UClass::StaticClass()); it; ++it) {
        UClass* const c = static_cast<UClass*>(*it);
        if (c->IsChildOf(UDecalLifetime::StaticClass()) && !(c->ClassFlags & CLASS_Abstract))
            LifetimePolicies.AddItem(static_cast<UDecalLifetime*>(StaticConstructObject(c, Outer)));
    }
}
