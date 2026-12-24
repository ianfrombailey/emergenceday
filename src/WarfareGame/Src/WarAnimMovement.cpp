// the pawns' animation nodes for mirroring, aiming, moving and turning on the spot.
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnScript.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"
#include "WarfareGameNames.h"

static void FindPawn(AWarPawn*& pawn, const USkeletalMeshComponent* component)
{
    if (pawn != component->Owner)
        pawn = Cast<AWarPawn>(component->Owner);
}

template <class T> static void FindNodes(UAnimNode* root, TArray<T*>& found)
{
    TArray<UAnimNode*> nodes;
    root->GetNodesByClass(nodes, T::StaticClass());
    for (INT i = 0; i < nodes.Num(); i++)
        if (T* const node = Cast<T>(nodes(i)))
            found.AddItem(node);
}

template <class T> static T* FindNode(UAnimNode* root)
{
    TArray<T*> found;
    FindNodes(root, found);
    return found.Num() ? found(0) : nullptr;
}

static UBOOL IsRelevant(const UAnimNodeSequence* sequence) { return sequence && sequence->AnimSeq && sequence->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH; }

// 82199780
void UWarAnim_Mirror_Master::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
    TransitionNodes.Empty();
    SynchNode = nullptr;
    TArray<UAnimNode*> nodes;
    meshComp->Animations->GetNodes(nodes);
    for (INT i = 0; i < nodes.Num(); i++) {
        if (UWarAnim_Mirror_TransitionBlend* const transition = Cast<UWarAnim_Mirror_TransitionBlend>(nodes(i)))
            TransitionNodes.AddItem(transition);
        else if (UAnimNodeSynch* const synch = Cast<UAnimNodeSynch>(nodes(i)))
            SynchNode = SynchNode ? SynchNode : synch;
    }
    Drive_SkelControls.Empty();
    for (INT i = 0; i < Drive_SkelControlNames.Num(); i++) {
        UAnimTree* const tree = Cast<UAnimTree>(meshComp->Animations);
        if (USkelControlBase* const control = tree ? tree->FindSkelControl(Drive_SkelControlNames(i)) : nullptr)
            AddUniqueItem(Drive_SkelControls, control);
    }
}

// 821999f8
static UWarAnim_Mirror_TransitionBlend* FindTransitionNode(const TArray<UWarAnim_Mirror_TransitionBlend*>& nodes, FName name)
{
    for (INT i = 0; i < nodes.Num(); i++)
        if (nodes(i)->NodeName == name)
            return nodes(i);
    return nullptr;
}

// 82199a60
UWarAnim_Mirror_TransitionBlend* UWarAnim_Mirror_Master::GetTransitionNode()
{
    if (WarPawnOwner && WarPawnOwner->CoverType != CT_None) {
        const bool bAimBack = WarPawnOwner->bDoing360Aiming && WarPawnOwner->SpecialMove != SM_CoverRun;
        const TCHAR* const name = WarPawnOwner->CoverType == CT_MidLevel ? (bAimBack ? TEXT("MTrans_MidCov_AimBack") : TEXT("MTrans_MidCov"))
                                                                         : (bAimBack ? TEXT("MTrans_StdCov_AimBack") : TEXT("MTrans_StdCov"));
        if (UWarAnim_Mirror_TransitionBlend* const node = FindTransitionNode(TransitionNodes, FName(name, 0, FNAME_Add, 1)))
            return node;
    }
    // the heaviest one, and of two in one branch the one further down
    UWarAnim_Mirror_TransitionBlend* best = nullptr;
    FLOAT bestWeight = ZERO_ANIMWEIGHT_THRESH;
    for (INT i = 0; i < TransitionNodes.Num(); i++) {
        UWarAnim_Mirror_TransitionBlend* const node = TransitionNodes(i);
        if (node && node->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH &&
            (!best || (bestWeight <= node->NodeTotalWeight && !best->IsChildOf(node)) || node->IsChildOf(best))) {
            best = node;
            bestWeight = node->NodeTotalWeight;
        }
    }
    return best;
}

// 82199bc8: the heaviest custom animation of the slots
static UAnimNodeSequence* GetHeaviestSequence(const TArray<UWarAnim_Slot*>& slots)
{
    UAnimNodeSequence* best = nullptr;
    for (INT i = 0; i < slots.Num(); i++) {
        if (!slots(i) || slots(i)->CustomChildIndex <= 0)
            continue;
        UAnimNodeSequence* const sequence = Cast<UAnimNodeSequence>(slots(i)->Children(slots(i)->CustomChildIndex).Anim);
        if (sequence && (!best || best->NodeTotalWeight < sequence->NodeTotalWeight))
            best = sequence;
    }
    return best;
}

