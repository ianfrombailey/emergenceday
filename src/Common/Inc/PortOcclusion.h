// what is behind walls, found on the cpu before anything is drawn: large meshes are drawn into a small depth picture, and boxes
// are held against it. the vita's gpu cannot count pixels for the game's own occlusion queries.
#pragma once

#include <cstdint>

namespace port::occlusion {

struct Occluder {
    const uint8_t* Vertices; // three floats at the start of each
    uint32_t Stride, First, Last; // the vertices the triangles use
    const void* Indices;
    bool Wide; // 32 bit indices
    uint32_t Triangles;
    const float* World; // 4x4, a point is a row in front of it
    int Drops; // 1: what turns clockwise on the screen is not seen, -1: the other way, 0: both are
    uint32_t Base = 0; // the vertex the indices count from
};

// EDAY_NO_CPU_OCCLUSION=1: nothing is hidden
bool On();
void Begin(const float* viewProjection);
// false when the picture has no room for it
bool Add(const Occluder& occluder);
// draws the picture. false when it is empty
bool Make();
// whether all eight points lie behind the picture, and so everything between them
bool Hidden(const float (&points)[8][3]);

}
