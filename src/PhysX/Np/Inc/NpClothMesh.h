// the api object of the cooked data of cloths.
#pragma once

#include "ClothMeshBuilder.h"
#include "NxCloth.h"

#include <atomic>
#include <memory>

class NpClothMesh final : public NxClothMesh
{
public:
    explicit NpClothMesh(ClothMeshBuilder* core) : Core(core) {}
    ~NpClothMesh();

    bool saveToDesc(NxClothMeshDesc& desc) const override;
    bool load(NxStream& stream) override;
    u32 getReferenceCount() const override { return References; }           // 828ee800

    ClothMeshBuilder* GetCore() const { return Core.get(); }

    std::unique_ptr<ClothMeshBuilder> Core;             // 10
    u32 References = 0;                                 // 14: the cloths made from it
};
