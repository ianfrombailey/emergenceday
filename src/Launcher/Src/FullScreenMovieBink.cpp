// the movies of the full screen: logos at the start, films of the story and the one that runs while a level loads.
// all of it is drawn on the render thread, the game thread only leaves commands for it.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <mutex>
#include <string>

#include "Bink.h"
#include "EngineClasses.h"
#include "PortCondition.h"
#include "SystemSettings.h"
#include "UnUserMusic.h"
#include "UnAsyncIO.h"
#include "UnAudio.h"
#include "UnCanvas.h"
#include "UnClass.h"
#include "EngineXdk.h"
#include "UnClient.h"
#include "UnConfig.h"
#include "UnFile.h"
#include "UnFileManager.h"
#include "UnFullScreenMovie.h"
#include "UnInit.h"
#include "UnMisc.h"
#include "UnModelCheck.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnPaths.h"
#include "UnRenderTarget.h"
#include "UnRenderingThread.h"
#include "UnSceneRenderTargets.h"
#include "UnViewport.h"
#include "UnWorld.h"

#if defined(__vita__)
namespace host {
bool GiveReserve(size_t bytes); // HostVita.h
}
#endif

extern UBOOL GUseBackupLoadingMovie;
extern UBOOL GAreScreenUpdatesEnabled;
extern FLOAT GGlobalVolumeMultiplier;

namespace {

UBOOL GStartBackupLoadingMovie = 0;          // 82bed118
FLOAT GTimeSinceFrame = 0.f;                 // 82bc5f48
DWORD NumFramesSkipped = 0; // of the movie that plays
constexpr FLOAT FrameTime = 1.f / 60.f;
constexpr INT NumStartupMovies = 4;
constexpr INT StartupLoop = 3;               // the last one goes on until the game has started
constexpr INT NumMovieFrames = 2;
constexpr DWORD NoWait = 0, WaitForever = 0xffffffff;

// what is at hand decides the low bits
constexpr DWORD MF_TypeMask = 3;
constexpr DWORD MF_TypeStreamed = 0;
constexpr DWORD MF_TypePreloaded = 1;
constexpr DWORD MF_TypeSupplied = 2;
constexpr DWORD MF_Looped = 0x80;
constexpr DWORD MF_LoopedSupplied = MF_Looped | MF_TypeSupplied;

// 82bbc288. the first one is put in by the constructor.
const TCHAR* GStartupMovies[NumStartupMovies] = {TEXT("REPLACEME.bik"), TEXT("EpicLogo.bik"), TEXT("MGSLogo.bik"), TEXT("Startup.bik")};

// stays set until it is reset
class FManualResetEvent {
public:
    void Trigger()
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        bIsSet = true;
        Changed.notify_all();
    }
    void Reset()
    {
        const std::lock_guard<std::mutex> lock(Mutex);
        bIsSet = false;
    }
    UBOOL Wait(DWORD milliseconds)
    {
        std::unique_lock<std::mutex> lock(Mutex);
        if (milliseconds == WaitForever)
            Changed.wait(lock, [this] { return bIsSet; });
        else
            Changed.wait_for(lock, std::chrono::milliseconds(milliseconds), [this] { return bIsSet; });
        return bIsSet;
    }

private:
    std::mutex Mutex;
    port::Condition Changed;
    bool bIsSet = false;
};

FString MovieFolder() { return appGameDir() + TEXT("Movies\\"); }

// names are in the console's own form there
HBINK OpenBinkFile(const FString& name, DWORD flags)
{
    std::string path;
    for (const TCHAR* c = *name; *c; c++)
        path += *c == '\\' ? '/' : static_cast<char>(*c);
    return BinkOpen(path.c_str(), flags);
}
// the console turns the words of the file around first (8221a168)
HBINK OpenBinkMemory(const void* data) { return BinkOpen(static_cast<const char*>(data), BINKFROMMEMORY | BINKSNDTRACK | BINKNOFRAMEBUFFERS); }

// 8221a070: each language has a track of its own behind the first five
INT GetVoiceTrackOfLanguage()
{
    static const TCHAR* const languages[] = {TEXT("FRA"), TEXT("ITA"), TEXT("DEU"), TEXT("ESN"), TEXT("ESM"), TEXT("JPN")};
    for (INT i = 0; i < 6; i++)
        if (!appStricmp(GLanguage, languages[i]))
            return i + 1;
    return 0;
}

// the texts of movies, from the text files that lie next to them
class FMovieSubtitles {
public:
    void Empty() { Movies.Empty(); }
    void Load(const FString& fileName);
    void SetActiveMovie(const FString& movieName);
    FString Find(DWORD milliseconds) const;

private:
    struct FLine {
        FString Key;
        DWORD Start = 0; // 0x0c, in milliseconds
        DWORD Stop = 0;  // 0x10
    };
    struct FMovie {
        FString Name;
        UBOOL bRandomLine = 0; // 0x0c, one line is shown all the time
        TArray<FLine> Lines;   // 0x10
    };
    TArray<FMovie> Movies;            // 0x00
    INT ActiveMovie = INDEX_NONE;     // 0x0c
    INT ActiveRandomLine = INDEX_NONE; // 0x10
};
FMovieSubtitles GMovieSubtitles; // 82bbdde4

