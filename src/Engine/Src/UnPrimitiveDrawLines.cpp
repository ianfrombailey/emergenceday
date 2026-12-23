// dashed lines, arrows and other marks that the editor draws from single lines.
#include "UnMatrix.h"
#include "UnParticleRender.h"
#include <algorithm>
#include <cmath>

// 823eab30: the gaps are as long as the dashes
void DrawDashedLine(FPrimitiveDrawInterface* pdi, const FVector& start, const FVector& end, FColor color, FLOAT dashSize, BYTE depthPriority)
{
    const FVector delta = end - start;
    FLOAT left = std::sqrt(Dot(delta, delta));
    const FVector direction = delta * (1.f / left);
    while (left > 0.f) {
        const FVector dashStart = end - direction * left;
        pdi->DrawLine(dashStart, dashStart + direction * std::min(dashSize, left), MakeLinearColor(color), depthPriority);
        left -= dashSize * 2.f;
    }
}

// 823ea538: along the x axis of the matrix, with four lines for the head
void DrawDirectionalArrow(FPrimitiveDrawInterface* pdi, const FMatrix& arrowToWorld, FColor color, FLOAT length, FLOAT arrowSize, BYTE depthPriority)
{
    const FLinearColor line = MakeLinearColor(color);
    const FVector tip = TransformPoint(arrowToWorld, MakeVector(length, 0.f, 0.f));
    pdi->DrawLine(tip, TransformPoint(arrowToWorld, MakeVector(0.f, 0.f, 0.f)), line, depthPriority);
    for (const FLOAT y : {arrowSize, -arrowSize})
        for (const FLOAT z : {arrowSize, -arrowSize})
            pdi->DrawLine(tip, TransformPoint(arrowToWorld, MakeVector(length - arrowSize, y, z)), line, depthPriority);
}

// 823eac68: two pyramids on one base, always in the foreground. the size is not used, it is always 3.
void DrawWireDiamond(FPrimitiveDrawInterface* pdi, const FMatrix& diamondToWorld, FLOAT /*size*/, const FColor& color)
{
    constexpr FLOAT radius = 3.f;
    const FLOAT side = std::sqrt(0.5f) * radius;
    const FLinearColor line = MakeLinearColor(color);
    const FVector corners[4] = {
        TransformPoint(diamondToWorld, MakeVector(side, side, 0.f)),
        TransformPoint(diamondToWorld, MakeVector(side, -side, 0.f)),
        TransformPoint(diamondToWorld, MakeVector(-side, -side, 0.f)),
        TransformPoint(diamondToWorld, MakeVector(-side, side, 0.f)),
    };
    for (const FLOAT z : {radius, -radius})
        for (const FVector& corner : corners)
            pdi->DrawLine(TransformPoint(diamondToWorld, MakeVector(0.f, 0.f, z)), corner, line, SDPG_Foreground);
    for (INT i = 0; i < 4; i++)
        pdi->DrawLine(corners[i], corners[(i + 1) % 4], line, SDPG_Foreground);
}
