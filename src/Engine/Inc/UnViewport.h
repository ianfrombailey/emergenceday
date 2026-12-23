// what the engine and the widgets see of the window.
#pragma once

#include "UnRenderTarget.h"

class FViewport : public FRenderTarget {
public:
    virtual void* GetWindow() = 0;               // 0x14
    virtual UBOOL KeyState(FName key) const = 0; // 0x18
    virtual void GetMousePos(FIntPoint& position) = 0;
    virtual void SetMouse(INT x, INT y) = 0;
};