// 82199c68: mirrors the body in the middle of a transition animation, or at once when none plays
void UWarAnim_Mirror_Master::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    Super::TickAnim(deltaSeconds, totalWeight);
    AWarPawn* const pawn = WarPawnOwner;
    // out of cover the body is never mirrored
    const bool bForceOff = bForceMirrorTransitionAnimInCover && pawn && pawn->CoverType == CT_None && pawn->SpecialMove == SM_None;
    if (bForceOff && pawn->bWantsToBeMirrored)
        pawn->eventSetMirroredSide(0);

    if (!bPlayingTransition) {
        const UBOOL bWanted = pawn ? pawn->bWantsToBeMirrored : bEditorMirrored;
        if (static_cast<UBOOL>(bIsMirrored) == bWanted)
            return;
        UWarAnim_Mirror_TransitionBlend* const transition = GetTransitionNode();
        const bool bTransition = transition && transition->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH;
        const UAnimNodeSequence* master = SynchNode ? SynchNode->GetMasterNodeOfGroup(GroupName) : nullptr;
        if (BodyStanceNodes.Num() > 0)
            master = GetHeaviestSequence(BodyStanceNodes);
        if (!(bForceOff && !bWanted) && !IsRelevant(master) && !bTransition)
            return;
        bPlayingTransition = 1;
        bPendingIsMirrored = bWanted;
        bToggledMirrorStatus = 0;
        if (WarPawnOwner)
            WarPawnOwner->bDoingMirrorTransition = 1;
        if (bTransition && !BodyStanceNodes.Num() && !IsRelevant(master)) {
            if (SynchNode)
                SynchNode->ForceRelativePosition(GroupName, 0.f);
            const FLOAT blendTime = BlendInTime;
            transition->Children(1).bMirrorSkeleton = 0;
            for (INT i = 0; i < transition->SeqNodes.Num(); i++)
                transition->SeqNodes(i)->PlayAnim(0, transition->SeqNodes(i)->Rate, 0.f);
            transition->SetBlendTarget(1.f, blendTime);
            bDelayUntilMasterRelevant = 1;
        }
        BlendDriveControlsOut();
        return;
    }

    const bool bAbort = bForceOff && !bPendingIsMirrored;
    UAnimNodeSequence* master = SynchNode ? SynchNode->GetMasterNodeOfGroup(GroupName) : nullptr;
    if (BodyStanceNodes.Num() > 0)
        master = GetHeaviestSequence(BodyStanceNodes);
    const UBOOL bRelevantMaster = IsRelevant(master);
    if (!bAbort && bDelayUntilMasterRelevant) {
        if (!bRelevantMaster)
            return;
        bDelayUntilMasterRelevant = 0;
    }
    const bool bFullWeight = bRelevantMaster && !(master->NodeTotalWeight < FULL_ANIMWEIGHT_THRESH);
    const FLOAT timeLeft = bRelevantMaster && master->bPlaying ? master->GetTimeLeft() : 0.f;
    const bool bDone = !bRelevantMaster || bAbort || timeLeft < 0.0001 || !master->bPlaying;

    if (!bToggledMirrorStatus) {
        bool bControlsOut = true;
        if (!bAbort)
            for (INT i = 0; i < Drive_SkelControls.Num(); i++)
                if (Drive_SkelControls(i)->ControlStrength > ZERO_ANIMWEIGHT_THRESH)
                    bControlsOut = false;
        if (bControlsOut && (bFullWeight || bDone)) {
            bToggledMirrorStatus = 1;
            for (INT i = 0; i < TransitionNodes.Num(); i++)
                TransitionNodes(i)->Children(1).bMirrorSkeleton = 1;
            for (INT i = 0; i < BodyStanceNodes.Num(); i++) {
                FAnimBlendChild& child = BodyStanceNodes(i)->Children(BodyStanceNodes(i)->CustomChildIndex);
                child.bMirrorSkeleton = !child.bMirrorSkeleton;
            }
            Children(0).bMirrorSkeleton = bPendingIsMirrored;
            bIsMirrored = bPendingIsMirrored;
            if (WarPawnOwner && WarPawnOwner->bIsMirrored != bIsMirrored) {
                WarPawnOwner->bIsMirrored = bIsMirrored;
                WarPawnOwner->ProcessEvent(WarPawnOwner->FindFunctionChecked(WARFAREGAME_OnMirroredNotify), nullptr);
            }
        }
    }
    if (!bToggledMirrorStatus)
        return;
    const bool bNearEnd = bRelevantMaster && !(timeLeft > BlendOutTime);
    if (!bLockBlendOut && !bBlendingOut && (bNearEnd || bDone)) {
        bBlendingOut = 1;
        BlendOutTimeToGo = bRelevantMaster ? timeLeft : 0.f;
        BlendTransitionOut(BlendOutTimeToGo);
    }
    if (!bLockBlendOut && bDone) {
        bPlayingTransition = 0;
        bBlendingOut = 0;
        if (WarPawnOwner) {
            WarPawnOwner->bDoingMirrorTransition = 0;
            if (WarPawnOwner->bCanDo360AimingInCover)
                WarPawnOwner->UpdateAimOffset(WarPawnOwner->AimOffsetPct, 0.f);
        }
    }
}

// 8219a308
void UWarAnim_Mirror_Master::BlendDriveControlsOut()
{
    for (INT i = 0; i < Drive_SkelControls.Num(); i++) {
        Drive_SkelControls(i)->BlendOutTime = BlendInTime;
        Drive_SkelControls(i)->SetSkelControlActive(0);
    }
}

// 8219a3b0
void UWarAnim_Mirror_Master::BlendTransitionOut(FLOAT blendTime)
{
    for (INT i = 0; i < TransitionNodes.Num(); i++)
        TransitionNodes(i)->SetBlendTarget(0.f, blendTime);
    for (INT i = 0; i < Drive_SkelControls.Num(); i++) {
        Drive_SkelControls(i)->BlendInTime = BlendOutTime;
        Drive_SkelControls(i)->SetSkelControlActive(1);
    }
    if (WarPawnOwner)
        WarPawnOwner->ProcessEvent(WarPawnOwner->FindFunctionChecked(WARFAREGAME_OnMirrorBlendOutNotify), nullptr);
}

