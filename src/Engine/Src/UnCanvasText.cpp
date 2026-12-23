// text on a canvas, and the canvas the scripts draw on.
#include <cstdarg>
#include "Crt.h"
#include "EngineNames.h"
#include "UnCanvas.h"
#include "UnParticleRender.h"
#include "UnScript.h"
#include "UnTextureResource.h"
#include "EngineEnums.h"

FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0
void StringSize(FRenderParameters& parameters, const TCHAR* text); // 82385590

namespace {

constexpr DWORD EVENT_ScriptWarning = 0x2ff;
constexpr INT MaxFormattedText = 0x1000;

FLOAT Truncate(FLOAT value) { return static_cast<FLOAT>(static_cast<INT>(value)); }

void FormatText(TCHAR (&buffer)[MaxFormattedText], const TCHAR* format, va_list args)
{
    if (CrtVsnwprintf(buffer, MaxFormattedText - 1, format, args) < 0)
        buffer[MaxFormattedText - 1] = 0;
}

} // namespace

// 82328ca8
INT DrawString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color)
{
    if (!font || !text)
        return 0;
    INT width = 0;
    for (; *text; text++) {
        const INT index = font->RemapChar(*text);
        if (index >= font->Characters.Num())
            continue;
        const FFontCharacter& data = font->Characters(index);
        const UTexture2D* const texture = data.TextureIndex < font->Textures.Num() ? font->Textures(data.TextureIndex) : nullptr;
        if (!texture)
            continue;
        const FLOAT scaleU = 1.f / static_cast<FLOAT>(texture->SizeX);
        const FLOAT scaleV = 1.f / static_cast<FLOAT>(texture->SizeY);
        const FLOAT sizeX = static_cast<FLOAT>(data.USize);
        const FLOAT sizeY = static_cast<FLOAT>(data.VSize);
        DrawTile(canvas, x + static_cast<FLOAT>(width), y, sizeX, sizeY, static_cast<FLOAT>(data.StartU) * scaleU,
            static_cast<FLOAT>(data.StartV) * scaleV, sizeX * scaleU, sizeY * scaleV, color, texture->Resource, 1);
        width += data.USize;
    }
    return width;
}

// 82328c20
void DrawStringCentered(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color)
{
    INT width, height;
    StringSize(font, width, height, text);
    DrawString(canvas, x - static_cast<FLOAT>(width / 2), y, text, font, color);
}

// 82328f88
void DrawShadowedString(FCanvas* canvas, FLOAT x, FLOAT y, const TCHAR* text, UFont* font, const FLinearColor& color)
{
    DrawString(canvas, x + 1.f, y + 1.f, text, font, {0.f, 0.f, 0.f, 1.f});
    DrawString(canvas, x, y, text, font, color);
}

// 82329000
void StringSize(UFont* font, INT& width, INT& height, const TCHAR* format, ...)
{
    TCHAR text[MaxFormattedText];
    va_list args;
    va_start(args, format);
    FormatText(text, format, args);
    va_end(args);
    FRenderParameters parameters = {};
    parameters.Scaling.X = parameters.Scaling.Y = 1.f;
    parameters.TextAlignment[0] = parameters.TextAlignment[1] = UIALIGN_Default;
    parameters.DrawFont = font;
    StringSize(parameters, text);
    width = static_cast<INT>(parameters.DrawXL);
    height = static_cast<INT>(parameters.DrawYL);
}

// 823290d0
void UCanvas::Init()
{
    ProcessEvent(FindFunctionChecked(FName(TEXT("Reset"))), nullptr);
    ClipX = static_cast<FLOAT>(SizeX);
    ClipY = static_cast<FLOAT>(SizeY);
}

// 82329178: on whole pixels, cut at the right and the bottom edge
void UCanvas::DrawTile(UTexture2D* texture, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV,
    const FLinearColor& color)
{
    if (!Canvas || !texture)
        return;
    const FLOAT right = ClipX + OrgX;
    const FLOAT bottom = ClipY + OrgY;
    const FLOAT clippedX = x + sizeX > right ? right - x : sizeX;
    const FLOAT clippedY = y + sizeY > bottom ? bottom - y : sizeY;
    if (!(sizeX > 0.f) || !(sizeY > 0.f))
        return;
    const FLOAT scaleU = 1.f / static_cast<FLOAT>(texture->SizeX);
    const FLOAT scaleV = 1.f / static_cast<FLOAT>(texture->SizeY);
    ::DrawTile(static_cast<FCanvas*>(Canvas), Truncate(x), Truncate(y), Truncate(clippedX), Truncate(clippedY), scaleU * u, scaleV * v,
        scaleU / sizeX * clippedX * sizeU, scaleV / sizeY * clippedY * sizeV, color, texture->Resource, 1);
}

