// starting, running and ending the game.
#include "PortStages.h"
#include "PortCensus.h"
#include "LaunchEngineLoop.h"

#include <algorithm>
#include <cstdlib>
#include <mutex>

#include "EngineNames.h"
#include "PortApp.h"
#include "OnlineSubsystemLiveClasses.h"
#include "UnAsyncIO.h"
#include "UnClass.h"
#include "UnConfig.h"
#include "UnContentStreaming.h"
#include "UnFileManager.h"
#include "UnFullScreenMovie.h"
#include "UnInit.h"
#include "UnKeyNames.h"
#include "UnLinker.h"
#include "UnMemStack.h"
#include "UnMisc.h"
#include "UnOutputDevices.h"
#include "UnParse.h"
#include "UnPaths.h"
#include "UnRenderingThread.h"
#include "UnVinceOnlineSubsystem.h"
#include "UnStartupPackages.h"
#include "UnSystem.h"
#include "UnTcpNet.h"
#include "OnlineSubsystemLiveNames.h"
#include "UnrealScriptTestNames.h"
#include "UnTextureLOD.h"
#include "UnThreadPool.h"
#include "UnVertexFactory.h"
#include "UnWorld.h"
#include "WarfareGameNames.h"

extern DOUBLE GCurrentTime;
extern UBOOL GIsBenchmarking;
extern UBOOL GIsDumpingMovie;
extern INT GUseLastFrameOcclusion;
FLOAT GetEngineMaxTickRate(UEngine* engine);
void AutoInitializeRegistrantsCore(INT& lookup);
void AutoInitializeRegistrantsEngine(INT& lookup);
void AutoInitializeRegistrantsGameFramework(INT& lookup);
void AutoInitializeRegistrantsUnrealScriptTest(INT& lookup);
void AutoInitializeRegistrantsOnlineSubsystemLive(INT& lookup);
void AutoInitializeRegistrantsWarfareGame(INT& lookup);
void AutoInitializeRegistrantsXeAudio();
void AutoInitializeRegistrantsXeDrv();
void InitXenonSockets();
void InitGameRBPhys(); // 82482458
void DestroyGameRBPhys();
void InitFaceFX();
void ShutDownFaceFX();

FEngineLoop GEngineLoop;
FFileManagerXenon FileManager;           // 82bbdb18
FOutputDeviceDebug DebugOutput;          // 82bbdb58
FOutputDeviceError ErrorOutput;          // 82bbdb90
FFeedbackContextConsole GameWarn;        // 82bbdde0
UBOOL GBiasCompressionForSize = 0;       // 82bf7aac
std::mutex GRemoteCommandMutex;          // 82bbd2ec
char GRemoteCommand[4096];               // 82bd3350, a console command from another machine
static UBOOL GUseThreadedRendering = 0;  // 82bfa384
constexpr INT NumHardwareThreads = 6;

namespace {

constexpr FLOAT BenchmarkDeltaTime = 1.f / 30.f;

// 82218568: all classes and names that are made in code
void RegisterClassesAndNames()
{
    INT lookup = 0;
    AutoInitializeRegistrantsCore(lookup);
    AutoInitializeRegistrantsEngine(lookup);
    AutoInitializeRegistrantsGameFramework(lookup);
    AutoInitializeRegistrantsUnrealScriptTest(lookup);
    AutoInitializeRegistrantsXeAudio();
    AutoInitializeRegistrantsXeDrv();
    UTcpipConnection::StaticClass();
    UTcpNetDriver::StaticClass();
    UIpNetDriverXe::StaticClass();
    UIpConnectionXe::StaticClass();
    AutoInitializeRegistrantsOnlineSubsystemLive(lookup);
    AutoInitializeRegistrantsVinceOnlineSubsystemLive(lookup);
    AutoInitializeRegistrantsWarfareGame(lookup);
    RegisterEngineNames();
    RegisterUIKeyNames();
    AutoInitializeNamesUnrealScriptTest();
    AutoInitializeNamesOnlineSubsystemLive();
    AutoInitializeNamesWarfareGame();
}

// 824455b8
void FlushTextureStreaming() { GStreamingManager->BlockTillAllRequestsFinished(); }

// 82218d38
void PlayAttractMovie(const FString& name)
{
    const FString movie = name.Len() ? *name : TEXT("AttractMode.bik");
    GFullScreenMovie->GameThreadPlayMovie(0, *movie, 0);
    GFullScreenMovie->GameThreadWaitForMovie();
}

void ExecOnFirstPlayer(UEngine* engine, const TCHAR* command)
{
    if (engine && engine->GamePlayers.Num() && engine->GamePlayers(0))
        engine->GamePlayers(0)->Exec(command, *GLog);
}

// the same end for a game that ran and one that did not
void ShutDownObjects()
{
    if (GEngine)
        GEngine->PreExit();
    FMemStack::Tick();
    UObject::StaticExit();
    if (GThreadPool)
        static_cast<FQueuedThreadPoolThreads*>(GThreadPool)->Destroy();
}

} // namespace

