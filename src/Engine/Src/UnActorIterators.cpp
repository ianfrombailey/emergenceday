// the script natives that a foreach statement calls: each hands out one actor or component after the other.
#include "EngineClasses.h"
#include "UnActorIterator.h"
#include "UnClass.h"
#include "UnMemStack.h"
#include "UnScript.h"
#include "UnTraceHitInfo.h"

constexpr BYTE EX_IteratorNext = 0x31;
constexpr DWORD VISIBLETRACE_Flags = 0x2286;
constexpr DWORD COLLIDINGTRACE_Flags = 0x2086;
constexpr DWORD ACTORSTRACE_Flags = 0x209f;
constexpr INT MAX_InventorySearch = 100;

// runs the statements of the loop for everything that next finds. the script goes on behind the loop when next returns false
template <class NextType> static void RunIterator(FFrame& Stack, NextType next)
{
    const INT endOffset = Stack.ReadWord();
    BYTE* const loopStart = Stack.Code;
    while (next()) {
        while (*Stack.Code != EX_IteratorPop && *Stack.Code != EX_IteratorNext) {
            alignas(16) BYTE buffer[64];
            Stack.Step(Stack.Object, buffer);
        }
        if (*Stack.Code++ == EX_IteratorPop)
            return;
        Stack.Code = loopStart;
    }
    Stack.Code = &Stack.Node->Script(endOffset + 1);
}

static UBOOL IsWanted(const AActor* actor, const UClass* baseClass)
{
    return actor && !actor->bDeleteMe && actor->IsA(baseClass);
}

// the actors of an iterator over levels that the test takes
template <class IteratorType, class TestType> static void RunActorIterator(FFrame& Stack, AActor** out, TestType test)
{
    IteratorType it;
    RunIterator(Stack, [&] {
        *out = nullptr;
        while (it && !*out) {
            AActor* const actor = *it;
            ++it;
            if (test(actor))
                *out = actor;
        }
        return *out != nullptr;
    });
}

// the statements of the loop may change the array
template <class T, class TestType> static void RunArrayIterator(FFrame& Stack, const TArray<T*>& items, T** out, TestType test)
{
    INT index = 0;
    RunIterator(Stack, [&] {
        *out = nullptr;
        for (; index < items.Num() && !*out; index++)
            if (test(items(index)))
                *out = items(index);
        return *out != nullptr;
    });
}

// the actors of a list of hits that the test takes
template <class TestType> static void RunHitIterator(FFrame& Stack, FCheckResult* hit, AActor** out, TestType test)
{
    RunIterator(Stack, [&] {
        *out = nullptr;
        for (; hit && !*out; hit = hit->Next)
            if (test(hit->Actor))
                *out = hit->Actor;
        return *out != nullptr;
    });
}

// 8236cfc0
void AActor::execAllActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    RunActorIterator<FActorIterator>(Stack, actor, [&](const AActor* a) { return IsWanted(a, baseClass); });
}

// 8236d248
void AActor::execDynamicActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    RunActorIterator<FDynamicActorIterator>(Stack, actor, [&](const AActor* a) { return IsWanted(a, baseClass); });
}

// 8236d4d0: an actor counts as its own child
void AActor::execChildActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    RunActorIterator<FActorIterator>(Stack, actor, [&](const AActor* a) { return IsWanted(a, baseClass) && a->IsOwnedBy(this); });
}

// 8236d778
void AActor::execBasedActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    RunArrayIterator(Stack, Attached, actor, [&](const AActor* a) { return IsWanted(a, baseClass); });
}

// 8236dec0
void AActor::execTouchingActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    RunArrayIterator(Stack, Touching, actor, [&](const AActor* a) { return IsWanted(a, baseClass); });
}

// 8236d9f8: without a class the loop runs on without a component
void AActor::execComponentList(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(UActorComponent*, component, nullptr);
    P_FINISH;
    if (baseClass)
        RunArrayIterator(Stack, Components, component, [&](const UActorComponent* c) { return c && c->IsA(baseClass); });
}

// 8236dc60
void AActor::execAllOwnedComponents(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(UActorComponent*, component, nullptr);
    P_FINISH;
    if (baseClass)
        RunArrayIterator(Stack, AllComponents, component, [&](const UActorComponent* c) { return c && c->IsA(baseClass); });
}

