// what the engine and the widgets see of the window.
#pragma once

#include "CoreClasses.h"
#include "UnRenderTarget.h"

class FViewport : public FRenderTarget {
public:
    virtual void* GetWindow() = 0;               // 0x14
    virtual UBOOL KeyState(FName key) const = 0; // 0x18
    virtual void GetMousePos(FIntPoint& position) = 0;
    virtual void SetMouse(INT x, INT y) = 0;
    virtual void CaptureMouseInput(UBOOL bCapture) = 0;   // 0x10
    virtual UBOOL IsFullscreen() const = 0;               // 0x34
    virtual FLOAT GetDesiredAspectRatio() const = 0;      // 0x38
    // one picture from the client, and what was asked to be saved of it
    void Draw(); // 824a3ef0

    class FViewportClient* ViewportClient = nullptr; // 0x34
    void* ViewportRHI = nullptr;                     // 0x70
};
