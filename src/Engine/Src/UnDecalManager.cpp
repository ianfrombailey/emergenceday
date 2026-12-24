// the manager of all decals in the world.
#include "EngineClasses.h"
#include "UnClass.h"
#include "UnWorld.h"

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

// 824f2478
UDecalLifetime* UDecalManager::FindPolicy(const FString& policyName) const
{
    for (INT i = 0; i < LifetimePolicies.Num(); i++)
        if (LifetimePolicies(i)->PolicyName == policyName)
            return LifetimePolicies(i);
    return nullptr;
}

// 824f2518: the policy of its lifetime looks after the decal
void UDecalManager::Connect(UDecalComponent* inDecalComponent)
{
    if (!inDecalComponent->LifetimeData)
        return;
    if (UDecalLifetime* const policy = FindPolicy(inDecalComponent->LifetimeData->LifetimePolicyName))
        policy->ManagedDecals.AddItem(inDecalComponent);
}

// 824f2570
void UDecalManager::Disconnect(UDecalComponent* inDecalComponent)
{
    if (!inDecalComponent->LifetimeData)
        return;
    UDecalLifetime* const policy = FindPolicy(inDecalComponent->LifetimeData->LifetimePolicyName);
    if (!policy)
        return;
    const INT index = policy->ManagedDecals.FindItem(inDecalComponent);
    if (index != -1)
        policy->ManagedDecals.Remove(index, 1);
}

// 824f1b10
UDecalManager* UDecalComponent::GetManager()
{
    return !bStaticDecal && GWorld ? GWorld->DecalManager : nullptr;
}

// 824f1b40
void UDecalComponent::ConnectToManager()
{
    if (UDecalManager* const manager = GetManager())
        manager->Connect(this);
}

// 824f1b98
void UDecalComponent::DisconnectFromManager()
{
    if (UDecalManager* const manager = GetManager())
        manager->Disconnect(this);
}