// 82219578: the first line gives the ticks of a second, each other one start, end and key
void FMovieSubtitles::Load(const FString& fileName)
{
    if (GFileManager->FileSize(*fileName) == INDEX_NONE)
        return;
    TArray<BYTE> bytes;
    FArchive* const reader = GFileManager->CreateFileReader(*fileName, 0, GNull);
    if (!reader || !appLoadFileToArray(bytes, reader))
        return;
    const std::string text(reinterpret_cast<const char*>(bytes.GetData()), bytes.Num());

    FMovie movie;
    movie.Name = BaseNameOf(fileName);
    UBOOL bHasTicks = 0;
    DWORD ticksPerSecond = 1000;
    size_t start = 0;
    while (start < text.size()) {
        size_t end = text.find_first_of("\r\n", start);
        if (end == std::string::npos)
            end = text.size();
        const std::string line = text.substr(start, end - start);
        start = end + 1;
        if (line.empty())
            continue;
        if (!bHasTicks) {
            bHasTicks = std::sscanf(line.c_str(), "%u", &ticksPerSecond) > 0 && ticksPerSecond != 0;
            continue;
        }
        constexpr size_t MaxLineLength = 1024;
        char key[MaxLineLength] = {};
        DWORD first = 0, last = 0;
        if (line.size() >= MaxLineLength || std::sscanf(line.c_str(), "%u,%u, %1023s", &first, &last, key) < 3)
            continue;
        FLine& added = movie.Lines(movie.Lines.AddZeroed());
        for (const char* c = key; *c; c++) {
            const TCHAR letter[2] = {static_cast<BYTE>(*c), 0};
            added.Key += letter;
        }
        added.Start = first * 1000 / ticksPerSecond;
        added.Stop = last * 1000 / ticksPerSecond;
        if (first == 0 && last == 0)
            movie.bRandomLine = 1;
    }
    Movies.AddItem(movie);
}

// 822199d0
void FMovieSubtitles::SetActiveMovie(const FString& movieName)
{
    const FString name = BaseNameOf(movieName);
    ActiveMovie = INDEX_NONE;
    ActiveRandomLine = INDEX_NONE;
    for (INT i = 0; i < Movies.Num(); i++) {
        if (appStricmp(*name, *Movies(i).Name))
            continue;
        const INT count = Movies(i).Lines.Num();
        ActiveMovie = i;
        ActiveRandomLine = std::max(0, std::min(static_cast<INT>(static_cast<FLOAT>(appRand()) / 32767.f * count), count - 1));
        return;
    }
}

// 82219c40
FString FMovieSubtitles::Find(DWORD milliseconds) const
{
    if (ActiveMovie == INDEX_NONE || ActiveMovie >= Movies.Num())
        return FString();
    const FMovie& movie = Movies(ActiveMovie);
    if (movie.bRandomLine)
        return ActiveRandomLine >= 0 && ActiveRandomLine < movie.Lines.Num() ? movie.Lines(ActiveRandomLine).Key : FString();
    for (INT i = 0; i < movie.Lines.Num() && milliseconds >= movie.Lines(i).Start; i++)
        if (milliseconds <= movie.Lines(i).Stop)
            return movie.Lines(i).Key;
    return FString();
}

// the picture of the screen as a target for text (820bceac)
class FScreenRenderTarget final : public FRenderTarget {
public:
    DWORD GetSizeX() const override { return GScreenWidth; }
    DWORD GetSizeY() const override { return GScreenHeight; }
};

// 0x18 bytes on the console, with the memory of the planes in the table of bink
struct FMovieFrameTextures {
    FTexture2DRHIRef Y, CR, CB;
    QWORD Uses[3] = {}; // the last time each was shown

    void Show()
    {
        INT i = 0;
        for (FRHITexture2D* const plane : {Y.Reference, CR.Reference, CB.Reference})
            Uses[i++] = plane ? Xdk::ShowMoviePlane(*plane) : 0;
    }
    void Wait() const
    {
        for (const QWORD use : Uses)
            Xdk::WaitForMoviePlane(use);
    }
};

struct FMovieVertex {
    FLOAT X, Y, Z, U, V;
};

} // namespace

// 0x1b0 bytes, 820bc848, and 820bc87c for the events
class FFullScreenMovieBink final : public FFullScreenMovieSupport, public FCallbackEventDevice {
public:
    FFullScreenMovieBink();
    // called on the render thread
    void Tick(FLOAT deltaTime) override;
    UBOOL IsTickable() override;
    UBOOL OpenStream(DWORD mode, const TCHAR* fileName, BYTE* data, INT startFrame, UBOOL bIsSkippable);
    void RequestStop(FLOAT delay);

    // called on the game thread
    void GameThreadPlayMovie(DWORD mode, const TCHAR* fileName, INT startFrame) override;
    void GameThreadStopMovie(FLOAT delay) override;
    void GameThreadWaitForMovie() override;
    UBOOL GameThreadIsMovieFinished(const TCHAR* fileName) override;
    UBOOL GameThreadIsMoviePlaying(const TCHAR* fileName) override;
    FString GameThreadGetLastMovieName() override { return LastMovieName; } // 8221c548
    void GameThreadInitiateStartupSequence() override;
    INT GameThreadGetCurrentFrame() override { return CurrentFrame; }       // 8221c5f0
    using FCallbackEventDevice::Send;
    void Send(DWORD type, UObject* object) override;

    BYTE* GetSuppliedData() { return static_cast<BYTE*>(MovieData.GetData()); }

private:
    struct FStartupMovie {
        BYTE* Data = nullptr;           // 0x00
        INT Size = 0;                   // 0x04
        std::atomic<INT> Pending{0};    // 0x08
        UBOOL bDoNotFree = 0;           // 0x0c
    };

    UBOOL OpenStreamedMovie(const TCHAR* fileName);
    UBOOL OpenPreloadedMovie(const TCHAR* fileName);
    void InitializeVolumes();
    UBOOL CreateTextures();
    void ReleaseTextures();
    UBOOL DrawNextFrame();
    void DrawFrame(const TCHAR* subtitle);
    void StopOrSkipMovie();
    void StopCurrentAndPlayNext();
    UBOOL PlayNextStartupMovie();
    void SuspendGameIO();
    void ResumeGameIO();
    UBOOL IsLastMovie(const TCHAR* fileName) const;

