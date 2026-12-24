// what an actor can do for debugging: console commands, charts and lines in the world.
#include "EngineNames.h"
#include "UnConsoleOutput.h"
#include "UnMath.h"
#include "UnOutputDevices.h"
#include "UnStatChart.h"
#include "UnWorld.h"

FColor MakeColor(const FLinearColor& color);
void DrawDebugLine(ULineBatchComponent* lines, const FVector& start, const FVector& end, FColor color);

namespace {

// 820d3670: keeps what is written to it
class FStringOutputDevice : public FOutputDevice {
public:
    void Serialize(const TCHAR* text, DWORD) override { Text += text; }
    FString Text;
};

} // namespace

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

// 82396fe8: the player takes the commands. without bWriteToLog the output is the result
FString APlayerController::ConsoleCommand(const FString& command, UBOOL bWriteToLog)
{
    if (!Player)
        return FString();
    FConsoleOutputDevice out(GEngine->GameViewport ? GEngine->GameViewport->ViewportConsole : nullptr);
    const FString commands = command.Left(1000);
    const TCHAR* stream = *commands;
    TCHAR line[256];
    while (ParseLine(stream, line, 256))
        Player->Exec(line, out);
    return bWriteToLog ? FString() : out.Text;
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
        ::DrawDebugLine(lines, axisLoc, axis * scale + axisLoc, color);
    };
    draw(TransformNormal(axes, MakeVector(1.f, 0.f, 0.f)), 255, 0, 0);
    draw(TransformNormal(axes, MakeVector(0.f, 1.f, 0.f)), 0, 255, 0);
    draw(TransformNormal(axes, MakeVector(0.f, 0.f, 1.f)), 0, 0, 255);
}
