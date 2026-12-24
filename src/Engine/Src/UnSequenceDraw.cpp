// how the kismet editor draws the objects of a sequence and the links between them.
#include "UnNavigation.h"
#include "UnLinkedObjDrawUtils.h"
#include "UnClient.h"
#include "UnParticle.h"
#include "UnAnim.h"
#include <cmath>

namespace {

const FColor White = {255, 255, 255, 255};
const FColor Yellow = {0, 255, 255, 255};
const FColor Black = {0, 0, 0, 255};
const FColor Red = {0, 0, 255, 255};
const FColor Orange = {0, 128, 255, 255};
const FColor Green = {0, 255, 0, 255};
const FColor BackgroundGrey = {140, 140, 140, 255};
const FColor CommentColor = {192, 64, 64, 255};
const FColor NameColor = {64, 64, 255, 255};
const FColor MouseOverConnectorColor = {0, 225, 225, 255}; // 82bbe13c
const FColor TitleColor = {112, 112, 112, 255};            // 82bbe140
const FColor SequenceTitleColor = {200, 112, 112, 255};    // 82bbe144
const FColor MatineeTitleColor = {0, 112, 200, 255};       // 82bbe148
const FColor OutdatedColor = {0, 0, 128, 255};

constexpr INT VariableRadius = 32;
constexpr INT TriangleHeight = 32; // of the points above and below the connectors of an event
constexpr INT MaxSpriteSize = 64;
const FVector2D Zero = {0.f, 0.f};

FLOAT ToFloat(INT value) { return static_cast<FLOAT>(value); }
FVector2D Point(INT x, INT y) { return {ToFloat(x), ToFloat(y)}; }

FColor Darken(const FColor& color)
{
    const FLinearColor linear = MakeLinearColor(color);
    return MakeColor({linear.R * 0.8f, linear.G * 0.8f, linear.B * 0.8f, linear.A * 0.8f});
}

void DrawPlainTile(FCanvas* canvas, INT x, INT y, INT sizeX, INT sizeY, const FColor& color)
{
    DrawTile(canvas, ToFloat(x), ToFloat(y), ToFloat(sizeX), ToFloat(sizeY), 0.f, 0.f, 0.f, 0.f, MakeLinearColor(color), nullptr, 0);
}

void DrawPlainTriangle(FCanvas* canvas, const FVector2D& a, const FVector2D& b, const FVector2D& c, const FColor& color)
{
    DrawTriangle2D(canvas, a, Zero, b, Zero, c, Zero, MakeLinearColor(color), 1);
}

// what is drawn while it exists can be clicked on as the object
class FObjectProxyScope {
public:
    FObjectProxyScope(FCanvas* canvas, HHitProxy* proxy) : Canvas(canvas)
    {
        if (proxy)
            canvas->SetHitProxy(proxy);
    }
    ~FObjectProxyScope() { Close(); }
    void Close()
    {
        if (Canvas && Canvas->HitProxyConsumer)
            Canvas->SetHitProxy(nullptr);
        Canvas = nullptr;
    }

private:
    FCanvas* Canvas;
};

HHitProxy* MakeObjectProxy(const FCanvas* canvas, UObject* object) { return canvas->HitProxyConsumer ? new HObject(object) : nullptr; }

FLOAT GetZoom(const FCanvas* canvas)
{
    const FMatrix transform = GetCanvasTransform(canvas);
    FLOAT zoom = 0.f;
    for (INT i = 0; i < 3; i++) {
        const FVector& row = MatrixRow(transform, i);
        zoom = std::max(zoom, std::sqrt(row.X * row.X + row.Y * row.Y + row.Z * row.Z));
    }
    return zoom;
}

// the picture an actor has in the editor, in the colour of its light
void DrawActorSprite(FCanvas* canvas, const AActor* actor, FLOAT centerX, INT centerY, UBOOL bWholePixels)
{
    const USpriteComponent* sprite = nullptr;
    const ULightComponent* light = nullptr;
    for (INT i = 0; i < actor->Components.Num() && !(sprite && light); i++) {
        UActorComponent* const component = actor->Components(i);
        if (const USpriteComponent* const found = Cast<USpriteComponent>(component)) {
            if (!found->HiddenEditor)
                sprite = found;
        } else if (const ULightComponent* const foundLight = Cast<ULightComponent>(component)) {
            light = foundLight;
        }
    }
    if (!sprite)
        return;
    FColor color = {128, 128, 128, 255};
    if (light) {
        color = light->LightColor;
        color.A = 255;
    }
    const INT sizeX = std::min(sprite->Sprite->SizeX, MaxSpriteSize);
    const INT sizeY = std::min(sprite->Sprite->SizeY, MaxSpriteSize);
    const FLOAT x = centerX - ToFloat(sizeX / 2);
    DrawTile(canvas, bWholePixels ? ToFloat(static_cast<INT>(x)) : x, ToFloat(centerY - sizeY / 2), ToFloat(sizeX), ToFloat(sizeY), 0.f, 0.f, 1.f, 1.f,
        MakeLinearColor(color), sprite->Sprite->Resource, 1);
}

void DrawStatusMaterial(FCanvas* canvas, const FVector& center, UBOOL bTick)
{
    if (!GEngine->TickMaterial || !GEngine->CrossMaterial)
        return;
    const UMaterial* const material = bTick ? GEngine->TickMaterial : GEngine->CrossMaterial;
    DrawTile(canvas, center.X - 16.f, center.Y - 16.f, 32.f, 32.f, 0.f, 0.f, 1.f, 1.f, material->GetInstance(0));
}

void DrawArrowTo(FCanvas* canvas, const FIntPoint& from, const FIntPoint& to, const FColor& color)
{
    LinkedObjDrawUtils::DrawArrowhead(canvas, to, SafeNormal2D(Point(to.X - from.X, to.Y - from.Y)), color);
}

template <class T>
void RemoveEmptyLinks(TArray<T*>& links)
{
    for (INT i = links.Num() - 1; i >= 0; i--)
        if (!links(i))
            links.Remove(i);
}

} // namespace

