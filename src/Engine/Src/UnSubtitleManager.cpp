// the subtitles of the sounds that play: which one is shown, and how it is broken into lines.
#include "UnAudio.h"
#include "UnCanvas.h"
#include "UnMap.h"
#include "UnRenderTarget.h"
#include "UnWorld.h"

UBOOL CanBreakBetween(TCHAR left, TCHAR right); // 822186e0

// 824a6550
FSubtitleManager& FSubtitleManager::Get()
{
    static FSubtitleManager manager; // 82c0eba0
    return manager;
}

// 824a58f8: the times of the lines become times of the world, an empty line marks the end
void FSubtitleManager::QueueSubtitles(const FWaveInstance* wave, FLOAT priority, UBOOL bManualWordWrap, FLOAT duration, const TArray<FSubtitleCue>& subtitles)
{
    if (!GEngine->bSubtitlesEnabled || !subtitles.Num() || priority == 0.f || duration == 0.f)
        return;
    const FLOAT now = GWorld->GetWorldInfo()->TimeSeconds;
    TArray<FSubtitleCue>& lines = ActiveSubtitles.Set(wave, FActiveSubtitle{0, priority, bManualWordWrap, subtitles}).Subtitles;
    for (INT i = 0; i < lines.Num(); i++)
        lines(i).Time = now + (lines(i).Time <= duration ? lines(i).Time : duration);
    FSubtitleCue end;
    end.Text = TEXT("");
    end.Time = now + duration;
    lines.AddItem(end);
}

void FSubtitleManager::KillSubtitles(const FWaveInstance* wave) { ActiveSubtitles.Remove(wave); }

static FString TrimLeadingBlanks(const FString& text)
{
    const TCHAR* start = *text;
    while (*start == TEXT(' ') || *start == TEXT('\t'))
        start++;
    return start;
}

// 824a53b0: breaks a text into lines that are not wider than width
static INT WrapText(const TCHAR* text, UFont* font, INT width, TArray<FSubtitleCue>& lines)
{
    if (!font || !*text)
        return 0;
    FSubtitleCue line;
    INT lineWidth = 0;
    TCHAR last = 0, next;
    do {
        // the character that ended the last word starts this one
        FString word;
        const auto append = [&word](TCHAR c) {
            const TCHAR one[] = {c, 0};
            word += one;
        };
        if (last)
            append(last);
        for (;;) {
            next = *text++;
            if (!next || next == TEXT('\n') || (last && CanBreakBetween(last, next)))
                break;
            append(next);
            last = next;
        }

        INT wordWidth = 0, height = 0;
        StringSize(font, wordWidth, height, TEXT("%s"), *word);
        if (lineWidth + wordWidth > width) {
            lines.AddItem(line);
            line.Text = TEXT("");
            lineWidth = 0;
            word = TrimLeadingBlanks(word);
        }
        line.Text += *word;
        lineWidth += wordWidth;
        last = next;
        if (lineWidth && next == TEXT('\n')) {
            lines.AddItem(line);
            line.Text = TEXT("");
            lineWidth = 0;
            last = 0;
        }
    } while (next);
    lines.AddItem(line);
    return lines.Num();
}

// 824a5d48: a long text is shown line by line, each for as long as its share of the characters
void FSubtitleManager::SplitLinesToSafeZone(const FSubtitleRegion& region)
{
    for (INT i = 0; i < ActiveSubtitles.Pairs.Num(); i++) {
        FActiveSubtitle& subtitle = ActiveSubtitles.Pairs(i).Value;
        if (subtitle.bSplit)
            continue;
        TArray<FSubtitleCue>& lines = subtitle.Subtitles;
        FString all = lines(0).Text;
        const FLOAT start = lines(0).Time;
        FLOAT duration = 0.f;
        for (INT k = 1; k < lines.Num(); k++) {
            all += *lines(k).Text;
            duration = lines(k).Time - start;
        }
        const FLOAT secondsPerCharacter = duration / static_cast<FLOAT>(all.Len());
        lines.Empty();
        WrapText(*all, GEngine->MediumFont, region.MaxX - region.MinX, lines);
        // an empty line marks the end
        FSubtitleCue end;
        end.Text = TEXT("");
        end.Time = start + duration;
        lines.AddItem(end);
        FLOAT time = 0.f;
        for (INT k = 0; k < lines.Num(); k++) {
            lines(k).Time = start + time;
            time += static_cast<FLOAT>(lines(k).Text.Len()) * secondsPerCharacter;
        }
        subtitle.bSplit = 1;
    }
}

