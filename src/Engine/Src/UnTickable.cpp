// the list of the objects that are ticked with the game.
#include "UnTickable.h"
#include "UnClass.h"

TArray<FTickableObject*> FTickableObject::Objects; // 82c0c974

FTickableObject::FTickableObject()
{
    if (!GIsAffectingClassDefaultObject)
        Objects.AddItem(this);
}

// 821bce20
FTickableObject::~FTickableObject()
{
    for (INT i = Objects.Num() - 1; i >= 0; i--)
        if (Objects(i) == this)
            Objects.Remove(i);
}

TArray<FTickableOnRenderThread*> FTickableOnRenderThread::Objects;

FTickableOnRenderThread::~FTickableOnRenderThread()
{
    for (INT i = Objects.Num() - 1; i >= 0; i--)
        if (Objects(i) == this)
            Objects.Remove(i);
}
