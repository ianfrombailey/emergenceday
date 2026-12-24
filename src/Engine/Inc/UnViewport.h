// what the engine and the widgets see of the window.
#pragma once

#include "CoreClasses.h"
#include "UnHitProxies.h"
#include "UnRenderResource.h"
#include "UnRenderTarget.h"

class FViewportClient;
class FViewportFrame;

// the screen a viewport is shown on
class FRHIViewport : public FRHIResource {
public:
    FRHIViewport(DWORD sizeX, DWORD sizeY, UBOOL bIsFullscreen); // 824872e0
    ~FRHIViewport() override;                                    // 82487220

    DWORD SizeX;         // 0x04
    DWORD SizeY;         // 0x08
    UBOOL bIsFullscreen; // 0x0c
};

// what lies under each pixel, for the clicks of an editor
class FHitProxyMap : public FHitProxyConsumer, public FRenderTarget {
public:
    void AddHitProxy(HHitProxy* hitProxy) override { HitProxies.AddItem(hitProxy); } // 824a4760
    DWORD GetSizeX() const override { return SizeX; }                                // 824a4aa8
    DWORD GetSizeY() const override { return SizeY; }                                // 824a4aa0

    DWORD SizeX = 0;                            // 0x24
    DWORD SizeY = 0;                            // 0x28
    TArray<TRefCountPtr<HHitProxy>> HitProxies; // 0x2c
};

class FViewport : public FRenderTarget, public FRenderResource {
public:
    explicit FViewport(FViewportClient* client); // 824a34e8
    ~FViewport() override = default;             // 824a4bd0

    virtual void* GetWindow() = 0;                      // 0x0c
    virtual void CaptureMouseInput(UBOOL bCapture) = 0; // 0x10
    virtual UBOOL KeyState(FName key) const = 0;        // 0x18
    virtual void GetMousePos(FIntPoint& position) = 0;
    virtual void SetMouse(INT x, INT y) = 0;
    virtual UBOOL MouseHasMoved() = 0;                                    // 0x30
    virtual UBOOL IsFullscreen() const { return bIsFullscreen; }          // 0x34, 824a4c80
    virtual FLOAT GetDesiredAspectRatio() const                           // 0x38, 824a4c90
    {
        return static_cast<FLOAT>(GetSizeX()) / static_cast<FLOAT>(GetSizeY());
    }
    virtual FViewportFrame* GetViewportFrame() = 0; // 0x40

    void InitRHI() override;    // 824a4680
    void ReleaseRHI() override; // 824a4728

    // one picture from the client, and what was asked to be saved of it
    void Draw(); // 824a3ef0

    FViewportClient* ViewportClient;        // 0x34
    FHitProxyMap HitProxyMap;               // 0x38
    TRefCountPtr<FRHIViewport> ViewportRHI; // 0x70

protected:
    // the window has another size, or is gone
    void UpdateViewportRHI(UBOOL bDestroyed, DWORD newSizeX, DWORD newSizeY, UBOOL bNewIsFullscreen); // 824a42e8

    DWORD SizeX = 0;                 // 0x74
    DWORD SizeY = 0;                 // 0x78
    DWORD HitProxySize = 5;          // 0x7c, pixels around the mouse
    UBOOL bIsFullscreen = 0;         // 0x80, one bit on the console
    UBOOL bRequiresHitProxyStorage;  // the next bit
};
