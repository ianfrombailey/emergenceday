#include <cstdlib>

#include "UnCanvas.h"
#include "UnBatchedElements.h"
#include "UnClient.h"
#include "UnMatrix.h"
#include "UnRenderTarget.h"
#include "UnRenderingThread.h"
#include "UnScenePrivate.h"
#include "UnSceneRenderTargets.h"
#include "UnTextureResource.h"
#include "UnTileRenderer.h"
#include "UnWorld.h"

UBOOL IsInRenderingThread(); // 82445210

namespace {

// draws a batch on the render thread, which frees it
class FFlushCommand : public FRenderCommand {
public:
    FFlushCommand(FBatchedElements* elements, const FMatrix& transform, DWORD sizeX, DWORD sizeY, UBOOL hitTesting)
        : Elements(elements), Transform(transform), SizeX(sizeX), SizeY(sizeY), bHitTesting(hitTesting)
    {
    }

    // 82327e00
    DWORD Execute() override
    {
        Elements->Draw(GDirect3DDevice, Transform, SizeX, SizeY, bHitTesting, 1.f / GEngine->Client->DisplayGamma);
        delete Elements;
        return sizeof(*this);
    }
    // 82327e88
    const TCHAR* DescribeCommand() const override { return TEXT("FlushCommand"); }

private:
    FBatchedElements* Elements;
    FMatrix Transform;
    DWORD SizeX, SizeY;
    BITFIELD bHitTesting : 1;
};

INT AddVertex(FBatchedElements* elements, FLOAT x, FLOAT y, FLOAT u, FLOAT v, const FLinearColor& color, INT hitProxyId)
{
    const FLOAT position[4] = {x, y, 0.f, 1.f};
    return elements->AddVertex(position, {u, v}, color, hitProxyId);
}

} // namespace

FVector2D GetLayoutSize(const FRenderTarget& target)
{
#if defined(__vita__)
    if (target.GetSizeX() == static_cast<DWORD>(GScreenWidth) && target.GetSizeY() == static_cast<DWORD>(GScreenHeight))
        return {1280.f, 720.f};
#endif
    return {static_cast<FLOAT>(target.GetSizeX()), static_cast<FLOAT>(target.GetSizeY())};
}

// 823278c0: pixels are counted from the top left, and moved by half of one so that texels fall on pixels
FCanvas::FCanvas(FRenderTarget* renderTarget) : AlphaModulate(1.f), RenderTarget(renderTarget)
{
    const FVector2D layout = GetLayoutSize(*renderTarget);
    FMatrix offset = MatrixIdentity;
    offset.WPlane.X = -0.5f * layout.X / static_cast<FLOAT>(renderTarget->GetSizeX());
    offset.WPlane.Y = -0.5f * layout.Y / static_cast<FLOAT>(renderTarget->GetSizeY());
    FMatrix projection = MatrixIdentity;
    projection.XPlane.X = 1.f / (layout.X * 0.5f);
    projection.YPlane.Y = -1.f / (layout.Y * 0.5f);
    projection.WPlane.X = -1.f;
    projection.WPlane.Y = 1.f;
    TransformStack.AddItem(offset * projection);
}

// 82327b60
FCanvas::~FCanvas() { Flush(); }

// 82327bc8
void FCanvas::Flush()
{
    if (BatchedElements) {
        FFlushCommand command(BatchedElements, TransformStack(TransformStack.Num() - 1), RenderTarget->GetSizeX(), RenderTarget->GetSizeY(),
            HitProxyConsumer != nullptr);
        if (!IsInRenderingThread() && GIsThreadedRendering)
            EnqueueRenderCommand<FFlushCommand>(command);
        else
            command.Execute();
    }
    BatchedElements = nullptr;
    BatchedTexture = nullptr;
    BatchedBlendMode = BLEND_MAX;
    BatchedElementType = ELEMENT_Max;
}

// 82327ef0
FBatchedElements* FCanvas::GetBatchedElements(EElementType type, FTexture* texture, EBlendMode blendMode)
{
    if (BatchedElements) {
        const UBOOL fits = (BatchedElementType == ELEMENT_Max || BatchedElementType == type)
            && (!BatchedTexture || !texture || BatchedTexture == texture)
            && (BatchedBlendMode == BLEND_MAX || blendMode == BLEND_MAX || BatchedBlendMode == blendMode);
        if (!fits)
            Flush();
    }
    if (!BatchedElements)
        BatchedElements = new FBatchedElements();
    BatchedTexture = texture;
    BatchedBlendMode = blendMode;
    BatchedElementType = type;
    return BatchedElements;
}

// 82327ff8
void FCanvas::PushRelativeTransform(const FMatrix& transform)
{
    Flush();
    TransformStack.AddItem(transform * TransformStack(TransformStack.Num() - 1));
}

// 82328188
void FCanvas::PushAbsoluteTransform(const FMatrix& transform)
{
    Flush();
    TransformStack.AddItem(transform * TransformStack(0));
}

void FCanvas::PopTransform()
{
    Flush();
    TransformStack.Remove(TransformStack.Num() - 1);
}

// 82328320
void FCanvas::SetHitProxy(HHitProxy* hitProxy)
{
    HitProxy = hitProxy;
    if (HitProxyConsumer && hitProxy)
        HitProxyConsumer->AddHitProxy(hitProxy);
}

// 82328388
void DrawLine2D(FCanvas* canvas, const FVector2D& start, const FVector2D& end, const FLinearColor& color)
{
    FBatchedElements* const elements = canvas->GetBatchedElements(FCanvas::ELEMENT_Line);
    elements->AddLine(MakeVector(start.X, start.Y, 0.f), MakeVector(end.X, end.Y, 0.f), color, canvas->GetHitProxyId());
}

