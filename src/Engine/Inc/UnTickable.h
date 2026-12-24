// objects that are no actors and want to be ticked with the game.
#pragma once

#include "UnTemplate.h"

class FTickableObject {
public:
    FTickableObject();          // adds itself to the list, a default object does not
    virtual ~FTickableObject(); // 821bce20
    virtual void Tick(FLOAT deltaTime) = 0;                // 0x4
    virtual UBOOL IsTickable() = 0;                        // 0x8
    virtual UBOOL IsTickableWhenPaused() { return 0; }     // 0xc

    static TArray<FTickableObject*> Objects; // 82c0c974
};

// the same on the render thread
class FTickableOnRenderThread {
public:
    FTickableOnRenderThread() { Objects.AddItem(this); }
    virtual ~FTickableOnRenderThread();     // 0x0
    virtual void Tick(FLOAT deltaTime) = 0; // 0x4
    virtual UBOOL IsTickable() = 0;         // 0x8

    static TArray<FTickableOnRenderThread*> Objects; // 82c0c980
};
