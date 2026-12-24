// actors that stand on others while a level is edited, and the collision switches of primitives.
#include "UnComponentReattach.h"
#include "UnMatrix.h"
#include "UnModel.h"
#include "UnNavigation.h"
#include "UnParticleRender.h"
#include "UnScene.h"
#include "UnScript.h"

UBOOL ModelFastLineCheck(UModel* model, INT node, const FVector& end, const FVector& start, BYTE bOutside); // 8256ecb8

// 823a0ed8
UBOOL UWorld::FastLineCheck(const FVector& end, const FVector& start)
{
    for (INT i = 0; i < GWorld->Levels.Num(); i++) {
        UModel* const model = GWorld->Levels(i)->Model;
        BYTE bOutside = static_cast<BYTE>(model->RootOutside);
        if (model->Nodes.Num())
            bOutside = static_cast<BYTE>(ModelFastLineCheck(model, 0, end, start, bOutside));
        if (!bOutside)
            return 0;
    }
    return 1;
}

// 82376a58
ANavigationPoint* UWorld::FindNavigationPointByGuid(const FGuid& guid)
{
    for (INT i = 0; i < GWorld->Levels.Num(); i++)
        for (ANavigationPoint* nav = GWorld->Levels(i)->NavListStart; nav; nav = nav->nextNavigationPoint)
            if (nav->NavGuid.A == guid.A && nav->NavGuid.B == guid.B && nav->NavGuid.C == guid.C && nav->NavGuid.D == guid.D)
                return nav;
    return nullptr;
}

// 823a1800: puts the actor on its base again, so that the relative place is right
void AActor::EditorUpdateBase()
{
    const FVector up = MakeVector(0.f, 0.f, 1.f);
    if (AActor* const base = Base) {
        const FName boneName = BaseBoneName;
        USkeletalMeshComponent* component = BaseSkelComponent;
        SetBase(nullptr, up, 1, nullptr, NAME_None);
        if (boneName == NAME_None) {
            component = nullptr;
        } else {
            if (!component || component->Owner != base)
                component = Cast<USkeletalMeshComponent>(base->CollisionComponent);
            APawn* const pawn = Cast<APawn>(base);
            if (!component && pawn)
                component = pawn->Mesh;
        }
        SetBase(base, up, 0, component, boneName);
    }
    // a base in another level is let go
    if (Base && Base->Outer != Outer)
        SetBase(nullptr, up, 1, nullptr, NAME_None);
}

// 823a19b0: takes what stands on the actor along
void AActor::EditorUpdateAttachedActors(const TArray<AActor*>& ignoreActors)
{
    const FMatrix actorToWorld = MakeTransform(Rotation, Location);
    for (INT i = 0; i < Attached.Num(); i++) {
        AActor* const other = Attached(i);
        if (!other || other->bDeleteMe || ignoreActors.FindItem(other) != -1)
            continue;
        FMatrix baseToWorld = actorToWorld;
        if (USkeletalMeshComponent* const component = other->BaseSkelComponent) {
            const INT boneIndex = component->MatchRefBone(other->BaseBoneName);
            if (boneIndex != -1) {
                baseToWorld = component->GetBoneMatrix(boneIndex);
                RemoveScaling(baseToWorld);
            }
        }
        const FMatrix m = MakeTransform(other->RelativeRotation, other->RelativeLocation) * baseToWorld;
        other->Location = MatrixRow(m, 3);
        other->Rotation = MatrixRotator(m);
        other->InvalidateLightingCache();
        other->ForceUpdateComponents(0);
        other->EditorUpdateAttachedActors(ignoreActors);
    }
}

// 823b61c8
void AActor::InvalidateLightingCache()
{
    for (INT i = 0; i < Components.Num(); i++)
        if (UActorComponent* const component = Components(i))
            component->InvalidateLightingCache();
}

// 823fe658
void UPrimitiveComponent::execSetActorCollision(FFrame& Stack, RESULT_DECL)
{
    P_GET_UBOOL(bNewCollideActors);
    P_GET_UBOOL(bNewBlockActors);
    P_FINISH;
    if (CollideActors != static_cast<DWORD>(bNewCollideActors)) {
        FComponentReattachContext context(this);
        CollideActors = bNewCollideActors;
    }
    BlockActors = bNewBlockActors;
}

// 82396210
void AController::Spawned() { PlayerNum = GWorld->PlayerNum++; }