FIntRect USequenceObject::GetSeqObjBoundingBox() { return {}; }

// 82359988
FColor USequenceObject::GetBorderColor(UBOOL bSelected, UBOOL bMouseOver) const
{
    if (bSelected)
        return {0, 255, 255, 255};
    return bMouseOver ? ObjColor : Darken(ObjColor);
}

// the name with what is special about the object
FString USequenceObject::GetTitle() const
{
    FString title = ObjName;
    const USequenceEvent* const event = Cast<USequenceEvent>(const_cast<USequenceObject*>(this));
    if (event && event->bClientSideOnly)
        title += TEXT(" (ClientSideOnly)");
    if (ObjInstanceVersion != ObjClassVersion && !IsA(USequence::StaticClass()))
        title += TEXT(" (Outdated)");
    return title;
}

// 82359a40
FIntPoint USequenceOp::GetTitleBarSize(FCanvas* canvas) const { return LinkedObjDrawUtils::GetTitleBarSize(canvas, *GetTitle()); }

// 82359b70
void USequenceOp::DrawTitleBar(FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, const FIntPoint& pos, const FIntPoint& size) const
{
    FColor background = TitleColor;
    const UBOOL isSequence = IsA(USequence::StaticClass());
    if (isSequence)
        background = SequenceTitleColor;
    else if (ObjInstanceVersion != ObjClassVersion)
        background = OutdatedColor;
    else if (IsA(USeqAct_Interp::StaticClass()))
        background = MatineeTitleColor;
    LinkedObjDrawUtils::DrawTitleBar(canvas, pos, size, GetBorderColor(bSelected, bMouseOver), background, *GetTitle(),
        ObjComment.Len() > 0 ? *ObjComment : nullptr);
}

// 82359db0
FIntRect USequenceOp::GetSeqObjBoundingBox() { return {ObjPosX, ObjPosY, ObjPosX + DrawWidth, ObjPosY + DrawHeight}; }
// 8235c0a0
FIntRect USequenceEvent::GetSeqObjBoundingBox() { return {ObjPosX, ObjPosY, ObjPosX + MaxWidth, ObjPosY + DrawHeight}; }
// 8235d108
FIntRect USequenceVariable::GetSeqObjBoundingBox()
{
    return {ObjPosX, ObjPosY, ObjPosX + 2 * VariableRadius, ObjPosY + 2 * VariableRadius};
}

// 82359de0: types as in GetConnectionLocation. a variable link has the colour of its variables
FColor USequenceOp::GetConnectionColor(INT type, INT index, INT mouseOverConnType, INT mouseOverConnIndex)
{
    const UBOOL isMouseOver = mouseOverConnType == type && mouseOverConnIndex == index;
    const auto logicColor = [isMouseOver](const auto& link) {
        return isMouseOver ? MouseOverConnectorColor : link.bDisabled ? Red : link.bDisabledPIE ? Orange : Black;
    };
    if (type == LOC_INPUT)
        return logicColor(InputLinks(index));
    if (type == LOC_OUTPUT)
        return logicColor(OutputLinks(index));
    if (type == LOC_VARIABLE) {
        FColor color = Black;
        if (index >= 0 && index < VariableLinks.Num() && VariableLinks(index).ExpectedType)
            color = static_cast<USequenceVariable*>(VariableLinks(index).ExpectedType->GetDefaultObject())->ObjColor;
        return isMouseOver ? color : Darken(color);
    }
    if (type == LOC_EVENT)
        return isMouseOver ? Red : Darken(Red);
    return Black;
}

