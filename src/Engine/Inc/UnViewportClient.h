// what a viewport passes its input to and draws with.
#pragma once

#include "CoreClasses.h"

class FCanvas;
class FViewport;
class UForceFeedbackManager;

class FViewportClient {
public:
    virtual void Precache() {}                                                                              // 0x00
    virtual void Slot04() {}                                                                                // 0x04
    virtual void Draw(FViewport* viewport, FCanvas* canvas) {}                                              // 0x08
    // the forms without a controller are for clients that do not tell the players apart
    virtual void InputKey(FViewport* viewport, FName key, BYTE eventType, FLOAT amountDepressed = 1.f) {}   // 0x0c
    virtual UBOOL InputKey(FViewport* viewport, INT controllerId, FName key, BYTE eventType, FLOAT amountDepressed = 1.f) // 0x10, 82381c48
    {
        InputKey(viewport, key, eventType, amountDepressed);
        return 0;
    }
    virtual void InputAxis(FViewport* viewport, FName key, FLOAT delta, FLOAT deltaTime) {}                 // 0x14
    virtual UBOOL InputAxis(FViewport* viewport, INT controllerId, FName key, FLOAT delta, FLOAT deltaTime) // 0x18, 82381c10
    {
        InputAxis(viewport, key, delta, deltaTime);
        return 0;
    }
    virtual void InputChar(FViewport* viewport, TCHAR character) {}                                         // 0x1c
    virtual UBOOL InputChar(FViewport* viewport, INT controllerId, TCHAR character) // 0x20, 82381bd8
    {
        InputChar(viewport, character);
        return 0;
    }
    virtual UForceFeedbackManager* GetForceFeedbackManager(INT controllerId) { return nullptr; }            // 0x24
    virtual void Slot28() {}                                                                                // 0x28
    // 0 is no cursor and 2 the arrow
    virtual INT GetCursor(FViewport* viewport, INT x, INT y) { return 2; }                                  // 0x2c
    virtual void LostFocus(FViewport* viewport) {}                                                          // 0x30
    virtual void ReceivedFocus(FViewport* viewport) {}                                                      // 0x34
    virtual void CloseRequested(FViewport* viewport) {}                                                     // 0x38
    virtual UBOOL RequiresHitProxyStorage() { return 0; }                                                   // 0x3c, 82790788
    virtual UBOOL Slot40() { return 0; }                                                                    // 0x40, 82790788
    virtual UBOOL HasSoftwareCursor() { return 0; }                                                                    // 0x44
};

// the window that holds a viewport
class FViewportFrame {
public:
    virtual FViewport* GetViewport() = 0;                                                          // 0x00
    virtual void Resize(DWORD sizeX, DWORD sizeY, UBOOL bFullscreen, INT posX = -1, INT posY = -1) = 0; // 0x04
};