// 8219a4f8
void UWarAnim_Mirror_Master::MirrorBodyStanceNode(UWarAnim_Slot* slotNode, UBOOL bBeginTransition, UBOOL bMirrorAnimation)
{
    if (!slotNode)
        return;
    if (!bBeginTransition) {
        for (INT i = 0; i < BodyStanceNodes.Num(); i++)
            if (BodyStanceNodes(i) == slotNode)
                BodyStanceNodes.Remove(i--);
        return;
    }
    slotNode->Children(slotNode->CustomChildIndex).bMirrorSkeleton = bMirrorAnimation;
    AddUniqueItem(BodyStanceNodes, slotNode);
    if (bPlayingTransition) {
        BlendDriveControlsOut();
        const UBOOL bWanted = WarPawnOwner ? WarPawnOwner->bWantsToBeMirrored : bEditorMirrored;
        if (static_cast<UBOOL>(bPendingIsMirrored) != bWanted) {
            bPendingIsMirrored = bWanted;
            bToggledMirrorStatus = 0;
        }
    }
}

// 8219a688
void UWarAnim_Mirror_TransitionBlend::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    SeqNodes.Empty();
    if (Children(1).Anim)
        Children(1).Anim->GetAnimSeqNodes(SeqNodes);
}

// 8219d6f0
void UWarAnim_AimOffset::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
    MirrorNode = FindNode<UWarAnim_Mirror_Master>(meshComp->Animations);
}

// 8219d7f0 and 8219d840
UBOOL UWarAnim_AimOffset::CanBlendOutFrom() { return !Children(0).Anim || Children(0).Anim->CanBlendOutFrom(); }
UBOOL UWarAnim_AimOffset::CanBlendTo() { return !Children(0).Anim || Children(0).Anim->CanBlendTo(); }

// 8219d890: a node that keeps its own aim counts the turn offset twice
FVector2D UWarAnim_AimOffset::GetAim()
{
    FVector2D aim;
    if (!WarPawnOwner || (bOnlyUpdateIn360Aiming && !WarPawnOwner->bDoing360Aiming)) {
        aim.X = TurnInPlaceOffset + Aim.X;
        aim.Y = Aim.Y;
    } else {
        Aim = WarPawnOwner->AimOffsetPct;
        aim = Aim;
    }
    aim.X += TurnInPlaceOffset;
    const bool bMirrored = bIsMirrorTransition ? !(MirrorNode && MirrorNode->bPendingIsMirrored) : MirrorNode && MirrorNode->bIsMirrored;
    if (bMirrored)
        aim.X = -aim.X;
    return aim;
}

// 8219d988: a jump of the aim to the other side is taken in steps
void UWarAnim_AimOffset::PostAimProcessing(FVector2D& aim)
{
    if (!bJustBecameRelevant && WarPawnOwner && !WarPawnOwner->bDoingMirrorTransition) {
        if (LastAimX != 0.f && std::fabs(aim.X - LastAimX) > 1.f)
            bInterpolating = 1;
        if (bInterpolating) {
            const FLOAT deltaTime = GWorld->GetWorldInfo()->DeltaSeconds;
            aim.X = FInterpTo(LastAimX, aim.X, deltaTime, InterpSpeed);
            if (!(std::fabs(aim.X - LastAimX) > 0.0001))
                bInterpolating = 0;
        }
    }
    LastAimX = aim.X;
}

// 8219da80
void UWarAnim_BlendAnimsByAim::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    const FName names[9] = {AnimName_LU, AnimName_LC, AnimName_LD, AnimName_CU, AnimName_CC, AnimName_CD, AnimName_RU, AnimName_RC, AnimName_RD};
    for (INT i = 0; i < 9; i++)
        Anims(i).AnimName = names[i];
    Super::InitAnim(meshComp, parent);
    CheckAnimsUpToDate();
    FindPawn(WarPawnOwner, meshComp);
}

// 8219dba0
FVector2D UWarAnim_BlendAnimsByAim::GetAim()
{
    if (WarPawnOwner) {
        Aim.X = WarPawnOwner->bIsMirrored ? -WarPawnOwner->AimOffsetPct.X : WarPawnOwner->AimOffsetPct.X;
        Aim.Y = WarPawnOwner->AimOffsetPct.Y;
    }
    return Aim;
}

// 8219dbe8: weights the four animations around the aim. the list goes left, centre, right, each up, centre, down.
void UWarAnim_BlendAnimsByAim::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        const FVector2D aim = NormalizeAim(GetAim(), AngleOffset, HorizontalRange, VerticalRange);
        const INT column = aim.X < 0.f ? 0 : 3;
        const INT row = aim.Y < 0.f ? 1 : 0;
        const FLOAT right = aim.X < 0.f ? aim.X + 1.f : aim.X;
        const FLOAT up = aim.Y < 0.f ? aim.Y + 1.f : aim.Y;
        for (INT i = 0; i < 9; i++)
            Anims(i).Weight = 0.f;
        Anims(column + row).Weight = (1.f - right) * up;
        Anims(column + row + 1).Weight = (1.f - right) * (1.f - up);
        Anims(column + 3 + row).Weight = right * up;
        Anims(column + 3 + row + 1).Weight = right * (1.f - up);
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219e070, 8219e0a8 and 8219e0e8
FLOAT UWarAnim_BlendAnimsByAim::GetSliderPosition(INT sliderIndex, INT valueIndex) { return valueIndex == 0 ? Aim.X * 0.5f + 0.5f : Aim.Y * -0.5f + 0.5f; }
void UWarAnim_BlendAnimsByAim::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    if (valueIndex == 0)
        Aim.X = (newValue - 0.5f) * 2.f;
    else
        Aim.Y = (newValue - 0.5f) * -2.f;
}
// 8219e0e8
FString UWarAnim_BlendAnimsByAim::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%0.2f,%0.2f"), Aim.X, Aim.Y); }