// 8235e558: red is a class whose branch ends the search
FColor USeqCond_SwitchClass::GetConnectionColor(INT type, INT index, INT mouseOverConnType, INT mouseOverConnIndex)
{
    if (type == LOC_OUTPUT && !(mouseOverConnType == LOC_OUTPUT && mouseOverConnIndex == index) && !ClassArray(index).bFallThru)
        return Red;
    return Super::GetConnectionColor(type, index, mouseOverConnType, mouseOverConnIndex);
}

// 8235a068
void USequenceOp::MakeLinkedObjDrawInfo(FLinkedObjDrawInfo& info, INT mouseOverConnType, INT mouseOverConnIndex)
{
    const auto add = [&](TArray<FLinkedObjConnInfo>& connectors, INT type, INT index, const FString& name, UBOOL bOutput) {
        FLinkedObjConnInfo connector;
        connector.Name = name;
        connector.Color = GetConnectionColor(type, index, mouseOverConnType, mouseOverConnIndex);
        connector.bOutput = bOutput;
        connectors.AddItem(connector);
    };
    for (INT i = 0; i < InputLinks.Num(); i++)
        if (!InputLinks(i).bHidden)
            add(info.Inputs, LOC_INPUT, i, InputLinks(i).LinkDesc, 0);
    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (!OutputLinks(i).bHidden)
            add(info.Outputs, LOC_OUTPUT, i, OutputLinks(i).LinkDesc, 0);
    for (INT i = 0; i < VariableLinks.Num(); i++)
        if (!VariableLinks(i).bHidden)
            add(info.Variables, LOC_VARIABLE, i, VariableLinks(i).LinkDesc, VariableLinks(i).bWriteable);
    for (INT i = 0; i < EventLinks.Num(); i++)
        if (!EventLinks(i).bHidden)
            add(info.Events, LOC_EVENT, i, EventLinks(i).LinkDesc, 0);
    info.ObjObject = this;
}

// 8235a9a0
FIntPoint USequenceOp::GetLogicConnectorsSize(FCanvas* canvas)
{
    FLinkedObjDrawInfo info;
    MakeLinkedObjDrawInfo(info);
    return LinkedObjDrawUtils::GetLogicConnectorsSize(canvas, info);
}

// 8235ab70
FIntPoint USequenceOp::GetVariableConnectorsSize(FCanvas* canvas)
{
    FLinkedObjDrawInfo info;
    MakeLinkedObjDrawInfo(info);
    return LinkedObjDrawUtils::GetVariableConnectorsSize(canvas, info);
}

// 8235ac40: remembers where the connectors are, the links are drawn to there
void USequenceOp::DrawLogicConnectors(FCanvas* canvas, const FIntPoint& pos, const FIntPoint& size, INT mouseOverConnType, INT mouseOverConnIndex)
{
    DrawWidth = size.X;
    FLinkedObjDrawInfo info;
    MakeLinkedObjDrawInfo(info, mouseOverConnType, mouseOverConnIndex);
    LinkedObjDrawUtils::DrawLogicConnectors(canvas, info, pos, size);
    INT shown = 0;
    for (INT i = 0; i < InputLinks.Num(); i++)
        if (!InputLinks(i).bHidden)
            InputLinks(i).DrawY = info.InputY(shown++);
    shown = 0;
    for (INT i = 0; i < OutputLinks.Num(); i++)
        if (!OutputLinks(i).bHidden)
            OutputLinks(i).DrawY = info.OutputY(shown++);
}

// 8235ada0
void USequenceOp::DrawVariableConnectors(FCanvas* canvas, const FIntPoint& pos, const FIntPoint& size, INT mouseOverConnType, INT mouseOverConnIndex)
{
    DrawHeight = pos.Y - ObjPosY + size.Y;
    FLinkedObjDrawInfo info;
    MakeLinkedObjDrawInfo(info, mouseOverConnType, mouseOverConnIndex);
    LinkedObjDrawUtils::DrawVariableConnectors(canvas, info, pos, size);
    INT shown = 0;
    for (INT i = 0; i < VariableLinks.Num(); i++)
        if (!VariableLinks(i).bHidden)
            VariableLinks(i).DrawX = info.VariableX(shown++);
    shown = 0;
    for (INT i = 0; i < EventLinks.Num(); i++)
        if (!EventLinks(i).bHidden)
            EventLinks(i).DrawX = info.EventX(shown++);
}

