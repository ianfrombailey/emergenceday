// lines that follow values over the last frames, drawn over the game.
#include <cmath>

#include "Crt.h"
#include "UnCanvas.h"
#include "UnInit.h"
#include "UnMath.h"
#include "UnMisc.h"
#include "UnParse.h"
#include "UnStatChart.h"
#include "UnWorld.h"

FColor MakeColor(const FLinearColor& color);
FLinearColor MakeLinearColor(const FColor& color); // 8238a2c0

FStatChart* GStatChart; // 82becbc0

// 8238a6a0: hue, saturation (255 is white) and brightness from bytes
static FLinearColor ColorFromHSV(BYTE h, BYTE s, BYTE v)
{
    FLOAT brightness = v * (1.4f / 255.f);
    brightness *= 0.7f / (std::sqrt(brightness) + 0.01f);
    brightness = brightness < 0.f ? 0.f : brightness < 1.f ? brightness : 1.f;
    FLOAT r = 0.f, g = 0.f, b = 0.f;
    if (h < 86) {
        r = (85 - h) * (1.f / 85.f);
        g = h * (1.f / 85.f);
    } else if (h < 171) {
        g = (170 - h) * (1.f / 85.f);
        b = (h - 85) * (1.f / 85.f);
    } else {
        r = (h - 170) * (1.f / 85.f);
        b = (255 - h) * (1.f / 84.f);
    }
    const FLOAT white = s * (1.f / 255.f);
    const auto channel = [&](FLOAT c) { return ((1.f - c) * white + c) * brightness; };
    return {channel(r), channel(g), channel(b), 1.f};
}

// 82548a00
void FStatChart::AddLine(const FString& name, FColor color)
{
    FLine& line = Lines(Lines.AddItem(FLine()));
    line.bHide = 0;
    for (INT i = 0; i < NumPoints; i++)
        line.Points.AddItem(0.f);
    line.Next = 0;
    line.Color = color;
    line.Name = name;
    line.Min = line.Max = 0.f;
    line.Field2c = 0.2f;
    line.bAutoScale = 0;
    LineByName.Set(name, Lines.Num() - 1);
}

// 82548bb8: a new name starts a line with the next color, which fits its scale to the values
void FStatChart::AddPoint(FLOAT value, const FString& name)
{
    if (!LineByName.Find(name)) {
        const INT hue = Lines.Num() * 40;
        FColor color = MakeColor(ColorFromHSV(static_cast<BYTE>(hue + hue / 255), 128, 255));
        color.A = 255;
        AddLine(name, color);
        Lines(*LineByName.Find(name)).bAutoScale = 1;
    }
    FLine& line = Lines(*LineByName.Find(name));
    line.Points(line.Next) = value;
    if (++line.Next >= NumPoints)
        line.Next = 0;
    if (line.bAutoScale) {
        line.Min = line.Min - value >= 0.f ? value : line.Min;
        line.Max = line.Max - value >= 0.f ? line.Max : value;
    }
}

// 82548b18
void FStatChart::Reset()
{
    Lines.Empty();
    LineByName.Empty();
}

UBOOL FStatChart::IsShown(const FLine& line) const { return !line.bHide && (!Filter.Len() || line.Name.Caps().InStr(*Filter.Caps()) != -1); }

// 82548d20
UBOOL FStatChart::Exec(const TCHAR* cmd, FOutputDevice&)
{
    if (!ParseCommand(&cmd, TEXT("CHART")))
        return 0;
    if (ParseCommand(&cmd, TEXT("SHOW"))) {
        bVisible = !bVisible;
    } else if (ParseCommand(&cmd, TEXT("KEY"))) {
        bHideKey = !bHideKey;
    } else if (ParseCommand(&cmd, TEXT("LOCKSCALE"))) {
        bLockScale = !bLockScale;
    } else if (ParseCommand(&cmd, TEXT("RESCALE"))) {
        for (INT i = 0; i < Lines.Num(); i++) {
            FLine& line = Lines(i);
            if (!line.bAutoScale)
                continue;
            line.Min = line.Max = 0.f;
            for (INT k = 0; k < NumPoints; k++) {
                line.Min = line.Min - line.Points(k) < 0.f ? line.Min : line.Points(k);
                line.Max = line.Max - line.Points(k) < 0.f ? line.Points(k) : line.Max;
            }
        }
    } else if (ParseCommand(&cmd, TEXT("RESET"))) {
        Reset();
    } else {
        Parse(cmd, TEXT("XRANGE="), XRange);
        Parse(cmd, TEXT("XSIZE="), XSize);
        Parse(cmd, TEXT("YSIZE="), YSize);
        Parse(cmd, TEXT("XPOS="), XPos);
        Parse(cmd, TEXT("YPOS="), YPos);
        if (const TCHAR* const alpha = appStrfind(cmd, TEXT("ALPHA=")))
            BackgroundAlpha = static_cast<BYTE>(appAtoi(alpha + 6));
        Parse(cmd, TEXT("FILTER="), Filter);
        if (Filter == TEXT("None"))
            Filter = TEXT("");
    }
    return 1;
}

