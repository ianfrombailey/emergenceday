#pragma once

#include "UnRHI.h"

// what can be drawn into
class FRenderTarget {
public:
    virtual ~FRenderTarget() = default;
    virtual DWORD GetSizeX() const = 0;
    virtual DWORD GetSizeY() const = 0;

    TRefCountPtr<FRHISurface> RenderTargetSurfaceRHI; // 0x04
};
