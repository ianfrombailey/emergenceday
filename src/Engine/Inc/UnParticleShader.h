// what the device and the shaders are told about the vertices of particles.
#pragma once

#include "UnVertexFactory.h"

// vtables 821342d0 for sprites, 82134448 for beams and trails
struct FParticleVertexFactoryShaderParameters final : FVertexFactoryShaderParameters {
    void Bind(const FShaderParameterMap& map) override; // 825dfc80
    void Serialize(FArchive& ar) override;              // 825e0810
    void Set(FCommandContextRHI* context, FShader* vertexShader, const FVertexFactory* factory, const FSceneView* view) const override; // 825df800, 825e0288
    void SetLocalToWorld(FCommandContextRHI* context, FShader* vertexShader, const FMatrix& localToWorld,
                         const FMatrix& worldToLocal) const override; // 825e0788

    FShaderParameter CameraWorldPosition; // 0x04
    FShaderParameter CameraRight;         // 0x08
    FShaderParameter CameraUp;            // 0x0c
    FShaderParameter ScreenAlignment;     // 0x10
    FShaderParameter LocalToWorld;        // 0x14
};
