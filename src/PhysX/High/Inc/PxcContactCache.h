// scratch memory of a thread for the contact tests against meshes.
#pragma once

#include "OpcodeVolume.h"
#include "PxcFoundation.h"

#include <vector>

class PxcContactCache
{
public:
    PxcContactCache();                                         // 82a75c68
    PxcContactCache(const PxcContactCache&) = delete;
    PxcContactCache& operator=(const PxcContactCache&) = delete;

    // room for one stamp a vertex.
    void ReserveStamps(u32 count);
    // a stamp no vertex has yet.
    u32 NextStamp();

    IceContainer Touched;                   // 0, the result of every collider here
    Opcode::SphereCollider Sphere;          // 10
    Opcode::SphereCache SphereQuery;        // 68
    Opcode::CapsuleCollider Capsule;        // 84
    Opcode::CapsuleCache CapsuleQuery;      // 148
    Opcode::PlanesCollider Planes;          // 170
    Opcode::VolumeCache PlanesQuery;        // 1c8
    Opcode::BoxCollider Box;                // 1d0
    Opcode::BoxCache BoxQuery;              // 3d0
    std::vector<u32> Stamps;                // 418
    u32 Stamp = 0;                          // 420
    std::vector<PxcVec3> EdgesA;            // 424, edge directions of two solids
    std::vector<PxcVec3> EdgesB;            // 430
};