// the way the pawn moves over the ground: its own velocity or the one of the animation, whichever is faster
static FVector GetMoveDirection(const AActor* owner, const USkeletalMeshComponent* component)
{
    FVector velocity = owner->Velocity;
    const FVector rootMotion = component ? component->RootMotionVelocity : FVector{};
    if (std::sqrt(velocity.X * velocity.X + velocity.Y * velocity.Y) < std::sqrt(rootMotion.X * rootMotion.X + rootMotion.Y * rootMotion.Y))
        velocity = rootMotion;
    velocity.Z = 0.f;
    return IsNearlyZero(velocity) ? FVector{} : SafeNormal(velocity);
}

static FVector GetFlatForward(const FRotator& rotation)
{
    FVector forward = MatrixRow(MakeRotationMatrix(rotation), 0);
    forward.Z = 0.f;
    return SafeNormal(forward);
}

// 8219ed68
void UWarAnim_ReverseByDirection::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
}

// 8219edc8: plays backwards for a pawn that moves to its left
void UWarAnim_ReverseByDirection::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        if (WarPawnOwner) {
            const FVector direction = GetMoveDirection(WarPawnOwner, SkelComponent);
            if (direction != FVector{}) {
                const FVector forward = GetFlatForward(WarPawnOwner->Rotation);
                bReversed = Dot(SafeNormal(MakeVector(forward.Y, -forward.X, 0.f)), direction) > 0.f;
            }
        }
        UBOOL bBackward = bInvertDirection ? !bReversed : bReversed;
        if (WarPawnOwner && WarPawnOwner->bIsMirrored)
            bBackward = !bBackward;
        Rate = bBackward ? -std::fabs(Rate) : std::fabs(Rate);
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219f128, 8219f130 and 8219f160
FLOAT UWarAnim_ReverseByDirection::GetSliderPosition(INT sliderIndex, INT valueIndex) { return SliderPosition; }
void UWarAnim_ReverseByDirection::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    SliderPosition = newValue;
    bReversed = newValue >= 0.5f;
}
// 8219f160
FString UWarAnim_ReverseByDirection::GetSliderDrawValue(INT sliderIndex) { return Printf(SliderPosition < 0.5f ? TEXT("Forward") : TEXT("Reversed")); }

// 8219f1c0
void UWarAnim_BlendAnimsByDirection::OnBecomeRelevant()
{
    Super::OnBecomeRelevant();
    bInterpolateWeights = 0;
}

// 8219f218: forward, backward, left and right, weighted by the angle of the movement
void UWarAnim_BlendAnimsByDirection::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        if (const AActor* const owner = SkelComponent->Owner) {
            const FVector direction = GetMoveDirection(owner, SkelComponent);
            if (direction != FVector{}) {
                const FVector forward = GetFlatForward(owner->Rotation);
                const FLOAT cosine = Dot(forward, direction);
                DirAngle = static_cast<FLOAT>(std::acos(static_cast<DOUBLE>(cosine < -1.f ? -1.f : cosine < 1.f ? cosine : 1.f)));
                if (Dot(SafeNormal(MakeVector(forward.Y, -forward.X, 0.f)), direction) < 0.f)
                    DirAngle = -DirAngle;
            }
        }
        constexpr DOUBLE halfPi = 1.5707963267948966;
        const DOUBLE quarters = std::fabs(DirAngle) / halfPi;
        FLOAT weights[4] = {};
        const INT main = std::fabs(DirAngle) > halfPi ? 1 : 0;
        weights[main] = static_cast<FLOAT>(main ? quarters - 1.0 : 1.0 - quarters);
        weights[DirAngle > 0.f ? 2 : 3] = 1.f - weights[main];
        if (!bInterpolateWeights) {
            bInterpolateWeights = 1;
            for (INT i = 0; i < 4; i++)
                Anims(i).Weight = weights[i];
        } else {
            FLOAT sum = 0.f, bestWeight = 0.f;
            INT best = 0;
            for (INT i = 0; i < 4; i++) {
                Anims(i).Weight = FInterpTo(Anims(i).Weight, weights[i], deltaSeconds, BlendSpeed);
                sum += Anims(i).Weight;
                if (Anims(i).Weight > bestWeight) {
                    best = i;
                    bestWeight = Anims(i).Weight;
                }
            }
            // the heaviest takes up what is missing to 1
            Anims(best).Weight = 1.f - (sum - Anims(best).Weight);
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219f750, 8219f770 and 8219f790
FLOAT UWarAnim_BlendAnimsByDirection::GetSliderPosition(INT sliderIndex, INT valueIndex) { return DirAngle * 0.31830987f * 0.5f + 0.5f; }
void UWarAnim_BlendAnimsByDirection::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) { DirAngle = (newValue - 0.5f) * 6.2831853f; }
// 8219f790
FString UWarAnim_BlendAnimsByDirection::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%3.2f%c"), DirAngle * 57.29578f, 0xb0); }

