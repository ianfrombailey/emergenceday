// contacts between two flat faces, one of them the reference that gives the normal.
#pragma once

#include "PxcContact.h"
#include "PxcMath.h"

// a face as the clipper sees it. Normal and Distance are in the space of the solid.
struct PxcFace
{
    u32 VertexCount;
    const PxcVec3* Vertices;
    const u8* Indices;
    const PxcMat34* World;
    const PxcVec3* Normal;
    float Distance;
};

// adds the corners of each face that are behind the other one, then the crossings of their edges. depths are along the normal of a.
// normal is the one of a in the world. the contacts get it as it is, or turned around when flip is set.
bool PxcContactPolygonPolygon(const PxcFace& a, const PxcFace& b, const PxcVec3& normal, const PxcMat34& aToB, const PxcMat34& bToA, u32 featureA, u32 featureB,
                              bool flip, PxcContactBuffer& contacts);
// the same test, stopped at the first contact.
bool PxcPolygonsTouch(const PxcFace& a, const PxcFace& b, const PxcVec3& normal, const PxcMat34& aToB, const PxcMat34& bToA);

// the rotation that takes one direction to another.
PxcMat34 PxcRotationBetween(const PxcVec3& from, const PxcVec3& to);
// even-odd test of the xy part. false as soon as a scan line crosses the outline a third time.
bool PxcPointInPolygon(const PxcVec3* points, u32 count, float x, float y);
