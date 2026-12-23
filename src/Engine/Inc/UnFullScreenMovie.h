// plays movies over the whole screen while the game loads. its thread is told what to do by the game thread.
#pragma once

#include "UnTemplate.h"

class FFullScreenMovieSupport {
public:
    virtual ~FFullScreenMovieSupport() = default;
    virtual void Tick(FLOAT deltaTime) = 0;
    virtual UBOOL IsTickable() = 0;
    virtual void GameThreadPlayMovie(DWORD mode, const TCHAR* fileName, INT startFrame) = 0; // 0x14
    virtual void GameThreadStopMovie(FLOAT delay) = 0;                                       // 0x18
    virtual void GameThreadWaitForMovie() = 0;                                               // 0x1c
    virtual UBOOL GameThreadIsMovieFinished(const TCHAR* fileName) = 0;                      // 0x20
    virtual UBOOL GameThreadIsMoviePlaying(const TCHAR* fileName) = 0;                       // 0x24
    virtual FString GameThreadGetLastMovieName() = 0;                                        // 0x28
};

constexpr DWORD MF_LoopedLoading = 0x81; // starts again at its end, stopped by the game

extern FFullScreenMovieSupport* GFullScreenMovie; // 82bd3754
