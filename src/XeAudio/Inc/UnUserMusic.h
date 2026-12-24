// the music of the player stops while the game plays music or a movie.
#pragma once

#include "UnObjBase.h"

struct FUserMusicControl {
    INT NumGameTracks = 0;         // 0x00
    UBOOL bIsMoviePlaying = 0;     // 0x04
    UBOOL bIsUserMusicAllowed = 1; // 0x08

    void Update(); // 824a1e60
};
extern FUserMusicControl GUserMusicControl; // 82bbecf8
