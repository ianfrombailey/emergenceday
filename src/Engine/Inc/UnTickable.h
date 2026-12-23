// objects that are no actors and want to be ticked with the game.
#pragma once

#include "UnTemplate.h"

class FTickable {
public:
    FTickable();          // adds itself to the list, 82c0c974
    virtual ~FTickable(); // 821bce20
    virtual void Tick(FLOAT deltaTime) = 0;                // 0x4
    virtual UBOOL IsTickable() = 0;                        // 0x8
    virtual UBOOL IsTickableWhenPaused() { return 0; }     // 0xc

    static TArray<FTickable*> Objects; // 82c0c974
};
