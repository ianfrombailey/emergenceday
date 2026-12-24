// plays movies over the whole screen while the game loads. its thread is told what to do by the game thread.
#pragma once

#include "UnTickable.h"

class FFullScreenMovieSupport : public FTickableOnRenderThread {
public:
    virtual void GameThreadPlayMovie(DWORD mode, const TCHAR* fileName, INT startFrame) = 0; // 0x14
    virtual void GameThreadStopMovie(FLOAT delay) = 0;                                       // 0x18
    virtual void GameThreadWaitForMovie() = 0;                                               // 0x1c
    virtual UBOOL GameThreadIsMovieFinished(const TCHAR* fileName) = 0;                      // 0x20
    virtual UBOOL GameThreadIsMoviePlaying(const TCHAR* fileName) = 0;                       // 0x24
    virtual FString GameThreadGetLastMovieName() = 0;                                        // 0x28
    virtual void GameThreadInitiateStartupSequence() = 0;                                    // 0x2c
    virtual INT GameThreadGetCurrentFrame() = 0;                                             // 0x30
};

constexpr DWORD MF_LoopedLoading = 0x81; // starts again at its end, stopped by the game

extern void (*GPlayMovieCallback)(const FString& name); // 82bfa53c
extern FFullScreenMovieSupport* GFullScreenMovie; // 82bd3754