// 82329320
void UCanvas::DrawMaterialTile(UMaterialInstance* material, FLOAT x, FLOAT y, FLOAT sizeX, FLOAT sizeY, FLOAT u, FLOAT v, FLOAT sizeU, FLOAT sizeV)
{
    if (Canvas && material)
        ::DrawTile(static_cast<FCanvas*>(Canvas), Truncate(x), Truncate(y), Truncate(sizeX), Truncate(sizeY), u, v, sizeU, sizeV,
            material->GetInstance(0));
}

// 82329458
void UCanvas::WrappedStrLenf(UFont* font, FLOAT scaleX, FLOAT scaleY, INT& width, INT& height, const TCHAR* format, ...)
{
    TCHAR text[MaxFormattedText];
    va_list args;
    va_start(args, format);
    FormatText(text, format, args);
    va_end(args);
    WrappedPrint(0, width, height, font, scaleX, scaleY, 0, text);
}

// 823294f0: as many words as fit go on a line. a word that is too long for one is cut.
void UCanvas::WrappedPrint(UBOOL bDraw, INT& width, INT& height, UFont* font, FLOAT scaleX, FLOAT scaleY, UBOOL bCenterText, const TCHAR* text)
{
    if (ClipX < 0.f || ClipY < 0.f)
        return;
    FLOAT textWidth = 0.f;
    FLOAT textHeight = 0.f;
    do {
        INT cleanLength = 0;
        FLOAT cleanWidth = 0.f;
        FLOAT cleanHeight = 0.f;
        FLOAT lineWidth = CurX;
        FLOAT lineHeight = 0.f;
        UBOOL hasWholeWord = 0;
        for (INT i = 0; text[i] && text[i] != '\n';) {
            FLOAT charWidth, charHeight;
            font->GetCharSize(text[i], charWidth, charHeight);
            lineWidth += (SpaceX + charWidth) * scaleX;
            lineHeight = std::max(lineHeight, (SpaceY + charHeight) * scaleY);
            if (lineWidth > ClipX)
                break;
            i++;
            const UBOOL isWordEnd = text[i] == ' ' || text[i] == '\n' || !text[i];
            if (isWordEnd || !hasWholeWord) {
                cleanLength = i;
                cleanWidth = lineWidth;
                cleanHeight = lineHeight;
            }
            hasWholeWord = hasWholeWord || isWordEnd;
        }
        if (!cleanLength)
            break;

        if (bDraw && CurY < ClipY && CurY + cleanHeight > 0.f) {
            const FLOAT left = bCenterText ? (ClipX - cleanWidth) * 0.5f + CurX : CurX;
            const FString line(cleanLength, text);
            CurX = left + static_cast<FLOAT>(
                DrawString(static_cast<FCanvas*>(Canvas), OrgX + left, OrgY + CurY, *line, font, MakeLinearColor(DrawColor)));
        }
        CurX = 0.f;
        CurY += cleanHeight;
        textHeight += cleanHeight;
        textWidth = std::max(textWidth, cleanWidth);
        text += cleanLength;
        while (*text == ' ' || *text == '\n')
            text++;
    } while (*text);
    width = static_cast<INT>(textWidth);
    height = static_cast<INT>(textHeight);
}

// 823298c8
void UCanvas::execDrawTile(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UTexture2D, texture);
    P_GET_FLOAT(sizeX);
    P_GET_FLOAT(sizeY);
    P_GET_FLOAT(u);
    P_GET_FLOAT(v);
    P_GET_FLOAT(sizeU);
    P_GET_FLOAT(sizeV);
    P_FINISH;
    if (!texture)
        return;
    DrawTile(texture, OrgX + CurX, OrgY + CurY, sizeX, sizeY, u, v, sizeU, sizeV, MakeLinearColor(DrawColor));
    CurX += SpaceX + sizeX;
    CurYL = std::max(CurYL, sizeY);
}

