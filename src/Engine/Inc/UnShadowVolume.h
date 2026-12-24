// shadow volumes: closed meshes that count in the stencil how many shadows lie before a pixel.
#pragma once

#include "UnParticleRender.h"
#include "UnVertexFactory.h"

class FIndexBuffer;

inline DWORD GetTypeHash(const FLightSceneInfo* light) { return static_cast<DWORD>(light->Id); }

// the volumes that lights which never move throw behind a primitive that never moves, vtable 82130590
class FShadowVolumeCache final : public FRenderResource {
public:
    struct FVolume {
        FBufferRHIRef IndexBufferRHI;
        INT NumTriangles = 0;
    };

    ~FShadowVolumeCache() override { Release(); }
    void ReleaseRHI() override { Volumes.Empty(); } // 825bf928
    // keeps a copy of the indices
    const FVolume& Add(const FLightSceneInfo* light, const TArray<WORD>& indices); // 825bf6b0
    void Remove(const FLightSceneInfo* light) { Volumes.Remove(light); }           // 825bf868
    const FVolume* Find(const FLightSceneInfo* light) const { return Volumes.Find(light); }
    static void Draw(class FShadowVolumeDrawInterface* svdi, const FVolume& volume, const FLocalShadowVertexFactory& vertexFactory,
                     const FMatrix& localToWorld);

private:
    TMap<const FLightSceneInfo*, FVolume> Volumes; // 0x14
};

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