    UBOOL bHasTextures = 0;           // 0x08
    FManualResetEvent MovieFinished;  // 0x0c
    TArray<BYTE> PreloadedData;       // 0x10
    TArray<BYTE> MovieData;           // 0x1c, the loop of the start, kept for the backup loading movie
    FString LastMovieName;            // 0x28
    FString MovieName;                // 0x34
    DWORD MovieMode = 0xffffffff;     // 0x40
    INT StartupIndex = INDEX_NONE;    // 0x44
    UBOOL bGameHasStarted = 0;        // 0x48, the logos may be left out from now on
    FLOAT EffectsVolume;              // 0x4c, 32768 is full
    FLOAT VoiceVolume;                // 0x50
    FStartupMovie StartupMovies[NumStartupMovies]; // 0x54
    FManualResetEvent MovieLoaded;    // 0xd4
    FLOAT SavedVolume = -1.f;         // 0xd8, below 0 when no movie changed the volume
    UBOOL bIsWideScreen;              // 0xdc
    FLOAT StopDelay = 0.f;            // 0xe0
    UBOOL bStartIsPressed = 0;        // 0xe4
    UBOOL bAcceptIsPressed = 0;       // 0xe8
    UBOOL bIsMovieSkippable = 0;      // 0xec
    UBOOL bIsGameIOSuspended = 0;     // 0xf0
    HBINK Bink = nullptr;             // 0xf4
    FMovieFrameTextures Textures[NumMovieFrames]; // 0xf8
    BINKFRAMEBUFFERS FrameBuffers = {}; // 0x128
    INT CurrentFrame = INDEX_NONE;    // 0x1a0
    INT FrameCount = INDEX_NONE;      // 0x1a4
    DOUBLE SecondsPerFrame = 0.0;     // 0x1a8
    FString SubtitleKey, Subtitle, LoadingText; // port: of the line that shows now, and of the loading movie
};

static FFullScreenMovieBink* GetBinkMovie() { return static_cast<FFullScreenMovieBink*>(GFullScreenMovie); }

FFullScreenMovieSupport* CreateFullScreenMovie() { return new FFullScreenMovieBink; }

// 82219d28
FFullScreenMovieBink::FFullScreenMovieBink() : EffectsVolume(22937.6f), VoiceVolume(22937.6f), bIsWideScreen(1)
{
    MovieFinished.Trigger();
    // north america gets the notice of its rating board, in the language of the console
    if (SystemSettings::IsInNorthAmerica()) {
        switch (SystemSettings::GetLanguage()) {
        case 3: GStartupMovies[0] = TEXT("ESRB_deu.bik"); break;
        case 4: GStartupMovies[0] = TEXT("ESRB_fra.bik"); break;
        case 5: GStartupMovies[0] = TEXT("ESRB_esa.bik"); break;
        case 6: GStartupMovies[0] = TEXT("ESRB_ita.bik"); break;
        case 7: GStartupMovies[0] = TEXT("ESRB_kor.bik"); break;
        case 8: GStartupMovies[0] = TEXT("ESRB_chi.bik"); break;
        default: GStartupMovies[0] = TEXT("ESRB.bik"); break;
        }
    }
}

// 8221d930
static void ClearScreen()
{
    RHIClear(GDirect3DDevice, Clear_Color, 0, 1.f, FLinearColor{0.f, 0.f, 0.f, 1.f});
    RHIPresent(0);
}

// 8221cf48, with 8221cc38 for each plane: bink writes right into the memory of the textures
// port: 0 when there is no memory for one, the movie is done without then
UBOOL FFullScreenMovieBink::CreateTextures()
{
    UBOOL bGood = 1;
    const auto create = [&bGood](FTexture2DRHIRef& texture, BINKPLANE& plane, DWORD width, DWORD height) {
        if (!plane.Allocate || !bGood)
            return;
        texture = RHICreateTexture2D(width, height, PF_G8, 1, TexCreate_Linear | TexCreate_MayFail);
#if defined(__vita__)
        if (!texture->Memory && host::GiveReserve(width * height))
            texture = RHICreateTexture2D(width, height, PF_G8, 1, TexCreate_Linear | TexCreate_MayFail);
#endif
        if (!texture->Memory) {
            texture = nullptr;
            bGood = 0;
            return;
        }
        DWORD stride = 0;
        plane.Buffer = RHILockTexture2D(texture, 0, 1, stride);
        plane.BufferPitch = stride;
        RHIUnlockTexture2D(texture, 0);
    };
    for (INT i = 0; i < FrameBuffers.TotalFrames; i++) {
        create(Textures[i].Y, FrameBuffers.Frames[i].YPlane, FrameBuffers.YABufferWidth, FrameBuffers.YABufferHeight);
        create(Textures[i].CR, FrameBuffers.Frames[i].cRPlane, FrameBuffers.cRcBBufferWidth, FrameBuffers.cRcBBufferHeight);
        create(Textures[i].CB, FrameBuffers.Frames[i].cBPlane, FrameBuffers.cRcBBufferWidth, FrameBuffers.cRcBBufferHeight);
    }
    return bGood;
}
// 8221d200, with 8221cd58
void FFullScreenMovieBink::ReleaseTextures()
{
    bHasTextures = 0;
    for (INT i = 0; i < FrameBuffers.TotalFrames; i++) {
        Textures[i].Wait();
        Textures[i] = FMovieFrameTextures();
        FrameBuffers.Frames[i] = BINKFRAMEPLANESET{};
    }
    ClearScreen();
}