// 8235af10
void USequenceOp::DrawLogicLinks(FCanvas* canvas, UBOOL bCurves, const TArray<USequenceObject*>& selectedObjects)
{
    const UBOOL isSelected = selectedObjects.FindItem(this) != -1;
    for (INT i = 0; i < OutputLinks.Num(); i++) {
        const FSeqOpOutputLink& link = OutputLinks(i);
        const FIntPoint start = GetConnectionLocation(LOC_OUTPUT, i);
        for (INT j = 0; j < link.Links.Num(); j++) {
            USequenceOp* const target = link.Links(j).LinkedOp;
            const INT inputIndex = link.Links(j).InputLinkIdx;
            if (!target || inputIndex < 0 || inputIndex >= target->InputLinks.Num())
                continue;
            const FIntPoint end = target->GetConnectionLocation(LOC_INPUT, inputIndex);
            const FSeqOpInputLink& input = target->InputLinks(inputIndex);
            FColor color = Black;
            if (isSelected || selectedObjects.FindItem(target) != -1)
                color = Yellow;
            else if (link.bDisabled || input.bDisabled)
                color = Red;
            else if (link.bDisabledPIE || input.bDisabledPIE)
                color = Orange;
            else if (link.bHasImpulse)
                color = Green;
            if (bCurves) {
                const FVector2D direction = {ToFloat(std::abs(start.X - end.X)), 0.f};
                LinkedObjDrawUtils::DrawSpline(canvas, start, direction, end, direction, color);
            } else {
                DrawLine2D(canvas, Point(start.X, start.Y), Point(end.X, end.Y), MakeLinearColor(color));
                DrawArrowTo(canvas, start, end, color);
            }
        }
        if (link.ActivateDelay > 0.f)
            DrawString(canvas, ToFloat(start.X), ToFloat(start.Y), *Printf(TEXT("Delay %2.1f"), link.ActivateDelay), GEngine->SmallFont, MakeLinearColor(White));
    }
}

// 8235b488: the arrow points at what is written
void USequenceOp::DrawVariableLinks(FCanvas* canvas, UBOOL bCurves, const TArray<USequenceObject*>& selectedObjects)
{
    const UBOOL isSelected = selectedObjects.FindItem(this) != -1;
    for (INT i = 0; i < VariableLinks.Num(); i++) {
        FSeqVarLink& link = VariableLinks(i);
        const FIntPoint start = GetConnectionLocation(LOC_VARIABLE, i);
        RemoveEmptyLinks(link.LinkedVariables);
        for (INT j = 0; j < link.LinkedVariables.Num(); j++) {
            USequenceVariable* const variable = link.LinkedVariables(j);
            const FIntPoint end = {variable->ObjPosX + variable->DrawWidth, variable->ObjPosY + variable->DrawHeight};
            const UBOOL highlight = isSelected || selectedObjects.FindItem(variable) != -1;
            const FColor color = highlight ? Yellow : Darken(variable->ObjColor);
            if (bCurves) {
                const FLOAT tension = ToFloat(std::abs(start.Y - end.Y));
                if (link.bWriteable)
                    LinkedObjDrawUtils::DrawSpline(canvas, start, {0.f, tension}, end, Zero, color);
                else
                    LinkedObjDrawUtils::DrawSpline(canvas, end, Zero, start, {0.f, -tension}, color);
            } else {
                DrawLine2D(canvas, Point(start.X, start.Y), Point(end.X, end.Y), MakeLinearColor(color));
                if (link.bWriteable)
                    DrawArrowTo(canvas, start, end, color);
                else
                    DrawArrowTo(canvas, end, start, color);
            }
        }
    }
    for (INT i = 0; i < EventLinks.Num(); i++) {
        FSeqEventLink& link = EventLinks(i);
        const FIntPoint start = GetConnectionLocation(LOC_EVENT, i);
        RemoveEmptyLinks(link.LinkedEvents);
        for (INT j = 0; j < link.LinkedEvents.Num(); j++) {
            USequenceEvent* const event = link.LinkedEvents(j);
            const FIntPoint end = {event->ObjPosX + event->MaxWidth / 2, event->ObjPosY};
            const FColor color = isSelected || selectedObjects.FindItem(event) != -1 ? Yellow : event->ObjColor;
            if (bCurves) {
                const FVector2D direction = {0.f, ToFloat(std::abs(start.Y - end.Y))};
                LinkedObjDrawUtils::DrawSpline(canvas, start, direction, end, direction, color);
            } else {
                DrawLine2D(canvas, Point(start.X, start.Y), Point(end.X, end.Y), MakeLinearColor(color));
                DrawArrowTo(canvas, start, end, color);
            }
        }
    }
}

