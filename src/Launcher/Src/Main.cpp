// the start of the program.
#include "Decomp.h"
#include "LaunchEngineLoop.h"
#include "UnClass.h"
#include "UnConfig.h"
#include "UnFullScreenMovie.h"
#include "UnMalloc.h"
#include "UnOutputDevices.h"
#include "UnSecureHash.h"
#include "UnSystem.h"
#include "UnThreadPool.h"

FFullScreenMovieSupport* CreateFullScreenMovie(); // 82219d28

// 82218f98
int main(int argc, char** argv)
{
    static FCallbackEvent callbacks; // 82bbd308
    GCallbackEvent = &callbacks;
    static FQueuedThreadPoolThreads threadPool; // 82bbe75c
    GThreadPool = &threadPool;
    threadPool.Create(2);
    appReadFileHashes();
    GFullScreenMovie = CreateFullScreenMovie();

    FString commandLine;
    for (int i = 0; i < argc; i++) {
        if (i)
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