INT FEngineLoop::PreInit(const TCHAR* commandLine)
{
    GFlushStreaming = FlushTextureStreaming;
    const TCHAR* const name = TEXT("War");
    std::copy(name, name + 4, GGameName);
    GUseSeekFreePackageMap = GUseSeekFreePackageMap || ParseParam(commandLine, TEXT("SEEKFREEPACKAGEMAP"));
    GBiasCompressionForSize = ParseParam(commandLine, TEXT("BIASCOMPRESSIONFORSIZE"));

    appInit(commandLine, FileManager, DebugOutput, ErrorOutput, GameWarn);
    InitXenonSockets();
    GTextureLODSettings.Initialize(GEngineIni, TEXT("TextureLODSettings"));
    GConfig->GetBool(TEXT("Engine.Engine"), TEXT("AllowShadowVolumes"), GAllowShadowVolumes, GEngineIni);
    RegisterClassesAndNames();

    FStreamingManagerTexture* const textures = new FStreamingManagerTexture;
    textures->AddTextureStreamingHandler(new FStreamingHandlerTextureStatic);
    textures->AddTextureStreamingHandler(new FStreamingHandlerTextureLevelForced);
    GStreamingManager = new FStreamingManagerCollection;
    GStreamingManager->AddStreamingManager(textures);
    GIOManager = new FIOManager;
    GIOManager->CachedIOSystems.AddItem(new FAsyncIOSystem);
    InitGameRBPhys();
    InitFaceFX();

    GIsClient = 1;
    GIsServer = 0;
    const TCHAR* rest = GCmdLine;
    if (!appStricmp(*ParseToken(&rest, 0), TEXT("SERVER"))) {
        GIsClient = 0;
        GIsServer = 1;
        const FString line(rest);
        std::copy(*line, *line + line.Len() + 1, GCmdLine);
        ShowServerSplashScreen();
    }

    GIsGame = 1;
    if (GIsRequestingExit) {
        ShutDownObjects();
        return 1;
    }
    GIsDumpingMovie = ParseParam(GCmdLine, TEXT("DUMPMOVIE"));
    GIsBenchmarking = ParseParam(GCmdLine, TEXT("BENCHMARK"));
    if (GIsBenchmarking || ParseParam(GCmdLine, TEXT("NOINI"))) {
        GConfig->Detach(GEngineIni);
        GConfig->Detach(GInputIni);
        GConfig->Detach(GGameIni);
        GConfig->Detach(GEditorIni);
    }
    if (!ParseParam(GCmdLine, TEXT("ONETHREAD")) && NumHardwareThreads > 1) {
        GUseThreadedRendering = 1;
        StartRenderingThread();
    }
    return 0;
}

