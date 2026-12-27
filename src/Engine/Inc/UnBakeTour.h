// port (vita): a level's baked data: which static things and which of their triangles the places a player can stand at show.
// it is made ahead in two steps. the tour (EDAY_TOUR=1 and a chapter's address, WarBakeTour.cpp) holds the game, takes the
// level through its checkpoints' states and streaming, and writes the static world around each path node to the card
// (UnLevelBakeExport.cpp). tools/level_bake then draws the pictures from the nodes on the desktop and writes a bake-<map>.bin
// for the package, which the game reads (UnLevelBake.cpp)
#pragma once

#if defined(__vita__)
#include <cmath>
#include <vector>

// a node's name in the baked files: its place in steps of 16 units
inline QWORD NodeKey(const FVector& place)
{
    const auto part = [](FLOAT value) { return static_cast<QWORD>(static_cast<INT>(std::floor(value / 16.f)) & 0x1fffff); };
    return part(place.X) | part(place.Y) << 21 | part(place.Z) << 42;
}
// whether a node's pictures do for another as well: one near it and at about its height
inline bool StandsFor(const FVector& done, const FVector& node)
{
    const FLOAT x = done.X - node.X, y = done.Y - node.Y;
    return std::fabs(done.Z - node.Z) < 70.f && x * x + y * y < 130.f * 130.f;
}

// a static thing is named by its box, in whole units: the last bits of a box are not the same on every machine
inline QWORD MixBox(const FBoxSphereBounds& bounds)
{
    QWORD hash = 0xcbf29ce484222325ull;
    for (const FLOAT value : {bounds.Origin.X, bounds.Origin.Y, bounds.Origin.Z, bounds.BoxExtent.X, bounds.BoxExtent.Y, bounds.BoxExtent.Z})
        hash = (hash ^ static_cast<DWORD>(static_cast<INT>(std::floor(value + 0.5f)))) * 0x100000001b3ull;
    return hash;
}
inline DWORD ThingKey(const FBoxSphereBounds& bounds)
{
    const QWORD hash = MixBox(bounds) * 0x9e3779b97f4a7c15ull;
    return static_cast<DWORD>(hash >> 32) | 1;
}
// a part of a placed mesh: its box and its triangles' place in the mesh's index list
inline QWORD CopyKey(const FBoxSphereBounds& bounds, DWORD firstIndex, DWORD triangles)
{
    return ((MixBox(bounds) ^ firstIndex) * 0x100000001b3ull ^ triangles) * 0x100000001b3ull;
}
inline DWORD SumOfIndices(const WORD* indices, DWORD count)
{
    DWORD sum = 2166136261u;
    for (DWORD i = 0; i < count; i++)
        sum = (sum ^ indices[i]) * 16777619u;
    return sum;
}
// a mesh that stands still in the world and is drawn from an index list: the only kind that has a record
bool IsBakedKind(const struct FStaticMesh* mesh);

// By: the node whose pictures stand for this one, itself or one close by
struct FTourNode {
    FVector Place, By;
};
bool BakeTourOn();
// a tour that draws nothing (EDAY_TOUR_DRAWS=1: it does): what only a draw reads need not be in memory
bool IsTourUndrawn();
// the game thread hands a batch over, asks whether it is written, and has the file brought to the card
void SetTourBatch(const std::vector<FTourNode>& batch, DWORD mapId);
bool IsTourBatchDone();
void SaveTourFiles();
bool AreTourFilesSaved();
// the rendering thread's side of it, once a frame
void BakeTourStep(const class FScene& scene, const class FViewInfo& view);

// the map's number in the files' names: the persistent level that is loaded, or the address' map without one
DWORD GetBakedMapId();
// what the streaming volumes ask for at a place, as one number
DWORD GetStreamingVolumeSum(const FVector& place);

// bake-<map>.bin, all of it little endian and each part at a multiple of 8. nodes, things and copies are sorted by key. the first
// Resident bytes stay in memory, up to the seen things. after them comes a page for each cell, read when the camera gets there
constexpr DWORD LevelBakeMagic = 0x3142564c, LevelBakeVersion = 3; // "LVB1"
struct FLevelBakeHead {
    DWORD Magic, Version, Nodes, Done, Sets, SetBytes, Things, Copies, Cells, SeenBytes, Resident, LargestPage;
};
// a path node, and the number of the node whose pictures stand for it
struct FLevelBakeNode {
    QWORD Key;
    DWORD Done, Unused;
};
// the things a finished node saw, by number, each as its step from the last in sevens of bits, and the cell it lies in
struct FLevelBakeDone {
    DWORD At, Bytes, Cell, Unused;
};
// Set: the finished nodes that were done with it in the world, a bit each
struct FLevelBakeThing {
    DWORD Key, Set;
};
struct FLevelBakeCopy {
    QWORD Key;
    DWORD Triangles, Set, IndexSum, Unused;
};
// nodes close to each other, with those around them: Set. its page: a bit a copy for those of which it sees nothing, at the next
// multiple of 8 its parts, sorted by copy, then their bits
struct FLevelBakeCell {
    DWORD Page, Bytes, Parts, Set;
};
// what a cell's nodes see of a copy that they do not see all of: a bit for each triangle that stays, at At in the page. parts with
// the same Same have the same bits, in any cell
struct FLevelBakePart {
    DWORD Copy, Kept, At, Same;
};
#endif