// 824a62f0: moves all subtitles on to their line of this time, those at their end go away
const FWaveInstance* FSubtitleManager::FindHighestPriority(FLOAT time)
{
    const FWaveInstance* best = nullptr;
    FLOAT bestPriority = -1.f;
    for (INT i = 0; i < ActiveSubtitles.Pairs.Num();) {
        FActiveSubtitle& subtitle = ActiveSubtitles.Pairs(i).Value;
        if (subtitle.Index == subtitle.Subtitles.Num() - 1) {
            const FWaveInstance* const ended = ActiveSubtitles.Pairs(i).Key; // (the map moves its pairs while it removes)
            ActiveSubtitles.Remove(ended);
        } else if (subtitle.Subtitles(subtitle.Index + 1).Time <= time) {
            subtitle.Index++;
        } else {
            if (subtitle.Priority > bestPriority) {
                best = ActiveSubtitles.Pairs(i).Key;
                bestPriority = subtitle.Priority;
            }
            i++;
        }
    }
    return best;
}

// 824a61f0: televisions cut off the border of the picture
static void TrimRegionToSafeZone(const FCanvas& canvas, FSubtitleRegion& region)
{
    const FVector2D layout = GetLayoutSize(*canvas.RenderTarget);
    const INT sizeX = static_cast<INT>(layout.X), sizeY = static_cast<INT>(layout.Y);
    const INT left = sizeX * 5 / 50, right = sizeX - left, bottom = sizeY - sizeY * 5 * 2 / 100;
    if (region.MinX < left || region.MaxX > right) {
        const INT shift = left - region.MinX > region.MaxX - right ? left - region.MinX : region.MaxX - right;
        region.MinX += shift;
        region.MaxX -= shift;
    }
    if (region.MaxY > bottom)
        region.MaxY = bottom;
}

// 824a5b28: a line with a black edge at the bottom of the region
void FSubtitleManager::DisplayLine(FCanvas* canvas, const TCHAR* text, FSubtitleRegion& region)
{
    constexpr INT LineHeight = 24;
    constexpr FLinearColor Black{0.f, 0.f, 0.f, 1.f}, White{1.f, 1.f, 1.f, 1.f};
    region.MaxY -= LineHeight;
    UFont* const font = GEngine->MediumFont;
    const FLOAT x = static_cast<FLOAT>((region.MaxX - region.MinX) / 2 + region.MinX), y = static_cast<FLOAT>(region.MaxY);
    DrawStringCentered(canvas, x - 1.f, y - 1.f, text, font, Black);
    DrawStringCentered(canvas, x - 1.f, y + 1.f, text, font, Black);
    DrawStringCentered(canvas, x + 1.f, y + 1.f, text, font, Black);
    DrawStringCentered(canvas, x + 1.f, y - 1.f, text, font, Black);
    DrawStringCentered(canvas, x, y, text, font, White);
}

// 824a6420
void FSubtitleManager::DisplaySubtitles(FCanvas* canvas, FSubtitleRegion& region)
{
    if (!GEngine->MediumFont || !GEngine->bSubtitlesEnabled)
        return;
    TrimRegionToSafeZone(*canvas, region);
    SplitLinesToSafeZone(region);
    if (const FWaveInstance* const wave = FindHighestPriority(GWorld->GetWorldInfo()->TimeSeconds)) {
        const FActiveSubtitle& subtitle = *ActiveSubtitles.Find(wave);
        DisplayLine(canvas, *subtitle.Subtitles(subtitle.Index).Text, region);
    }
}
