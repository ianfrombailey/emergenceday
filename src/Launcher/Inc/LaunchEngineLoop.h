// starting, running and ending the game.
#pragma once

#include "UnRenderResource.h"

class FEngineLoop {
public:
    INT PreInit(const TCHAR* commandLine); // 82216d38, above 0 when the game is to end at once
    INT Init();                            // 82217388
    void Tick();                           // 822180f8
    void Exit();                           // 82217978

private:
    TArray<FLOAT> FrameTimes;            // 0x00, in milliseconds, for a benchmark
    DOUBLE OldTime = 0.0;                // 0x0c
    INT FrameCounter = 0;                // 0x14
    INT MaxFrameCounter = 0;             // 0x18, a benchmark ends after it. 0 for no end
    DWORD LastFrameCycles = 0;           // 0x1c
    INT PendingCleanupObjectsFence = 0;  // 0x20
    FPendingCleanupObjects* PendingCleanupObjects = nullptr; // 0x24
};
extern FEngineLoop GEngineLoop; // 82bfb3d0

void InitSplashScreen();       // 8249aed8
void ShowServerSplashScreen(); // 8249b038

// 82218e10: from the command line to the end of the game
void GuardedMain(const TCHAR* commandLine);
