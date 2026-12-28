// port: the cg texts of several pairs of shaders that draw the same triangles, made one pair that gives the sum of their colours.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "VitaShaderNames.h"

namespace shaderjoin {

// one pair as the translator wrote it (XenosCg), and what it is drawn with now
struct Half {
    std::string Vertex, Pixel;
    // the console's register of each c[n]
    std::vector<uint16_t> VertexMap, PixelMap;
    // the registers' contents, by the console's numbers
    const float (*VertexValues)[4] = nullptr;
    const float (*PixelValues)[4] = nullptr;
    // what the registers stand for: two pairs share one by its name, so the text is the same whatever they hold
    const Names* VertexNames = nullptr;
    const Names* PixelNames = nullptr;
    // the slot each sampler takes in the joined shader
    uint8_t Slots[16];
};
// a register of one of the pairs
struct From {
    uint8_t Half;
    uint16_t Register;
};
// two registers of one name that the joined shaders take for one: they are only right while the two hold the same
struct Same {
    From A, B;
    bool Pixel;
};
struct Joined {
    std::string Vertex, Pixel;
    // what each c[n] of the joined shaders is
    std::vector<From> VertexConstants, PixelConstants;
    std::vector<Same> Sames;
    int Numbers = 0; // interpolated numbers in use, of the gpu's forty
    int Straight = 0; // texture coordinates that come ready from the vertices
    std::string Why; // the refusal's reason
};
bool Join(const std::vector<Half>& halves, Joined* out);

}
