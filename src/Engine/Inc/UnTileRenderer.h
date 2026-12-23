// draws a rectangle of the screen with a material.
#pragma once

#include "UnStaticMeshRender.h"

struct FCommandContextRHI;
struct FSceneView;
class FMaterialInstance;

// 825576e0
class FTileRenderer {
public:
    // 825578d8. for hit testing the default material takes the place of the material.
    void DrawTile(FCommandContextRHI* context, const FSceneView& view, const FMaterialInstance* material, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u,
                  FLOAT v, FLOAT sizeU, FLOAT sizeV, UBOOL bIsHitTesting = 0, INT hitProxyId = -1);
    // 82557878: covers all of the view
    void DrawTile(FCommandContextRHI* context, FSceneView& view, const FMaterialInstance* material);
};
