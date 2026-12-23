// the image of a widget: fits it into the space it gets and draws it
#include "UnCanvas.h"
#include "UnUI.h"
#include <math.h>

// 822f6b80
void UUITexture::CalculateExtent(FLOAT& width, FLOAT& height) const
{
    const USurface* surface = Cast<UTexture>(ImageTexture);
    if (!surface)
        surface = Cast<UMaterialInstance>(ImageTexture);
    if (!surface && ImageStyleData.bInitialized)
        surface = ImageStyleData.FallbackImage;
    if (surface) {
        width = surface->GetSurfaceWidth();
        height = surface->GetSurfaceHeight();
    }
}

// 822f6b68
void UUITexture::CalculateExtent(FVector2D& extent) const { CalculateExtent(extent.X, extent.Y); }

// 822f6008: works out the space and the part of the image in one direction
static void AdjustImage(UBOOL vertical, const USurface* image, const FUIStyleDataContainer& style, const FRenderParameters& given, FRenderParameters& result)
{
    const FUIImageAdjustmentData& adjustment = style.AdjustmentType[vertical];
    const FLOAT asked = vertical ? given.ImageExtent.Y : given.ImageExtent.X;
    const FLOAT size = asked > 0.f ? asked : vertical ? image->GetSurfaceHeight() : image->GetSurfaceWidth();
    const FLOAT space = vertical ? given.DrawYL : given.DrawXL;
    FLOAT& position = vertical ? result.DrawY : result.DrawX;
    FLOAT& extent = vertical ? result.DrawYL : result.DrawXL;
    FLOAT& coordinate = vertical ? result.DrawCoords.V : result.DrawCoords.U;
    FLOAT& coordinateSize = vertical ? result.DrawCoords.VL : result.DrawCoords.UL;
    if (coordinateSize == 0.f)
        coordinateSize = size;

    FLOAT* moved = &position;
    FLOAT rest;
    if (adjustment.AdjustmentType == ADJUST_None) {
        rest = fabsf(size - space);
        if (size > space) {
            // only the part that fits is shown
            coordinateSize = space / size * coordinateSize;
            moved = &coordinate;
        } else {
            extent = size;
        }
    } else if (adjustment.AdjustmentType == ADJUST_Bound) {
        extent = size;
        rest = space - size;
    } else {
        return;
    }
    if (adjustment.Alignment == UIALIGN_Center)
        *moved += rest * 0.5f;
    else if (adjustment.Alignment == UIALIGN_Right)
        *moved += rest;
}

// 822f61e8: a material is drawn through the scene client's instance, which adds the opacity of the canvas
static void DrawImagePart(FCanvas* canvas, USurface* image, const FUIStyleDataContainer& style, FLOAT x, FLOAT y, FLOAT width, FLOAT height, FLOAT u, FLOAT v,
    FLOAT sizeU, FLOAT sizeV)
{
    const FLOAT scaleU = 1.f / image->GetSurfaceWidth(), scaleV = 1.f / image->GetSurfaceHeight();
    u *= scaleU;
    sizeU *= scaleU;
    v *= scaleV;
    sizeV *= scaleV;
    if (const UTexture* const texture = Cast<UTexture>(image)) {
        DrawTile(canvas, x, y, width, height, u, v, sizeU, sizeV, style.DrawColor, texture->Resource, 1);
        return;
    }
    UMaterialInstance* const material = Cast<UMaterialInstance>(image);
    if (!material)
        return;
    const UUIInteraction* const controller = GetUIController();
    UGameUISceneClient* const client = controller ? controller->SceneClient : nullptr;
    if (!client) {
        DrawTile(canvas, x, y, width, height, u, v, sizeU, sizeV, material->GetInstance(0));
        return;
    }
    UMaterialInstanceConstant* const opacity = client->OpacityParameter;
    opacity->SetScalarParameterValue(client->OpacityParameterName, canvas->AlphaModulate);
    opacity->Parent = material;
    opacity->InitResources();
    DrawTile(canvas, x, y, width, height, u, v, sizeU, sizeV, opacity->GetInstance(0));
    opacity->Parent = nullptr;
    opacity->InitResources();
}

// 822f63f8: an image with a protected border. the border keeps its width and the inside is stretched.
static void DrawBorderedImage(FCanvas* canvas, USurface* image, const FUIStyleDataContainer& style, const FRenderParameters& parameters)
{
    const FLOAT left = style.AdjustmentType[UIORIENT_Horizontal].ProtectedRegion.Value[0], right = style.AdjustmentType[UIORIENT_Horizontal].ProtectedRegion.Value[1];
    const FLOAT top = style.AdjustmentType[UIORIENT_Vertical].ProtectedRegion.Value[0], bottom = style.AdjustmentType[UIORIENT_Vertical].ProtectedRegion.Value[1];
    const FLOAT x = parameters.DrawX, y = parameters.DrawY;
    const FLOAT insideX = x + left, insideY = y + top;
    const FLOAT insideWidth = parameters.DrawXL - (right + left), insideHeight = parameters.DrawYL - (bottom + top);
    const FLOAT imageWidth = image->GetSurfaceWidth(), imageHeight = image->GetSurfaceHeight();
    const FLOAT sizeU = imageWidth - left - right, sizeV = imageHeight - top - bottom;
    const FLOAT outerX = insideX - left, outerY = insideY - top;
    const FLOAT width = insideWidth + right + left, height = insideHeight + bottom + top;

    // the coordinates of the borders are those of the console: they count from the inside
    DrawImagePart(canvas, image, style, insideX, insideY, insideWidth, insideHeight, left, top, sizeU, sizeV);
    if (left != 0.f)
        DrawImagePart(canvas, image, style, outerX, outerY, left, height, left, top, left, imageHeight);
    if (right != 0.f)
        DrawImagePart(canvas, image, style, insideWidth + insideX, outerY, right, height, sizeU, top, right, imageHeight);
    if (top != 0.f)
        DrawImagePart(canvas, image, style, outerX, outerY, width, top, left, top, imageWidth, top);
    if (bottom != 0.f)
        DrawImagePart(canvas, image, style, outerX, insideHeight + insideY, width, bottom, left, sizeV, imageWidth, bottom);
}

