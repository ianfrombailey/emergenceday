// the garbage collector.
#include "PortCensus.h"
#include "PortStages.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnLinker.h"

UBOOL GIsGarbageCollecting;
UBOOL GIsPurgingObject;
UBOOL GExitPurge; // 82bf7a80, the objects go away with the program
UBOOL UObject::GObjIncrementalPurgeIsInProgress;
UBOOL UObject::GObjFinishDestroyHasBeenRouted;
UBOOL UObject::GObjPurgeIsRequired;
INT UObject::GObjCurrentPurgeObjectIndex;

// called before and after a collection
void (*GPreGarbageCollectionCallbacks[10])();  // 82becac0
void (*GPostGarbageCollectionCallbacks[10])(); // 82beca98

// objects of the first packages are never collected
static bool IsPermanent(const UObject* object)
{
    const BYTE* at = reinterpret_cast<const BYTE*>(object);
    return at >= UObject::PermanentObjectPool && at <= UObject::PermanentObjectPoolTail;
}

void UObject::AddReferencedObject(TArray<UObject*>& objects, UObject* object)
{
    if (!object || IsPermanent(object) || !(object->ObjectFlags & RF_Unreachable))
        return;
    object->ObjectFlags &= ~RF_Unreachable;
    objects.AddItem(object);
}

// follows a reference, or clears it when the object it leads to is about to go
static void MarkOrClear(TArray<UObject*>& objects, UObject*& reference)
{
    if (!reference || IsPermanent(reference))
        return;
    if (reference->ObjectFlags & RF_PendingKill)
        reference = nullptr;
    else
        UObject::AddReferencedObject(objects, reference);
}

template <class T>
static T& At(BYTE* data, DWORD token) { return *reinterpret_cast<T*>(data + (token & 0xffff)); }

// 824435c0: goes through the objects found so far, which adds more, until all are done
static void MarkReachableObjects(QWORD keepFlags)
{
    TArray<UObject*> objects;
    for (INT i = UObject::GObjFirstGCIndex; i < UObject::GObjObjects.Num(); i++) {
        UObject* object = UObject::GObjObjects(i);
        if (!object)
            continue;
        if (object->ObjectFlags & RF_RootSet) {
            objects.AddItem(object);
        } else {
            if (object->IsPendingKill())
                object->ObjectFlags |= RF_PendingKill;
            if (object->ObjectFlags & keepFlags && !(object->ObjectFlags & RF_PendingKill))
                objects.AddItem(object);
            else
                object->ObjectFlags |= RF_Unreachable;
        }
        if (object->Class == UClass::StaticClass())
            static_cast<UClass*>(object)->AssembleReferenceTokens();
    }

    // an array the tokens are in the middle of
    struct FFrame {
        BYTE* Data;
        INT Stride;
        INT Count; // elements left
        INT Loop;  // the first token of an element
    };
    FFrame frames[128];
    for (INT i = 0; i < objects.Num(); i++) {
        UObject* object = objects(i);
        object->AddReferencedObjects(objects);
        const DWORD* tokens = object->Class->AllReferenceTokens.GetData();
        INT at = 0;
        FFrame* frame = frames;
        *frame = { reinterpret_cast<BYTE*>(object), 0, -1, -1 };
        BYTE* data = frame->Data;
        for (bool done = false; !done;) {
            const DWORD token = tokens[at++];
            INT ends = token >> 24; // how many arrays this was the last reference of
            switch (token & 0xff0000) {
            case UClass::ReferenceObject:
                MarkOrClear(objects, At<UObject*>(data, token));
                break;
            case UClass::ReferencePersistentObject:
                UObject::AddReferencedObject(objects, At<UObject*>(data, token));
                break;
            case UClass::ReferenceObjectArray: {
                TArray<UObject*>& array = At<TArray<UObject*>>(data, token);
                for (INT j = 0; j < array.Num(); j++)
                    MarkOrClear(objects, array(j));
                break;
            }
            case UClass::ReferenceStructArray: {
                const FArray& array = At<FArray>(data, token);
                const DWORD skip = tokens[at + 1];
                *++frame = { static_cast<BYTE*>(array.Data), static_cast<INT>(tokens[at]), array.ArrayNum, at + 2 };
                data = frame->Data;
                if (array.ArrayNum) {
                    at += 2;
                    ends = 0;
                } else {
                    // goes on behind the last token of the array, which ends this one and maybe some around it
                    at += 1 + (skip & 0xffffff);
                    ends = static_cast<INT>(tokens[at - 1] >> 24) - static_cast<INT>(skip >> 24);
                }
                break;
            }
            case UClass::ReferenceFixedArray:
                *++frame = { data, static_cast<INT>(tokens[at]), static_cast<INT>(tokens[at + 1]), at + 2 };
                at += 2;
                ends = 0;
                break;
            case UClass::ReferenceDelegate: {
                // one without an object calls the function of its owner and keeps its name. only one that loses its object here is emptied
                FScriptDelegate& value = At<FScriptDelegate>(data, token);
                const UBOOL bHadObject = value.Object != nullptr;
                MarkOrClear(objects, value.Object);
                if (bHadObject && !value.Object)
                    value.FunctionName = FName(NAME_None);
                break;
            }
            case UClass::ReferenceEnd:
                done = true;
                ends = 0;
                break;
            }
            for (; ends > 0; ends--) {
                if (--frame->Count > 0) {
                    frame->Data += frame->Stride;
                    data = frame->Data;
                    at = frame->Loop;
                    break;
                }
                data = (--frame)->Data;
            }
        }
    }
}

