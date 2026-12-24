// the cloths of a scene. numbers are console offsets.
#pragma once

#include "ClothHash.h"
#include "NxDebugRenderable.h"

#include <vector>

class Cloth;
class ClothCore;
class Scene;
class ShapeSim;
struct ClothSegment;
struct NxClothDesc;

class ClothManager
{
public:
    explicit ClothManager(Scene* scene);                // 829b5850
    ClothManager(const ClothManager&) = delete;
    ClothManager& operator=(const ClothManager&) = delete;
    ~ClothManager();                                    // 829b5648, 829b5918
    ClothCore* CreateCloth(const NxClothDesc& desc);    // 829b5b58
    void ReleaseCloth(ClothCore* cloth);                // 829b5980
    bool IsEmpty() const { return Cloths.empty(); }
    void OnShapeDeleted(ShapeSim* shape);               // 829b55d8
    void Step(NxReal timeStep);                         // 829b5198
    void FetchResults();                                // 829b5588
    void Visualize(NxDebugRenderable& renderable);      // 829b5520

    // a vertex of the cloth with a handle.
    ClothSegment GetPath(u32 cloth, u32 vertex) const;                      // 829b5480
    NxVec3 GetPredicted(u32 cloth, u32 vertex) const;                       // 829b54a8
    void Push(u32 cloth, u32 vertex, const NxVec3& predicted);              // 829b54d0
    NxReal GetInverseMass(u32 cloth, u32 vertex) const;                     // 829b54f8

    Scene* OwnerScene;                                  // 04
    std::vector<u32> Places;                            // 08: in the list below, for each handle
    std::vector<Cloth*> Cloths;                         // 1c
    ClothHash Hash;                                     // 30
    std::vector<u32> FreeHandles;                       // 213e8

private:
    Cloth& Get(u32 handle) const { return *Cloths[Places[handle]]; }
};