// 8236e140
void AActor::execTraceActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_GET_STRUCT_REF(FVector, hitLocation);
    P_GET_STRUCT_REF(FVector, hitNormal);
    P_GET_STRUCT(FVector, end);
    P_GET_OPTX(FVector, start, Location);
    P_GET_OPTX(FVector, extent, {});
    P_GET_OPTX_POINTER(FTraceHitInfo, hitInfo);
    P_FINISH;
    FMemMark mark(GMem);
    if (!baseClass)
        baseClass = AActor::StaticClass();
    const FCheckResult* hit = GWorld->MultiLineCheck(GMem, end, start, extent, ACTORSTRACE_Flags, this);
    RunIterator(Stack, [&]() -> UBOOL {
        while (hit && !IsWanted(hit->Actor, baseClass))
            hit = hit->Next;
        if (!hit) {
            *actor = nullptr;
            return 0;
        }
        *actor = hit->Actor;
        *hitLocation = hit->Location;
        *hitNormal = hit->Normal;
        if (hitInfo)
            SetTraceHitInfo(*hit, *hitInfo);
        hit = hit->Next;
        return 1;
    });
    mark.Pop();
}

// 8236e708: without a radius all actors in the world are looked at
void AActor::execVisibleActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_GET_OPTX(FLOAT, radius, 0.f);
    P_GET_OPTX(FVector, location, Location);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    RunActorIterator<FActorIterator>(Stack, actor, [&](const AActor* a) -> UBOOL {
        if (!IsWanted(a, baseClass) || a->bHidden)
            return 0;
        const FVector delta = a->Location - location;
        if (radius != 0.f && !(delta.X * delta.X + delta.Z * delta.Z + delta.Y * delta.Y < radius * radius))
            return 0;
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, a->Location, location, VISIBLETRACE_Flags);
        return !hit.Actor || hit.Actor == a;
    });
}

// 8236eb48
void AActor::execVisibleCollidingActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_GET_FLOAT(radius);
    P_GET_OPTX(FVector, location, Location);
    P_GET_UBOOL_OPTX(bIgnoreHidden, 0);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    FMemMark mark(GMem);
    FCheckResult* const first = GWorld->Hash->ActorRadiusCheck(GMem, location, radius, 1);
    RunHitIterator(Stack, first, actor, [&](AActor* a) -> UBOOL {
        if (a == this || !IsWanted(a, baseClass) || !a->bCollideActors || (bIgnoreHidden && a->bHidden))
            return 0;
        const FBox box = a->GetComponentsBoundingBox();
        const FVector center = (box.Max + box.Min) * 0.5f;
        FCheckResult hit;
        GWorld->SingleLineCheck(hit, this, center, location, COLLIDINGTRACE_Flags);
        return !hit.Actor || hit.Actor == a;
    });
    mark.Pop();
}

// 8236f030
void AActor::execCollidingActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_GET_FLOAT(radius);
    P_GET_OPTX(FVector, location, Location);
    P_GET_UBOOL_OPTX(bUseOverlapCheck, 0);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    FMemMark mark(GMem);
    FCheckResult* const first = GWorld->Hash->ActorRadiusCheck(GMem, location, radius, bUseOverlapCheck);
    RunHitIterator(Stack, first, actor, [&](const AActor* a) { return IsWanted(a, baseClass) && a->bCollideActors; });
    mark.Pop();
}

// 8236f3e8
void AActor::execOverlappingActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AActor*, actor, nullptr);
    P_GET_FLOAT(radius);
    P_GET_OPTX(FVector, location, Location);
    P_GET_UBOOL_OPTX(bIgnoreHidden, 0);
    P_FINISH;
    if (!baseClass)
        baseClass = AActor::StaticClass();
    FMemMark mark(GMem);
    FCheckResult* const first = GWorld->Hash->ActorOverlapCheck(GMem, Owner, location, radius);
    RunHitIterator(Stack, first, actor, [&](const AActor* a) { return IsWanted(a, baseClass) && !(bIgnoreHidden && a->bHidden); });
    mark.Pop();
}

// 8236f7a8: a chain that runs in a circle ends after a hundred items of other classes
void AInventoryManager::execInventoryActors(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UClass, baseClass);
    P_GET_REF(AInventory*, item, nullptr);
    P_FINISH;
    if (!baseClass)
        baseClass = AInventory::StaticClass();
    AInventory* next = InventoryChain;
    RunIterator(Stack, [&] {
        *item = nullptr;
        for (INT i = 0; next && i <= MAX_InventorySearch && !*item; i++) {
            if (next->IsA(baseClass))
                *item = next;
            next = next->Inventory;
        }
        return *item != nullptr;
    });
}

// 8236fa00
void AActor::execLocalPlayerControllers(FFrame& Stack, RESULT_DECL)
{
    P_GET_REF(APlayerController*, controller, nullptr);
    P_FINISH;
    INT index = 0;
    RunIterator(Stack, [&] {
        *controller = nullptr;
        for (; index < GEngine->GamePlayers.Num() && !*controller; index++)
            if (const ULocalPlayer* const player = GEngine->GamePlayers(index))
                *controller = player->Actor;
        return *controller != nullptr;
    });
}

// 82370f90
void AVolume::execEncompasses(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(AActor, other);
    P_FINISH;
    *static_cast<UBOOL*>(Result) = Encompasses(other->Location);
}
