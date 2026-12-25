// drawing in two dimensions on a render target
#pragma once
#include "EngineClasses.h"
#include "UnHitProxies.h"
#include "UnTemplate.h"

class FBatchedElements;
class FMaterialInstance;
class FRenderTarget;
class FTexture;
class FTextureResource;

// the size in pixels that the interface, the hud and subtitles are laid out for. on the vita the screen has fewer pixels than the
// layouts expect, so a canvas shrinks what is drawn on it.
FVector2D GetLayoutSize(const FRenderTarget& target);

// collects what is drawn as long as it is of one kind, with one texture and one way to blend
class FCanvas {
public:
    enum EElementType { ELEMENT_Line, ELEMENT_Triangle, ELEMENT_Max };

    explicit FCanvas(FRenderTarget* renderTarget); // 823278c0
    ~FCanvas();                                    // 82327b60
    FCanvas(const FCanvas&) = delete;
    FCanvas& operator=(const FCanvas&) = delete;

    void Flush(); // 82327bc8
    FBatchedElements* GetBatchedElements(EElementType type, FTexture* texture = nullptr, EBlendMode blendMode = BLEND_MAX); // 82327ef0
    void PushRelativeTransform(const FMatrix& transform); // 82327ff8
    void PushAbsoluteTransform(const FMatrix& transform); // 82328188
    void PopTransform();
    void SetHitProxy(HHitProxy* hitProxy); // 82328320
    INT GetHitProxyId() const { return HitProxy ? HitProxy->Id : -1; }

    FLOAT AlphaModulate;                           // 0x00
    FRenderTarget* RenderTarget;                   // 0x04
    FHitProxyConsumer* HitProxyConsumer = nullptr; // 0x08
    TArray<FMatrix> TransformStack;                // 0x0c, the first one turns pixels into the space of the screen
    TRefCountPtr<HHitProxy> HitProxy;              // 0x18

private:
    FBatchedElements* BatchedElements = nullptr;    // 0x1c
    FTexture* BatchedTexture = nullptr;             // 0x20
    EBlendMode BatchedBlendMode = BLEND_MAX;        // 0x24
    EElementType BatchedElementType = ELEMENT_Max;  // 0x28
};

void DrawLine2D(FCanvas* canvas, const FVector2D& start, const FVector2D& end, const FLinearColor& color); // 82328388
void DrawBox2D(FCanvas* canvas, const FVector2D& min, const FVector2D& max, const FLinearColor& color); // 82328420
void DrawTriangle2D(FCanvas* canvas, const FVector2D& p0, const FVector2D& uv0, const FVector2D& p1, const FVector2D& uv1, const FVector2D& p2,
    const FVector2D& uv2, const FLinearColor& color, UBOOL alphaBlend); // 82328ac8
// the width of the text is given back
INT DrawString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color); // 82328ca8
void DrawStringCentered(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color); // 82328c20
void DrawShadowedString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color); // 82328f88
void StringSize(UFont* font, INT& width, INT& height, const TCHAR* format, ...); // 82329000
void DrawTile(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, const FLinearColor& color,
    const FTextureResource* texture, UBOOL alphaBlend); // 82328500
void DrawTile(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV,
    const FMaterialInstance* material); // 823286f8