// 8221b570
void FFullScreenMovieBink::SuspendGameIO()
{
    if (bIsGameIOSuspended)
        return;
    constexpr DWORD BinkResume = 2;
    if (Bink)
        BinkControlBackgroundIO(Bink, BinkResume);
    GetAsyncIOSystem()->Suspend();
    bIsGameIOSuspended = 1;
}
// 8221b5f0
void FFullScreenMovieBink::ResumeGameIO()
{
    if (!bIsGameIOSuspended)
        return;
    constexpr DWORD BinkSuspend = 1;
    if (Bink)
        BinkControlBackgroundIO(Bink, BinkSuspend);
    GetAsyncIOSystem()->Resume();
    bIsGameIOSuspended = 0;
}

// 8221a1d8
UBOOL FFullScreenMovieBink::OpenStreamedMovie(const TCHAR* fileName)
{
    SuspendGameIO();
    Bink = OpenBinkFile(MovieFolder() + *BaseNameOf(FString(fileName)) + TEXT(".bik"), BINKSNDTRACK | BINKNOFRAMEBUFFERS);
    if (!Bink)
        ShowDirtyDisc();
    return Bink != nullptr;
}

// 8221a450: reads the movie into memory. behind the first logo the others are read too.
UBOOL FFullScreenMovieBink::OpenPreloadedMovie(const TCHAR* fileName)
{
    const UBOOL bIsStartup = !appStricmp(fileName, GStartupMovies[0]);
    INT first = 0;
    if (bIsStartup) {
        // a movie that is not on the disc is left out
        while (first < NumStartupMovies - 1 && GFileManager->FileSize(*(MovieFolder() + GStartupMovies[first])) == INDEX_NONE)
            first++;
        fileName = GStartupMovies[first];
    }
    FString file = MovieFolder() + fileName;
    if (!appStricmp(*ExtensionOf(file), TEXT("sfd")))
        file = FolderOf(file) + TEXT("\\") + *BaseNameOf(file) + TEXT(".bik");

    FArchive* const reader =
        GFileManager->FileSize(*file) != INDEX_NONE ? GFileManager->CreateFileReader(*file, 0, GNull) : nullptr;
    const UBOOL bIsRead = reader && appLoadFileToArray(PreloadedData, reader);
    MovieLoaded.Trigger();
    if (!bIsRead)
        return 0;
    Bink = OpenBinkMemory(PreloadedData.GetData());
    if (!Bink) {
        PreloadedData.Empty();
        return 0;
    }
    if (!bIsStartup)
        return 1;

    for (INT i = first + 1; i < NumStartupMovies; i++) {
        FStartupMovie& movie = StartupMovies[i];
        const FString name = MovieFolder() + GStartupMovies[i];
        movie.Size = GFileManager->FileSize(*name);
        if (movie.Size == INDEX_NONE) {
            movie.Data = nullptr;
            movie.Size = 0;
            continue;
        }
        if (i == StartupLoop) {
            MovieData.Empty();
            MovieData.AddZeroed(movie.Size);
            movie.Data = GetSuppliedData();
            movie.bDoNotFree = 1;
        } else {
            movie.Data = static_cast<BYTE*>(appMalloc(movie.Size));
            movie.bDoNotFree = 0;
        }
        movie.Pending++;
        constexpr INT Priority = 2;
        GetAsyncIOSystem()->LoadData(name, 0, movie.Size, movie.Data, &movie.Pending, Priority);
    }
    StartupIndex = first;
    return 1;
}

// 8221ac08
UBOOL FFullScreenMovieBink::OpenStream(DWORD mode, const TCHAR* fileName, BYTE* data, INT startFrame, UBOOL bIsSkippable)
{
    ClearScreen();
    // five tracks for the speakers and one with the voices
    constexpr u32 NumTracks = 6;
    const u32 tracks[NumTracks] = {0, 1, 2, 3, 4, static_cast<u32>(5 + GetVoiceTrackOfLanguage())};
    BinkSetSoundTrack(NumTracks, tracks);
    GMovieSubtitles.Empty();
    GMovieSubtitles.Load(MovieFolder() + *BaseNameOf(FString(fileName)) + TEXT(".txt"));

    bIsMovieSkippable = bIsSkippable;
    switch (mode & MF_TypeMask) {
    case MF_TypeStreamed: OpenStreamedMovie(fileName); break;
    case MF_TypePreloaded: OpenPreloadedMovie(fileName); break;
    case MF_TypeSupplied:
        Bink = OpenBinkMemory(data);
        break;
    default: break;
    }
    if (!Bink) {
        StopCurrentAndPlayNext();
        return 0;
    }

    BINKSUMMARY summary;
    BinkGetSummary(Bink, &summary);
    FrameCount = summary.TotalFrames;
    if (startFrame > 0)
        BinkGoto(Bink, BinkGetKeyFrame(Bink, startFrame, BINKGETKEYNEXT), BINKGOTOQUICK);
    BINKREALTIME realtime;
    BinkGetRealtime(Bink, &realtime, 0);
    SecondsPerFrame = static_cast<DOUBLE>(realtime.FrameRateDiv) / static_cast<DOUBLE>(realtime.FrameRate);
    BinkGetFrameBuffersInfo(Bink, &FrameBuffers);
    bHasTextures = 1;
    if (!CreateTextures()) {
        std::fprintf(stderr, "movie: no memory for its pictures, not shown\n");
        StopCurrentAndPlayNext();
        return 0;
    }
    BinkRegisterFrameBuffers(Bink, &FrameBuffers);

    // the speakers of each track, by the number of its bin
    const s32 effects = static_cast<s32>(EffectsVolume), voice = static_cast<s32>(VoiceVolume);
    const auto route = [this](u32 track, std::initializer_list<u32> bins, s32 volume) {
        BinkSetMixBins(Bink, track, bins.begin(), static_cast<u32>(bins.size()));
        BinkSetVolume(Bink, track, volume);
    };
    if (Bink->NumTracks >= static_cast<s32>(NumTracks)) {
        constexpr u32 bins[] = {0, 1, 4, 5, 3, 2};
        for (u32 i = 0; i < NumTracks; i++)
            route(tracks[i], {bins[std::min(tracks[i], 5u)]}, tracks[i] < 5 ? effects : voice);
    } else if (Bink->NumTracks == 3) {
        route(0, {0, 1}, effects);
        route(1, {4, 5}, effects);
        route(2, {2, 3}, effects);
    } else if (Bink->NumTracks > 0) {
        route(0, {0, 1}, effects);
    }

    if (SavedVolume == -1.f) {
        GUserMusicControl.bIsMoviePlaying = 1;
        GUserMusicControl.Update();
    }
    MovieMode = mode;
    SavedVolume = 1.f;
    GGlobalVolumeMultiplier = 0.f;
    GAreScreenUpdatesEnabled = 0;
    MovieName = fileName;
    // (the language can have changed since the last movie)
    SubtitleKey.Empty();
    Subtitle.Empty();
    LoadingText.Empty();
    GMovieSubtitles.SetActiveMovie(MovieName);
    return 1;
}

