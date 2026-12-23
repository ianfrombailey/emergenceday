// what stands for a thing on the screen that the mouse can hit: its number is drawn in place of its colour.
#pragma once

#include "CoreTypes.h"

class HHitProxy {
public:
    virtual ~HHitProxy() = default;
    void AddRef() { RefCount++; }
    void Release()
    {
        if (!--RefCount)
            delete this;
    }

    INT RefCount = 0; // 0x04
    INT Order = 0;    // 0x08
    INT Id = -1;      // 0x0c
};

class FHitProxyConsumer {
public:
    virtual void AddHitProxy(HHitProxy* hitProxy) = 0; // 0x00
};