// 8235bd68
void USequenceOp::DrawSeqObj(FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime)
{
    const FIntPoint titleSize = GetTitleBarSize(canvas);
    const FIntPoint logicSize = GetLogicConnectorsSize(canvas);
    const FIntPoint variableSize = GetVariableConnectorsSize(canvas);
    const INT width = std::max({titleSize.X, logicSize.X, variableSize.X});
    const INT height = logicSize.Y + variableSize.Y;
    const INT top = ObjPosY + titleSize.Y + 1;
    {
        FObjectProxyScope proxy(canvas, MakeObjectProxy(canvas, this));
        DrawTitleBar(canvas, bSelected, bMouseOver, {ObjPosX, ObjPosY}, {width, titleSize.Y});
        DrawPlainTile(canvas, ObjPosX, top, width, height, GetBorderColor(bSelected, bMouseOver));
        DrawPlainTile(canvas, ObjPosX + 1, top + 1, width - 2, height - 2, BackgroundGrey);
    }
    if (!bMouseOver)
        mouseOverConnType = mouseOverConnIndex = -1;
    DrawLogicConnectors(canvas, {ObjPosX, top}, {width, logicSize.Y}, mouseOverConnType, mouseOverConnIndex);
    DrawVariableConnectors(canvas, {ObjPosX, top + logicSize.Y}, {width, variableSize.Y}, mouseOverConnType, mouseOverConnIndex);
}

// 8235c0d0: a box that is pointed above and below, with the picture of the actor in it
void USequenceEvent::DrawSeqObj(FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime)
{
    const FColor borderColor = GetBorderColor(bSelected, bMouseOver);
    const FIntPoint titleSize = GetTitleBarSize(canvas);
    const FIntPoint logicSize = GetLogicConnectorsSize(canvas);
    const FIntPoint variableSize = GetVariableConnectorsSize(canvas);
    MaxWidth = std::max({titleSize.X, logicSize.X, variableSize.X});
    if (!bMouseOver)
        mouseOverConnType = mouseOverConnIndex = -1;

    FObjectProxyScope proxy(canvas, MakeObjectProxy(canvas, this));
    DrawTitleBar(canvas, bSelected, bMouseOver, {ObjPosX, ObjPosY}, {MaxWidth, titleSize.Y});

    const INT center = ObjPosX + MaxWidth / 2;
    const INT left = center - logicSize.X / 2;
    const INT right = center + logicSize.X / 2;
    const INT tip = ObjPosY + titleSize.Y + 1;
    const INT boxTop = tip + TriangleHeight;
    const INT boxBottom = tip + logicSize.Y + TriangleHeight;
    DrawPlainTriangle(canvas, Point(center, tip), Point(left - 1, boxTop), Point(right + 1, boxTop), borderColor);
    DrawPlainTriangle(canvas, Point(center, tip + 1), Point(left, boxTop), Point(right, boxTop), BackgroundGrey);
    DrawPlainTriangle(canvas, Point(left - 1, boxBottom), Point(right + 1, boxBottom), Point(center, boxBottom + TriangleHeight), borderColor);
    DrawPlainTriangle(canvas, Point(left, boxBottom - 1), Point(right, boxBottom - 1), Point(center, boxBottom + TriangleHeight - 1), BackgroundGrey);
    DrawPlainTile(canvas, left - 1, boxTop, logicSize.X + 2, logicSize.Y, borderColor);
    DrawPlainTile(canvas, left, boxTop, logicSize.X, logicSize.Y, BackgroundGrey);
    if (Originator)
        DrawActorSprite(canvas, Originator, ToFloat(center), boxTop + logicSize.Y / 2, 0);

    UBOOL hasVariables = 0;
    for (INT i = 0; i < VariableLinks.Num() && !hasVariables; i++)
        hasVariables = !VariableLinks(i).bHidden;
    if (hasVariables) {
        const INT top = boxBottom + TriangleHeight + 3;
        DrawPlainTile(canvas, ObjPosX, top, MaxWidth, variableSize.Y, borderColor);
        DrawPlainTile(canvas, ObjPosX + 1, top + 1, MaxWidth - 2, variableSize.Y - 2, BackgroundGrey);
        DrawVariableConnectors(canvas, {ObjPosX, top}, {MaxWidth, variableSize.Y}, mouseOverConnType, mouseOverConnIndex);
    }
    proxy.Close();

    DrawLogicConnectors(canvas, {left, boxTop}, {logicSize.X + 1, logicSize.Y}, mouseOverConnType, mouseOverConnIndex);
    // the outputs are where the narrow part ends
    DrawWidth = (MaxWidth + logicSize.X) / 2 + 1;
}