// 8221b350
UBOOL FFullScreenMovieBink::IsTickable() { return Bink || GStartBackupLoadingMovie; }

// 8221b378
void FFullScreenMovieBink::Tick(FLOAT deltaTime)
{
    UBOOL bStop = 0;
    if (StopDelay != 0.f) {
        StopDelay -= deltaTime;
        bStop = StopDelay <= 0.f;
    }
    // a button counts when it is let go. movies of the story need two seconds first.
    constexpr WORD ButtonStart = 0x10, ButtonA = 0x1000, ButtonX = 0x4000;
    constexpr DOUBLE MinTimeBeforeSkip = 2.0;
    if (bGameHasStarted || (bIsMovieSkippable && CurrentFrame * SecondsPerFrame > MinTimeBeforeSkip)) {
        constexpr DWORD NumControllers = 4;
        for (DWORD i = 0; i < NumControllers; i++) {
            WORD buttons;
            if (!SystemSettings::GetControllerButtons(i, buttons))
                continue;
            const auto wasReleased = [](UBOOL& bWasPressed, UBOOL bIsPressed) {
                const UBOOL bResult = bWasPressed && !bIsPressed;
                bWasPressed = bIsPressed;
                return bResult;
            };
            if (bIsMovieSkippable) {
                if (MovieMode == MF_LoopedSupplied)
                    continue;
                bStop |= wasReleased(bAcceptIsPressed, (buttons & ButtonX) != 0);
            } else {
                bStop |= wasReleased(bStartIsPressed, (buttons & ButtonStart) != 0);
                bStop |= wasReleased(bAcceptIsPressed, (buttons & ButtonA) != 0);
            }
        }
    }

    GTimeSinceFrame += deltaTime;
    if (GTimeSinceFrame < FrameTime && !bStop)
        return;
    GTimeSinceFrame -= FrameTime;
    if (GStartBackupLoadingMovie) {
        MovieFinished.Reset();
        LastMovieName = TEXT("Startup");
        OpenStream(MF_LoopedSupplied, TEXT("Startup.sfd"), GetSuppliedData(), 0, 0);
        GStartBackupLoadingMovie = 0;
    }
    if (bStop)
        StopOrSkipMovie();
    else
        DrawNextFrame();
}

// 8221b670
UBOOL FFullScreenMovieBink::DrawNextFrame()
{
    if (!Bink)
        return 0;
    if (!BinkWait(Bink)) {
        const auto decode = [this] {
            // the frame goes into the planes that were not shown last
            const s32 started = BinkStartFrame(Bink);
            Textures[started >= 0 ? started : (FrameBuffers.FrameNum + 1) % FrameBuffers.TotalFrames].Wait();
            BinkDoFrame(Bink);
            Textures[FrameBuffers.FrameNum].Show();
            if (Bink->ReadError)
                ShowDirtyDisc();
        };
        decode();
        while (BinkShouldSkip(Bink)) {
            NumFramesSkipped++;
            BinkNextFrame(Bink);
            decode();
        }
        BINKREALTIME realtime;
        BinkGetRealtime(Bink, &realtime, 0);
        CurrentFrame = realtime.FrameNum;

        // a key without a text is shown itself
        // (looked up once: the game thread reads and writes the same tables while it loads)
        const FString key = GMovieSubtitles.Find(static_cast<DWORD>(CurrentFrame * SecondsPerFrame * 1000.0 + 0.5));
        if (appStrcmp(*key, *SubtitleKey)) {
            SubtitleKey = key;
            Subtitle = key;
            if (key.Len()) {
                const FString text = Localize(TEXT("Subtitles"), *key, TEXT("Subtitles"), nullptr, 1);
                if (text.Len())
                    Subtitle = text;
            }
        }
        DrawFrame(*Subtitle);
        RHIPresent(1);
        if (!(MovieMode & MF_Looped) && Bink->FrameNum == Bink->Frames) {
            StopCurrentAndPlayNext();
            return 0;
        }
        BinkNextFrame(Bink);
    }
    // the disc belongs to the movie until most of its buffer is full
    if ((MovieMode & MF_TypeMask) == MF_TypeStreamed) {
        BINKREALTIME realtime;
        BinkGetRealtime(Bink, &realtime, 0);
        const DWORD percent = realtime.ReadBufferSize ? realtime.ReadBufferUsed * 100 / realtime.ReadBufferSize : 100;
        if (percent < 20)
            SuspendGameIO();
        else if (percent > 80 || !realtime.ReadBufferSize)
            ResumeGameIO();
    }
    return 1;
}

