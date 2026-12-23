// how the contact code sees a box or a convex mesh: corners, faces and edges. numbers are console slots.
#pragma once

#include "NxMath.h"

struct HullPolygon
{
    u32 cornerCount = 0;                                // 00
    const u8* corners = nullptr;                        // 04
    const u8* edges = nullptr;                          // 08
    NxPlane plane;                                      // 0c
    // the hull along the normal.
    NxReal minimum = 0.0f;                              // 1c
    NxReal maximum = 0.0f;                              // 20
};

// 82059f90
class ConvexHull
{
public:
    virtual const NxVec3& GetCenter() const = 0;                        // 00
    virtual u32 GetCornerCount() const = 0;                             // 04
    virtual const NxVec3* GetCorners() const = 0;                       // 08
    virtual u32 GetPolygonCount() const = 0;                            // 0c
    virtual const HullPolygon& GetPolygon(u32 index) const = 0;         // 10
    virtual u32 GetEdgeCount() const = 0;                               // 14
    // the face that looks most along the direction. it is in the frame of the hull, or goes there through the inverse of toWorld.
    virtual u32 SelectPolygon(const NxVec3& direction, const NxMat33* toWorld) const = 0;               // 18
    // looks at the edges too: one that fits better gives the better of its two faces.
    virtual u32 SelectPolygonOrEdge(const NxVec3& direction, const NxMat33* toWorld, u32* isEdge) const = 0;    // 1c

protected:
    ~ConvexHull() = default;
};