// 8235caf8: a circle with the value in it, the name below and the comment above
void USequenceVariable::DrawSeqObj(FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime)
{
    const FColor borderColor = GetBorderColor(bSelected, bMouseOver);
    FObjectProxyScope proxy(canvas, MakeObjectProxy(canvas, this));
    UFont* const font = GEngine->SmallFont;
    const auto drawText = [canvas, font](INT x, INT y, const FIntPoint& size, const TCHAR* text, const FColor& color) {
        if (LinkedObjDrawUtils::AABBLiesWithinViewport(canvas, ToFloat(x), ToFloat(y), ToFloat(size.X), ToFloat(size.Y)))
            LinkedObjDrawUtils::DrawShadowedString(canvas, ToFloat(x), ToFloat(y), text, font, MakeLinearColor(color));
    };
    FIntPoint size{};
    if (ObjComment.Len() > 0) {
        StringSize(font, size.X, size.Y, *ObjComment);
        drawText(ObjPosX + 2, ObjPosY - size.Y - 2, size, *ObjComment, CommentColor);
    }

    const INT centerX = ObjPosX + VariableRadius;
    const INT centerY = ObjPosY + VariableRadius;
    DrawWidth = VariableRadius;
    DrawHeight = VariableRadius;
    LinkedObjDrawUtils::DrawNGon(canvas, Point(centerX, centerY), VariableRadius, borderColor);
    LinkedObjDrawUtils::DrawNGon(canvas, Point(centerX, centerY), VariableRadius - 1, BackgroundGrey);
    DrawExtraInfo(canvas, {ToFloat(centerX) - 0.5f, ToFloat(centerY) - 0.5f, 0.f});

    FString value = GetValueStr();
    StringSize(font, size.X, size.Y, *value);
    if (!bSelected && value.Len() > 8 && size.X > 2 * VariableRadius && !IsA(USeqVar_Named::StaticClass())) {
        FString shortened = value.Left(4);
        shortened += TEXT("..");
        shortened += *value.Right(4);
        value = shortened;
        StringSize(font, size.X, size.Y, *value);
    }
    drawText(centerX - size.X / 2, centerY - size.Y / 2, size, *value, White);
    if (VarName != NAME_None) {
        const FString name = VarName.ToString();
        StringSize(font, size.X, size.Y, *name);
        drawText(centerX - size.X / 2, ObjPosY + 2 * VariableRadius + 2, size, *name, NameColor);
    }
}

// 8235d130
void USeqVar_Object::DrawExtraInfo(FCanvas* canvas, const FVector& center)
{
    if (const AActor* const actor = Cast<AActor>(ObjValue))
        DrawActorSprite(canvas, actor, center.X, static_cast<INT>(center.Y), 1);
}

// 8235d388: a small square on each side
void USeqVar_ObjectVolume::DrawExtraInfo(FCanvas* canvas, const FVector& center)
{
    Super::DrawExtraInfo(canvas, center);
    for (const FLOAT offset : {-32.f, 32.f})
        DrawTile(canvas, center.X + offset, center.Y - 32.f, 8.f, 8.f, 0.f, 0.f, 1.f, 1.f, MakeLinearColor(ObjColor), nullptr, 1);
}

// 8235d510: the picture of the first object
void USeqVar_ObjectList::DrawExtraInfo(FCanvas* canvas, const FVector& center)
{
    const AActor* const actor = ObjList.Num() ? Cast<AActor>(ObjList(0)) : nullptr;
    if (!actor)
        return;
    for (INT i = 0; i < actor->Components.Num(); i++) {
        const USpriteComponent* const sprite = Cast<USpriteComponent>(actor->Components(i));
        if (!sprite)
            continue;
        const UTexture2D* const texture = sprite->Sprite;
        DrawTile(canvas, ToFloat(static_cast<INT>(center.X - ToFloat(texture->SizeX / 2))), center.Y - ToFloat(texture->SizeY / 2), ToFloat(texture->SizeX),
            ToFloat(texture->SizeY), 0.f, 0.f, 1.f, 1.f, MakeLinearColor({102, 0, 102, 255}), texture->Resource, 1);
        return;
    }
}

// 8235d6c0
void USeqVar_MusicTrack::DrawExtraInfo(FCanvas* canvas, const FVector& center) { DrawStatusMaterial(canvas, center, 1); }
// 8235d7c0
void USeqVar_MusicTrackBank::DrawExtraInfo(FCanvas* canvas, const FVector& center) { DrawStatusMaterial(canvas, center, 0); }
// 8235d8c0
void USeqVar_Named::DrawExtraInfo(FCanvas* canvas, const FVector& center) { DrawStatusMaterial(canvas, center, bStatusIsOk); }