INT FEngineLoop::Init()
{
    TArray<FString> forced;
    PreloadAndLoadStartupPackages(forced);

    // the collector never looks at what is there now, it only needs the lists of the references
    for (FObjectIterator it(UClass::StaticClass()); it; ++it) {
        UClass* const c = static_cast<UClass*>(*it);
        c->GetDefaultObject();
        c->AssembleReferenceTokens();
    }
    for (FObjectIterator it; it; ++it)
        if (!it->IsA(ULinkerLoad::StaticClass()) || it->HasAnyFlags(RF_ClassDefaultObject))
            it->ObjectFlags |= RF_RootSet;
    GIsInitialLoad = 0;

    UClass* const engineClass = StaticLoadClass(UGameEngine::StaticClass(), nullptr, TEXT("engine-ini:Engine.Engine.GameEngine"));
    GEngine = static_cast<UEngine*>(UObject::StaticConstructObject(engineClass, UObject::GObjTransientPkg));
    if (ParseParam(GCmdLine, TEXT("nosound")) || GIsBenchmarking)
        GEngine->bUseSound = 0;
    LoadPackages(forced);
    GEngine->Init();

    OldTime = appSeconds();
    FrameCounter = 0;
    MaxFrameCounter = 0;
    GCurrentTime = appSeconds();
    LastFrameCycles = static_cast<DWORD>(appCycles());
    // the length of a benchmark, at 30 frames for each second
    const TCHAR* const secondsKey = TEXT("SECONDS=");
    if (const TCHAR* const seconds = appStrfind(GCmdLine, secondsKey)) {
        FLOAT value = 0.f;
        Parse(seconds, secondsKey, value);
        MaxFrameCounter = static_cast<INT>(value);
    }
    MaxFrameCounter *= 30;

    TCHAR file[1024];
    if (Parse(GCmdLine, TEXT("EXEC="), file, 1024))
        ExecOnFirstPlayer(Cast<UGameEngine>(GEngine), *(FString(TEXT("exec ")) + file));

    GIsRunning = 1;
    GUseLastFrameOcclusion = 1;
    return 0;
}

void FEngineLoop::Tick()
{
    CENSUS_SCOPE("game/frame", "whole frame of the game thread");
    STAGE_SCOPE("game: frame whole");
    // another thread shows the message, this one stops
    while (GIsCriticalError)
        appSleep(1000);
    GLog->FlushThreadedLogs();

    FLOAT deltaTime;
    if (!GIsBenchmarking) {
        GCurrentTime = appSeconds();
        deltaTime = static_cast<FLOAT>(GCurrentTime - OldTime);
        OldTime = GCurrentTime;
    } else {
        if (MaxFrameCounter && FrameCounter > MaxFrameCounter)
            GIsRequestingExit = 1;
        OldTime = GCurrentTime;
        GCurrentTime += BenchmarkDeltaTime;
        deltaTime = BenchmarkDeltaTime;
    }
#if defined(__vita__)
    // (the main menu does not pause the game)
    const UUIInteraction* const interface = GEngine->GameViewport ? GEngine->GameViewport->UIController : nullptr;
    // in a level only the pause's menus count: a screen left open there would keep the pad off for the whole level
    const bool inMenuMap = GWorld && appStricmp(*GWorld->GetOutermost()->GetName(), TEXT("warstart")) == 0;
    const int resting = (!GWorld ? 1 : 0) | (GWorld && GWorld->IsPaused() ? 2 : 0) | (inMenuMap && interface && interface->bProcessInput ? 4 : 0);
    // why the rear touch pad rests, when that changes
    static int told = -1;
    if (resting != told) {
        std::fprintf(stderr, "rear touch: %s%s%s%s\n", resting ? "rests," : "on", resting & 1 ? " no world" : "", resting & 2 ? " paused" : "", resting & 4 ? " a menu takes the input" : "");
        if (resting & 4 && interface->SceneClient)
            if (const auto* const client = Cast<UGameUISceneClient>(interface->SceneClient))
                for (INT i = 0; i < client->ActiveScenes.Num(); i++)
                    GLog->Logf(TEXT("rear touch:   scene %s, input mode %d"), *client->ActiveScenes(i)->GetName(), static_cast<INT>(client->ActiveScenes(i)->SceneInputMode));
        told = resting;
    }
    port::BeginTick(resting != 0);
#endif
    GEngine->Tick(deltaTime);
    FrameCounter++;
    // dev aid: EDAY_FRAME_MS=n makes every frame at least that long, for faults that only show at the console's frame rate
    static const FLOAT leastFrame = std::getenv("EDAY_FRAME_MS") ? static_cast<FLOAT>(std::atof(std::getenv("EDAY_FRAME_MS"))) * 0.001f : 0.f;
    if (leastFrame > 0.f)
        if (const FLOAT spent = static_cast<FLOAT>(appSeconds() - GCurrentTime); spent < leastFrame)
            appSleep(static_cast<DWORD>((leastFrame - spent) * 1000.f));

    const FLOAT maxTickRate = GetEngineMaxTickRate(GEngine);
    if (!GIsBenchmarking && maxTickRate > 0.f) {
        const FLOAT left = static_cast<FLOAT>(1.0 / maxTickRate - (appSeconds() - OldTime));
        appSleep(static_cast<DWORD>(std::max(0.f, left) * 1000.f));
    }

    // objects the render thread may still use live one frame longer
    FPendingCleanupObjects* const previous = PendingCleanupObjects;
    PendingCleanupObjects = GPendingCleanupObjects;
    GPendingCleanupObjects = nullptr;
    BeginFence(PendingCleanupObjectsFence);
    WaitForFence(PendingCleanupObjectsFence, 1);
    delete previous;

    // (the console adds an empty command each frame, which goes through every handler of the game)
    if (GRemoteCommand[0]) {
        const std::lock_guard<std::mutex> lock(GRemoteCommandMutex);
        FString command;
        for (const char* c = GRemoteCommand; *c; c++) {
            const TCHAR text[2] = {static_cast<BYTE>(*c), 0};
            command += text;
        }
        GEngine->DeferredCommands.AddItem(command);
        GRemoteCommand[0] = 0;
    }
    if (GEngine->GamePlayers.Num() && GEngine->GamePlayers(0)) {
        for (INT i = 0; i < GEngine->DeferredCommands.Num(); i++)
            ExecOnFirstPlayer(GEngine, *GEngine->DeferredCommands(i));
        GEngine->DeferredCommands.Empty();
    }
}

