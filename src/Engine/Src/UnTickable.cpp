// the list of the objects that are ticked with the game.
#include "UnTickable.h"

TArray<FTickable*> FTickable::Objects; // 82c0c974

FTickable::FTickable() { Objects.AddItem(this); }

// 821bce20
FTickable::~FTickable()
{
    for (INT i = Objects.Num() - 1; i >= 0; i--)
        if (Objects(i) == this)
            Objects.Remove(i);
}