// 8219d5b8
void UWarAnim_DirectionalMove2Idle::PlayTransition(FName transitionName, FLOAT startTime)
{
    for (INT i = 0; i < DTransList.Num(); i++) {
        const FDTransInfo& info = DTransList(i);
        if (info.TransitionName != transitionName)
            continue;
        Anims(0).AnimName = info.AnimName_Fd;
        Anims(1).AnimName = info.AnimName_Bd;
        Anims(2).AnimName = info.AnimName_Lt;
        Anims(3).AnimName = info.AnimName_Rt;
        CheckAnimsUpToDate();
        PlayAnim(0, Rate, startTime);
        RootBoneOption[0] = RBA_Translate;
        RootBoneOption[1] = RBA_Translate;
        return;
    }
}

// 8219c320, 8219c350 and 8219c380
FLOAT UWarAnim_MovementNode::GetSliderPosition(INT sliderIndex, INT valueIndex) { return Speed / (Movements(Movements.Num() - 1).BaseSpeed * 1.5f); }
void UWarAnim_MovementNode::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) { Speed = Movements(Movements.Num() - 1).BaseSpeed * 1.5f * newValue; }
FString UWarAnim_MovementNode::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%3.2f"), Speed); }

// 8219c3c8
void UWarAnim_MovementNode::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
    CacheNodes();
}

// 8219c430: the first two movements are idle and the transition to it
void UWarAnim_MovementNode::CacheNodes()
{
    if (!SkelComponent || !SkelComponent->Animations)
        return;
    SynchNode = nullptr;
    TArray<UAnimNodeSynch*> synchNodes;
    FindNodes(SkelComponent->Animations, synchNodes);
    for (INT i = 0; i < synchNodes.Num() && !SynchNode; i++)
        if (synchNodes(i)->NodeName == Name_SynchNode)
            SynchNode = synchNodes(i);
    TransitionNodes.Empty();
    if (Children(1).Anim)
        FindNodes(Children(1).Anim, TransitionNodes);
    for (INT i = 2; i < Movements.Num(); i++) {
        Movements(i).SeqNodes.Empty();
        if (i < Children.Num() && Children(i).Anim)
            Children(i).Anim->GetAnimSeqNodes(Movements(i).SeqNodes, Name_SynchGroupName);
    }
    GroupRelPos = SynchNode ? SynchNode->GetRelativePosition(Name_SynchGroupName) : 0.f;
}

// 8219c6e0: the transition for this point of the walk cycle, or the one passed since the last frame
FTransInfo* UWarAnim_MovementNode::FindTransition(TArray<FTransInfo>& transitions)
{
    const UAnimNodeSequence* const master = SynchNode ? SynchNode->GetMasterNodeOfGroup(Name_SynchGroupName) : nullptr;
    const FLOAT position = FindGroupRelativePosition(master, GroupRelPos);
    for (INT i = 0; i < transitions.Num(); i++) {
        const FVector2D& range = transitions(i).Range;
        // a range can go over the end of the cycle
        if (range.X <= range.Y ? range.X <= position && position <= range.Y : range.X <= position || position <= range.Y)
            return &transitions(i);
    }
    const FLOAT previous = master ? FindGroupRelativePosition(master, PrevGroupRelPos) : 0.f;
    for (INT i = 0; i < transitions.Num(); i++) {
        const FVector2D& range = transitions(i).Range;
        bool bStart, bEnd;
        if (previous <= position) {
            bStart = previous <= range.X && range.X <= position;
            bEnd = previous <= range.Y && range.Y <= position;
        } else {
            bStart = previous <= range.X || range.X <= position;
            bEnd = previous <= range.Y || range.Y <= position;
        }
        if (bStart || bEnd)
            return &transitions(i);
    }
    return nullptr;
}

// the part 8219c898 and 8219ca30 share
static void AlertWeapon(AWarPawn* pawn, const FTransInfo* info)
{
    if (info->bForcePlayerToAim && pawn) {
        FLOAT time = pawn->AimTimeAfterFiring;
        pawn->ProcessEvent(pawn->FindFunctionChecked(WARFAREGAME_SetWeaponAlert), &time);
    }
}

// 8219c898
void UWarAnim_MovementNode::PlayTransition(FTransInfo* info)
{
    LastTransInfo = info;
    bPlayingTransitionToIdle = 1;
    SetActiveChild(1, (1.f - Children(1).Weight) * info->BlendTime);
    FLOAT startTime = 0.f;
    if (info->bAdjustAnimPos && SynchNode) {
        if (UAnimNodeSequence* const master = SynchNode->GetMasterNodeOfGroup(Name_SynchGroupName)) {
            const FLOAT position = FindGroupRelativePosition(master, GroupRelPos);
            const FLOAT length = master->GetAnimPlaybackLength();
            startTime = static_cast<FLOAT>(std::fmod(static_cast<DOUBLE>(position - info->Range.X), 1.0)) * length;
        }
    }
    for (INT i = 0; i < TransitionNodes.Num(); i++)
        if (TransitionNodes(i))
            TransitionNodes(i)->PlayTransition(info->TransName, startTime);
    if (SkelComponent)
        SkelComponent->RootMotionMode = RMM_Velocity;
    AlertWeapon(WarPawnOwner, info);
}

