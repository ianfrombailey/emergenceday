// shared by the parts of the device layer.
#pragma once

#include "EngineXdk.h"
#include "PortGfx.h"
#include "UnSceneRenderTargets.h"

// the backend's texture of a surface, null for none
port::gfx::Texture GetDeviceTexture(FRHISurface* surface);
// the backend's texture of a picture, with the memory's present contents
port::gfx::Texture GetDeviceTexture(const FRHITexture* texture);
// one more frame on the screen, for the shader lists
void CountShownFrame();
