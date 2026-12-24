// port (vita): a view's visibility worked out on the cpu in place of the two memory exporting shaders. the level's records lie in
// leaves of sixteen, the leaves in groups of eight; the backend keeps the occluders' picture and has a second thread to share with.
#pragma once

#include <cstdint>
#include <vector>

namespace port::gfx {

// the extent of the records below it. First to End are leaves for a group
struct ViewBox {
    float Low[3], High[3];
    float Radius, Scale; // the largest (the scale's size)
    uint32_t First, End;
    uint32_t Shown;      // not 0: some of them are never hidden by the occluders
};

struct ViewLeaf {
    float Centre[3][16], Extents[3][16], Radius[16], Scale[16];
    uint32_t Index[16]; // each one's record
    uint8_t Kind[16];
    uint16_t Live;      // a bit for each that still holds (the others are loose, or past the end)
    uint16_t Shown;     // never hidden by the occluders
};

struct ViewTree {
    const ViewBox *Groups, *Leaves;
    const ViewLeaf* Contents; // a leaf's box and its contents have one index
    uint32_t GroupCount;
    uint32_t Serial;          // another one whenever a leaf's contents are others, in any tree
};

// what the two shaders are given
struct ViewQuery {
    float ViewProjection[4][4];
    float Planes[12][4];
    float Settings[7][4]; // by kind: drawn at all, least size, size below which it fades, nearness
    float Projection[4][4]; // transposed
    float Eye[4];
    uint32_t PlaneCount;
    uint32_t Occluders;
};

// records of 12 floats that no box covers. Index (null: all in order) holds those to test, the ones not below Limit left out
struct ViewRun {
    const float* Records = nullptr;
    const uint32_t* Index = nullptr;
    uint32_t Count = 0, Limit = 0;
};

// a list's seen records in order, and each one's result bits (2 and below: seen; 4: near or seen close by; 8: near; 16: small; 0xe0)
struct ViewSeen {
    struct Range {
        int32_t Start = 0, Count = 0;
    };
    std::vector<uint32_t> Index;
    std::vector<uint8_t> Results;
    Range Ranges[5];
    // what the leaves gave, good as long as the query, the tree and the occluders' picture are the same
    std::vector<uint32_t> Leaves;
    ViewQuery Query = {};
    uint32_t TreeSerial = 0, Picture = 0;
};

#ifdef __vita__
// an occluder's draw as it was noted for a view's test, to be noted again without drawing
struct KeptOccluder {
    const void* Part;
    uint32_t Epoch, Serial, Cull;
    uint64_t Vertices, Indices; // the buffers it was read from, and their changes then
    uint32_t VerticesAt, IndicesAt;
};

namespace gpu {
// how many occluders are noted for the next view's test, and one of them; false when it cannot be noted again
uint32_t OccludersNoted();
bool KeepOccluder(uint32_t index, KeptOccluder* kept);
// noted again, its buffers unchanged: rows are the constants of registers 4 to 7 (scale, then the place), view the view projection.
// false when it is not known any more
bool NoteOccluder(const KeptOccluder& kept, const float (*rows)[4], const float* view);
// the tree's records belong to the first list, as runs[0] does. the occluders are the draws noted since the last call, which it lets go of
void TestView(const ViewQuery& query, const ViewTree& tree, const ViewRun (&runs)[5], ViewSeen* seen);
}
#endif

}