// 8219ca30: back to a transition that was still blending out
void UWarAnim_MovementNode::KeepTransition(const FTransInfo* info)
{
    bPlayingTransitionToIdle = 1;
    SetActiveChild(1, (1.f - Children(1).Weight) * info->BlendTime);
    if (SkelComponent)
        SkelComponent->RootMotionMode = RMM_Velocity;
    AlertWeapon(WarPawnOwner, info);
}

// 8219cb00
UBOOL UWarAnim_MovementNode::IsTransitionEnding(FLOAT timeLeft)
{
    for (INT i = 0; i < TransitionNodes.Num(); i++) {
        const UWarAnim_DirectionalMove2Idle* const node = TransitionNodes(i);
        if (node && (!node->bPlaying || (node->AnimSeq && node->AnimSeq->SequenceLength - node->CurrentTime <= timeLeft)))
            return 1;
    }
    return 0;
}

// 8219cb70
void UWarAnim_MovementNode::StopTransition(UBOOL bKeepMoving)
{
    if (WarPawnOwner)
        WarPawnOwner->ProcessEvent(WarPawnOwner->FindFunctionChecked(WARFAREGAME_Move2IdleTransitionFinished), nullptr);
    if (!bKeepMoving) {
        if (WarPawnOwner) {
            WarPawnOwner->Acceleration = {};
            WarPawnOwner->Velocity = {};
        }
        LastTransInfo = nullptr;
        SetActiveChild(0, (1.f - Children(0).Weight) * TransitionBlendOutTime);
    }
    bPlayingTransitionToIdle = 0;
}

// 8219cca8: the speed over the ground, or the one the pawn wants to reach
FLOAT UWarAnim_MovementNode::CalcSpeed()
{
    if (!WarPawnOwner)
        return Speed;
    if (SpeedType == 0) {
        const FVector& velocity = WarPawnOwner->Velocity;
        const FLOAT speed = std::sqrt(velocity.X * velocity.X + velocity.Y * velocity.Y);
        const FVector rootMotion = SkelComponent ? SkelComponent->RootMotionVelocity : FVector{};
        const FLOAT rootSpeed = std::sqrt(rootMotion.X * rootMotion.X + rootMotion.Y * rootMotion.Y);
        return speed - rootSpeed < 0.f ? rootSpeed : speed;
    }
    if (SpeedType == 1 && !IsNearlyZero(WarPawnOwner->Acceleration))
        return WarPawnOwner->GroundSpeed * WarPawnOwner->MaxSpeedModifier();
    return 0.f;
}

