// makes a convex mesh from the user's points and writes it in the format the sdk loads.
#pragma once

#include "CookedHull.h"
#include "NxInertia.h"
#include "NxMeshDescs.h"
#include "NxStream.h"
#include "OpcodeModel.h"

#include <memory>

bool IsValid(const NxConvexMeshDesc& desc);

// the console offsets are those of the simulation's mesh, which this one inherits there.
class ConvexMeshBuilder
{
public:
    ConvexMeshBuilder() = default;
    ConvexMeshBuilder(const ConvexMeshBuilder&) = delete;
    ConvexMeshBuilder& operator=(const ConvexMeshBuilder&) = delete;

    bool LoadFromDesc(const NxConvexMeshDesc& desc);                    // 828fe0d0
    bool Save(NxStream& stream, bool uncompressedNormals);              // 828fe748

private:
    bool ComputeHull(const NxConvexMeshDesc& desc);                     // 828fda78
    bool LoadHull(const NxConvexMeshDesc& desc);                        // 828fdb98
    void BuildModel();                                                  // 828fd8f8
    void ComputeBounds();                                               // 828fde10
    bool CheckLimits();                                                 // 828fdee8
    const NxInertiaTensor* ComputeMass();                               // 828fe3b0

    std::unique_ptr<Opcode::HybridModel> Model;                         // 08
    Opcode::MeshInterface Mesh;                                         // 30
    NxBounds3 Bounds;                                                   // 4c
    NxSphere Sphere;                                                    // 64
    NxReal GeomEpsilon = 0.0f;                                          // 74
    std::unique_ptr<CookedHull> Hull;                                   // 78
    std::unique_ptr<CookedHull::SupportMap> SupportMap;                 // 7c
    NxInertiaTensor Mass{-1.0f, {}, {}};                                // 80
};
