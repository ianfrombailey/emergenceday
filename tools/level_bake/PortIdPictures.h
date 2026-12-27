// port (vita): the level compiler's id pictures. from an eye point the static world is drawn into the six faces of a
// cube, each triangle as its own number with a depth test, and every number left on a face is a triangle that can be
// seen from there. drawn on the cpu: the same answer in an emulator and on a console, no target, nothing read back.
#pragma once

#include <cstdint>
#include <vector>

namespace port {

class IdPictures {
public:
    // size: the texels along a face's side (a face spans 90 degrees)
    explicit IdPictures(uint32_t size);
    // the six faces emptied for a new eye point. nearer than near nothing is drawn
    void Begin(const float eye[3], float near);
    // triangles in world space: three floats a vertex every stride bytes, three indices a triangle. triangle k is
    // drawn as the number firstId + k. only what hides things is drawn (no blended or alpha tested surfaces, nothing
    // a script can move). a triangle that holds no texel's centre, and one that lies on the surface a texel already
    // shows, is judged at once against the picture as it stands and marked in seen when nothing drawn so far hides
    // it (draw from the nearest on: what comes later can only have hidden it, never shown it). returns whether any
    // was marked so. drops says which side is never drawn, as the game culls: 1 or -1 by the winding, 0 for a surface with two
    // sides. a triangle turned away from the eye point hides nothing and is not seen
    bool Draw(const float* positions, uint32_t stride, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, int drops, uint32_t firstId, uint8_t* seen, uint32_t count);
    // seen[id] set for every number on the faces. returns the texels drawn on
    uint32_t Mark(uint8_t* seen, uint32_t count) const;
    // triangles that hide nothing (blended or alpha tested surfaces, things a script can move), after every Draw of
    // the eye point: seen[id] set for each that a texel's centre shows in front of the picture, or whose middle does
    // returns whether any of them shows from this eye point (one already seen from another is only looked at until one does)
    bool Test(const float* positions, uint32_t stride, uint32_t vertexCount, const uint32_t* indices, uint32_t indexCount, int drops, uint32_t firstId, uint8_t* seen, uint32_t count) const;
    // triangles the texels are too coarse for (under two texels, or a sliver), after every Draw of the eye point: seen[id] set
    // for each that lies before the farthest thing the texels around it show. returns how many were set that were not
    uint32_t TestSmall(const float* positions, const uint32_t* indices, uint32_t indexCount, int drops, uint32_t firstId, uint8_t* seen, uint32_t count) const;
    // how far it is from the eye point to the first thing drawn in a direction, 1e30 when nothing is there
    float Distance(const float direction[3]) const;
    // the farthest depth of each block of eight by eight texels worked out from the faces as they stand, for Hidden
    void Coarsen();
    // whether a box (its low and high corner in world space) lies behind what the faces showed at the last Coarsen.
    // never true for a box the eye is in or one that crosses the near distance of a face it is on
    // around: texels to each side of the box that count as its own
    bool Hidden(const float low[3], const float high[3], float around = 0.f) const;
    // the number on each texel (one up, 0 for none) and its depth, six faces one after the other
    const std::vector<uint32_t>& Ids() const { return Id; }
    const std::vector<float>& Depths() const { return Depth; }
    uint32_t Size() const { return Side; }
    // how much was done since the object was made: triangles given, pieces of them filled on a face, pieces passed
    // over behind their blocks, rows walked, texels looked at
    struct Work {
        uint64_t Triangles = 0, Pieces = 0, Behind = 0, Rows = 0, Texels = 0;
    };
    const Work& Done() const { return Worked; }

private:
    bool Triangle(uint32_t face, const float (*corners)[3], uint32_t id);
    bool Fill(uint32_t face, const float (*screen)[3], uint32_t id);
    bool Shown(uint32_t face, const float (*corners)[3]) const;
    bool ShownPiece(uint32_t face, const float (*screen)[3]) const;
    bool ShownAround(const float from[3]) const;

    uint32_t Side;
    float Eye[3] = {}, Near = 1.f;
    // six faces one after the other: the number on each texel (0 for none: numbers are kept one up) and its depth as
    // one over the distance along the face's axis (larger is nearer)
    std::vector<uint32_t> Id;
    std::vector<float> Depth;
    // the smallest depth (the farthest surface, 0 where a texel is empty) of each block of eight by eight texels: never
    // nearer than the truth (worked out again for a block after some writes into it, and for all by Coarsen)
    std::vector<float> Far;
    std::vector<uint8_t> Written;
    Work Worked;
    void Wrote(uint32_t face, uint32_t x, uint32_t y);
};

}