// 8219cdf0
void UWarAnim_MovementNode::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    PrevGroupRelPos = GroupRelPos;
    GroupRelPos = SynchNode ? SynchNode->GetRelativePosition(Name_SynchGroupName) : 0.f;
    const bool bWeighted = totalWeight > ZERO_ANIMWEIGHT_THRESH;
    if (!bWeighted && !bPlayingTransitionToIdle) {
        Super::TickAnim(deltaSeconds, totalWeight);
        return;
    }
    const FLOAT speed = CalcSpeed();
    AWarPawn* const pawn = WarPawnOwner;
    const bool bStopping = pawn && (pawn->SpecialMove == SM_Run2Idle || pawn->SpecialMove == SM_Walk2Idle);
    bool bPickMovement = true;

    if (bShouldHandleTransitions && bStopping && !bPlayingTransitionToIdle && bWeighted) {
        TArray<FTransInfo>& transitions = Movements(pawn->SpecialMove == SM_Walk2Idle ? 2 : 3).Move2IdleTransitions;
        bPickMovement = false;
        if (transitions.Num() <= 0) {
            StopTransition(0);
        } else {
            FTransInfo* const info = FindTransition(transitions);
            const bool bBlendingOut = Children(1).Weight > ZERO_ANIMWEIGHT_THRESH;
            const bool bFullWeight = !(NodeTotalWeight < FULL_ANIMWEIGHT_THRESH);
            const FTransInfo* const last = static_cast<FTransInfo*>(LastTransInfo);
            if (bBlendingOut && last && Children(1).Weight > TransWeightResumeTheshold && !IsTransitionEnding((last->BlendTime + TransitionBlendOutTime) * 4.f)) {
                KeepTransition(last);
            } else if (info && info->bNoTransitionAnim) {
                StopTransition(0);
                if (info->BlendTime > 0.f)
                    SetActiveChild(0, (1.f - Children(0).Weight) * info->BlendTime);
            } else if (info && bFullWeight && !bBlendingOut) {
                PlayTransition(info);
            } else {
                LastTransInfo = nullptr;
                bPickMovement = true;
            }
        }
    } else if (bPlayingTransitionToIdle) {
        if (IsTransitionEnding(TransitionBlendOutTime)) {
            StopTransition(0);
            SynchNode->ForceRelativePosition(Name_SynchGroupName, MoveCycleFirstStepStartPosition);
            bPickMovement = false;
        } else {
            // a pawn that leaves its place in cover does not finish the stop
            const bool bLeavingCover = pawn && pawn->CoverType != CT_None && pawn->CurrentLink && pawn->CurrentSlotIdx >= 0 &&
                                       (pawn->CoverAction != CA_Default || pawn->CurrentSlotDirection != CD_Default);
            if (!bLeavingCover && bStopping && (pawn->bForceMaxAccel || (pawn->Mesh && pawn->Mesh->RootMotionMode != RMM_Ignore)) &&
                GWorld->GetTimeSeconds() - pawn->LastBumpTime < 0.33f) {
                pawn->bForceMaxAccel = 0;
                if (pawn->Mesh && bWeighted)
                    pawn->Mesh->RootMotionMode = RMM_Ignore;
            }
            if (bStopping && !bLeavingCover)
                bPickMovement = false;
            else
                StopTransition(!bLeavingCover);
        }
    }

    if (bPickMovement) {
        INT movement = 0;
        if (speed > 0.0001 && !(pawn && pawn->bPlayedDeath)) {
            FLOAT scale = 1.f;
            if (bScaleConstraintsByBaseSpeed && pawn) {
                scale = pawn->GroundSpeed * 0.0033333334f;
                scale = scale < 0.5f ? 0.5f : scale < 2.f ? scale : 2.f;
            }
            movement = Movements.Num() - 1;
            for (INT i = Movements.Num() - 1; i > 2; i--) {
                const FLOAT slower = Movements(i - 1).BaseSpeed * scale;
                if (speed <= (Movements(i).BaseSpeed * scale - slower) * BlendDownPerc + slower)
                    movement = i - 1;
            }
            if (pawn && pawn->SpecialMove == SM_StdLvlSwatTurn && movement > 2)
                movement = 4;
        }
        if (movement != ActiveChildIndex && (ActiveChildIndex < 0 || !Children(ActiveChildIndex).Anim || Children(ActiveChildIndex).Anim->CanBlendOutFrom())) {
            FLOAT time = 0.f;
            if (bWeighted && !bJustBecameRelevant)
                time = movement < 2 ? TransitionBlendOutTime : ActiveChildIndex < 2 ? IdleBlendOutTime : movement < ActiveChildIndex ? BlendDownTime : BlendUpTime;
            if (ActiveChildIndex < 2 && movement >= 2 && SynchNode && Name_SynchGroupName != NAME_None) {
                // the first step starts at its own place of the cycle
                const UAnimNodeSequence* const master = SynchNode->GetMasterNodeOfGroup(Name_SynchGroupName);
                if (!master || !(master->NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH))
                    SynchNode->ForceRelativePosition(Name_SynchGroupName, MoveCycleFirstStepStartPosition);
            }
            SetActiveChild(movement, (1.f - Children(movement).Weight) * time);
        }
    }

    if (bScaleAnimationsPlayRateBySpeed) {
        for (INT i = 2; i < Movements.Num(); i++) {
            FMovementDef& movement = Movements(i);
            if (movement.SeqNodes.Num() > 0 && movement.BaseSpeed > 0.f)
                for (INT k = 0; k < movement.SeqNodes.Num(); k++)
                    movement.SeqNodes(k)->Rate = speed / movement.BaseSpeed;
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219f7e8
void UWarAnim_TurnInPlace::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
    PlayerNodes.Empty(PlayerNodes.Num());
    FindNodes(this, PlayerNodes);
    OffsetNodes.Empty(OffsetNodes.Num());
    FindNodes(meshComp->Animations, OffsetNodes);
}

// 8219fa88
UBOOL UWarAnim_TurnInPlace::CanBlendOutFrom() { return !(NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH) || !bDelayBlendOutToPlayAnim || !bPlayingTurnTransition; }

static UWarAnim_TurnInPlace_Player* GetPlayer(const TArray<UWarAnim_TurnInPlace_Player*>& nodes)
{
    for (INT i = 0; i < nodes.Num(); i++)
        if (nodes(i) && nodes(i)->AnimSeq)
            return nodes(i);
    return nullptr;
}

// 8219fac8: the feet stay where they are while the pawn turns, until the angle is worth a turn animation
void UWarAnim_TurnInPlace::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    const INT yaw = WarPawnOwner ? WarPawnOwner->Rotation.Yaw : LastPawnYaw;
    PawnRotationRate = 0.f;
    if (!WarPawnOwner || !WarPawnOwner->bCanDoTurnInPlaceAnim || !(totalWeight > ZERO_ANIMWEIGHT_THRESH)) {
        if (YawOffset) {
            YawOffset = 0;
            for (INT i = 0; i < OffsetNodes.Num(); i++)
                if (OffsetNodes(i))
                    OffsetNodes(i)->TurnInPlaceOffset = 0.f;
        }
        if (bPlayingTurnTransition) {
            bPlayingTurnTransition = 0;
            SetBlendTarget(0.f, 0.f);
        }
    } else {
        if (bInitialized) {
            const INT delta = NormalizeAxis(yaw - LastPawnYaw);
            YawOffset += delta;
            PawnRotationRate = delta / deltaSeconds;
        }
        UWarAnim_TurnInPlace_Player* const player = GetPlayer(PlayerNodes);
        bool bCanSwitch = false;
        if (bPlayingTurnTransition) {
            if (player) {
                YawOffset -= static_cast<INT>(std::floor(RotTransitions(CurrentTransitionIndex).RotationOffset / player->GetAnimPlaybackLength() * deltaSeconds));
                const FLOAT length = player->AnimSeq->SequenceLength;
                if (!player->bPlaying || length - player->CurrentTime <= TransitionBlendTime) {
                    if (Child2WeightTarget != 0.f)
                        SetBlendTarget(0.f, length - player->CurrentTime);
                    if (!(Child2Weight > ZERO_ANIMWEIGHT_THRESH)) {
                        bPlayingTurnTransition = 0;
                        YawOffset = NormalizeAxis(YawOffset);
                    }
                }
                bCanSwitch = length > 0.f && player->CurrentTime / length < 0.5f;
            } else {
                SetBlendTarget(0.f, 0.f);
                bPlayingTurnTransition = 0;
            }
        }
        if (!bPlayingTurnTransition || bCanSwitch) {
            const FLOAT offset = static_cast<FLOAT>(NormalizeAxis(YawOffset));
            FLOAT timeLeft = 0.f;
            if (bPlayingTurnTransition && player)
                timeLeft = (1.f - player->GetNormalizedPosition()) * player->GetAnimPlaybackLength();
            const FLOAT predicted = PawnRotationRate * timeLeft + offset;
            INT best = -1;
            FLOAT bestOffset = 0.f;
            for (INT i = 0; i < RotTransitions.Num(); i++) {
                const FLOAT turn = RotTransitions(i).RotationOffset;
                if (turn * offset >= 0.f && std::fabs(turn) - TransitionThresholdAngle < std::fabs(predicted) && (best == -1 || std::fabs(bestOffset) < std::fabs(turn))) {
                    best = i;
                    bestOffset = turn;
                }
            }
            if (best != -1 && bCanSwitch) {
                // a longer turn to the same side goes on from where the shorter one is
                const FLOAT current = RotTransitions(CurrentTransitionIndex).RotationOffset;
                if (current * bestOffset > 0.f && CurrentTransitionIndex != best &&
                    (std::fabs(current) <= std::fabs(bestOffset) || std::fabs(predicted) < TransitionThresholdAngle + std::fabs(bestOffset))) {
                    const FLOAT position = player ? player->CurrentTime : 0.f;
                    CurrentTransitionIndex = best;
                    for (INT i = 0; i < PlayerNodes.Num(); i++) {
                        PlayerNodes(i)->PlayTransition(RotTransitions(best).TransName);
                        PlayerNodes(i)->SetPosition(position, 0);
                    }
                }
            } else if (best != -1) {
                CurrentTransitionIndex = best;
                bPlayingTurnTransition = 1;
                bRootRotInitialized = 0;
                SetBlendTarget(1.f, TransitionBlendTime);
                for (INT i = 0; i < PlayerNodes.Num(); i++)
                    PlayerNodes(i)->PlayTransition(RotTransitions(best).TransName);
            }
        }
    }
    if (WarPawnOwner) {
        LastPawnYaw = yaw;
        bInitialized = 1;
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 821a0118
void UWarAnim_TurnInPlace::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    Super::GetBoneAtoms(atoms, desiredBones, rootMotionDelta, bHasRootMotion);
    if (OffsetNodes.Num() > 0) {
        RelativeOffset = YawOffset * NodeTotalWeight * (1.f / 16384.f);
        for (INT i = 0; i < OffsetNodes.Num(); i++)
            if (OffsetNodes(i))
                OffsetNodes(i)->TurnInPlaceOffset = RelativeOffset;
    }
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}

// 821a0290, 821a02c0 and 821a0318
FLOAT UWarAnim_TurnInPlace::GetSliderPosition(INT sliderIndex, INT valueIndex) { return YawOffset * (1.f / 131072.f) + 0.5f; }
void UWarAnim_TurnInPlace::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) { YawOffset = static_cast<INT>(std::ceil((newValue - 0.5f) * 131072.f)); }
// 821a0318
FString UWarAnim_TurnInPlace::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("Yaw Offset: %d"), YawOffset); }