// 82548fe0
void FStatChart::Render(FCanvas* canvas) const
{
    if (!Lines.Num())
        return;
    constexpr FLOAT Border = 12.f, KeyWidth = 124.f, NoScale = 1.e9f;
    constexpr FLinearColor White{1.f, 1.f, 1.f, 1.f}, Black{0.f, 0.f, 0.f, 1.f};
    FColor back{};
    back.A = BackgroundAlpha;
    const FLinearColor backColor = MakeLinearColor(back);
    DrawTile(canvas, XPos - Border, YPos + Border, XSize + 2.f * Border, -(YSize + 2.f * Border), 0.f, 0.f, 1.f, 1.f, backColor, nullptr, 1);
    if (!bHideKey)
        DrawTile(canvas, XSize + XPos + 20.f, YPos + Border, KeyWidth, -(YSize + 2.f * Border), 0.f, 0.f, 1.f, 1.f, backColor, nullptr, 1);
    const FLOAT zeroY = YPos - ZeroHeight * YSize;
    DrawLine2D(canvas, {XPos, YPos}, {XPos, YPos - YSize}, White);
    DrawLine2D(canvas, {XPos, zeroY}, {XSize + XPos, zeroY}, White);

    FLOAT sharedMin = 0.f, sharedMax = 0.f;
    for (INT i = 0; bLockScale && i < Lines.Num(); i++)
        if (IsShown(Lines(i))) {
            sharedMin = sharedMin - Lines(i).Min < 0.f ? sharedMin : Lines(i).Min;
            sharedMax = sharedMax - Lines(i).Max < 0.f ? Lines(i).Max : sharedMax;
        }

    INT keyY = 0;
    for (INT i = 0; i < Lines.Num(); i++) {
        const FLine& line = Lines(i);
        if (!IsShown(line))
            continue;
        const FLinearColor color = MakeLinearColor(line.Color);
        if (!bHideKey) {
            const FString text = Printf(TEXT("%s: %f"), *line.Name, line.Max);
            const FLOAT x = static_cast<FLOAT>(static_cast<INT>(XSize + XPos + 32.f)), y = static_cast<FLOAT>(static_cast<INT>(YPos - YSize + keyY));
            DrawString(canvas, x + 1.f, y + 1.f, *text, GEngine->SmallFont, Black);
            DrawString(canvas, x, y, *text, GEngine->SmallFont, color);
        }
        // the scale at which both the lowest and the highest value fit
        FLOAT scaleBelow = NoScale, scaleAbove = NoScale;
        if (line.Min < -0.001f)
            scaleBelow = ZeroHeight * YSize * (-1.f / (bLockScale ? sharedMin : line.Min));
        if (line.Max > 0.001f)
            scaleAbove = (1.f - ZeroHeight) * YSize / (bLockScale ? sharedMax : line.Max);
        const FLOAT scale = scaleBelow - scaleAbove < 0.f ? scaleBelow : scaleAbove;

        // from the newest point on the right to the oldest
        const auto before = [](INT index) { return index ? index - 1 : NumPoints - 1; };
        INT last = before(line.Next);
        FLOAT x = XSize + XPos, lastX = x;
        for (INT index = last; x > XPos && index != line.Next; index = before(index)) {
            DrawLine2D(canvas, {x, zeroY - line.Points(index) * scale}, {lastX, zeroY - line.Points(last) * scale}, color);
            lastX = x;
            last = index;
            x -= XSize / static_cast<FLOAT>(XRange);
        }
        keyY += 10;
    }
}
