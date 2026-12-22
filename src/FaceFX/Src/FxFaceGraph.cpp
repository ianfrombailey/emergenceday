#include "FxFaceGraph.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxFaceGraph, 1, FxObject)

// 828edc08 is the array of these
static FxArchive& operator<<(FxArchive& archive, FxFaceGraphNode*& node)
{
    FxObject* object = node;
    SerializeObjectPointer(archive, object);
    node = static_cast<FxFaceGraphNode*>(object);
    return archive;
}

bool FxFaceGraphNodeTypeList::Add(FxFaceGraphNode* node)
{
    if (!node->IsExactKindOf(Type) || Contains(node))
        return false;
    Nodes.PushBack(node);
    return true;
}

void FxFaceGraphNodeTypeList::Reset(u32 count)
{
    Nodes.Clear();
    Nodes.Reserve(count);
}

void FxFaceGraph::Clear()
{
    for (u32 i = 0; i < Nodes.Size; i++)
        delete Nodes[i];
    Nodes.Clear();
    NodeTypes.Clear(); // 828ee048
}

FxFaceGraphNode* FxFaceGraph::FindNode(const FxName& name, FxFaceGraphNode*** place) const
{
    for (u32 i = 0; i < Nodes.Size; i++) {
        FxFaceGraphNode* node = Nodes.Data[i];
        if (node && node->GetName() == name) {
            if (place)
                *place = &Nodes.Data[i];
            return node;
        }
    }
    return nullptr;
}

u32 FxFaceGraph::FindNodeType(const FxClass* type) const
{
    if (type) {
        for (u32 i = 0; i < NodeTypes.Size; i++) {
            if (NodeTypes[i].Type == type)
                return i;
        }
    }
    return 0xffffffff;
}

u32 FxFaceGraph::GetNumNodes(const FxClass* type) const
{
    if (type == FxFaceGraphNode::StaticClass())
        return Nodes.Size;
    u32 index = FindNodeType(type);
    return index == 0xffffffff ? 0 : NodeTypes[index].Nodes.Size;
}

FxFaceGraphNode* const* FxFaceGraph::Begin(const FxClass* type) const
{
    if (type == FxFaceGraphNode::StaticClass())
        return Nodes.Data;
    u32 index = FindNodeType(type);
    return index == 0xffffffff ? Nodes.Data + Nodes.Size : NodeTypes[index].Nodes.Data;
}

FxFaceGraphNode* const* FxFaceGraph::End(const FxClass* type) const
{
    u32 index = type == FxFaceGraphNode::StaticClass() ? 0xffffffff : FindNodeType(type);
    const FxArray<FxFaceGraphNode*>& nodes = index == 0xffffffff ? Nodes : NodeTypes[index].Nodes;
    return nodes.Data + nodes.Size;
}

void FxFaceGraph::LinkNodes(bool clearOutputs)
{
    if (clearOutputs) {
        for (u32 i = 0; i < Nodes.Size; i++) {
            if (Nodes[i])
                Nodes[i]->Outputs.Clear();
        }
    }
    for (u32 i = 0; i < Nodes.Size; i++) {
        FxFaceGraphNode* node = Nodes[i];
        if (!node)
            continue;
        for (u32 j = 0; j < node->Inputs.Size; j++) {
            FxFaceGraphNode* input = FindNode(node->Inputs[j].InputName);
            node->Inputs[j].SetNode(input);
            if (input)
                input->Outputs.PushBack(node);
        }
    }
}

void FxFaceGraph::AddNodeType(const FxFaceGraphNode* node)
{
    const FxClass* type = node->GetClassDesc();
    if (FindNodeType(type) != 0xffffffff)
        return;
    for (u32 i = 0; i < NodeTypes.Size; i++) {
        if (!NodeTypes[i].Type) {
            NodeTypes[i].Type = type;
            return;
        }
    }
    NodeTypes.PushBack(FxFaceGraphNodeTypeList(type));
}

void FxFaceGraph::ListNodesByType(bool clearTypes)
{
    if (clearTypes)
        NodeTypes.Clear();
    for (u32 i = 0; i < Nodes.Size; i++) {
        FxFaceGraphNode* node = Nodes[i];
        AddNodeType(node);
        u32 index = FindNodeType(node->GetClassDesc());
        if (index != 0xffffffff)
            NodeTypes[index].Add(node);
    }
    CurrentTimeType = FindNodeType(FxCurrentTimeNode::StaticClass());
}

void FxFaceGraph::Serialize(FxArchive& archive)
{
    if (archive.IsLoading())
        Clear();
    FxObject::Serialize(archive);
    u16 version = FxSerializeVersion(archive, StaticClass());
    archive << Nodes;
    if (version != 0) {
        u32 types = NodeTypes.Size;
        archive << types;
        if (archive.IsSaving()) {
            for (u32 i = 0; i < types; i++) {
                u32 count = NodeTypes[i].Nodes.Size;
                archive << count;
            }
        } else if (archive.IsLoading()) {
            NodeTypes.Reserve(types);
            for (u32 i = 0; i < types; i++) {
                u32 count = 0;
                archive << count;
                NodeTypes.PushBack(FxFaceGraphNodeTypeList(nullptr));
                NodeTypes[NodeTypes.Size - 1].Reset(count);
            }
        }
    }
    if (archive.IsLoading()) {
        LinkNodes(version == 0);
        ListNodesByType(version == 0);
    }
}

} // namespace Face
} // namespace OC3Ent
