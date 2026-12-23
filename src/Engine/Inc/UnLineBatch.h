#pragma once
// lines that stay in the world for a frame or for a time
#include "EngineClasses.h"
#include "UnParticle.h"

struct FBatchedLine {
    FVector Start;           // 0x00
    FVector End;             // 0x0c
    FLinearColor Color;      // 0x18
    FLOAT RemainingLifeTime; // 0x28, zero for a line that stays until the list is emptied
    BYTE DepthPriorityGroup; // 0x2c
};
static_assert(sizeof(FBatchedLine) == 0x30);

// the generated member has no element type
inline TArray<FBatchedLine>& GetBatchedLines(ULineBatchComponent* component)
{
    return reinterpret_cast<TArray<FBatchedLine>&>(component->BatchedLines);
}

// lets the shape functions draw into a line batch. it takes only lines
class FLineBatchDrawInterface final : public FPrimitiveDrawInterface {
public:
    explicit FLineBatchDrawInterface(ULineBatchComponent* component) : Component(component) {}

    void SetHitProxy(HHitProxy* hitProxy) override {}
    void RegisterDynamicResource(FDynamicPrimitiveResource* resource) override {}
    void DrawSprite(const FVector& position, FLOAT sizeX, FLOAT sizeY, FTexture* texture, const FLinearColor& color, BYTE depthPriority) override {}
    void DrawLine(const FVector& start, const FVector& end, const FLinearColor& color, BYTE depthPriority) override; // 82441158
    void DrawPoint(const FVector& position, const FLinearColor& color, FLOAT pointSize, BYTE depthPriority) override {}
    void DrawMesh(const FMeshElement& mesh) override {}

private:
    ULineBatchComponent* Component;
};
