// the boxes, connectors, lines and sliders that the editors for trees of linked objects draw with.
#pragma once

#include "UnCanvas.h"

// the corners of a box, in pixels
struct FIntRect {
    INT MinX = 0;
    INT MinY = 0;
    INT MaxX = 0;
    INT MaxY = 0;
};

// the object that a box stands for
class HObject final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HObject, HHitProxy) // 82359508
    explicit HObject(UObject* object);

    UObject* Object; // 0x10
};

enum ELinkedObjConnectorType { LOC_INPUT, LOC_OUTPUT, LOC_VARIABLE, LOC_EVENT };

class HLinkedObjConnectorProxy final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HLinkedObjConnectorProxy, HHitProxy) // 82563d40
    HLinkedObjConnectorProxy(UObject* object, INT type, INT index);

    UObject* ConnObj; // 0x10
    INT ConnType;     // 0x14
    INT ConnIndex;    // 0x18
};

// a part of a box with a meaning of its own, as a slider
class HLinkedObjProxySpecial final : public HHitProxy {
public:
    DECLARE_HIT_PROXY(HLinkedObjProxySpecial, HHitProxy) // 823595c8
    HLinkedObjProxySpecial(UObject* object, INT specialIndex);

    UObject* Obj;     // 0x10
    INT SpecialIndex; // 0x14
};

struct FLinkedObjConnInfo {
    FString Name;
    FColor Color;    // 0x0c
    UBOOL bOutput = 0; // 0x10, a variable that is written: drawn as a triangle
};

struct FLinkedObjDrawInfo {
    TArray<FLinkedObjConnInfo> Inputs;
    TArray<FLinkedObjConnInfo> Outputs;   // 0x0c
    TArray<FLinkedObjConnInfo> Variables; // 0x18
    TArray<FLinkedObjConnInfo> Events;    // 0x24
    UObject* ObjObject = nullptr;         // 0x30

    // written while the box is drawn: where the connectors are and how large the box is
    TArray<INT> InputY;    // 0x34
    TArray<INT> OutputY;   // 0x40
    TArray<INT> VariableX; // 0x4c
    TArray<INT> EventX;    // 0x58
    INT DrawWidth = 0;     // 0x64
    INT DrawHeight = 0;    // 0x68
};

namespace LinkedObjDrawUtils {

// a filled circle of 16 triangles
void DrawNGon(FCanvas* canvas, const FVector2D& center, FLOAT radius, const FColor& color); // 82563db0
// a curve with an arrow at its end, as long as the zoom shows it
void DrawSpline(FCanvas* canvas, const FIntPoint& start, const FVector2D& startDir, const FIntPoint& end, const FVector2D& endDir, const FColor& color); // 82563f20
void DrawArrowhead(FCanvas* canvas, const FIntPoint& pos, const FVector2D& dir, const FColor& color); // 82564328
FIntPoint GetTitleBarSize(FCanvas* canvas, const TCHAR* name); // 825644d0
void DrawTitleBar(FCanvas* canvas, const FIntPoint& pos, const FIntPoint& size, const FColor& borderColor, const FColor& bkgColor, const TCHAR* name,
    const TCHAR* comment); // 82564538
FIntPoint GetLogicConnectorsSize(FCanvas* canvas, const FLinkedObjDrawInfo& info); // 82564a00
void DrawLogicConnectors(FCanvas* canvas, FLinkedObjDrawInfo& info, const FIntPoint& pos, const FIntPoint& size); // 82564b78
FIntPoint GetVariableConnectorsSize(FCanvas* canvas, const FLinkedObjDrawInfo& info); // 825651e0
void DrawVariableConnectors(FCanvas* canvas, FLinkedObjDrawInfo& info, const FIntPoint& pos, const FIntPoint& size); // 82565330
void DrawLinkedObj(FCanvas* canvas, FLinkedObjDrawInfo& info, const TCHAR* name, const TCHAR* comment, const FColor& borderColor, const FColor& bkgColor,
    const FIntPoint& pos); // 82565e50
// both give back the height they take
INT DrawSlider(FCanvas* canvas, const FIntPoint& pos, INT width, const FColor& borderColor, FLOAT sliderPosition, const FString& valueText, UObject* object,
    INT sliderIndex = 0, UBOOL bDrawTextOnSide = 0); // 82566168
INT Draw2DSlider(FCanvas* canvas, const FIntPoint& pos, INT width, const FColor& borderColor, FLOAT positionX, FLOAT positionY, const FString& valueText,
    UObject* object, INT sliderIndex = 0, UBOOL bDrawTextOnSide = 0); // 825666a0

UBOOL AABBLiesWithinViewport(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY); // 82566be0
// drawing that leaves out what is outside of the view or too small to read
void DrawTile(FCanvas* canvas, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV, const FLinearColor& color,
    const FTextureResource* texture = nullptr); // 82566d80
INT DrawString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color); // 82566e20
INT DrawShadowedString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color); // 82566f10

} // namespace LinkedObjDrawUtils

// the transform of a canvas without the one that turns pixels into the space of the screen
FMatrix GetCanvasTransform(const FCanvas* canvas); // 8235e6d0
FVector2D SafeNormal2D(const FVector2D& v);        // 8235e860
FIntPoint RoundToIntPoint(const FVector2D& v);     // 82567020