// 821a06f8
void UWarAnim_TurnInPlace_Player::PlayTransition(FName transitionName)
{
    for (INT i = 0; i < TIP_Transitions.Num(); i++) {
        if (TIP_Transitions(i).TransName != transitionName)
            continue;
        if (AnimSeqName != TIP_Transitions(i).AnimName)
            SetAnim(TIP_Transitions(i).AnimName);
        PlayAnim(0, Rate, 0.f);
        return;
    }
}

// 821a0358
void UWarAnim_TurnInPlace_Rotator::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    TurnInPlaceNode = FindNode<UWarAnim_TurnInPlace>(this);
}

// 821a0468: turns the root back by the angle the feet are behind
void UWarAnim_TurnInPlace_Rotator::GetBoneAtoms(TArray<FBoneAtom>& atoms, const TArray<BYTE>& desiredBones, FBoneAtom& rootMotionDelta, INT& bHasRootMotion)
{
    if (GetCachedResults(atoms, rootMotionDelta, bHasRootMotion))
        return;
    Super::GetBoneAtoms(atoms, desiredBones, rootMotionDelta, bHasRootMotion);
    if (!TurnInPlaceNode || !TurnInPlaceNode->YawOffset)
        return;
    const INT yaw = static_cast<INT>(std::ceil(TurnInPlaceNode->NodeTotalWeight / NodeTotalWeight * TurnInPlaceNode->YawOffset));
    if (!yaw)
        return;
    const FQuat meshRotation = MatrixQuat(MakeRotationMatrix(SkelComponent->SkeletalMesh->RotOrigin));
    const FQuat turn = MatrixQuat(MakeRotationMatrix({0, -yaw, 0}));
    atoms(0).Rotation = Inverse(meshRotation) * (turn * (meshRotation * atoms(0).Rotation));
    NormalizeQuat(atoms(0).Rotation);
    SaveCachedResults(atoms, rootMotionDelta, bHasRootMotion);
}
