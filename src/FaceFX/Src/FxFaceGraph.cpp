#include "FxFaceGraph.h"

namespace OC3Ent {
namespace Face {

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

} // namespace Face
} // namespace OC3Ent
