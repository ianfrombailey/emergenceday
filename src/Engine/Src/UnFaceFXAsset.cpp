// FaceFX objects in packages: the library reads and writes them as one block of bytes.
#include <cstring>
#include "EngineClasses.h"
#include "FxActor.h"
#include "FxMemory.h"
#include "UnMisc.h"
#include "UnOutputDevice.h"

using namespace OC3Ent::Face;

// 82500cc0
void UFaceFXAsset::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArVer < 0x11a) {
        UObject* unused = nullptr;
        ar << unused;
    }
    if (ar.ArIsSaving) {
        RawFaceFXActorBytes.Empty();
        if (FaceFXActor) {
            u8* memory = nullptr;
            u32 size = 0;
            FxSaveToMemory(*static_cast<FxActor*>(FaceFXActor), memory, size, 0);
            RawFaceFXActorBytes.AddZeroed(size);
            memcpy(RawFaceFXActorBytes.GetData(), memory, size);
            FxFree(memory, size);
        }
        ar << RawFaceFXActorBytes << RawFaceFXSessionBytes;
    } else if (ar.ArIsLoading) {
        ReferencedSoundCues.Empty();
        RawFaceFXActorBytes.Empty();
        RawFaceFXSessionBytes.Empty();
        if (ar.ArVer < 0x11a) {
            TArray<FString> names;
            ar << names;
        }
        ar << RawFaceFXActorBytes << RawFaceFXSessionBytes;
        if (FaceFXActor)
            FxActor::RemoveActor(static_cast<FxActor*>(FaceFXActor));
        FxActor* object = new FxActor;
        FaceFXActor = object;
        FxLoadFromMemory(*object, RawFaceFXActorBytes.GetData(), RawFaceFXActorBytes.Num());
        object->SetNeedsClientLink(true);
        if (!FxActor::FindActor(object->GetName()))
            FxActor::AddActor(object);
        // the object is all that is needed from here on
        RawFaceFXActorBytes.Empty();
        RawFaceFXSessionBytes.Empty();
    }
}

// 82526f28
void UFaceFXAnimSet::Serialize(FArchive& ar)
{
    Super::Serialize(ar);
    if (ar.ArIsSaving) {
        RawFaceFXAnimSetBytes.Empty();
        if (InternalFaceFXAnimSet) {
            u8* memory = nullptr;
            u32 size = 0;
            FxSaveToMemory(*static_cast<FxAnimSet*>(InternalFaceFXAnimSet), memory, size, 0);
            RawFaceFXAnimSetBytes.AddZeroed(size);
            memcpy(RawFaceFXAnimSetBytes.GetData(), memory, size);
            FxFree(memory, size);
        }
        ar << RawFaceFXAnimSetBytes << RawFaceFXMiniSessionBytes;
    } else if (ar.ArIsLoading) {
        RawFaceFXAnimSetBytes.Empty();
        RawFaceFXMiniSessionBytes.Empty();
        ar << RawFaceFXAnimSetBytes << RawFaceFXMiniSessionBytes;
        if (InternalFaceFXAnimSet)
            delete static_cast<FxAnimSet*>(InternalFaceFXAnimSet);
        FxAnimSet* object = new FxAnimSet;
        InternalFaceFXAnimSet = object;
        FxLoadFromMemory(*object, RawFaceFXAnimSetBytes.GetData(), RawFaceFXAnimSetBytes.Num());
        // the object is all that is needed from here on
        RawFaceFXAnimSetBytes.Empty();
        RawFaceFXMiniSessionBytes.Empty();
    }
}

static FString MakeString(const FxName& name)
{
    FString text;
    for (const char* c = name.GetAsCstr(); *c; c++)
        text.AppendChar(static_cast<TCHAR>(static_cast<BYTE>(*c)));
    return text;
}

// gives an animation its sound. the file only has the place in the list. 0 when an animation has the name of a sound but no place.
static UBOOL FixupSoundCue(FxAnim& anim, const TArray<USoundCue*>& cues, UObject* owner, const FxName& ownerName, const FxName& groupName, const TCHAR* message)
{
    if (anim.SoundCueIndex == -1)
        return anim.SoundCuePath.GetLength() == 0;
    if (static_cast<u32>(anim.SoundCueIndex) < static_cast<u32>(cues.Num())) {
        anim.SetSoundCuePointer(cues(anim.SoundCueIndex));
        return 1;
    }
    anim.SetSoundCueIndex(-1);
    anim.SetSoundCuePointer(nullptr);
    GWarn->Logf(message, *MakeString(ownerName), *MakeString(groupName), *MakeString(anim.GetName()), *UObject::GetFullName(owner));
    return 1;
}

void UFaceFXAsset::PostLoad()
{
    Super::PostLoad();
    FixupReferencedSoundCues();
}
void UFaceFXAsset::FixupReferencedSoundCues()
{
    NumLoadErrors = 0;
    FxActor* const actor = static_cast<FxActor*>(FaceFXActor);
    if (!actor)
        return;
    // the mounted groups belong to their sets
    const auto isMounted = [actor](const FxAnimGroup& group) {
        for (auto* node = actor->MountedAnimGroups.Begin(); node != actor->MountedAnimGroups.End(); node = node->Next)
            if (node->Value.GetName() == group.GetName())
                return true;
        return false;
    };
    const u32 numGroups = actor->AnimGroups.Size + actor->MountedAnimGroups.Size + 1;
    u32 numAnims = 0;
    for (u32 i = 0; i < numGroups; i++)
        if (const FxAnimGroup& group = actor->GetAnimGroup(i); !isMounted(group))
            numAnims += group.Anims.Size;
    if (!ReferencedSoundCues.Num() && numAnims)
        return;
    for (u32 i = 0; i < numGroups; i++) {
        FxAnimGroup& group = actor->GetAnimGroup(i);
        if (isMounted(group))
            continue;
        for (u32 k = 0; k < group.Anims.Size; k++)
            if (!FixupSoundCue(group.Anims[k], ReferencedSoundCues, this, actor->GetName(), group.GetName(),
                    TEXT("Error finding SoundCue for FaceFX Anim: %s.%s.%s. Open and resave FaceFXAsset (%s).")))
                NumLoadErrors++;
    }
}

void UFaceFXAnimSet::PostLoad()
{
    Super::PostLoad();
    FixupReferencedSoundCues();
}
void UFaceFXAnimSet::FixupReferencedSoundCues()
{
    NumLoadErrors = 0;
    FxAnimSet* const set = static_cast<FxAnimSet*>(InternalFaceFXAnimSet);
    if (!set || !ReferencedSoundCues.Num())
        return;
    for (u32 i = 0; i < set->Group.Anims.Size; i++)
        if (!FixupSoundCue(set->Group.Anims[i], ReferencedSoundCues, this, set->GetName(), set->Group.GetName(),
                TEXT("Error finding SoundCue for FaceFX Anim: %s.%s.%s. Open and resave FaceFXAnimSet (%s).")))
            NumLoadErrors++;
}