// 8235d9d8: the frame, a corner to pull it larger and the comment above it, which keeps its size at every zoom
void USequenceFrame::DrawSeqObj(FCanvas* canvas, UBOOL bSelected, UBOOL bMouseOver, INT mouseOverConnType, INT mouseOverConnIndex, FLOAT mouseOverTime)
{
    if (bDrawBox) {
        const FLOAT x = ToFloat(ObjPosX);
        const FLOAT y = ToFloat(ObjPosY);
        const FLOAT sizeX = ToFloat(SizeX);
        const FLOAT sizeY = ToFloat(SizeY);
        if (bFilled) {
            const FLOAT sizeU = bTileFill ? sizeX / 64.f : 1.f;
            const FLOAT sizeV = bTileFill ? sizeY / 64.f : 1.f;
            if (FillMaterial)
                DrawTile(canvas, x, y, sizeX, sizeY, 0.f, 0.f, sizeU, sizeV, FillMaterial->GetInstance(0));
            else if (FillTexture)
                DrawTile(canvas, x, y, sizeX, sizeY, 0.f, 0.f, sizeU, sizeV, MakeLinearColor(FillColor), FillTexture->Resource, 1);
            else
                DrawTile(canvas, x, y, sizeX, sizeY, 0.f, 0.f, 1.f, 1.f, MakeLinearColor(FillColor), nullptr, 1);
        }

        const FLinearColor borderColor = MakeLinearColor(bSelected ? Yellow : BorderColor);
        const INT right = ObjPosX + SizeX;
        const INT bottom = ObjPosY + SizeY;
        const INT width = BorderWidth < 0 ? 0 : std::min(BorderWidth, std::min(SizeX, SizeY) / 2 - 3);
        for (INT i = 0; i < width; i++) {
            DrawLine2D(canvas, Point(ObjPosX, ObjPosY + i), Point(right, ObjPosY + i), borderColor);
            DrawLine2D(canvas, Point(right - i, ObjPosY), Point(right - i, bottom), borderColor);
            DrawLine2D(canvas, Point(right, bottom - i), Point(ObjPosX, bottom - i), borderColor);
            DrawLine2D(canvas, Point(ObjPosX + i, bottom), Point(ObjPosX + i, ObjPosY - 1), borderColor);
        }

        FObjectProxyScope proxy(canvas, canvas->HitProxyConsumer ? new HLinkedObjProxySpecial(this, 1) : nullptr);
        DrawPlainTriangle(canvas, Point(right, bottom), Point(right, bottom - 16), Point(right - 16, bottom),
            {0, 0, 0, static_cast<BYTE>(bSelected ? 255 : 32)});
    }

    UBOOL hasText = 0;
    for (INT i = 0; i < ObjComment.Len() && !hasText; i++)
        hasText = (*ObjComment)[i] != ' ';
    if (!hasText)
        ObjComment = TEXT("Comment");

    const FLOAT zoom = GetZoom(canvas);
    UFont* const font = GEngine->SmallFont;
    FIntPoint size{};
    StringSize(font, size.X, size.Y, *ObjComment);
    if (LinkedObjDrawUtils::AABBLiesWithinViewport(canvas, ToFloat(ObjPosX + 2), ToFloat(ObjPosY - size.Y - 2), ToFloat(size.X), ToFloat(size.Y))) {
        const FLOAT x = ToFloat(static_cast<INT>(ToFloat(ObjPosX) * zoom + 2.f));
        const FLOAT y = ToFloat(static_cast<INT>(ToFloat(ObjPosY) * zoom - ToFloat(size.Y) - 2.f));
        const FLOAT scale = 1.f / zoom;
        canvas->PushRelativeTransform(MakeScaleRotationTranslationMatrix({scale, scale, scale}, FRotator{0, 0, 0}, {0.f, 0.f, 0.f}));
        {
            FObjectProxyScope proxy(canvas, MakeObjectProxy(canvas, this));
            DrawString(canvas, x + 1.f, y + 1.f, *ObjComment, font, MakeLinearColor(Black));
            DrawString(canvas, x, y, *ObjComment, font, MakeLinearColor(CommentColor));
        }
        canvas->PopTransform();
    }
    DrawWidth = SizeX;
    DrawHeight = SizeY;
}