void FEngineLoop::Exit()
{
    GIsRunning = 0;
    if (GIsBenchmarking) {
        // the first frames are not counted
        constexpr INT FirstFrame = 10;
        FLOAT least = 1000.f, most = 0.f, sum = 0.f;
        for (INT i = FirstFrame; i < FrameTimes.Num(); i++) {
            sum += FrameTimes(i);
            least = std::min(least, FrameTimes(i));
            most = std::max(most, FrameTimes(i));
        }
        const FLOAT average = sum / static_cast<FLOAT>(FrameTimes.Num() - FirstFrame);
        const FString file = appGameDir() + TEXT("Logs\\benchmark.log");
        FString text;
        if (FArchive* const reader = GFileManager->CreateFileReader(*file, 0, GNull))
            appLoadFileToString(text, reader);
        text += *Printf(TEXT("min= %6.2f   avg= %6.2f   max= %6.2f%s"), 1000.f / most, 1000.f / average, 1000.f / least, TEXT("\r\n"));
        appSaveStringToFile(text, *file, GFileManager);
        FrameTimes.Empty();
    }

    UObject::FlushAsyncLoading();
    GStreamingManager->BlockTillAllRequestsFinished();
    ShutDownObjects();
    DestroyGameRBPhys();
    ShutDownFaceFX();
    StopRenderingThread();
    delete GStreamingManager;
    GStreamingManager = nullptr;
    delete GIOManager;
    GIOManager = nullptr;
}

void GuardedMain(const TCHAR* commandLine)
{
    GEngineLoop.PreInit(commandLine);
    if (appStrfind(commandLine, TEXT("movietest"))) {
        UObject::SetLanguage(*GetConsoleLanguage());
        TCHAR name[1024] = {};
        Parse(commandLine, TEXT("movietest="), name, 1024);
        GFullScreenMovie->GameThreadPlayMovie(0, name[0] ? name : TEXT("MeetGus.sfd"), 0);
        GFullScreenMovie->GameThreadWaitForMovie();
    }
    GFullScreenMovie->GameThreadInitiateStartupSequence();
    GPlayMovieCallback = PlayAttractMovie;
    GEngineLoop.Init();
    GFullScreenMovie->GameThreadStopMovie(0.f);
    while (!GIsRequestingExit) {
        if (port::QuitRequested())
            GIsRequestingExit = 1;
        GEngineLoop.Tick();
    }
    GEngineLoop.Exit();
}