// 82328420
void DrawBox2D(FCanvas* canvas, const FVector2D& min, const FVector2D& max, const FLinearColor& color)
{
    DrawLine2D(canvas, {min.X, min.Y}, {min.X, max.Y}, color);
    DrawLine2D(canvas, {min.X, max.Y}, {max.X, max.Y}, color);
    DrawLine2D(canvas, {max.X, max.Y}, {max.X, min.Y}, color);
    DrawLine2D(canvas, {max.X, min.Y}, {min.X, min.Y}, color);
}

// 82328500: always blended, whatever is asked for. without a texture it is one colour.
void DrawTile(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, const FLinearColor& color,
    const FTextureResource* resource, UBOOL alphaBlend)
{
    FLinearColor tileColor = color;
    tileColor.A *= canvas->AlphaModulate;
#if defined(__vita__)
    // (menus keep faded out pictures as large as the screen: each would be blended with nothing. EDAY_DRAW_UNSEEN_TILES=1: drawn)
    static const UBOOL bAll = std::getenv("EDAY_DRAW_UNSEEN_TILES") != nullptr;
    if (tileColor.A < 0.001f && !canvas->HitProxyConsumer && !bAll)
        return;
#endif
    FTexture* const texture = resource ? const_cast<FTextureResource*>(resource) : GWhiteTexture;
    FBatchedElements* const elements = canvas->GetBatchedElements(FCanvas::ELEMENT_Triangle, texture, BLEND_Translucent);
    const INT hitProxyId = canvas->GetHitProxyId();
    const INT topLeft = AddVertex(elements, x, y, u, v, tileColor, hitProxyId);
    const INT topRight = AddVertex(elements, x + sizeX, y, u + sizeU, v, tileColor, hitProxyId);
    const INT bottomLeft = AddVertex(elements, x, y + sizeY, u, v + sizeV, tileColor, hitProxyId);
    const INT bottomRight = AddVertex(elements, x + sizeX, y + sizeY, u + sizeU, v + sizeV, tileColor, hitProxyId);
    elements->AddTriangle(topLeft, topRight, bottomRight, texture, BLEND_Translucent);
    elements->AddTriangle(topLeft, bottomRight, bottomLeft, texture, BLEND_Translucent);
}

// 82328ac8
void DrawTriangle2D(FCanvas* canvas, const FVector2D& p0, const FVector2D& uv0, const FVector2D& p1, const FVector2D& uv1, const FVector2D& p2,
    const FVector2D& uv2, const FLinearColor& color, UBOOL alphaBlend)
{
    const EBlendMode blendMode = alphaBlend ? BLEND_Translucent : BLEND_Opaque;
    FBatchedElements* const elements = canvas->GetBatchedElements(FCanvas::ELEMENT_Triangle, GWhiteTexture, blendMode);
    const INT hitProxyId = canvas->GetHitProxyId();
    const INT a = AddVertex(elements, p0.X, p0.Y, uv0.X, uv0.Y, color, hitProxyId);
    const INT b = AddVertex(elements, p1.X, p1.Y, uv1.X, uv1.Y, color, hitProxyId);
    const INT c = AddVertex(elements, p2.X, p2.Y, uv2.X, uv2.Y, color, hitProxyId);
    elements->AddTriangle(a, b, c, GWhiteTexture, blendMode);
}

// has a view of its own, which goes with the command
class FDrawTileCommand final : public FRenderCommand {
public:
    struct FTile {
        FLOAT X, Y, SizeX, SizeY, U, V, SizeU, SizeV;
        const FMaterialInstance* Material;
        UBOOL bHitTesting;
        INT HitProxyId;
    };

    FDrawTileCommand(FViewInfo* view, const FTile& tile) : View(view), Tile(tile) {}
    // 823289f8
    DWORD Execute() override
    {
        FTileRenderer().DrawTile(GDirect3DDevice, *View, Tile.Material, Tile.X, Tile.Y, Tile.SizeX, Tile.SizeY, Tile.U, Tile.V, Tile.SizeU, Tile.SizeV,
                                 Tile.bHitTesting, Tile.HitProxyId);
        delete View->Family;
        delete View;
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("DrawTileCommand"); }

private:
    FViewInfo* View;
    FTile Tile;
};

// 823286f8
void DrawTile(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, const FMaterialInstance* material)
{
    canvas->Flush();
    const AWorldInfo* const info = GWorld->GetWorldInfo();
    auto* const family = new FSceneViewFamily;
    family->RenderTarget = canvas->RenderTarget;
    family->CurrentTime = info->TimeSeconds;
    family->CurrentRealTime = info->RealTimeSeconds;
    family->ShowFlags = 0x4023bc200003362; // those of a game
    family->bResolveScene = 0;
    const FLinearColor black{0.f, 0.f, 0.f, 1.f}, white{1.f, 1.f, 1.f, 1.f};
    auto* const view = new FViewInfo(family, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, 0.f, 0.f, static_cast<FLOAT>(canvas->RenderTarget->GetSizeX()),
                                     static_cast<FLOAT>(canvas->RenderTarget->GetSizeY()), MatrixIdentity,
                                     canvas->TransformStack(canvas->TransformStack.Num() - 1), black, white, white,
                                     TArray<const FPrimitiveSceneInfo*>());
    const FDrawTileCommand::FTile tile{x, y, sizeX, sizeY, u, v, sizeU, sizeV, material, canvas->HitProxyConsumer != nullptr, canvas->GetHitProxyId()};
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FDrawTileCommand>(view, tile);
    else
        FDrawTileCommand(view, tile).Execute();
}
