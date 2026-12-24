// the scene proxy of components that draw nothing but debug shapes.
#pragma once

#include "UnMath.h"
#include "UnParticle.h"
#include "UnParticleRender.h"

struct FDebugRenderSceneProxy : FPrimitiveSceneProxy {
    struct FDebugLine {
        FVector Start;
        FVector End;
        FColor Color;
    };
    struct FArrowLine {
        FVector Start;
        FVector End;
        FColor Color;
    };
    struct FWireCylinder {
        FVector Base;
        FLOAT Radius;
        FLOAT HalfHeight;
        FColor Color;
    };
    struct FWireStar {
        FVector Position;
        FColor Color;
        FLOAT Size;
    };
    struct FDashedLine {
        FVector Start;
        FVector End;
        FColor Color;
        FLOAT DashSize;
    };

    explicit FDebugRenderSceneProxy(const UPrimitiveComponent* component); // 821ad900
    ~FDebugRenderSceneProxy() override;                                    // 821ad980
    void DrawDynamicElements(FPrimitiveDrawInterface* pdi, const FSceneView* view, BYTE depthPriorityGroup) override; // 82402c50
    FPrimitiveViewRelevance GetViewRelevance(const FSceneView* view) override;                                        // 824cca10
    DWORD GetMemoryStatType() const override { return 0x3f1; } // 824cca68
    DWORD GetMemoryFootprint() const override;                                                                        // 824c99b0

    TArray<FWireCylinder> Cylinders; // 0x28
    TArray<FArrowLine> ArrowLines;   // 0x34
    TArray<FWireStar> Stars;         // 0x40
    TArray<FDashedLine> DashedLines; // 0x4c
    TArray<FDebugLine> Lines;        // 0x58
};
// an arrow from one point to another
void DrawLineArrow(FPrimitiveDrawInterface* pdi, const FVector& start, const FVector& end, const FColor& color, FLOAT arrowSize); // 82402e48