// 822f65c8: only the middle of the image is stretched, the corners keep their size. a negative space mirrors the image.
static void DrawStretchedImage(FCanvas* canvas, USurface* image, const FUIStyleDataContainer& style, const FRenderParameters& parameters)
{
    const FLOAT x = parameters.DrawX, y = parameters.DrawY, width = parameters.DrawXL, height = parameters.DrawYL;
    const FLOAT u = parameters.DrawCoords.U, v = parameters.DrawCoords.V, sizeU = parameters.DrawCoords.UL, sizeV = parameters.DrawCoords.VL;
    const FLOAT spaceX = fabsf(width), spaceY = fabsf(height);
    const FLOAT halfU = sizeU * 0.5f, halfV = sizeV * 0.5f;
    const FLOAT middleWidth = copysignf(spaceX - sizeU, width), middleHeight = copysignf(spaceY - sizeV, height);
    const UBOOL stretchX = !(sizeU >= spaceX) && style.AdjustmentType[UIORIENT_Horizontal].AdjustmentType == ADJUST_Stretch;
    const UBOOL stretchY = !(sizeV >= spaceY) && style.AdjustmentType[UIORIENT_Vertical].AdjustmentType == ADJUST_Stretch;
    const FLOAT sideWidth = copysignf(stretchX ? halfU : spaceX * 0.5f, width), sideHeight = copysignf(stretchY ? halfV : spaceY * 0.5f, height);
    const FLOAT farX = width + x - sideWidth, farY = height + y - sideHeight;
    const FLOAT farU = sizeU + u - halfU, farV = sizeV + v - halfV;

    if (stretchX) {
        DrawImagePart(canvas, image, style, sideWidth + x, y, middleWidth, sideHeight, halfU + u, v, 1.f, halfV);
        DrawImagePart(canvas, image, style, sideWidth + x, farY, middleWidth, sideHeight, halfU + u, farV, 1.f, halfV);
    }
    if (stretchY) {
        DrawImagePart(canvas, image, style, x, sideHeight + y, sideWidth, middleHeight, u, halfV + v, halfU, 1.f);
        DrawImagePart(canvas, image, style, farX, sideHeight + y, sideWidth, middleHeight, farU, halfV + v, halfU, 1.f);
    }
    if (stretchX && stretchY)
        DrawImagePart(canvas, image, style, sideWidth + x, sideHeight + y, middleWidth, middleHeight, halfU + u, halfV + v, 1.f, 1.f);
    DrawImagePart(canvas, image, style, x, y, sideWidth, sideHeight, u, v, halfU, halfV);
    DrawImagePart(canvas, image, style, farX, y, sideWidth, sideHeight, farU, v, halfU, halfV);
    DrawImagePart(canvas, image, style, x, farY, sideWidth, sideHeight, u, farV, halfU, halfV);
    DrawImagePart(canvas, image, style, farX, farY, sideWidth, sideHeight, farU, farV, halfU, halfV);
}

// 822f69b8
void UUITexture::Render_Texture(FCanvas* canvas, const FRenderParameters& parameters)
{
    USurface* const image = ImageTexture ? ImageTexture : ImageStyleData.FallbackImage;
    if (!image || !ImageStyleData.bInitialized)
        return;
    FRenderParameters adjusted = parameters;
    if (!ImageTexture)
        adjusted.DrawCoords = ImageStyleData.AtlasCoords;
    AdjustImage(0, image, ImageStyleData, parameters, adjusted);
    AdjustImage(1, image, ImageStyleData, parameters, adjusted);

    const FUIImageAdjustmentData& horizontal = ImageStyleData.AdjustmentType[UIORIENT_Horizontal];
    const FUIImageAdjustmentData& vertical = ImageStyleData.AdjustmentType[UIORIENT_Vertical];
    const UBOOL hasBorder = horizontal.ProtectedRegion.Value[0] != 0.f || horizontal.ProtectedRegion.Value[1] != 0.f || vertical.ProtectedRegion.Value[0] != 0.f
        || vertical.ProtectedRegion.Value[1] != 0.f;
    if (hasBorder)
        DrawBorderedImage(canvas, image, ImageStyleData, adjusted);
    else if (horizontal.AdjustmentType == ADJUST_Stretch || vertical.AdjustmentType == ADJUST_Stretch)
        DrawStretchedImage(canvas, image, ImageStyleData, adjusted);
    else
        DrawImagePart(canvas, image, ImageStyleData, adjusted.DrawX, adjusted.DrawY, adjusted.DrawXL, adjusted.DrawYL, adjusted.DrawCoords.U, adjusted.DrawCoords.V,
            adjusted.DrawCoords.UL, adjusted.DrawCoords.VL);
}
