// the start of the program.
#include "Bink.h"
#include "Decomp.h"
#include "LaunchEngineLoop.h"
#include "PortApp.h"
#include "SystemSettings.h"
#include "UnClass.h"
#include "UnConfig.h"
#include "UnFullScreenMovie.h"
#include "UnMalloc.h"
#include "UnOutputDevices.h"
#include "UnSceneRenderTargets.h"
#include "UnSecureHash.h"
#include "UnSystem.h"
#include "UnThreadPool.h"
#include "XeDrvXdk.h"

FFullScreenMovieSupport* CreateFullScreenMovie(); // 82219d28

// 82218f98
static int GameMain(int argc, char** argv)
{
    static FCallbackEvent callbacks; // 82bbd308
    GCallbackEvent = &callbacks;
    static FQueuedThreadPoolThreads threadPool; // 82bbe75c
    GThreadPool = &threadPool;
    threadPool.Create(2);
    InitSplashScreen();
    SystemSettings::ReadDeviceSettings = &RHIReadSettings;
    appReadFileHashes();
    RHIInit(Xdk::IsHighDefinition());
    BinkSetSoundSystem(BinkOpenXAudio, 0);
    GFullScreenMovie = CreateFullScreenMovie();

    // the first word is the name of the program, appInit leaves it out. the path of the host may have blanks in it.
    FString commandLine(TEXT("emergenceday"));
    for (int i = 1; i < argc; i++) {
        commandLine += TEXT(" ");
        for (const char* c = argv[i]; *c; c++) {
            const TCHAR text[2] = {static_cast<BYTE>(*c), 0};
            commandLine += text;
        }
    }
    GIsStarted = 1;
    GIsGuarded = 0;
    GuardedMain(*commandLine);
    GIsGuarded = 0;

    if (GConfig) {
        GConfig->Exit();
        delete GConfig;
        GConfig = nullptr;
    }
    FName::StaticExit();
    GLog->TearDown();
    GLog = nullptr;
    GIsStarted = 0;
    return 0;
}

// the host serves its window on this thread and runs the game on another
int main(int argc, char** argv) { return port::RunApp(GameMain, argc, argv); }
