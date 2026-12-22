#include "FxMasterBoneList.h"

namespace OC3Ent {
namespace Face {

static FxVec3 Subtract(const FxVec3& a, const FxVec3& b) { return {a.X - b.X, a.Y - b.Y, a.Z - b.Z}; }

void FxMasterBoneListEntry::Link(const FxFaceGraph& graph)
{
    Links.Clear();
    const FxClass* type = FxBonePoseNode::StaticClass();
    FxFaceGraphNode* const* first = graph.Begin(type);
    FxFaceGraphNode* const* end = graph.End(type);
    u32 count = 0;
    for (FxFaceGraphNode* const* node = first; node != end; node++) {
        const FxBonePoseNode* pose = static_cast<const FxBonePoseNode*>(*node);
        for (u32 i = 0; pose && i < pose->Bones.Size; i++) {
            if (pose->Bones[i].GetName() == RefBone.GetName())
                count++;
        }
    }
    Links.Reserve(count);
    InvRefBoneRot = {RefBone.Rot.W, -RefBone.Rot.X, -RefBone.Rot.Y, -RefBone.Rot.Z};
    u32 index = 0;
    for (FxFaceGraphNode* const* node = first; node != end; node++, index++) {
        const FxBonePoseNode* pose = static_cast<const FxBonePoseNode*>(*node);
        for (u32 i = 0; pose && i < pose->Bones.Size; i++) {
            if (pose->Bones[i].GetName() != RefBone.GetName())
                continue;
            FxBone offset(pose->Bones[i]);
            offset.SetPos(Subtract(offset.Pos, RefBone.Pos));
            offset.SetScale(Subtract(offset.Scale, RefBone.Scale));
            Links.PushBack({index, offset});
        }
    }
}

void FxMasterBoneList::Link(const FxFaceGraph& graph)
{
    NodeValues.Clear();
    u32 count = graph.GetNumNodes(FxBonePoseNode::StaticClass());
    NodeValues.Reserve(count);
    for (u32 i = 0; i < count; i++)
        NodeValues.PushBack(FxInvalidValue);
    for (u32 i = 0; i < Entries.Size; i++)
        Entries[i].Link(graph);
}

FxArchive& operator<<(FxArchive& archive, FxMasterBoneList& list)
{
    if (archive.IsLoading())
        list.Entries.Clear(); // 828eb870
    u16 version = 1;
    archive << version;
    u32 count = list.Entries.Size;
    archive << count;
    if (archive.IsSaving()) {
        for (u32 i = 0; i < count; i++) {
            FxMasterBoneListEntry& entry = list.Entries[i];
            archive << entry.RefBone << entry.ClientIndex << entry.Weight;
        }
        return archive;
    }
    list.Entries.Reserve(count);
    for (u32 i = 0; i < count; i++) {
        FxBone bone;
        archive << bone;
        FxMasterBoneListEntry entry(bone);
        archive << entry.ClientIndex;
        if (version != 0)
            archive << entry.Weight;
        list.Entries.PushBack(entry);
    }
    return archive;
}

} // namespace Face
} // namespace OC3Ent
