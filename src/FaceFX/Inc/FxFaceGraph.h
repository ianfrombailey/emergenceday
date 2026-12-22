// FaceFX's face graph: the nodes animation curves drive.
#pragma once

#include "FxFaceGraphNode.h"

namespace OC3Ent {
namespace Face {

// a graph's nodes of one class (0x10 bytes)
struct FxFaceGraphNodeTypeList {
    // (828ed760 is the destructor)
    explicit FxFaceGraphNodeTypeList(const FxClass* type) : Type(type) {}
    // 828ed458
    bool Contains(const FxFaceGraphNode* node) const { return Nodes.Find(node) != 0xffffffff; }
    // 828ed7a8: false when it is of another class or listed already
    bool Add(FxFaceGraphNode* node);
    // 828ed808: emptied, with room for count nodes
    void Reset(u32 count);

    const FxClass* Type;              // 0x00: null until a class takes the list
    FxArray<FxFaceGraphNode*> Nodes;  // 0x04
};

// the nodes of a face (0x20 bytes)
class FxFaceGraph : public FxObject {
    // 828ee390, 828ee3d0, 828ee298 (version 1 under FxObject, size 0x20), 828ee260. 82bd2578
    FX_DECLARE_CLASS(FxFaceGraph)
public:
    // 828ee098
    FxFaceGraph() : CurrentTimeType(0xffffffff) {}
    // 828ee318 (deleting 828ee410)
    ~FxFaceGraph() override { Clear(); }
    // 0x0c 828ee460: the nodes, then (version 1) how many of each type there are
    void Serialize(FxArchive& archive) override;

    // 828ee0f8: the nodes deleted
    void Clear();
    // 828ed4a8 and 828ed5f8: a node by name, and where the list holds it
    FxFaceGraphNode* FindNode(const FxName& name, FxFaceGraphNode*** place = nullptr) const;
    // 828ed548: the list of a class, -1 for none
    u32 FindNodeType(const FxClass* type) const;
    // 828ed600: how many nodes of a class there are, all of them for the node base
    u32 GetNumNodes(const FxClass* type) const;
    // inlined: the first node of a class and the place after the last one (all nodes for the node base)
    FxFaceGraphNode* const* Begin(const FxClass* type) const;
    FxFaceGraphNode* const* End(const FxClass* type) const;
    // 828ed868: the links' input nodes found by name, each one's outputs listed
    void LinkNodes(bool clearOutputs);
    // 828ee1a0: the nodes listed by class
    void ListNodesByType(bool clearTypes);

    FxArray<FxFaceGraphNode*> Nodes;             // 0x04
    FxArray<FxFaceGraphNodeTypeList> NodeTypes;  // 0x10
    u32 CurrentTimeType;                         // 0x1c: the list of the current time nodes

private:
    // 828edf88: a list for a node's class: a new one, or one read from an archive that has no class yet
    void AddNodeType(const FxFaceGraphNode* node);
};

} // namespace Face
} // namespace OC3Ent
