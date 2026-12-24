// the boxes, connectors, lines and sliders that the editors for trees of linked objects draw with.
#include <cmath>
#include <utility>

#include "UnInterpCurve.h"
#include "UnLinkedObjDrawUtils.h"
#include "UnMatrix.h"
#include "UnParticle.h"
#include "UnRenderTarget.h"
#include "UnWorld.h"

namespace {

constexpr INT CaptionHeight = 22;
constexpr FLOAT ConnectorWidth = 8.f;
constexpr FLOAT ConnectorLength = 10.f; // 82bb8440
constexpr INT DescriptionPadding = 8;
constexpr FLOAT MinZoomForConnectors = 0.2f;
constexpr FLOAT MinZoomForText = 0.3f;

const FColor Black = {0, 0, 0, 255};
const FColor BackgroundGrey = {140, 140, 140, 255};
const FLinearColor White = {1.f, 1.f, 1.f, 1.f}; // 82bbe150

FVector2D ToVector2D(const FIntPoint& p) { return {static_cast<FLOAT>(p.X), static_cast<FLOAT>(p.Y)}; }

FLOAT RowLength(const FMatrix& m, INT row)
{
    const FVector& v = MatrixRow(m, row);
    return std::sqrt(v.X * v.X + v.Y * v.Y + v.Z * v.Z);
}

// how much the canvas enlarges, along the axis where that is the most
FLOAT GetZoom(const FCanvas* canvas)
{
    const FMatrix transform = GetCanvasTransform(canvas);
    return SelectMax(SelectMax(RowLength(transform, 0), RowLength(transform, 1)), RowLength(transform, 2));
}

FIntPoint GetTextSize(const TCHAR* text)
{
    FIntPoint size{};
    StringSize(GEngine->SmallFont, size.X, size.Y, TEXT("%s"), text);
    return size;
}

// the labels and connectors share a row: where they begin and how far they are apart
std::pair<INT, INT> SpreadConnectors(INT length, INT count, INT start)
{
    const INT step = length / count;
    return {start + length / 2 + 3 - (count - 1) * step / 2, step};
}

void DrawConnectorName(FCanvas* canvas, const FString& name, INT x, INT y, const FIntPoint& size)
{
    const FLOAT left = static_cast<FLOAT>(x);
    const FLOAT top = static_cast<FLOAT>(y);
    if (LinkedObjDrawUtils::AABBLiesWithinViewport(canvas, left, top, static_cast<FLOAT>(size.X), static_cast<FLOAT>(size.Y)))
        LinkedObjDrawUtils::DrawShadowedString(canvas, left, top, *name, GEngine->SmallFont, White);
}

void DrawPlainTile(FCanvas* canvas, INT x, INT y, FLOAT sizeX, FLOAT sizeY, const FColor& color)
{
    LinkedObjDrawUtils::DrawTile(canvas, static_cast<FLOAT>(x), static_cast<FLOAT>(y), sizeX, sizeY, 0.f, 0.f, 0.f, 0.f, MakeLinearColor(color));
}

void DrawSliderValue(FCanvas* canvas, const FIntPoint& pos, INT below, INT height, const FString& valueText, UBOOL bDrawTextOnSide)
{
    FIntPoint textPos = {pos.X + 2, pos.Y + below};
    if (bDrawTextOnSide) {
        const FIntPoint size = GetTextSize(*valueText);
        textPos = {pos.X - size.X - 2, pos.Y + (height - size.Y) / 2};
        if (!LinkedObjDrawUtils::AABBLiesWithinViewport(canvas, static_cast<FLOAT>(textPos.X), static_cast<FLOAT>(textPos.Y), static_cast<FLOAT>(size.X),
                static_cast<FLOAT>(size.Y)))
            return;
    }
    LinkedObjDrawUtils::DrawString(canvas, static_cast<FLOAT>(textPos.X), static_cast<FLOAT>(textPos.Y), *valueText, GEngine->SmallFont,
        MakeLinearColor(Black));
}

} // namespace

// 82359578
HObject::HObject(UObject* object) : HHitProxy(2), Object(object) {}

HLinkedObjConnectorProxy::HLinkedObjConnectorProxy(UObject* object, INT type, INT index) : HHitProxy(2), ConnObj(object), ConnType(type), ConnIndex(index) {}

