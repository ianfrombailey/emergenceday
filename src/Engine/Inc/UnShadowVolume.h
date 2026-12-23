// shadow volumes: closed meshes that count in the stencil how many shadows lie before a pixel.
#pragma once

#include "UnParticleRender.h"
#include "UnVertexFactory.h"

class FIndexBuffer;

class FShadowVolumeDrawInterface {
public:
    FShadowVolumeDrawInterface(FCommandContextRHI* context, const FLightSceneInfo* light, DWORD depthPriorityGroup);
    virtual ~FShadowVolumeDrawInterface(); // 825bff00
    FShadowVolumeDrawInterface(const FShadowVolumeDrawInterface&) = delete;
    FShadowVolumeDrawInterface& operator=(const FShadowVolumeDrawInterface&) = delete;

    // 0x00, 825c0010
    virtual void DrawShadowVolume(const FIndexBuffer* indices, const FLocalShadowVertexFactory& vertexFactory, const FMatrix& localToWorld, INT firstIndex, INT numTriangles);

    void SetView(const FSceneView* view) { View = view; }
    void DrawPrimitive(FPrimitiveSceneInfo* primitive);
    UBOOL IsDirty() const { return bDirty; }

private:
    class FShadowVolumeVertexShader* VertexShader; // 0x04
    const FSceneView* View = nullptr;              // 0x08
    const FLightSceneInfo* Light;                  // 0x0c
    DWORD DepthPriorityGroup;                      // 0x10
    UBOOL bDirty = 0;                              // 0x14, something was drawn
    FCommandContextRHI* Context;                   // 0x18
};