static void RunCallbacks(void (*const (&callbacks)[10])())
{
    for (void (*callback)() : callbacks)
        if (callback)
            callback();
}

void UObject::CollectGarbage(QWORD keepFlags, UBOOL fullPurge)
{
    CENSUS_SCOPE("game/loading", "garbage collected");
    STAGE_SCOPE("game: garbage looked for");
    RunCallbacks(GPreGarbageCollectionCallbacks);
    GIsGarbageCollecting = 1;
    // the last one has to be done
    if (GObjIncrementalPurgeIsInProgress || GObjPurgeIsRequired)
        IncrementalPurgeGarbage(0);

    MarkReachableObjects(keepFlags);
    for (INT i = GObjFirstGCIndex; i < GObjObjects.Num(); i++)
        if (UObject* object = GObjObjects(i); object && object->ObjectFlags & RF_Unreachable)
            object->ConditionalBeginDestroy();
    if (GDebugger)
        GDebugger->NotifyGC();
    GObjPurgeIsRequired = 1;
    if (fullPurge)
        IncrementalPurgeGarbage(0);
    GIsGarbageCollecting = 0;
    RunCallbacks(GPostGarbageCollectionCallbacks);
}

void UObject::IncrementalPurgeGarbage(UBOOL useTimeLimit, FLOAT timeLimit)
{
    if (!GObjPurgeIsRequired)
        return;
    STAGE_SCOPE("game: garbage let go of");
    GIsGarbageCollecting = 1;
    GObjIncrementalPurgeIsInProgress = 1;
    const DOUBLE start = appSeconds();
    const auto isLate = [&] { return useTimeLimit && appSeconds() - start > timeLimit; };
    INT& index = GObjCurrentPurgeObjectIndex;
    UBOOL late = 0;

    if (!GObjFinishDestroyHasBeenRouted) {
        static INT calls; // 82c0e934
        for (; index < GObjObjects.Num();) {
            UObject* object = GObjObjects(index);
            // it stays at an object the hardware still uses, and asks again
            if (!object || !(object->ObjectFlags & RF_Unreachable)) {
                index++;
            } else if (object->IsReadyForFinishDestroy()) {
                object->ConditionalFinishDestroy();
                index++;
            }
            if (calls++ % 10 == 0 && isLate()) {
                late = 1;
                break;
            }
        }
        if (index == GObjObjects.Num()) {
            GObjFinishDestroyHasBeenRouted = 1;
            index = 0;
        }
    }

    if (GObjFinishDestroyHasBeenRouted && !late) {
        while (index < GObjObjects.Num()) {
            UObject* object = GObjObjects(index);
            if (object && object->ObjectFlags & RF_Unreachable) {
                const UBOOL wasAffecting = GIsAffectingClassDefaultObject;
                GIsAffectingClassDefaultObject = (object->ObjectFlags & RF_ClassDefaultObject) != 0;
                GIsPurgingObject = 1;
                delete object;
                GIsAffectingClassDefaultObject = wasAffecting;
                GIsPurgingObject = 0;
            }
            if (++index % 100 == 0 && isLate())
                break;
        }
        if (index == GObjObjects.Num()) {
            GObjIncrementalPurgeIsInProgress = 0;
            GObjFinishDestroyHasBeenRouted = 0;
            GObjPurgeIsRequired = 0;
            index = GObjFirstGCIndex;
        }
    }
    GIsGarbageCollecting = 0;
}

void UObject::StaticExit()
{
    GObjTransientPkg->ObjectFlags &= ~RF_RootSet;
    if (GObjIncrementalPurgeIsInProgress)
        IncrementalPurgeGarbage(0);
    TArray<UObject*> objects;
    for (FObjectIterator it; it; ++it) {
        it->ObjectFlags |= RF_Unreachable;
        objects.AddItem(*it);
    }
    for (INT i = 0; i < objects.Num(); i++)
        objects(i)->ConditionalBeginDestroy();
    GExitPurge = 1;
    GObjPurgeIsRequired = 1;
    // the objects that are never collected too: their destructors need classes that are gone by then
    GObjCurrentPurgeObjectIndex = 0;
    IncrementalPurgeGarbage(0);

    GObjLoaded.Empty();
    GObjObjects.Empty();
    GObjAvailable.Empty();
    GObjLoaders.Empty();
    // the original also empties 82bfc5c8 and the list of packages that are being read, 82bfc5d4
    GObjInitialized = 0;
}
