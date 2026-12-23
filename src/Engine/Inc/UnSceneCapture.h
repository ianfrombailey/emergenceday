// what the renderer keeps of a scene capture component: a picture of the scene that goes into a texture.
#pragma once

#include "EngineClasses.h"
#include "UnMatrix.h"

class FSceneRenderer;

class FSceneCaptureProbe {
public:
    FSceneCaptureProbe(QWORD showFlags, const FLinearColor& backgroundColor, UTexture* target)
        : ShowFlags(showFlags), TextureTarget(target), BackgroundColor(backgroundColor) {}
    virtual ~FSceneCaptureProbe() = default;                 // 0x00, 8250d240
    virtual void CaptureScene(FSceneRenderer* renderer) = 0; // 0x04

    QWORD ShowFlags;              // 0x04
    UTexture* TextureTarget;      // 0x0c
    FLinearColor BackgroundColor; // 0x10
};

class FSceneCaptureProbe2D : public FSceneCaptureProbe {
public:
    FSceneCaptureProbe2D(QWORD showFlags, const FLinearColor& backgroundColor, UTexture* target, const FMatrix& view, const FMatrix& projection)
        : FSceneCaptureProbe(showFlags, backgroundColor, target), ViewMatrix(view), ProjMatrix(projection) {}
    void CaptureScene(FSceneRenderer* renderer) override;

    FMatrix ViewMatrix; // 0x20
    FMatrix ProjMatrix; // 0x60
};

class FSceneCaptureProbeCube : public FSceneCaptureProbe {
public:
    FSceneCaptureProbeCube(QWORD showFlags, const FLinearColor& backgroundColor, UTexture* target, const FVector& location, FLOAT nearPlane)
        : FSceneCaptureProbe(showFlags, backgroundColor, target), WorldLocation(location), NearPlane(nearPlane) {}
    void CaptureScene(FSceneRenderer* renderer) override;
    FMatrix CalcCubeFaceViewMatrix(INT face) const; // 8250b770

    FVector WorldLocation; // 0x20
    FLOAT NearPlane;       // 0x2c
};

// the surfaces all views share. the flag is set while they exist.
struct FSceneRenderTargets {
    BITFIELD bAllocated : 1;
    DWORD BufferSizeX;
    DWORD BufferSizeY;
    INT FilterDownsampleFactor;   // 0x0c, of the surfaces for blurs
    DWORD FilterBufferSizeX;      // 0x10, with a border
    DWORD FilterBufferSizeY;      // 0x14

    void Allocate(DWORD minSizeX, DWORD minSizeY); // they only grow
    void InitRHI();    // 825b3bd8
    void ReleaseRHI(); // 825b4250
};
extern FSceneRenderTargets GSceneRenderTargets; // 82c0de14

// 82381e78: depth goes from 0 to 1 and never reaches the far end
FMatrix MakePerspectiveMatrix(FLOAT halfFOV, FLOAT width, FLOAT height, FLOAT minZ);
// 8250d158: into the space of three axes around an origin
FMatrix MakeBasisVectorMatrix(const FVector& x, const FVector& y, const FVector& z, const FVector& origin);