// what an actor stood on before it was edited
struct FSavedBase {
    AActor* Actor;
    AActor* Base;
    USkeletalMeshComponent* BaseSkelComponent;
    FName BaseBoneName{NoInit};
};
static TArray<FSavedBase> SavedBases; // 82c0c8b8

// 823201a0
void AActor::PreEditChange(UProperty* property)
{
    Super::PreEditChange(property);
    ClearComponents();
    FSavedBase saved;
    saved.Actor = this;
    saved.Base = Base;
    saved.BaseSkelComponent = BaseSkelComponent;
    saved.BaseBoneName = BaseBoneName;
    SavedBases.AddItem(saved);
}

// 82320268
void AActor::PostEditChange(UProperty* property)
{
    for (INT i = 0; i < Attached.Num(); i++)
        if (!Attached(i))
            Attached.Remove(i--);
    ForceUpdateComponents(0);

    for (INT i = 0; i < SavedBases.Num(); i++) {
        const FSavedBase saved = SavedBases(i);
        if (saved.Actor != this)
            continue;
        if (Base != saved.Base || BaseSkelComponent != saved.BaseSkelComponent || BaseBoneName != saved.BaseBoneName) {
            // leaves the old base the usual way before it goes to the new one
            AActor* const newBase = Base;
            USkeletalMeshComponent* const newComponent = BaseSkelComponent;
            const FName newBoneName = BaseBoneName;
            Base = saved.Base;
            BaseSkelComponent = saved.BaseSkelComponent;
            BaseBoneName = saved.BaseBoneName;
            SetBase(newBase, MakeVector(0.f, 0.f, 1.f), 1, nullptr, NAME_None);
            BaseSkelComponent = newComponent;
            BaseBoneName = newBoneName;
            EditorUpdateBase();
        }
        SavedBases.Remove(i);
        break;
    }
    GCallbackEvent->Send(25);
    Super::PostEditChange(property);
}

void UpdateConstraintFramesFromActor(ARB_ConstraintActor* constraint); // 8245e310

// 82320480: the console has nothing that listens to moved actors
void AActor::PostEditMove(UBOOL bFinished)
{
    if (bFinished) {
        for (FActorIterator it; it; ++it) {
            ARB_ConstraintActor* const constraint = Cast<ARB_ConstraintActor>(*it);
            if (constraint && (constraint->ConstraintActor1 == this || constraint->ConstraintActor2 == this
                    || constraint->PulleyPivotActor1 == this || constraint->PulleyPivotActor2 == this))
                UpdateConstraintFramesFromActor(constraint);
        }
    }
    for (INT i = 0; i < Components.Num(); i++) // 823b5dc8
        if (Components(i))
            Components(i)->bDirty = 1;
}

// 8236fc08
UBOOL AActor::ContainsPoint(FVector spot)
{
    for (INT i = 0; i < Components.Num(); i++) {
        UPrimitiveComponent* const component = Cast<UPrimitiveComponent>(Components(i));
        if (!component || !component->CollideActors || (component->Owner && !component->Owner->bCollideActors))
            continue;
        FCheckResult hit;
        if (!component->PointCheck(hit, spot, MakeVector(0.f, 0.f, 0.f)))
            return 1;
    }
    return 0;
}

// 8236b838
UBOOL AActor::SetRelativeLocation(FVector newLocation)
{
    if (!Base)
        return 0;
    const FVector location = TransformNormal(MakeRotationMatrix(Base->Rotation), newLocation) + Base->Location;
    if (bHardAttach && !bBlockActors) {
        RelativeLocation = newLocation;
        return GWorld->FarMoveActor(this, location, 0, 0, 1);
    }
    const UBOOL bMoved = GWorld->FarMoveActor(this, location, 0, 0, 1);
    if (Base)
        RelativeLocation = Location - Base->Location;
    return bMoved;
}

// 8236bb78
UBOOL AActor::SetRelativeRotation(FRotator newRotation)
{
    if (Base) {
        const FMatrix rotation = MakeRotationMatrix(newRotation);
        if (bHardAttach && !bBlockActors)
            RelativeRotation = MatrixRotator(rotation);
        newRotation = MatrixRotator(rotation * MakeRotationMatrix(Base->Rotation));
    }
    return SetRotation(newRotation);
}

