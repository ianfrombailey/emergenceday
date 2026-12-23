// how long decals stay.
#include "EngineClasses.h"

// 824f2600
void UDecalLifetimeAge::Tick(FLOAT deltaTime)
{
    TArray<UDecalComponent*> expired;
    for (INT i = ManagedDecals.Num() - 1; i >= 0; i--) {
        UDecalComponent* const decal = ManagedDecals(i);
        if (!decal) {
            ManagedDecals.Remove(i);
            continue;
        }
        auto* const data = Cast<UDecalLifetimeDataAge>(decal->LifetimeData);
        data->Age += deltaTime;
        if (!(data->LifeSpan > data->Age)) {
            ManagedDecals.Remove(i);
            expired.AddUniqueItem(decal);
        }
    }
    for (INT i = 0; i < expired.Num(); i++) {
        AActor* const owner = expired(i)->Owner;
        expired(i)->ConditionalDetach();
        const INT index = owner ? owner->Components.FindItem(expired(i)) : -1;
        if (index != -1)
            owner->Components.Remove(index);
    }
}
