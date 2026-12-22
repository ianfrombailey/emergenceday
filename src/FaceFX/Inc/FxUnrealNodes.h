// the face graph nodes unreal adds to FaceFX: material parameters and morph targets of a mesh.
#pragma once

#include "FxFaceGraph.h"

namespace OC3Ent {
namespace Face {

// the base of unreal's nodes (0x5c bytes)
class FUnrealFaceFXNode : public FxGenericTargetNode {
    // 828f7fe8, 828f8028, 828f7f08 (version 0 under FxGenericTargetNode, size 0x5c), 828f7ed0, Serialize 828f8068,
    // Clone 828f7e18. 82bd26a4
    FX_DECLARE_NODE(FUnrealFaceFXNode)
    // 828f7dc0
    FUnrealFaceFXNode() : TargetChanged(false) {}
    // 828f7e08 (deleting 828f7f88)
    ~FUnrealFaceFXNode() override {}
    // 0x20 828f7e98: the target is looked for again
    void ReplaceUserProperty(const FxFaceGraphNodeUserProperty& property) override
    {
        FxGenericTargetNode::ReplaceUserProperty(property);
        TargetChanged = true;
    }
    // 0x28 828f7e88 and 0x2c 828f7e90
    bool ShouldRelink() const override { return TargetChanged; }
    void SetShouldRelink(bool relink) override { TargetChanged = relink; }

    bool TargetChanged; // 0x58: takes the place of the base's Relink
};

// a material parameter by its slot and name (0x5c bytes)
class FUnrealFaceFXMaterialParameterNode : public FUnrealFaceFXNode {
    // 828e8688, 828e86c8, 828e8608 (version 0 under FUnrealFaceFXNode, size 0x5c), 828e85d0, Serialize 828e8708,
    // Clone 828e8560. 82bd2560
    FX_DECLARE_NODE(FUnrealFaceFXMaterialParameterNode)
    // 828e8448: a "Material Slot Id" of 0 and a "Parameter Name" of "Param"
    FUnrealFaceFXMaterialParameterNode();
    // (deleting 828e8310)
    ~FUnrealFaceFXMaterialParameterNode() override {}
    // 0x14 828e8308 (a jump, shared with the next): the base's
};

// a morph target by name (0x5c bytes)
class FUnrealFaceFXMorphNode : public FUnrealFaceFXNode {
    // 828e89b8, 828e89f8, 828e8938 (version 0 under FUnrealFaceFXNode, size 0x5c), 828e8900, Serialize 828e8a38,
    // Clone 828e8890. 82bd2564
    FX_DECLARE_NODE(FUnrealFaceFXMorphNode)
    // 828e87c8: a "Target Name" of "Target"
    FUnrealFaceFXMorphNode();
    // (deleting 828e8768)
    ~FUnrealFaceFXMorphNode() override {}
};

} // namespace Face
} // namespace OC3Ent