// 8236bac8
UBOOL AActor::SetRotation(FRotator newRotation)
{
    FCheckResult hit;
    return GWorld->MoveActor(this, MakeVector(0.f, 0.f, 0.f), newRotation, 0, hit);
}

// 82372538
void AActor::AttachComponent(UActorComponent* newComponent)
{
    if (bDeleteMe || IsPendingKill() || !newComponent)
        return;
    newComponent->ConditionalAttach(GWorld->Scene, this, LocalToWorld());
    Components.AddItem(newComponent);
}

// 823bdd48: the acceleration is rounded as it is for the server, so both move alike
void AActor::AutonomousPhysics(FLOAT deltaSeconds)
{
    const auto rounded = [](FLOAT f) { return static_cast<FLOAT>(static_cast<INT>(f * 10.f)) * 0.1f; };
    Acceleration = MakeVector(rounded(Acceleration.X), rounded(Acceleration.Y), rounded(Acceleration.Z));
    if (Physics != PHYS_None)
        performPhysics(deltaSeconds);
}

// 82372d58
UBOOL AActor::eventOverRotated(FRotator& out_Desired, FRotator& out_Actual)
{
    struct {
        FRotator out_Desired, out_Actual;
        UBOOL ReturnValue;
    } parms = {out_Desired, out_Actual, 0};
    ProcessEvent(FindFunctionChecked(ENGINE_OverRotated), &parms);
    out_Desired = parms.out_Desired;
    out_Actual = parms.out_Actual;
    return parms.ReturnValue;
}

// 82372630: true when the rotation was within the limits. a negative limit counts for nothing
UBOOL AActor::ClampRotation(FRotator& out_Rot, FRotator rBase, FRotator rUpperLimits, FRotator rLowerLimits)
{
    const auto clamp = [](INT angle, INT upper, INT lower) {
        if (upper >= 0 && angle > upper)
            angle = upper;
        return lower >= 0 && angle < -lower ? -lower : angle;
    };
    FRotator wanted = Normalize(out_Rot);
    rBase = Normalize(rBase);
    const FRotator turn = Normalize(wanted - rBase);
    out_Rot = Normalize(MakeRotator(clamp(turn.Pitch, rUpperLimits.Pitch, rLowerLimits.Pitch), clamp(turn.Yaw, rUpperLimits.Yaw, rLowerLimits.Yaw),
                                    clamp(turn.Roll, rUpperLimits.Roll, rLowerLimits.Roll)) + rBase);
    if (out_Rot.Pitch == wanted.Pitch && out_Rot.Yaw == wanted.Yaw && out_Rot.Roll == wanted.Roll)
        return 1;
    eventOverRotated(wanted, out_Rot);
    return 0;
}

// 8231fef0
void AActor::FinishDestroy()
{
    ClearComponents();
    Super::FinishDestroy();
}

// 823190b0
void AActor::NetDirty(UProperty* property)
{
    if (property && property->PropertyFlags & CPF_Net)
        bNetDirty = 1;
}

// 82320148: no script runs before play starts, but for the default objects
void AActor::ProcessEvent(UFunction* function, void* parms, void* result)
{
    if (!HasBegunPlay() && !HasAnyFlags(RF_ClassDefaultObject))
        return;
    if (!GIsGarbageCollecting)
        Super::ProcessEvent(function, parms, result);
}

// 823701f8: broken code in a state stops the state, anywhere else it is only written to the log
void AActor::ProcessUndefinedNative(FFrame& Stack, void* result)
{
    if (Stack.Node && Stack.Node->IsA(UState::StaticClass()))
        bBadStateCode = 1;
    else
        Stack.Logf(NAME_Critical, TEXT("Unknown code token %02X"), Stack.Code[-1]);
}

// 82323698: the editor has switches of its own, and layers
UBOOL AActor::IsShown(const FSceneView* view) const
{
    if (!(view->Family->ShowFlags & SHOW_Editor))
        return !bHidden;
    return !bHiddenEd && !bHiddenEdGroup && (!Layer || Layer->bVisible);
}
// 82323720
UBOOL ANavigationPoint::IsShown(const FSceneView* view) const
{
    const QWORD flags = view->Family->ShowFlags;
    return (!(flags & SHOW_Editor) || flags & SHOW_NavigationNodes) && Super::IsShown(view);
}

// 8254bdf0
void UEdLayer::PostEditChange(UProperty* property)
{
    GCallbackEvent->Send(4);
    Super::PostEditChange(property);
}
