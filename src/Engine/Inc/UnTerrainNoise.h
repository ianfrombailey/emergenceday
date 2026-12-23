// the noise that breaks up the limits of terrain layers.
#pragma once

#include "UnMath.h"

// a limit that wanders by up to twice Amount
struct FTerrainNoiseLimit {
    FLOAT Base;
    FLOAT Scale;  // vertices for one step of the first octave
    FLOAT Amount;

    UBOOL TestGreater(INT x, INT y, FLOAT value) const; // 824b9b10
};

FLOAT PerlinNoise2D(FLOAT x, FLOAT y); // 824b9998