namespace {

// 820bcce0. the console puts the pixel centers of the movie at a half, the offset does that here.
const char MovieVertexShaderText[] =
    "struct VS_IN { float3 Pos : POSITION; float2 UV : TEXCOORD0; };\n"
    "struct VS_OUT { float4 Position : POSITION; float2 UV : TEXCOORD0; };\n"
    "float2 HalfPixel : register(c0);\n"
    "VS_OUT main(VS_IN In)\n"
    "{\n"
    "    VS_OUT Out;\n"
    "    Out.Position = float4(In.Pos.xy + HalfPixel, In.Pos.z, 1.0);\n"
    "    Out.UV = In.UV;\n"
    "    return Out;\n"
    "}\n";
const char MoviePixelShaderText[] = // 820bc8c0
    "sampler PlaneY : register(s0);\n"
    "sampler PlaneCR : register(s1);\n"
    "sampler PlaneCB : register(s2);\n"
    "float4 ToRed : register(c0);\n"
    "float4 ToGreen : register(c1);\n"
    "float4 ToBlue : register(c2);\n"
    "float4 Consts : register(c3);\n"
    "struct PS_IN { float2 UV : TEXCOORD0; };\n"
    "float4 main(PS_IN In) : COLOR\n"
    "{\n"
    "    float4 c = float4(tex2D(PlaneY, In.UV).x, tex2D(PlaneCR, In.UV).x, tex2D(PlaneCB, In.UV).x, Consts.x);\n"
    "    return float4(dot(ToRed, c), dot(ToGreen, c), dot(ToBlue, c), Consts.w);\n"
    "}\n";

struct FMovieShaders {
    FVertexShaderRHIRef VertexShader;
    FPixelShaderRHIRef PixelShader;
    FVertexDeclarationRHIRef Declaration;
    FBoundShaderStateRHIRef State;

    // 8221d020
    FMovieShaders()
    {
        const FVertexElement elements[] = {{0, 0, VET_Float3, VEU_Position, 0}, {0, 12, VET_Float2, VEU_TextureCoordinate, 0}};
        Declaration = RHICreateVertexDeclaration(elements, 2);
        TArray<BYTE> code;
        Xdk::CompileShader(MovieVertexShaderText, "vs_2_0", code);
        VertexShader = new FRHIVertexShader(code);
        code.Empty();
        Xdk::CompileShader(MoviePixelShaderText, "ps_2_0", code);
        PixelShader = new FRHIPixelShader(code);
        const DWORD strides[MaxVertexElementCount] = {sizeof(FMovieVertex)};
        State = RHICreateBoundShaderState(Declaration, strides, VertexShader, PixelShader);
    }
};

// a sampler for each plane, and the picture replaces what is there
void RHISetMovieShaders(FCommandContextRHI* context, const FRHITexture2D* y, const FRHITexture2D* cr, const FRHITexture2D* cb, const FLinearColor (&colorConversion)[4])
{
    static const auto& shaders = *new FMovieShaders;
    RHISetBoundShaderState(context, shaders.State);
    const FRHITexture2D* const planes[] = {y, cr, cb};
    for (INT i = 0; i < 3; i++)
        RHISetSamplerState(context, shaders.PixelShader, i, TStaticSamplerState<SF_Bilinear, AM_Clamp, AM_Clamp>::GetRHI(), planes[i]);
    const FLOAT halfPixel[4] = {-1.f / static_cast<FLOAT>(GScreenWidth), 1.f / static_cast<FLOAT>(GScreenHeight), 0.f, 0.f};
    RHISetVertexShaderConstants(context, 0, halfPixel, 1);
    std::memcpy(context->PixelShaderConstants, colorConversion, sizeof(colorConversion));
    context->DirtyPixelConstants |= 0x8000000000000000ull; // the first four registers
    FCommandContextRHI::MarkChanged(context->ChangedPixelConstants, 0, 4);
    RHISetRasterizerState(context, TStaticRasterizerState<>::GetRHI());
    RHISetDepthState(context, TStaticDepthState<0, CF_Always>::GetRHI());
    RHISetBlendState(context, TStaticBlendState<>::GetRHI());
}

}

