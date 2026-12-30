// the garbage collector.
#include "UnTickTimes.h"
#include "PortCensus.h"
#include "PortStages.h"
#include "UnClass.h"
#include "UnMisc.h"
#include "UnLinker.h"
#include "UnSecureHash.h"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <mutex>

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
    // (several threads mark: the one that takes the flag off has found the object. the flag is in the upper half)
    static_assert(RF_Unreachable == 1ull << 33 && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__);
    DWORD* const upper = reinterpret_cast<DWORD*>(&object->ObjectFlags) + 1;
    if (__atomic_fetch_and(upper, ~2u, __ATOMIC_ACQ_REL) & 2u)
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

// an array the tokens are in the middle of
struct FMarkFrame {
    BYTE* Data;
    INT Stride;
    INT Count; // elements left
    INT Loop;  // the first token of an element
};

// what one object leads to goes to the list
static void MarkReferencesOf(UObject* object, TArray<UObject*>& objects)
{
    using FFrame = FMarkFrame;
    FFrame frames[128];
    {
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

#if defined(__vita__)
// ---- port: the pool's threads mark with the game thread ----
// each has a stack of found objects of its own and gives half of it to the others when one of them has none left.
// EDAY_GC_ONE_THREAD=1: the game thread alone
namespace {
struct FMarkShare {
    std::mutex Lock;
    TArray<UObject*> Spare;
    INT Workers = 0, Idle = 0;
    bool bDone = true;
    std::atomic<INT> Wanting{0};
    std::atomic<DWORD> ByPool{0};
};
FMarkShare GMarkShare;

void MarkWithOthers(bool pool)
{
    FMarkShare& share = GMarkShare;
    TArray<UObject*> own;
    {
        const std::lock_guard<std::mutex> lock(share.Lock);
        if (share.bDone)
            return;
        share.Workers++;
    }
    DWORD marked = 0;
    for (;;) {
        while (own.Num()) {
            UObject* const object = own(own.Num() - 1);
            own.Remove(own.Num() - 1);
            MarkReferencesOf(object, own);
            marked++;
            if (share.Wanting.load(std::memory_order_relaxed) && own.Num() > 32) {
                const std::lock_guard<std::mutex> lock(share.Lock);
                const INT given = own.Num() / 2;
                for (INT i = 0; i < given; i++)
                    share.Spare.AddItem(own(i));
                own.Remove(0, given);
            }
        }
        std::unique_lock<std::mutex> lock(share.Lock);
        share.Idle++;
        share.Wanting.fetch_add(1);
        while (!share.Spare.Num() && share.Idle < share.Workers && !share.bDone) {
            lock.unlock();
            appSleep(DWORD(0));
            lock.lock();
        }
        share.Wanting.fetch_sub(1);
        if (!share.Spare.Num()) {
            // (all have none: the mark is over. each leaves the count as it goes, the next mark begins when none is left)
            share.bDone = true;
            if (pool)
                share.ByPool.fetch_add(marked);
            share.Idle--;
            share.Workers--;
            break;
        }
        share.Idle--;
        const INT taken = std::min(share.Spare.Num(), 256);
        for (INT i = 0; i < taken; i++)
            own.AddItem(share.Spare(share.Spare.Num() - 1 - i));
        share.Spare.Remove(share.Spare.Num() - taken, taken);
    }
}
class FMarkWork final : public FQueuedWork {
public:
    void DoWork() override { MarkWithOthers(true); }
    void Abandon() override { bQueued.store(false); }
    void Dispose() override { bQueued.store(false); }
    std::atomic<bool> bQueued{false};
};
FMarkWork GMarkWork[2];
}
#endif

static void MarkFrom(TArray<UObject*>& objects)
{
#if defined(__vita__)
    static const bool alone = std::getenv("EDAY_GC_ONE_THREAD") != nullptr;
    if (!alone && GThreadPool && objects.Num() > 64) {
        FMarkShare& share = GMarkShare;
        {
            const std::lock_guard<std::mutex> lock(share.Lock);
            share.Spare = objects;
            share.Workers = share.Idle = 0;
            share.bDone = false;
        }
        share.ByPool.store(0);
        // (one that has not begun since the collection before joins this one when it does)
        for (FMarkWork& work : GMarkWork)
            if (!work.bQueued.exchange(true))
                GThreadPool->AddQueuedWork(&work);
        MarkWithOthers(false);
        // (one that still sleeps in here would take the next mark for its own)
        for (;;) {
            {
                const std::lock_guard<std::mutex> lock(share.Lock);
                if (!share.Workers)
                    break;
            }
            appSleep(DWORD(0));
        }
        static DWORD told;
        if (told++ < 8)
            std::fprintf(stderr, "garbage: %d roots marked from on three threads, the pool's two took %u objects\n", static_cast<int>(objects.Num()),
                         static_cast<unsigned>(share.ByPool.load()));
        return;
    }
#endif
    for (INT i = 0; i < objects.Num(); i++)
        MarkReferencesOf(objects(i), objects);
}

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

    MarkFrom(objects);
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
    FinishBegunAsyncPackage();
    RunCallbacks(GPreGarbageCollectionCallbacks);
    ForgetTickTimes();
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
