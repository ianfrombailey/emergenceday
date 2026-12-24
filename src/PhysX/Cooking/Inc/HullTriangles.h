// small functions on the triangles of a hull, for the steps of its cooking.
#pragma once

#include "CookedHull.h"

struct HullPlane
{
    NxVec3 Normal;
    NxReal Distance;
};

HullPlane TrianglePlane(const NxVec3& a, const NxVec3& b, const NxVec3& c);                 // 829358b0
HullPlane PolygonPlane(const u8* corners, u32 count, const NxVec3* vertices);               // 829373a8
// the mean of the triangle centers by area.
NxVec3 HullCenter(const std::vector<HullTriangle>& triangles, const std::vector<NxVec3>& vertices);  // 8293b410
// false when there were equal ones. repair takes them out, which also sorts the triangles.
bool CheckEqualTriangles(std::vector<HullTriangle>& triangles, bool repair);                // 82925568
// false when a triangle looks at the center of the points. repair turns it.
bool CheckOrientation(const std::vector<NxVec3>& vertices, std::vector<HullTriangle>& triangles, bool repair);  // 829256d0
// takes flat triangles out by joining the ends of their shortest edge.
bool RemoveSlivers(std::vector<HullTriangle>& triangles, const std::vector<NxVec3>& vertices, bool repair);     // 829258b0
// joins equal points and takes degenerate triangles out. remap gets the old number of each triangle that stays.
bool CleanMesh(std::vector<NxVec3>& vertices, std::vector<HullTriangle>& triangles, std::vector<u32>* remap = nullptr);    // 829268d8

struct FlatParts
{
    u32 Count = 0;
    std::vector<u32> Contours;      // a count and its corners, for each part
    std::vector<u32> Triangles;     // a count and its triangles, for each part
};
// 82926330: splits a closed mesh at its active edges.
bool SplitFlatParts(const std::vector<HullTriangle>& triangles, const std::vector<NxVec3>& vertices, FlatParts& parts);
