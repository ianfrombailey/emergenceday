#include "FxActor.h"

#include <cstring>

#include "FxActorInstance.h"

namespace OC3Ent {
namespace Face {

FX_IMPLEMENT_CLASS(FxActor, 2, FxNamedObject)

// 82bd256c: the actors kept by name
static FxList<FxActor*>* GFxActorList;
bool GFxActorListOwnsActors = true;

FxActor::FxActor() : NeedsClientLink(false), Unknown09(false)
{
    SetName(FxName::NewActor);
    DefaultAnimGroup.SetName(FxName::Default);
}

void FxActor::Link()
{
    MasterBoneList.Link(FaceGraph);
    DefaultAnimGroup.Link(FaceGraph);
    for (u32 i = 0; i < AnimGroups.Size; i++)
        AnimGroups[i].Link(FaceGraph);
    for (FxList<FxAnimGroup>::Node* node = MountedAnimGroups.Begin(); node != MountedAnimGroups.End(); node = node->Next)
        node->Value.Link(FaceGraph);
}

u32 FxActor::FindAnimGroup(const FxName& name) const
{
    u32 index = AnimGroups.Size + 1;
    for (FxList<FxAnimGroup>::Node* node = MountedAnimGroups.Begin(); node != MountedAnimGroups.End();
         node = node->Next, index++) {
        if (node->Value.GetName() == name)
            return index;
    }
    for (u32 i = 0; i < AnimGroups.Size; i++) {
        if (AnimGroups[i].GetName() == name)
            return i + 1;
    }
    return DefaultAnimGroup.GetName() == name ? 0 : 0xffffffff;
}

FxAnimGroup& FxActor::GetAnimGroup(u32 index)
{
    if (index == 0)
        return DefaultAnimGroup;
    if (index <= AnimGroups.Size)
        return AnimGroups[index - 1];
    FxList<FxAnimGroup>::Node* node = MountedAnimGroups.Begin();
    for (u32 i = AnimGroups.Size + 1; i < index; i++)
        node = node->Next;
    return node->Value;
}

bool FxActor::MountAnimSet(const FxAnimSet& set, u32* status)
{
    const FxAnimGroup& group = set.GetAnimGroup();
    const bool isNew = FindAnimGroup(group.GetName()) == 0xffffffff;
    if (isNew)
        MountedAnimGroups.PushBack(group)->Value.Link(FaceGraph);
    if (status)
        *status = isNew ? MountDone : MountNameUsed;
    return isNew;
}

bool FxActor::UnmountAnimSet(const FxName& name, bool force, u32* status)
{
    u32 result = MountNotFound;
    FxList<FxAnimGroup>::Node* group = MountedAnimGroups.Begin();
    while (group != MountedAnimGroups.End() && group->Value.GetName() != name)
        group = group->Next;
    if (group != MountedAnimGroups.End()) {
        result = MountDone;
        for (FxList<FxActorInstance*>::Node* node = Instances.Begin(); node != Instances.End(); node = node->Next) {
            FxAnimPlayer& player = node->Value->Player;
            if (player.State == PS_Stopped || player.GroupName != name)
                continue;
            if (!force) {
                result = MountInUse;
                break;
            }
            player.Stop();
        }
        if (result == MountDone)
            MountedAnimGroups.Erase(group);
    }
    if (status)
        *status = result;
    return result == MountDone;
}

bool FxActor::AddRegister(const FxName& name)
{
    for (u32 i = 0; i < RegisterNodes.Size; i++) {
        if (RegisterNodes[i]->GetName() == name)
            return false;
    }
    FxFaceGraphNode* node = FaceGraph.FindNode(name);
    if (!node)
        return false;
    RegisterNodes.PushBack(node);
    for (FxList<FxActorInstance*>::Node* user = Instances.Begin(); user != Instances.End(); user = user->Next)
        user->Value->AddRegister(node);
    return true;
}

void FxActor::Serialize(FxArchive& archive)
{
    FxNamedObject::Serialize(archive);
    u16 version = FxSerializeVersion(archive, StaticClass());
    archive << MasterBoneList;
    FaceGraph.Serialize(archive);
    if (version < 2) {
        archive << AnimGroups;
        for (u32 i = 0; i < AnimGroups.Size; i++) {
            if (AnimGroups[i].GetName() == FxName::Default) {
                DefaultAnimGroup = AnimGroups[i];
                AnimGroups.RemoveAt(i); // 828ebd18
                break;
            }
        }
    } else {
        DefaultAnimGroup.Serialize(archive);
        archive << AnimGroups;
    }
    u32 registers = RegisterNodes.Size;
    archive << registers;
    if (archive.IsSaving()) {
        for (u32 i = 0; i < registers; i++) {
            FxName name = RegisterNodes[i]->GetName();
            archive << name;
        }
    } else {
        RegisterNodes.Reserve(registers);
        for (u32 i = 0; i < registers; i++) {
            FxName name;
            archive << name;
            AddRegister(name);
        }
        // the curves of mounted animations point at the old graph's nodes
        if (MountedAnimGroups.Length() != 0) {
            for (FxList<FxAnimGroup>::Node* node = MountedAnimGroups.Begin(); node != MountedAnimGroups.End();
                 node = node->Next)
                node->Value.Unlink();
        }
        MasterBoneList.Link(FaceGraph);
    }
    if ((archive.IsLoading() && version != 0) || archive.IsSaving())
        PhonemeMap.Serialize(archive);
}

void FxActor::Startup()
{
    if (!GFxActorList)
        GFxActorList = FxNew<FxList<FxActor*>>();
}

void FxActor::Shutdown()
{
    FlushActors();
    FxDeleteContainer(GFxActorList);
}

FxActor* FxActor::FindActor(const FxName& name)
{
    if (!GFxActorList)
        return nullptr;
    for (FxList<FxActor*>::Node* node = GFxActorList->Begin(); node != GFxActorList->End(); node = node->Next) {
        if (node->Value->GetName() == name)
            return node->Value;
    }
    return nullptr;
}

bool FxActor::AddActor(FxActor* actor)
{
    if (!GFxActorList || !actor || FindActor(actor->GetName()))
        return false;
    GFxActorList->PushBack(actor);
    return true;
}

bool FxActor::RemoveActor(FxActor* actor)
{
    if (!GFxActorList || !actor)
        return false;
    FxList<FxActor*>::Node* node = GFxActorList->Find(actor);
    if (node == GFxActorList->End())
        return false;
    if (GFxActorListOwnsActors)
        delete node->Value;
    GFxActorList->Erase(node);
    return true;
}

void FxActor::FlushActors()
{
    if (!GFxActorList)
        return;
    if (GFxActorListOwnsActors) {
        for (FxList<FxActor*>::Node* node = GFxActorList->Begin(); node != GFxActorList->End(); node = node->Next)
            delete node->Value;
    }
    GFxActorList->Clear();
}

bool FxLoadFromMemory(FxObject& object, const u8* memory, u32 size, void (*progress)(float), float interval)
{
    if (!memory)
        return false;
    FxArchive archive(FxArchiveStoreMemoryNoCopy::Create(memory, size), 0, 0);
    archive.Open();
    if (!archive.IsValid)
        return false;
    archive.SetProgressCallback(interval, progress);
    object.Serialize(archive);
    return true;
}

bool FxSaveToMemory(FxObject& object, u8*& memory, u32& size, s32 byteOrder, void (*progress)(float), float interval)
{
    if (memory)
        return false;
    FxArchive counter(FxArchiveStoreNull::Create(), 2, 0);
    counter.Open();
    object.Serialize(counter);
    FxArchiveStoreMemory* store = FxArchiveStoreMemory::Create(nullptr, 0);
    FxArchive archive(store, 4, byteOrder);
    archive.Open();
    if (!archive.IsValid)
        return false;
    archive.SerializeNameTable(*counter.GetDirectory());
    archive.SetProgressCallback(interval, progress);
    object.Serialize(archive);
    size = store->GetUsedSize();
    memory = static_cast<u8*>(FxAlloc(size));
    std::memcpy(memory, store->GetMemory(), size);
    return true;
}

} // namespace Face
} // namespace OC3Ent