// 82359638: frames that lie behind come first, then the others, the links and what lies in front
void USequence::DrawSequence(FCanvas* canvas, const TArray<USequenceObject*>& selectedObjects, USequenceObject* mouseOverObject, INT mouseOverConnType,
    INT mouseOverConnIndex, FLOAT mouseOverTime, UBOOL bCurves)
{
    const auto drawWhere = [&](auto&& isWanted) {
        for (INT i = 0; i < SequenceObjects.Num(); i++) {
            USequenceObject* const object = SequenceObjects(i);
            if (isWanted(object))
                object->DrawSeqObj(canvas, selectedObjects.FindItem(object) != -1, object == mouseOverObject, mouseOverConnType, mouseOverConnIndex, mouseOverTime);
        }
    };
    drawWhere([](const USequenceObject* object) { return object->bDrawFirst; });
    drawWhere([](const USequenceObject* object) { return !object->bDrawFirst && !object->bDrawLast; });
    for (INT i = 0; i < SequenceObjects.Num(); i++) {
        SequenceObjects(i)->DrawLogicLinks(canvas, bCurves, selectedObjects);
        SequenceObjects(i)->DrawVariableLinks(canvas, bCurves, selectedObjects);
    }
    drawWhere([](const USequenceObject* object) { return object->bDrawLast; });
}

// a box of a sound cue: its name on top, the output on its left and an input for each child on its right
static FString GetSoundNodeTitle(const USoundNode* node)
{
    return node->IsA(USoundNodeWave::StaticClass()) ? node->GetFName().ToString() : node->Class->GetDescription();
}
static INT GetSoundNodeHeight(INT numChildren) { return std::max(VariableRadius * 2, std::max(1, numChildren) * 18 + 32); }

// 825a17f0
void USoundNode::DrawSoundNode(FCanvas* canvas, const FSoundNodeEditorData& data, UBOOL bSelected)
{
    constexpr INT ConnectorLength = 10;
    constexpr INT ConnectorWidth = 8;
    constexpr FLinearColor black = {0.f, 0.f, 0.f, 1.f};
    const FString title = GetSoundNodeTitle(this);
    FObjectProxyScope proxy(canvas, MakeObjectProxy(canvas, this));
    FIntPoint textSize{};
    StringSize(GEngine->SmallFont, textSize.X, textSize.Y, TEXT("%s"), *title);

    const INT x = data.NodePosX;
    const INT y = data.NodePosY;
    const INT width = std::max(64, textSize.X + 14);
    const INT height = GetSoundNodeHeight(ChildNodes.Num());
    DrawPlainTile(canvas, x, y, width, height, bSelected ? FColor{0, 255, 255, 255} : FColor{0, 0, 0, 255});
    DrawPlainTile(canvas, x + 1, y + 1, width - 2, height - 2, {112, 112, 112, 255});
    DrawTile(canvas, ToFloat(x + 1), ToFloat(y + 22), ToFloat(width - 2), 1.f, 0.f, 0.f, 0.f, 0.f, black, nullptr, 0);
    DrawPlainTile(canvas, x + 1, y + 1, width - 2, 21, {140, 140, 140, 255});
    DrawShadowedString(canvas, ToFloat(x + (width - textSize.X) / 2), ToFloat(y + (22 - textSize.Y) / 2), *title, GEngine->SmallFont,
        MakeLinearColor({128, 255, 255, 255}));
    proxy.Close();

    const auto drawConnector = [&](INT type, INT index, INT left, INT top) {
        FObjectProxyScope connector(canvas, canvas->HitProxyConsumer ? new HLinkedObjConnectorProxy(this, type, index) : nullptr);
        DrawTile(canvas, ToFloat(left), ToFloat(top), ToFloat(ConnectorLength), ToFloat(ConnectorWidth), 0.f, 0.f, 0.f, 0.f, black, nullptr, 0);
    };
    const INT top = y + (height - 22) / 2 + 22 - ConnectorWidth / 2;
    drawConnector(1, 0, x - ConnectorLength, top);
    if (const INT count = ChildNodes.Num(); count > 0) {
        const INT spacing = (height - 22) / count;
        for (INT i = 0; i < count; i++)
            drawConnector(0, i, x + width, top - (count - 1) * spacing / 2 + i * spacing);
    }
}

// 825a1f20: where the curves to other boxes start. the width is not quite that of the box
FIntPoint USoundNode::GetConnectionLocation(FCanvas*, INT connType, INT connIndex, const FSoundNodeEditorData& data)
{
    const INT free = GetSoundNodeHeight(ChildNodes.Num()) - 22;
    if (connType == 1)
        return {data.NodePosX - 10, data.NodePosY + 22 + free / 2};
    FIntPoint textSize{};
    StringSize(GEngine->SmallFont, textSize.X, textSize.Y, TEXT("%s"), *GetSoundNodeTitle(this));
    const INT count = ChildNodes.Num();
    const INT spacing = free / count;
    return {data.NodePosX + std::max(64, textSize.X + 6) + 10, data.NodePosY + 22 + free / 2 - (count - 1) * spacing / 2 + connIndex * spacing};
}
