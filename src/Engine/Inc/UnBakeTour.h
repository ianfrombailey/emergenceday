// port (vita): a level's baked data (what the path nodes see: things and triangles) made ahead for the whole level, without
// playing it. EDAY_TOUR=1 and a chapter's address: the game stands still, takes the level through its checkpoints'
// states, moves the streaming point from node to node and hands the renderer batches of nodes to take pictures from
// (WarBakeTour.cpp). the files it leaves go into the package (tools/ship_bake.py) and are read from there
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

// By: the node whose pictures stand for this one, itself or one close by
struct FTourNode {
    FVector Place, By;
};
bool BakeTourOn();
// the game thread hands a batch over, asks whether it is done, and has both files written
void SetTourBatch(const std::vector<FTourNode>& batch, DWORD mapId);
bool IsTourBatchDone();
void SaveTourFiles();
bool AreTourFilesSaved();

// the seen triangles' part of it, for the rendering thread (UnSceneSeenTriangles.cpp)
void SeenTrianglesTour(const std::vector<FTourNode>& batch, DWORD mapId);
bool SeenTrianglesTourDone();
void SeenTrianglesSave();
bool SeenTrianglesSaved();

// a baked file of the package, whole. empty when the package has none for the map
std::vector<BYTE> ReadShippedBake(const char* kind, DWORD mapId);
// the map's number in the files' names: the persistent level that is loaded, or the address' map without one
DWORD GetBakedMapId();
// what the streaming volumes ask for at a place, as one number
DWORD GetStreamingVolumeSum(const FVector& place);
#endif