// 82329b10
void UCanvas::execDrawMaterialTile(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UMaterialInstance, material);
    P_GET_FLOAT(sizeX);
    P_GET_FLOAT(sizeY);
    P_GET_OPTX(FLOAT, u, 0.f);
    P_GET_OPTX(FLOAT, v, 0.f);
    P_GET_OPTX(FLOAT, sizeU, 1.f);
    P_GET_OPTX(FLOAT, sizeV, 1.f);
    P_FINISH;
    if (!material)
        return;
    DrawMaterialTile(material, OrgX + CurX, OrgY + CurY, sizeX, sizeY, u, v, sizeU, sizeV);
    CurX += SpaceX + sizeX;
    CurYL = std::max(CurYL, sizeY);
}

// 82329d80
void UCanvas::execDrawText(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(text);
    P_GET_UBOOL_OPTX(bNewLine, 1);
    P_FINISH;
    if (!Font) {
        Stack.Logf(EVENT_ScriptWarning, TEXT("DrawText: No font"));
        return;
    }
    const FLOAT oldX = CurX;
    const FLOAT oldY = CurY;
    INT width = 0;
    INT height = 0;
    WrappedPrint(1, width, height, Font, 1.f, 1.f, bCenter, *text);
    CurX += static_cast<FLOAT>(width);
    CurYL = std::max(CurYL, static_cast<FLOAT>(height));
    if (bNewLine) {
        CurX = oldX;
        CurY = oldY + CurYL;
        CurYL = 0.f;
    }
}

// 82329f78
void UCanvas::execDrawTextClipped(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(text);
    P_GET_UBOOL_OPTX(bCheckHotKey, 0);
    P_FINISH;
    if (!Font) {
        Stack.Logf(TEXT("DrawTextClipped: No font"));
        return;
    }
    DrawString(static_cast<FCanvas*>(Canvas), Truncate(CurX + OrgX), Truncate(CurY + OrgY), *text, Font, MakeLinearColor(DrawColor));
}

// 8232a130
void UCanvas::execStrLen(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(text);
    P_GET_FLOAT_REF(width);
    P_GET_FLOAT_REF(height);
    P_FINISH;
    const FLOAT oldX = Truncate(CurX);
    const FLOAT oldY = Truncate(CurY);
    CurX = CurY = 0.f;
    INT wrappedWidth = 0;
    INT wrappedHeight = 0;
    WrappedStrLenf(Font, 1.f, 1.f, wrappedWidth, wrappedHeight, TEXT("%s"), *text);
    CurX = oldX;
    CurY = oldY;
    *width = static_cast<FLOAT>(wrappedWidth);
    *height = static_cast<FLOAT>(wrappedHeight);
}

// 8232a3f0
void UCanvas::execTextSize(FFrame& Stack, RESULT_DECL)
{
    P_GET_STR(text);
    P_GET_FLOAT_REF(width);
    P_GET_FLOAT_REF(height);
    P_FINISH;
    if (!Font) {
        Stack.Logf(TEXT("TextSize: No font"));
        return;
    }
    FRenderParameters parameters = {};
    parameters.Scaling.X = parameters.Scaling.Y = 1.f;
    parameters.TextAlignment[0] = parameters.TextAlignment[1] = UIALIGN_Default;
    parameters.DrawFont = Font;
    StringSize(parameters, *text);
    *width = Truncate(parameters.DrawXL);
    *height = Truncate(parameters.DrawYL);
}

// 8232a678: a point of the world on the canvas
void UCanvas::execProject(FFrame& Stack, RESULT_DECL)
{
    P_GET_STRUCT(FVector, location);
    P_FINISH;
    FVector projected = MakeVector(0.f, 0.f, 0.f);
    if (SceneView) {
        const FPlane point = static_cast<const FSceneView*>(SceneView)->WorldToScreen(location);
        const FLOAT scale = 1.f / point.W;
        projected = MakeVector(point.X * scale, point.Y * scale, point.Z * scale);
    }
    const FLOAT halfX = ClipX * 0.5f;
    const FLOAT halfY = ClipY * 0.5f;
    *static_cast<FVector*>(Result) = MakeVector(halfX * projected.X + halfX, -projected.Y * halfY + halfY, projected.Z);
}
