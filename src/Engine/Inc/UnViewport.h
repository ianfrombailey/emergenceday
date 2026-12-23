// what the engine and the widgets see of the window.
#pragma once

#include "UnNames.h"

class FRenderTarget {
public:
    virtual ~FRenderTarget() = default;                 // 0x00
    virtual const void* GetRenderTargetSurface() const = 0; // 0x04
    virtual DWORD GetSizeX() const = 0;                 // 0x08
    virtual DWORD GetSizeY() const = 0;                 // 0x0c
    virtual FLOAT GetDisplayGamma() const = 0;          // 0x10
};

class FViewport : public FRenderTarget {
public:
    virtual void* GetWindow() = 0;                      // 0x14
    virtual UBOOL KeyState(FName key) const = 0;        // 0x18
};