// 8221d3a8
void FFullScreenMovieBink::DrawFrame(const TCHAR* subtitle)
{
    // red, green and blue from the planes, and what is added (82bbc240)
    static const FLinearColor colorConversion[4] = {
        {1.164124f, 1.595795f, 0.f, -0.870655f},
        {1.164124f, -0.8134766f, -0.391449f, 0.529705f},
        {1.164124f, 0.f, 2.017822f, -1.081669f},
        {1.f, 0.f, 0.f, 0.f},
    };
    static const FMovieVertex wideScreen[4] = {
        {-1.f, 1.f, 0.f, 0.f, 0.f}, {1.f, 1.f, 0.f, 1.f, 0.f}, {1.f, -1.f, 0.f, 1.f, 1.f}, {-1.f, -1.f, 0.f, 0.f, 1.f}};
    // a narrow screen has black bars above and below
    static const FMovieVertex letterBox[4] = {
        {-1.f, 0.75f, 0.f, 0.f, 0.f}, {1.f, 0.75f, 0.f, 1.f, 0.f}, {1.f, -0.75f, 0.f, 1.f, 1.f}, {-1.f, -0.75f, 0.f, 0.f, 1.f}};
    const FMovieFrameTextures& textures = Textures[FrameBuffers.FrameNum];
    RHISetMovieShaders(GDirect3DDevice, textures.Y, textures.CR, textures.CB, colorConversion);
    if (!bIsWideScreen)
        RHIClear(GDirect3DDevice, Clear_Color, 0, 0.f, FLinearColor{0.f, 0.f, 0.f, 0.f});
    RHIDrawPrimitiveUP(GDirect3DDevice, PT_QuadList, 1, bIsWideScreen ? wideScreen : letterBox, sizeof(FMovieVertex));

    if (!GEngine || !GEngine->Client)
        return;
    const UBOOL bIsLoading = MovieMode == MF_LoopedSupplied;
    const UBOOL bHasSubtitle = subtitle && *subtitle;
    // the text of a loading movie shows with the subtitles off too
    if (!bIsLoading && !(bHasSubtitle && GEngine->bSubtitlesEnabled))
        return;
    FScreenRenderTarget screen;
    const FVector2D layout = GetLayoutSize(screen);
    const INT width = static_cast<INT>(layout.X);
    const FLOAT height = layout.Y;
    const FLOAT bar = !bIsWideScreen && bIsLoading ? height * 0.0625f : 0.f;
    FCanvas canvas(&screen);
    if (bIsLoading) {
        FSubtitleRegion region = {0, 0, width - 15, static_cast<INT>(height - (bar + 165.f))};
        if (!LoadingText.Len())
            LoadingText = Localize(TEXT("WarHud"), TEXT("LoadingString"), TEXT("WarfareGame"));
        if (GEngine->MediumFont)
            FSubtitleManager::DisplayLine(&canvas, *LoadingText, region);
    }
    if (bHasSubtitle) {
        FSubtitleRegion region = {0, 0, width, static_cast<INT>(height - (bar + 120.f))};
        if (GEngine->MediumFont)
            FSubtitleManager::DisplayLine(&canvas, subtitle, region);
    }
}

// 8221ba40: the first one while the logos run only lets the player skip them
void FFullScreenMovieBink::StopOrSkipMovie()
{
    if (!bGameHasStarted && StartupIndex != INDEX_NONE && StartupIndex < StartupLoop) {
        bGameHasStarted = 1;
        return;
    }
    StopCurrentAndPlayNext();
    if (GUseBackupLoadingMovie && MovieMode != MF_LoopedSupplied)
        GStartBackupLoadingMovie = 1;
}

// 8221bac8
void FFullScreenMovieBink::StopCurrentAndPlayNext()
{
    StopDelay = 0.f;
    FrameCount = INDEX_NONE;
    CurrentFrame = INDEX_NONE;
    if (Bink) {
        if (bHasTextures)
            ReleaseTextures();
        BINKSUMMARY summary;
        BinkGetSummary(Bink, &summary);
        std::fprintf(stderr, "movie: closed after %u of %u frames, %u skipped, %u sound skips\n", summary.TotalPlayedFrames, summary.TotalFrames, NumFramesSkipped,
                     summary.SoundSkips);
        NumFramesSkipped = 0;
        BinkClose(Bink);
        Bink = nullptr;
        // bink reads from it until it is closed
        PreloadedData.Empty();
    }
    ResumeGameIO();
    if (PlayNextStartupMovie())
        return;
    if (SavedVolume != -1.f) {
        SavedVolume = -1.f;
        GGlobalVolumeMultiplier = 1.f;
        GUserMusicControl.bIsMoviePlaying = 0;
        GUserMusicControl.Update();
    }
    GAreScreenUpdatesEnabled = 1;
    MovieFinished.Trigger();
}

// 8221bbd8
UBOOL FFullScreenMovieBink::PlayNextStartupMovie()
{
    if (StartupIndex == INDEX_NONE)
        return 0;
    const auto release = [](FStartupMovie& movie) {
        if (!movie.bDoNotFree)
            appFree(movie.Data);
        movie.Data = nullptr;
    };
    if (StartupIndex < NumStartupMovies)
        release(StartupMovies[StartupIndex]);
    StartupIndex++;
    while (StartupIndex < NumStartupMovies && !StartupMovies[StartupIndex].Data)
        StartupIndex++;
    // the loop is of no use when the game is ready
    if (StartupIndex < NumStartupMovies && (!bGameHasStarted || StartupIndex < StartupLoop)) {
        const INT index = StartupIndex;
        if (index == StartupLoop)
            bGameHasStarted = 0;
        FStartupMovie& movie = StartupMovies[index];
        while (movie.Pending)
            appSleep(0);
        OpenStream(index == StartupLoop ? MF_LoopedSupplied : MF_TypeSupplied, GStartupMovies[index], movie.Data, 0, 0);
        return 1;
    }
    release(StartupMovies[StartupLoop]);
    StartupIndex = INDEX_NONE;
    return 0;
}

// 8221c2a0
void FFullScreenMovieBink::RequestStop(FLOAT delay)
{
    if (delay != 0.f)
        StopDelay = delay;
    else
        StopOrSkipMovie();
}

// 8221c6b8: the volumes of the options menu
void FFullScreenMovieBink::InitializeVolumes()
{
    EffectsVolume = VoiceVolume = 0.7f;
    if (GEngine && GEngine->Client) {
        if (UAudioDevice* const device = GEngine->Client->GetAudioDevice()) {
            typedef TMap<FName, FSoundGroupProperties> FPropertiesMap;
            FPropertiesMap& groups = reinterpret_cast<FPropertiesMap&>(device->NameToPropagatedSoundGroupPropertiesMap);
            if (const FSoundGroupProperties* const group = groups.Find(FName(TEXT("MovieEffects"))))
                EffectsVolume = group->Volume;
            if (const FSoundGroupProperties* const group = groups.Find(FName(TEXT("MovieVoice"))))
                VoiceVolume = group->Volume;
        }
    }
    constexpr FLOAT FullVolume = 32768.f;
    EffectsVolume = std::clamp(EffectsVolume, 0.f, 1.f) * FullVolume;
    VoiceVolume = std::clamp(VoiceVolume, 0.f, 1.f) * FullVolume;
}

