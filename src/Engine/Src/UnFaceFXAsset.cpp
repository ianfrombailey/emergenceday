// FaceFX objects in packages: the library reads and writes them as one block of bytes.
#include <cstring>
#include "EngineClasses.h"
#include "FxActor.h"
#include "FxMemory.h"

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
