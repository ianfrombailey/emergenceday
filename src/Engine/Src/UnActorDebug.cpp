// what an actor can do for debugging: console commands, charts and lines in the world.
#include "UnMath.h"
#include "UnOutputDevices.h"
#include "UnWorld.h"

FColor MakeColor(const FLinearColor& color);
void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color);

// the lines of a chart on the screen, each a ring of the last values
class FStatChart {
public:
    static constexpr INT NumPoints = 256;

    struct FLine {
        INT Field0;
        TArray<FLOAT> Points;
        INT Next; // 0x10
        FColor Color;
        FString Name;
        FLOAT Min; // 0x24
        FLOAT Max;
        FLOAT Field2c;
        UBOOL bAutoScale;
    };

    void AddPoint(FLOAT value, const FString& name);
    void AddLine(const FString& name, FColor color);

private:
    [[maybe_unused]] BYTE Unknown0[8];
    TMap<FString, INT> LineByName; // 0x08
    TArray<FLine> Lines;           // 0x1c
};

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
    line.Field0 = 0;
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

namespace {

// 820d3670: keeps what is written to it
class FStringOutputDevice : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD) override { Text += text; }
    FString Text;
};

// 8232e550: takes one command off the text. a command ends at a new line or at a | outside of quotes, what follows // is left out
UBOOL ParseLine(const TCHAR*& stream, TCHAR* line, INT size)
{
    const auto isLineEnd = [](TCHAR c) { return c == '\n' || c == '\r'; };
    UBOOL bGotAny = 0, bInQuotes = 0, bInComment = 0;
    while (*stream && !isLineEnd(*stream) && --size > 0) {
        if (!bInQuotes) {
            if (stream[0] == '/' && stream[1] == '/')
                bInComment = 1;
            if (*stream == '|')
                break;
        }
        bGotAny = 1;
        if (*stream == '"')
            bInQuotes = !bInQuotes;
        if (!bInComment)
            *line++ = *stream;
        stream++;
    }
    while (isLineEnd(*stream) || *stream == '|')
        stream++;
    *line = 0;
    return *stream || bGotAny;
}

} // namespace

// 8236a020: what the commands print is the result, or it goes to the log. only the first 1000 characters are used
FString AActor::ConsoleCommand(const FString& command, UBOOL bWriteToLog)
{
    FStringOutputDevice text;
    FOutputDevice& out = bWriteToLog ? static_cast<FOutputDevice&>(*GLog) : text;
    const FString commands = command.Left(1000);
    const TCHAR* stream = *commands;
    TCHAR line[256];
    while (ParseLine(stream, line, 256))
        GEngine->Exec(line, out);
    return bWriteToLog ? FString() : text.Text;
}

// 82322878
void AActor::ChartData(const FString& dataName, FLOAT dataValue)
{
    if (GStatChart)
        GStatChart->AddPoint(dataValue, Printf(TEXT("%s_%s"), *GetName(), *dataName));
}

// 82371628: x is red, y is green and z is blue
void AActor::DrawDebugCoordinateSystem(FVector axisLoc, FRotator axisRot, FLOAT scale, UBOOL bPersistentLines)
{
    const FMatrix axes = MakeRotationMatrix(axisRot);
    ULineBatchComponent* const lines = bPersistentLines ? GWorld->PersistentLineBatcher : GWorld->LineBatcher;
    const auto draw = [&](const FVector& axis, BYTE r, BYTE g, BYTE b) {
        FColor color;
        color.R = r;
        color.G = g;
        color.B = b;
        color.A = 255;
        DrawDebugLine(lines, axisLoc, axis * scale + axisLoc, color);
    };
    draw(TransformNormal(axes, MakeVector(1.f, 0.f, 0.f)), 255, 0, 0);
    draw(TransformNormal(axes, MakeVector(0.f, 1.f, 0.f)), 0, 255, 0);
    draw(TransformNormal(axes, MakeVector(0.f, 0.f, 1.f)), 0, 0, 255);
}