namespace {

// 820bc89c
class FPlayMovieCommand final : public FRenderCommand {
public:
    FPlayMovieCommand(const TCHAR* fileName, DWORD mode, INT startFrame, UBOOL bIsSkippable)
        : FileName(fileName), Mode(mode), StartFrame(startFrame), bIsMovieSkippable(bIsSkippable) {}
    DWORD Execute() override // 8221c088
    {
        FFullScreenMovieBink* const movie = GetBinkMovie();
        movie->OpenStream(Mode, *FileName, movie->GetSuppliedData(), StartFrame, bIsMovieSkippable);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("PlayGearsMovieCommand"); } // 8221c0e8

private:
    FString FileName;        // 0x04
    DWORD Mode;              // 0x10
    INT StartFrame;          // 0x14
    UBOOL bIsMovieSkippable; // 0x18
};
// 820bc8a8
class FStopMovieCommand final : public FRenderCommand {
public:
    explicit FStopMovieCommand(FLOAT delay) : Delay(delay) {}
    DWORD Execute() override
    {
        GetBinkMovie()->RequestStop(Delay);
        return sizeof(*this);
    }
    const TCHAR* DescribeCommand() const override { return TEXT("StopGearsMovieCommand"); } // 8221c2f8

private:
    FLOAT Delay; // 0x04
};

} // namespace

// 8221bd60
void FFullScreenMovieBink::GameThreadPlayMovie(DWORD mode, const TCHAR* fileName, INT startFrame)
{
    bGameHasStarted = 0;
    if (ParseParam(GCmdLine, TEXT("onethread")) || ParseParam(GCmdLine, TEXT("nomovie")) || !MovieFinished.Wait(NoWait))
        return;
    const FString name = BaseNameOf(FString(fileName));
    if (name == TEXT("Startup"))
        mode = MF_LoopedSupplied;
    INT fence = 0;
    BeginFence(fence);
    WaitForFence(fence);
    GAreScreenUpdatesEnabled = 0;
    LastMovieName = name;
    MovieFinished.Reset();
    const UBOOL bIsPreloaded = mode == MF_TypePreloaded || mode == MF_LoopedLoading;
    if (bIsPreloaded)
        MovieLoaded.Reset();
    // guests can not end a movie for all
    const UBOOL bIsStoryMovie = !appStricmp(*name, TEXT("HOSOutro")) || !appStricmp(*name, TEXT("Caves")) || !appStricmp(*name, TEXT("Ending"));
    const UBOOL bIsSkippable = bIsStoryMovie && (!GWorld || GWorld->GetWorldInfo()->NetMode != NM_Client);
    InitializeVolumes();
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FPlayMovieCommand>(fileName, mode, startFrame, bIsSkippable);
    else
        FPlayMovieCommand(fileName, mode, startFrame, bIsSkippable).Execute();
    // the disc is free for the game after this
    if (bIsPreloaded)
        MovieLoaded.Wait(WaitForever);
}

// 8221c1b8
void FFullScreenMovieBink::GameThreadStopMovie(FLOAT delay)
{
    if (GIsThreadedRendering)
        EnqueueRenderCommand<FStopMovieCommand>(delay);
    else
        FStopMovieCommand(delay).Execute();
    if (delay == 0.f)
        GameThreadWaitForMovie();
}

// 8221c308
void FFullScreenMovieBink::GameThreadWaitForMovie() { MovieFinished.Wait(WaitForever); }

// no name stands for any movie
UBOOL FFullScreenMovieBink::IsLastMovie(const TCHAR* fileName) const
{
    return !*fileName || !LastMovieName.Len() || LastMovieName == *BaseNameOf(FString(fileName));
}
// 8221c320
UBOOL FFullScreenMovieBink::GameThreadIsMovieFinished(const TCHAR* fileName)
{
    return IsLastMovie(fileName) && MovieFinished.Wait(NoWait);
}
// 8221c430
UBOOL FFullScreenMovieBink::GameThreadIsMoviePlaying(const TCHAR* fileName)
{
    return IsLastMovie(fileName) && !MovieFinished.Wait(NoWait);
}

// 8221c580
void FFullScreenMovieBink::GameThreadInitiateStartupSequence()
{
    constexpr DWORD CALLBACK_LoadingStarted = 0x2f;
    bGameHasStarted = 0;
    GameThreadPlayMovie(MF_TypePreloaded, GStartupMovies[0], 0);
    GCallbackEvent->Register(CALLBACK_LoadingStarted, this);
}

// 8221c5f8: all players of the network see the loading movie
void FFullScreenMovieBink::Send(DWORD, UObject*)
{
    if (!GUseBackupLoadingMovie)
        return;
    struct {
        BITFIELD bShowMovie : 1;
        BITFIELD : 0;
        BITFIELD bPauseAfterHide : 1;
        FLOAT PauseDuration;
    } parms = {1, 0, 0.f};
    for (AController* controller = GWorld->GetWorldInfo()->ControllerList; controller; controller = controller->NextController)
        if (APlayerController* const player = Cast<APlayerController>(controller))
            player->ProcessEvent(player->FindFunctionChecked(FName(TEXT("ClientShowLoadingMovie"))), &parms);
}
