// FaceFX's actor: a face graph with its bones, animation groups (its own and mounted sets), the phoneme map and the
// instances playing it.
#pragma once

#include "FxAnimSet.h"
#include "FxMasterBoneList.h"
#include "FxPhonemeMap.h"

namespace OC3Ent {
namespace Face {

class FxActorInstance;

// 0xa0 bytes
class FxActor : public FxNamedObject {
    // 828ecfb0, 828ecff0, 828ecea0 (version 2 under FxNamedObject, size 0xa0), 828ece68. 82bd2570
    FX_DECLARE_CLASS(FxActor)
public:
    // what mounting and unmounting an animation set came to
    enum { MountNameUsed = 0, MountNotFound = 1, MountInUse = 2, MountDone = 3 };

    // 828eccb8: named "NewActor", with an empty group named "Default"
    FxActor();
    // 828ecd60 (deleting 828ecf20)
    ~FxActor() override {}
    // 0x0c 828ed030: the bones, the graph, the groups ("Default" among them before version 2), the names of the
    // registers and the phoneme map (from version 1)
    void Serialize(FxArchive& archive) override;
    // 0x10 828ec800: the bones and every animation linked to the graph
    virtual void Link();

    // 828ebb08
    void SetNeedsClientLink(bool needs) { NeedsClientLink = needs; }
    // inlined: a group's place: 0 the default one, then the actor's own, then the mounted ones; -1 for none
    u32 FindAnimGroup(const FxName& name) const;
    FxAnimGroup& GetAnimGroup(u32 index);
    // 828ec8b8: a copy of a set's group mounted when no group has its name
    bool MountAnimSet(const FxAnimSet& set, u32* status);
    // 828ecad0: a mounted group taken off; with force the instances playing from it are stopped
    bool UnmountAnimSet(const FxName& name, bool force, u32* status);
    // 828ec5a0: a node made a register in every instance; false when it is one already or there is no such node
    bool AddRegister(const FxName& name);

    // 828ebf08: the actor list made; 828ecf70: the actors flushed, the list freed
    static void Startup();
    static void Shutdown();
    // 828ec298, 828ec398 and 828ec400: an actor by name, one added when its name is new, one taken off
    static FxActor* FindActor(const FxName& name);
    static bool AddActor(FxActor* actor);
    static bool RemoveActor(FxActor* actor);
    // 828ec4d8: the actor list emptied
    static void FlushActors();

    bool NeedsClientLink;                    // 0x08: the game has to match its bones again
    bool Unknown09;                          // 0x09: only cleared
    FxMasterBoneList MasterBoneList;         // 0x0c
    FxFaceGraph FaceGraph;                   // 0x28
    FxAnimGroup DefaultAnimGroup;            // 0x48
    FxArray<FxAnimGroup> AnimGroups;         // 0x5c
    FxList<FxAnimGroup> MountedAnimGroups;   // 0x68
    FxList<FxActorInstance*> Instances;      // 0x70
    FxArray<FxFaceGraphNode*> RegisterNodes; // 0x78
    FxPhonemeMap PhonemeMap;                 // 0x84
};

// 82bb4c58: whether the actor list deletes the actors it lets go of
extern bool GFxActorListOwnsActors;

// 828ebb10: an object read from memory (an archive over the bytes in place)
bool FxLoadFromMemory(FxObject& object, const u8* memory, u32 size, void (*progress)(float) = nullptr,
                      float interval = 0.01f);
// 828ebbd0: an object written to a new block (when none is given), after a first pass for its names
bool FxSaveToMemory(FxObject& object, u8*& memory, u32& size, s32 byteOrder, void (*progress)(float) = nullptr,
                    float interval = 0.01f);

} // namespace Face
} // namespace OC3Ent