HLinkedObjProxySpecial::HLinkedObjProxySpecial(UObject* object, INT specialIndex) : HHitProxy(2), Obj(object), SpecialIndex(specialIndex) {}

// 8235e6d0
FMatrix GetCanvasTransform(const FCanvas* canvas)
{
    return canvas->TransformStack(canvas->TransformStack.Num() - 1) * MatrixInverse(canvas->TransformStack(0));
}

// 8235e860
FVector2D SafeNormal2D(const FVector2D& v)
{
    const FLOAT length = std::sqrt(v.X * v.X + v.Y * v.Y);
    if (length < SMALL_NUMBER)
        return {0.f, 0.f};
    const FLOAT scale = 1.f / length;
    return {v.X * scale, v.Y * scale};
}

// 82567020
FIntPoint RoundToIntPoint(const FVector2D& v)
{
    return {static_cast<INT>(std::floor(v.X + 0.5f)), static_cast<INT>(std::floor(v.Y + 0.5f))};
}

namespace LinkedObjDrawUtils {

// 82563db0
void DrawNGon(FCanvas* canvas, const FVector2D& center, FLOAT radius, const FColor& color)
{
    constexpr INT NumSides = 16;
    if (!AABBLiesWithinViewport(canvas, center.X - radius, center.Y - radius, radius * 2.f, radius * 2.f))
        return;
    FVector2D rim[NumSides + 1];
    for (INT i = 0; i <= NumSides; i++) {
        const FLOAT angle = static_cast<FLOAT>(i) * (2.f * PI / NumSides);
        rim[i] = {center.X + std::cos(angle) * radius, center.Y + std::sin(angle) * radius};
    }
    const FVector2D zero = {0.f, 0.f};
    for (INT i = 0; i < NumSides; i++)
        DrawTriangle2D(canvas, center, zero, rim[i], zero, rim[i + 1], zero, MakeLinearColor(color), 1);
}

// 82563f20
void DrawSpline(FCanvas* canvas, const FIntPoint& start, const FVector2D& startDir, const FIntPoint& end, const FVector2D& endDir, const FColor& color)
{
    constexpr FLOAT PixelsPerStep = 15.f;
    const INT minX = start.X < end.X ? start.X : end.X;
    const INT maxX = start.X < end.X ? end.X : start.X;
    const INT minY = start.Y < end.Y ? start.Y : end.Y;
    const INT maxY = start.Y < end.Y ? end.Y : start.Y;
    if (!AABBLiesWithinViewport(canvas, static_cast<FLOAT>(minX), static_cast<FLOAT>(minY), static_cast<FLOAT>(maxX - minX), static_cast<FLOAT>(maxY - minY)))
        return;
    const UBOOL bArrow = !(GetZoom(canvas) < MinZoomForText);

    const FVector2D from = ToVector2D(start);
    const FVector2D to = ToVector2D(end);
    const auto length = [](FLOAT x, FLOAT y) { return std::sqrt(x * x + y * y); };
    const FLOAT straight = length(to.X - from.X, to.Y - from.Y);
    const FLOAT bent = length((to.X - endDir.X) - (from.X + startDir.X), (to.Y - endDir.Y) - (from.Y + startDir.Y));
    const INT numSteps = static_cast<INT>(std::ceil(SelectMax(straight, bent) * (1.f / PixelsPerStep)));

    FVector2D oldPos = from;
    for (INT i = 0; i < numSteps; i++) {
        const FLOAT alpha = (static_cast<FLOAT>(i) + 1.f) / static_cast<FLOAT>(numSteps);
        const FVector2D newPos = {CubicInterp(from.X, startDir.X, to.X, endDir.X, alpha), CubicInterp(from.Y, startDir.Y, to.Y, endDir.Y, alpha)};
        const FIntPoint oldPixel = RoundToIntPoint(oldPos);
        const FIntPoint newPixel = RoundToIntPoint(newPos);
        DrawLine2D(canvas, ToVector2D(oldPixel), ToVector2D(newPixel), MakeLinearColor(color));
        if (i == numSteps - 1 && i >= 2 && bArrow)
            DrawArrowhead(canvas, newPixel, SafeNormal2D({newPos.X - oldPos.X, newPos.Y - oldPos.Y}), color);
        oldPos = newPos;
    }
}

// 82564328
void DrawArrowhead(FCanvas* canvas, const FIntPoint& pos, const FVector2D& dir, const FColor& color)
{
    constexpr FLOAT Length = 14.f;
    constexpr FLOAT HalfWidth = 4.f;
    if (GetZoom(canvas) <= MinZoomForText)
        return;
    const FVector2D tip = ToVector2D(pos);
    const FVector2D base = {tip.X - dir.X * Length, tip.Y - dir.Y * Length};
    const FVector2D side = {dir.Y * HalfWidth, -dir.X * HalfWidth};
    const FVector2D zero = {0.f, 0.f};
    DrawTriangle2D(canvas, tip, zero, {base.X - side.X, base.Y - side.Y}, zero, {base.X + side.X, base.Y + side.Y}, zero, MakeLinearColor(color), 0);
}

// 825644d0
FIntPoint GetTitleBarSize(FCanvas* canvas, const TCHAR* name)
{
    constexpr INT MinWidth = 64;
    const INT width = GetTextSize(name).X + 10;
    return {width < MinWidth ? MinWidth : width, CaptionHeight};
}

// 82564538
void DrawTitleBar(FCanvas* canvas, const FIntPoint& pos, const FIntPoint& size, const FColor& borderColor, const FColor& bkgColor, const TCHAR* name,
    const TCHAR* comment)
{
    if (AABBLiesWithinViewport(canvas, static_cast<FLOAT>(pos.X), static_cast<FLOAT>(pos.Y), static_cast<FLOAT>(size.X), static_cast<FLOAT>(size.Y))) {
        DrawPlainTile(canvas, pos.X, pos.Y, static_cast<FLOAT>(size.X), static_cast<FLOAT>(size.Y), borderColor);
        DrawPlainTile(canvas, pos.X + 1, pos.Y + 1, static_cast<FLOAT>(size.X - 2), static_cast<FLOAT>(size.Y - 2), bkgColor);
    }

    if (name) {
        const FIntPoint textSize = GetTextSize(name);
        const FLOAT x = static_cast<FLOAT>(pos.X + (size.X - textSize.X) / 2);
        const FLOAT y = static_cast<FLOAT>(pos.Y + (size.Y - textSize.Y) / 2 + 1);
        if (AABBLiesWithinViewport(canvas, x, y, static_cast<FLOAT>(textSize.X), static_cast<FLOAT>(textSize.Y)))
            LinkedObjDrawUtils::DrawShadowedString(canvas, x, y, name, GEngine->SmallFont, MakeLinearColor({128, 255, 255, 255}));
    }

    if (comment) {
        const FIntPoint textSize = GetTextSize(comment);
        const FLOAT x = static_cast<FLOAT>(pos.X + 2);
        const FLOAT y = static_cast<FLOAT>(pos.Y - textSize.Y - 2);
        if (AABBLiesWithinViewport(canvas, x, y, static_cast<FLOAT>(textSize.X), static_cast<FLOAT>(textSize.Y))) {
            const FLOAT zoom = GetZoom(canvas);
            LinkedObjDrawUtils::DrawString(canvas, x, y, comment, GEngine->SmallFont, MakeLinearColor(Black));
            if (zoom > 0.99999f)
                LinkedObjDrawUtils::DrawString(canvas, static_cast<FLOAT>(pos.X + 3), y, comment, GEngine->SmallFont, MakeLinearColor({192, 64, 64, 255}));
        }
    }
}

// 82564a00
FIntPoint GetLogicConnectorsSize(FCanvas* canvas, const FLinkedObjDrawInfo& info)
{
    const auto measure = [](const TArray<FLinkedObjConnInfo>& connectors) {
        FIntPoint total{};
        for (INT i = 0; i < connectors.Num(); i++) {
            const FIntPoint size = GetTextSize(*connectors(i).Name);
            total.X = total.X < size.X ? size.X : total.X;
            if (i > 0)
                total.Y += DescriptionPadding;
            total.Y += size.Y < DescriptionPadding ? DescriptionPadding : size.Y;
        }
        return total;
    };
    const FIntPoint inputs = measure(info.Inputs);
    const FIntPoint outputs = measure(info.Outputs);
    return {inputs.X + outputs.X + 14, (inputs.Y < outputs.Y ? outputs.Y : inputs.Y) + 6};
}

// 82564b78
void DrawLogicConnectors(FCanvas* canvas, FLinkedObjDrawInfo& info, const FIntPoint& pos, const FIntPoint& size)
{
    const UBOOL bHitTesting = canvas->HitProxyConsumer != nullptr;
    const UBOOL bSufficientlyZoomed = GetZoom(canvas) > MinZoomForConnectors;

    const auto draw = [&](const TArray<FLinkedObjConnInfo>& connectors, TArray<INT>& connectorY, INT type) {
        if (connectors.Num() <= 0)
            return;
        const auto [first, step] = SpreadConnectors(size.Y - 6, connectors.Num(), pos.Y);
        connectorY.AddZeroed(connectors.Num());
        for (INT i = 0; i < connectors.Num(); i++) {
            const INT y = first + i * step;
            connectorY(i) = y;
            if (!bSufficientlyZoomed)
                continue;
            const FLinkedObjConnInfo& connector = connectors(i);
            const UBOOL bInput = type == LOC_INPUT;
            if (bHitTesting)
                canvas->SetHitProxy(new HLinkedObjConnectorProxy(info.ObjObject, type, i));
            DrawPlainTile(canvas, bInput ? pos.X - 10 : pos.X + size.X, y - 4, ConnectorLength, ConnectorWidth, connector.Color);
            if (bHitTesting)
                canvas->SetHitProxy(nullptr);
            const FIntPoint textSize = GetTextSize(*connector.Name);
            DrawConnectorName(canvas, connector.Name, bInput ? pos.X + 3 : pos.X + size.X - textSize.X - 3, y - textSize.Y / 2, textSize);
        }
    };
    draw(info.Inputs, info.InputY, LOC_INPUT);
    draw(info.Outputs, info.OutputY, LOC_OUTPUT);
}

// 825651e0
FIntPoint GetVariableConnectorsSize(FCanvas* canvas, const FLinkedObjDrawInfo& info)
{
    FIntPoint largest{};
    for (const TArray<FLinkedObjConnInfo>* connectors : {&info.Variables, &info.Events}) {
        for (INT i = 0; i < connectors->Num(); i++) {
            const FIntPoint size = GetTextSize(*(*connectors)(i).Name);
            largest.X = largest.X < size.X ? size.X : largest.X;
            largest.Y = largest.Y < size.Y ? size.Y : largest.Y;
        }
    }
    return {(info.Variables.Num() + info.Events.Num()) * (largest.X + DescriptionPadding) + 6, largest.Y + 3};
}

// 82565330
void DrawVariableConnectors(FCanvas* canvas, FLinkedObjDrawInfo& info, const FIntPoint& pos, const FIntPoint& size)
{
    const INT numVariables = info.Variables.Num();
    const INT numConnectors = numVariables + info.Events.Num();
    if (!numConnectors)
        return;
    const UBOOL bHitTesting = canvas->HitProxyConsumer != nullptr;
    const UBOOL bSufficientlyZoomed = GetZoom(canvas) > MinZoomForConnectors;

    const INT bottom = pos.Y + size.Y;
    const INT labelY = bottom - (GetVariableConnectorsSize(canvas, info).Y - 3) - 3;
    const auto [first, step] = SpreadConnectors(size.X - 6, numConnectors, pos.X);
    const auto drawName = [&, labelY = labelY](const FString& name, INT x) {
        const FIntPoint textSize = GetTextSize(*name);
        DrawConnectorName(canvas, name, x - textSize.X / 2, labelY, textSize);
    };

    info.VariableX.AddZeroed(numVariables);
    for (INT i = 0; i < numVariables; i++) {
        const INT x = first + i * step;
        info.VariableX(i) = x;
        if (!bSufficientlyZoomed)
            continue;
        const FLinkedObjConnInfo& connector = info.Variables(i);
        if (bHitTesting)
            canvas->SetHitProxy(new HLinkedObjConnectorProxy(info.ObjObject, LOC_VARIABLE, i));
        if (connector.bOutput) {
            const FVector2D zero = {0.f, 0.f};
            DrawTriangle2D(canvas, ToVector2D({x - 6, bottom}), zero, ToVector2D({x + 4, bottom}), zero, ToVector2D({(x - 6 + x + 4) / 2, bottom + 12}),
                zero, MakeLinearColor(connector.Color), 1);
        } else {
            DrawPlainTile(canvas, x - 4, bottom, ConnectorWidth, ConnectorLength, connector.Color);
        }
        if (bHitTesting)
            canvas->SetHitProxy(nullptr);
        drawName(connector.Name, x);
    }

    info.EventX.AddZeroed(info.Events.Num());
    for (INT i = 0; i < info.Events.Num(); i++) {
        const INT x = first + (i + numVariables) * step;
        info.EventX(i) = x;
        if (!bSufficientlyZoomed)
            continue;
        const FLinkedObjConnInfo& connector = info.Events(i);
        if (bHitTesting)
            canvas->SetHitProxy(new HLinkedObjConnectorProxy(info.ObjObject, LOC_EVENT, i));
        DrawPlainTile(canvas, x - 4, bottom, ConnectorWidth, ConnectorLength, connector.Color);
        DrawPlainTile(canvas, x - 5, bottom, ConnectorLength, 2.f, Black);
        if (bHitTesting)
            canvas->SetHitProxy(nullptr);
        drawName(connector.Name, x);
    }
}

// 82565e50: the comment is not shown
void DrawLinkedObj(FCanvas* canvas, FLinkedObjDrawInfo& info, const TCHAR* name, const TCHAR* comment, const FColor& borderColor, const FColor& bkgColor,
    const FIntPoint& pos)
{
    const FIntPoint titleSize = GetTitleBarSize(canvas, name);
    const FIntPoint logicSize = GetLogicConnectorsSize(canvas, info);
    const FIntPoint variableSize = GetVariableConnectorsSize(canvas, info);
    INT width = titleSize.X < logicSize.X ? logicSize.X : titleSize.X;
    width = width < variableSize.X ? variableSize.X : width;
    const INT bodyHeight = logicSize.Y + variableSize.Y;
    info.DrawWidth = width;
    info.DrawHeight = titleSize.Y + bodyHeight + 3;

    const UBOOL bHitTesting = canvas->HitProxyConsumer != nullptr;
    if (bHitTesting)
        canvas->SetHitProxy(new HObject(info.ObjObject));
    DrawTitleBar(canvas, pos, {width, titleSize.Y}, borderColor, bkgColor, name, nullptr);
    const INT bodyY = pos.Y + titleSize.Y + 1;
    DrawPlainTile(canvas, pos.X, bodyY, static_cast<FLOAT>(width), static_cast<FLOAT>(bodyHeight), borderColor);
    DrawPlainTile(canvas, pos.X + 1, bodyY + 1, static_cast<FLOAT>(width - 2), static_cast<FLOAT>(bodyHeight - 2), BackgroundGrey);
    if (bHitTesting)
        canvas->SetHitProxy(nullptr);

    DrawLogicConnectors(canvas, info, {pos.X, bodyY}, {width, logicSize.Y});
    DrawVariableConnectors(canvas, info, {pos.X, bodyY + logicSize.Y}, {width, variableSize.Y});
}

// 82566168
INT DrawSlider(FCanvas* canvas, const FIntPoint& pos, INT width, const FColor& borderColor, FLOAT sliderPosition, const FString& valueText, UObject* object,
    INT sliderIndex, UBOOL bDrawTextOnSide)
{
    constexpr INT Height = 19;
    constexpr INT HandleWidth = 7;
    if (AABBLiesWithinViewport(canvas, static_cast<FLOAT>(pos.X), static_cast<FLOAT>(pos.Y), static_cast<FLOAT>(width), static_cast<FLOAT>(Height))) {
        const FLOAT zoom = GetZoom(canvas);
        const INT handleX = static_cast<INT>(static_cast<FLOAT>(width - HandleWidth - 4) * sliderPosition + static_cast<FLOAT>(pos.X + 2));
        const UBOOL bHitTesting = canvas->HitProxyConsumer != nullptr;
        if (bHitTesting)
            canvas->SetHitProxy(new HLinkedObjProxySpecial(object, sliderIndex));
        DrawPlainTile(canvas, pos.X, pos.Y - 1, static_cast<FLOAT>(width), static_cast<FLOAT>(Height), borderColor);
        DrawPlainTile(canvas, pos.X + 1, pos.Y, static_cast<FLOAT>(width - 2), static_cast<FLOAT>(Height - 2), BackgroundGrey);
        if (zoom > MinZoomForConnectors)
            DrawTile(canvas, static_cast<FLOAT>(handleX), static_cast<FLOAT>(pos.Y + 1), static_cast<FLOAT>(HandleWidth), 15.f, 0.f, 0.f, 1.f, 1.f,
                MakeLinearColor(Black));
        if (bHitTesting)
            canvas->SetHitProxy(nullptr);
    }
    DrawSliderValue(canvas, pos, Height + 1, Height + 1, valueText, bDrawTextOnSide);
    return Height;
}

// 825666a0
INT Draw2DSlider(FCanvas* canvas, const FIntPoint& pos, INT width, const FColor& borderColor, FLOAT positionX, FLOAT positionY, const FString& valueText,
    UObject* object, INT sliderIndex, UBOOL bDrawTextOnSide)
{
    constexpr INT HandleSize = 15;
    const FLOAT edge = static_cast<FLOAT>(width);
    if (AABBLiesWithinViewport(canvas, static_cast<FLOAT>(pos.X), static_cast<FLOAT>(pos.Y), edge, edge)) {
        const FLOAT zoom = GetZoom(canvas);
        const FLOAT range = static_cast<FLOAT>(width - HandleSize - 4);
        const INT handleX = static_cast<INT>(range * positionX) + pos.X + 2;
        const INT handleY = static_cast<INT>(range * positionY) + pos.Y + 2;
        const UBOOL bHitTesting = canvas->HitProxyConsumer != nullptr;
        if (bHitTesting)
            canvas->SetHitProxy(new HLinkedObjProxySpecial(object, sliderIndex));
        DrawPlainTile(canvas, pos.X, pos.Y - 1, edge, edge, borderColor);
        DrawPlainTile(canvas, pos.X + 1, pos.Y, static_cast<FLOAT>(width - 2), static_cast<FLOAT>(width - 2), BackgroundGrey);
        if (zoom > MinZoomForConnectors)
            DrawTile(canvas, static_cast<FLOAT>(handleX), static_cast<FLOAT>(handleY), static_cast<FLOAT>(HandleSize), static_cast<FLOAT>(HandleSize), 0.f,
                0.f, 1.f, 1.f, MakeLinearColor(Black));
        if (bHitTesting)
            canvas->SetHitProxy(nullptr);
    }
    DrawSliderValue(canvas, pos, width + 1, width + 1, valueText, bDrawTextOnSide);
    return width;
}

// 82566be0
UBOOL AABBLiesWithinViewport(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY)
{
    const FMatrix transform = GetCanvasTransform(canvas);
    const FLOAT zoom = GetZoom(canvas);
    const FRenderTarget* const target = canvas->RenderTarget;
    if (!target)
        return 0;
    const FVector origin = TransformPoint(transform, MakeVector(x, y, 0.f));
    return origin.X <= static_cast<FLOAT>(target->GetSizeX()) && origin.X + sizeX * zoom >= 0.f && origin.Y <= static_cast<FLOAT>(target->GetSizeY())
        && origin.Y + sizeY * zoom >= 0.f;
}

// 82566d80: the texture always starts at its corner, u and v have no effect
void DrawTile(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, const FLinearColor& color,
    const FTextureResource* texture)
{
    if (AABBLiesWithinViewport(canvas, x, y, sizeX, sizeY))
        ::DrawTile(canvas, x, y, sizeX, sizeY, 0.f, 0.f, sizeU, sizeV, color, texture, 1);
}

// 82566e20
INT DrawString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color)
{
    if (GetZoom(canvas) <= MinZoomForText)
        return 0;
    return ::DrawString(canvas, x, y, text, font, color);
}

// 82566f10: the shadow is left out when the text is made smaller
INT DrawShadowedString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color)
{
    const FLOAT zoom = GetZoom(canvas);
    if (zoom <= MinZoomForText)
        return 0;
    if (zoom < 0.99999f)
        return ::DrawString(canvas, x, y, text, font, color);
    ::DrawShadowedString(canvas, x, y, text, font, color);
    return 0;
}

} // namespace LinkedObjDrawUtils
