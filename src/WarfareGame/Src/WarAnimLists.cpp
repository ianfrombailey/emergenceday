// blend lists of the pawns' animation trees: each picks one child from the state of the pawn.
#include <cmath>

#include "UnAnim.h"
#include "UnClass.h"
#include "UnMatrix.h"
#include "UnWorld.h"
#include "WarfareGameClasses.h"
#include "WarfareGameEnums.h"

// the time a list takes to blend into a child, 0 for a child without one
static FLOAT BlendInTime(const TArray<FLOAT>& times, INT childIndex) { return childIndex < times.Num() ? times(childIndex) : 0.f; }

static void FindPawn(AWarPawn*& pawn, const USkeletalMeshComponent* component)
{
    if (pawn != component->Owner)
        pawn = Cast<AWarPawn>(component->Owner);
}

// 82198f10
FLOAT UWarAnim_BlendList::GetSliderPosition(INT sliderIndex, INT valueIndex) { return SliderPosition; }

// 82198f18
void UWarAnim_BlendList::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue)
{
    SliderPosition = newValue;
    const INT childIndex = static_cast<INT>(std::floor((Children.Num() - 1) * newValue + 0.5f));
    if (ActiveChildIndex != childIndex)
        SetActiveChild(childIndex, BlendInTime(ChildBlendInTime, childIndex));
}

// 82198fc8
FString UWarAnim_BlendList::GetSliderDrawValue(INT sliderIndex)
{
    const INT childIndex = static_cast<INT>(std::floor((Children.Num() - 1) * SliderPosition + 0.5f));
    return Printf(TEXT("%3.2f %s"), SliderPosition, *Children(childIndex).Name.ToString());
}

// 821990c8
void UWarAnim_BaseBlendNode::OnBecomeRelevant()
{
    Super::OnBecomeRelevant();
    bInitialized = 0;
}

// 82199120
void UWarAnim_BaseBlendNode::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
}

// 82199170: the second child plays in cover
void UWarAnim_BaseBlendNode::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        const INT childIndex = WarPawnOwner && WarPawnOwner->CoverType != CT_None ? 1 : 0;
        if (ActiveChildIndex != childIndex)
            SetActiveChild(childIndex, bInitialized ? BlendInTime(ChildBlendInTime, childIndex) : 0.f);
        bInitialized = 1;
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 82199250
void UWarAnim_BlendByWeaponFire::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    Super::InitAnim(meshComp, parent);
    FindPawn(WarPawnOwner, meshComp);
}

// 821992a0
void UWarAnim_BlendByWeaponFire::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (WarPawnOwner) {
        if (WarPawnOwner->ShotCount > 0) {
            if (Child2WeightTarget != MaxFireBlendWeight)
                SetBlendTarget(MaxFireBlendWeight, BlendInTime);
        } else if (Child2WeightTarget != 0.f) {
            SetBlendTarget(0.f, BlendOutTime);
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219bf00: one body for seven classes
#define INIT_WITH_PAWN(cls)                                                               \
    void cls::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)      \
    {                                                                                     \
        Super::InitAnim(meshComp, parent);                                                \
        FindPawn(WarPawnOwner, meshComp);                                                 \
    }
INIT_WITH_PAWN(UWarAnim_BlendByBlindUpStance)
INIT_WITH_PAWN(UWarAnim_BlendByCoverDirection)
INIT_WITH_PAWN(UWarAnim_BlendByCoverType)
INIT_WITH_PAWN(UWarAnim_BlendByTargetingMode)
INIT_WITH_PAWN(UWarAnim_BlendByTransition)
INIT_WITH_PAWN(UWarAnim_BlendByWeaponType)
INIT_WITH_PAWN(UWarAnim_CoverBlend)
// 8219c040
INIT_WITH_PAWN(UWarAnim_BlendBySpeedDirection)
#undef INIT_WITH_PAWN

// 82199318: idle ready, aiming, aiming while firing, down the sights, firing down the sights
void UWarAnim_BlendByTargetingMode::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    INT childIndex = ActiveChildIndex;
    if (AWarPawn* const pawn = WarPawnOwner) {
        if (Weapon != pawn->Weapon)
            Weapon = Cast<AWarWeapon>(pawn->Weapon);
        const bool bHasStance = !Weapon || Weapon->bHasAimingStance;
        const bool bNotFiring = pawn->ShotCount < 1;
        const FLOAT time = GWorld->GetTimeSeconds();
        const bool bAiming = bHasStance && (pawn->ForcedAimTime > time || pawn->AimTimeAfterFiring > time - pawn->LastWeaponEndFireTime || pawn->FiringMode == 4);
        const bool bDownSights = bHasStance && pawn->bIsTargeting;
        childIndex = 0;
        if (bHasStance) {
            if (bDownSights && !bMergeDownSightsIntoAim)
                childIndex = bNotFiring || bMergeDownSightsFireIntoIdle ? 3 : 4;
            else if (bAiming || (!bNotFiring && bMergeAimFiringIntoIdle) || (bMergeDownSightsIntoAim && bDownSights))
                childIndex = bNotFiring || bMergeAimFiringIntoIdle ? !bMergeAimIdleIntoIdleReady : 2;
        }
    }
    if (childIndex != ActiveChildIndex) {
        FLOAT time;
        if ((childIndex == 0 && ActiveChildIndex > 0) || ((childIndex == 1 || childIndex == 2) && ActiveChildIndex >= 3))
            time = Aim2IdleBlendOutTime;
        else
            time = BlendInTime(ChildBlendInTime, childIndex);
        SetActiveChild(childIndex, time);
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 82199568
void UWarAnim_BlendByCoverType::OnBecomeRelevant()
{
    Super::OnBecomeRelevant();
    if (WarPawnOwner && WarPawnOwner->CoverType != CT_None && ActiveChildIndex != WarPawnOwner->CoverType - 1)
        SetActiveChild(WarPawnOwner->CoverType - 1, 0.f);
}

// 821995f8
void UWarAnim_BlendByCoverType::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        INT childIndex = ActiveChildIndex;
        if (WarPawnOwner && WarPawnOwner->CoverType != CT_None)
            childIndex = WarPawnOwner->CoverType - 1;
        if (ActiveChildIndex != childIndex)
            SetActiveChild(childIndex, BlendInTime(ChildBlendInTime, childIndex));
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 821996b8
void UWarAnim_BlendByCoverDirection::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    INT childIndex = 0;
    if (WarPawnOwner)
        childIndex = WarPawnOwner->CurrentSlotDirection == CD_Right ? 1 : WarPawnOwner->CurrentSlotDirection == CD_Left ? 2 : 0;
    if (ActiveChildIndex != childIndex)
        SetActiveChild(childIndex, ActiveChildIndex != -1 ? BlendInTime(ChildBlendInTime, childIndex) : 0.f);
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219a6f8: a child per action in cover. the pawn learns when the blend of an action is not done yet.
void UWarAnim_CoverBlend::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (bUpdatePawnActionFiringFlag && WarPawnOwner) {
        const FLOAT time = GWorld->GetTimeSeconds();
        if (WarPawnOwner->LastCoverActionAnimUpdateTime != time) {
            WarPawnOwner->LastCoverActionAnimUpdateTime = time;
            WarPawnOwner->bDoingCoverActionAnimTransition = 0;
        }
    }
    if (WarPawnOwner && WarPawnOwner->CoverType == CT_None)
        WarPawnOwner->LastCoverActionAnim = CA_Default;
    if (!(totalWeight > ZERO_ANIMWEIGHT_THRESH)) {
        AnimCoverAction = CA_Default;
        ActiveChildIndex = -1;
        if (GIsGame) {
            Super::TickAnim(deltaSeconds, totalWeight);
            return;
        }
    }

    const INT oldIndex = ActiveChildIndex;
    INT childIndex = 0;
    BYTE action = CA_Default;
    if (WarPawnOwner && WarPawnOwner->CoverType != CT_None) {
        const BYTE mode = WarPawnOwner->FiringMode;
        if (WarPawnOwner->bDoing360Aiming && mode != 1 && mode != 8 && mode != 9 && mode != 10 && !WarPawnOwner->bSwitchingWeapons) {
            childIndex = 1;
        } else if (WarPawnOwner->SpecialMove != SM_CoverRun) {
            action = WarPawnOwner->CoverAction;
            switch (action) {
            case CA_BlindLeft:
            case CA_BlindRight: childIndex = 2; break;
            case CA_LeanLeft:
            case CA_LeanRight:
            case CA_StepLeft:
            case CA_StepRight: childIndex = 5; break;
            case CA_PopUp: childIndex = 4; break;
            case CA_BlindUp: childIndex = 3; break;
            case CA_PeekLeft:
            case CA_PeekRight: childIndex = 7; break;
            case CA_PeekUp:
                if (WarPawnOwner->CoverType == CT_MidLevel)
                    childIndex = 8;
                else
                    action = CA_Default;
                break;
            default: action = CA_Default; break;
            }
        }
    }

    if (oldIndex != childIndex) {
        const bool bFirst = oldIndex == -1;
        UAnimNode* const newAnim = Children(childIndex).Anim;
        if (!bFirst && Children(oldIndex).Anim == newAnim) {
            AnimCoverAction = action;
            SetActiveChild(childIndex, 0.f);
        } else if ((bFirst || !Children(oldIndex).Anim || Children(oldIndex).Anim->CanBlendOutFrom()) && (!newAnim || newAnim->CanBlendTo())) {
            const FLOAT time = bFirst ? 0.f : BlendInTime(ChildBlendInTime, childIndex);
            AnimCoverAction = action;
            SetActiveChild(childIndex, time);
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
    if (bUpdatePawnActionFiringFlag && WarPawnOwner && totalWeight >= FULL_ANIMWEIGHT_THRESH) {
        if (Children(ActiveChildIndex).Weight < FULL_ANIMWEIGHT_THRESH)
            WarPawnOwner->bDoingCoverActionAnimTransition = 1;
        WarPawnOwner->LastCoverActionAnim = AnimCoverAction;
    }
}

// 82197c08
void UWarAnim_CoverBlend::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) { SliderPosition = newValue; }

// 8219aaa0
void UWarAnim_BlendByBlindUpStance::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH && WarPawnOwner && WarPawnOwner->CoverType != CT_None &&
        (WarPawnOwner->CoverAction == CA_BlindUp || WarPawnOwner->CoverAction == CA_BlindRight || WarPawnOwner->CoverAction == CA_BlindLeft)) {
        if (WarPawnOwner->Weapon != Weapon)
            Weapon = Cast<AWarWeapon>(WarPawnOwner->Weapon);
        const INT childIndex = Weapon && Weapon->bPlayDefaultBlindFireStance ? 0 : 1;
        if (ActiveChildIndex != childIndex)
            SetActiveChild(childIndex, 0.f);
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219bf50
void UWarAnim_BlendByWeaponType::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight >= ZERO_ANIMWEIGHT_THRESH) {
        INT childIndex = ActiveChildIndex;
        if (WarPawnOwner) {
            if (const AWarWeapon* const weapon = Cast<AWarWeapon>(WarPawnOwner->Weapon))
                childIndex = weapon->WeaponAnimType == EWAT_Shotgun || weapon->WeaponAnimType == EWAT_SniperRifle || weapon->WeaponAnimType == EWAT_Pistol ? weapon->WeaponAnimType : EWAT_AssaultRifle;
        }
        if (ActiveChildIndex != childIndex)
            SetActiveChild(childIndex, 0.f);
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219c0a0
void UWarAnim_BlendBySpeedDirection::OnBecomeRelevant()
{
    Super::OnBecomeRelevant();
    LastChildIndex = -1;
}

// 8219c0f8: idle, forward, backward
void UWarAnim_BlendBySpeedDirection::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH && WarPawnOwner) {
        INT childIndex = 0;
        if (!IsNearlyZero(WarPawnOwner->Acceleration)) {
            const FMatrix rotation = MakeRotationMatrix(WarPawnOwner->Rotation);
            childIndex = Dot(MatrixRow(rotation, 0), SafeNormal(WarPawnOwner->Acceleration)) < 0.f ? 2 : 1;
        }
        if (childIndex != LastChildIndex && (!Children(childIndex).Anim || Children(childIndex).Anim->CanBlendTo()) &&
            (LastChildIndex == -1 || !Children(LastChildIndex).Anim || Children(LastChildIndex).Anim->CanBlendOutFrom())) {
            SetActiveChild(childIndex, LastChildIndex != -1 ? ChildBlendInTime(childIndex) : 0.f);
            LastChildIndex = childIndex;
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219bbf0: the first child whose limit is not below the speed. the way down starts a part of the step earlier.
void UWarAnim_BlendBySpeed::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    const INT count = Children.Num();
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH && count > 1 && count <= Constraints.Num()) {
        Speed = CalcSpeed();
        INT channel = 0;
        while (channel < count - 1 && !(Speed <= Constraints(channel)))
            channel++;
        if (channel > 0 && (Speed - Constraints(channel - 1)) / (Constraints(channel) - Constraints(channel - 1)) <= BlendDownPerc)
            channel--;
        if (channel != LastChannel) {
            if (LastChannel == -1)
                SetActiveChild(channel, 0.f);
            SetActiveChild(channel, channel < LastChannel ? BlendDownTime : BlendUpTime);
            LastChannel = channel;
        }
        for (INT i = 0; i < count; i++) {
            if (!Children(i).Anim)
                continue;
            TArray<UAnimNodeSequence*> sequences;
            Children(i).Anim->GetAnimSeqNodes(sequences);
            const FLOAT rate = Constraints(i) > 0.f ? Speed / Constraints(i) : 1.f;
            for (INT k = 0; k < sequences.Num(); k++)
                sequences(k)->Rate = rate;
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 823da678
void UWarAnim_BlendBySpeed::OnBecomeRelevant()
{
    UAnimNode::OnBecomeRelevant();
    LastChannel = -1;
}

// 8219bec0
FLOAT UWarAnim_BlendBySpeed::CalcSpeed()
{
    if (SkelComponent && SkelComponent->Owner)
        return std::sqrt(Dot(SkelComponent->Owner->Velocity, SkelComponent->Owner->Velocity));
    return Speed;
}

// 8219bb68, 8219bb88 and 8219bba8
FLOAT UWarAnim_BlendBySpeed::GetSliderPosition(INT sliderIndex, INT valueIndex) { return Speed / Constraints(Constraints.Num() - 1); }
void UWarAnim_BlendBySpeed::HandleSliderMove(INT sliderIndex, INT valueIndex, FLOAT newValue) { Speed = Constraints(Constraints.Num() - 1) * newValue; }
// 8219bba8
FString UWarAnim_BlendBySpeed::GetSliderDrawValue(INT sliderIndex) { return Printf(TEXT("%3.2f"), Speed); }

// 8219b980
void UWarAnim_Wretch_BaseBlendNode::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    INT childIndex = 0;
    if (WarPawnOwner)
        childIndex = WarPawnOwner->Physics == PHYS_Spider ? 2 : WarPawnOwner->CoverType != CT_None ? 3 : 0;
    if (ActiveChildIndex != childIndex)
        SetActiveChild(childIndex, ActiveChildIndex != -1 ? BlendInTime(ChildBlendInTime, childIndex) : 0.f);
    UAnimNodeBlendList::TickAnim(deltaSeconds, totalWeight);
}

// 8219ba50
void UWarAnim_Wretch_JumpAttack::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (ActiveChildIndex != AttackState) {
        SetActiveChild(AttackState, ActiveChildIndex != -1 ? BlendInTime(ChildBlendInTime, AttackState) : 0.f);
        if (UAnimNodeSequence* const sequence = Cast<UAnimNodeSequence>(Children(AttackState).Anim))
            sequence->PlayAnim(sequence->bLooping, sequence->Rate, 0.f);
    }
    Super::TickAnim(deltaSeconds, totalWeight);
}

// 8219bb40: the jump starts when its first animation is over
void UWarAnim_Wretch_JumpAttack::OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime)
{
    if (child == Children(0).Anim && AttackState == 0)
        AttackState = 1;
}

// the children of a transition list: the way in, the loop, the way out

// 8219aba8
void UWarAnim_BlendByTransition::OnBecomeRelevant()
{
    Super::OnBecomeRelevant();
    bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
    if (!Children(0).Anim || !StartIntro()) {
        bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
        SetActiveChild(1, (1.f - Children(1).Weight) * ChildBlendInTime(1));
    }
}

// 8219ac68
void UWarAnim_BlendByTransition::OnCeaseRelevant()
{
    Super::OnCeaseRelevant();
    bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
    StopChild(0);
    StopChild(2);
}

// 8219acd0: quicker for the player who watches
UBOOL UWarAnim_BlendByTransition::StartIntro()
{
    bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
    if (!Children(0).Anim)
        return 0;
    TArray<UAnimNodeSequence*> sequences;
    Children(0).Anim->GetAnimSeqNodes(sequences);
    const FLOAT rate = WarPawnOwner && WarPawnOwner->GetTopPlayerController() ? 1.5f : 1.f;
    for (INT i = 0; i < sequences.Num(); i++) {
        sequences(i)->PlayAnim(0, rate, 0.f);
        bPlayingIntro = 1;
    }
    if (!bPlayingIntro)
        return 0;
    SetActiveChild(0, (1.f - Children(0).Weight) * ChildBlendInTime(0));
    return 1;
}

// 8219ae50
UBOOL UWarAnim_BlendByTransition::StartOutro()
{
    bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
    if (!Children(2).Anim)
        return 0;
    TArray<UAnimNodeSequence*> sequences;
    Children(2).Anim->GetAnimSeqNodes(sequences);
    for (INT i = 0; i < sequences.Num(); i++) {
        sequences(i)->PlayAnim(0, sequences(i)->Rate, 0.f);
        bPlayingOutro = 1;
    }
    if (!bPlayingOutro)
        return 0;
    SetActiveChild(2, (1.f - Children(2).Weight) * ChildBlendInTime(2));
    return 1;
}

// 8219af78 for the way in, 8219b028 for the way out
void UWarAnim_BlendByTransition::StopChild(INT childIndex)
{
    if (!Children(childIndex).Anim)
        return;
    TArray<UAnimNodeSequence*> sequences;
    Children(childIndex).Anim->GetAnimSeqNodes(sequences);
    for (INT i = 0; i < sequences.Num(); i++)
        sequences(i)->StopAnim();
}

// 8219b0d8 for the way in, 8219b1a8 for the way out
UBOOL UWarAnim_BlendByTransition::IsSequenceOf(INT childIndex, const UAnimNodeSequence* sequence)
{
    if (!Children(childIndex).Anim)
        return 0;
    TArray<UAnimNodeSequence*> sequences;
    Children(childIndex).Anim->GetAnimSeqNodes(sequences);
    for (INT i = 0; i < sequences.Num(); i++)
        if (sequences(i) == sequence)
            return 1;
    return 0;
}

// 8219b278
void UWarAnim_BlendByTransition::OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime)
{
    Super::OnChildAnimEnd(child, playedTime, excessTime);
    if (!(NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH))
        return;
    if (bPlayingIntro && IsSequenceOf(0, child)) {
        StopChild(0);
        bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
        SetActiveChild(1, (1.f - Children(1).Weight) * ChildBlendInTime(1));
    } else if (bPlayingOutro && IsSequenceOf(2, child)) {
        StopChild(2);
        bPlayingIntro = bPlayingOutro = 0;
        bPlayedOutro = 1;
    }
}

// 8219b378
UBOOL UWarAnim_BlendByTransition::CanBlendTo() { return bPlayedOutro || !(NodeTotalWeight > ZERO_ANIMWEIGHT_THRESH); }

// 8219b3a8: the way out starts when another node asks to take over
UBOOL UWarAnim_BlendByTransition::CanBlendOutFrom()
{
    if (bPlayedOutro)
        return 1;
    if (bPlayingIntro)
        return 0;
    if (!bPlayingOutro)
        return !Children(2).Anim || !StartOutro();
    if (!Children(2).Anim)
        return 0;
    TArray<UAnimNodeSequence*> sequences;
    Children(2).Anim->GetAnimSeqNodes(sequences);
    const UAnimNodeSequence* const sequence = sequences.Num() ? sequences(0) : nullptr;
    return sequence && sequence->AnimSeq && sequence->AnimSeq->SequenceLength - sequence->CurrentTime < 0.15f;
}

// 8219b4b8
void UWarAnim_BlendByTransition::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH) {
        if (bPlayingIntro) {
            const UAnimNodeSequence* sequence = nullptr;
            if (Children(0).Anim) {
                TArray<UAnimNodeSequence*> sequences;
                Children(0).Anim->GetAnimSeqNodes(sequences);
                sequence = sequences.Num() ? sequences(0) : nullptr;
            }
            // over, or so close to its end that the loop can blend in
            if (!sequence || !sequence->AnimSeq || sequence->AnimSeq->SequenceLength - sequence->CurrentTime < ChildBlendInTime(1)) {
                bPlayingIntro = bPlayingOutro = bPlayedOutro = 0;
                SetActiveChild(1, (1.f - Children(1).Weight) * ChildBlendInTime(1));
            }
        } else if (bPlayedOutro && Children(0).Anim && totalWeight >= FULL_ANIMWEIGHT_THRESH) {
            bPlayedOutro = 0;
            StartIntro();
        }
    }
    Super::TickAnim(deltaSeconds, totalWeight);
    if (!WarPawnOwner)
        return;
    const FLOAT time = GWorld->GetTimeSeconds();
    if (WarPawnOwner->PlayingTransitionAnimationsUpdateTime != time) {
        WarPawnOwner->PlayingTransitionAnimationsUpdateTime = time;
        WarPawnOwner->bPlayingTransitionAnimations = 0;
    }
    if (totalWeight > ZERO_ANIMWEIGHT_THRESH && (Children(0).bRelevant || Children(2).bRelevant))
        WarPawnOwner->bPlayingTransitionAnimations = 1;
}

// 8219b6f8
UAnimNodeSequence* UWarAnim_Corpser_BlendClaw::PlayAttackAnim(INT legIdx, FLOAT inTargetWeight, FName animSeqName)
{
    if (!BlendTimeToGo.Num()) {
        BlendTimeToGo.AddZeroed(ChildBlendInTime.Num());
        TargetWeight.AddZeroed(ChildBlendInTime.Num());
    }
    const INT childIndex = legIdx + 1;
    BlendTimeToGo(childIndex) = ChildBlendInTime(childIndex);
    TargetWeight(childIndex) = inTargetWeight;
    UAnimNodeSequence* const sequence = Cast<UAnimNodeSequence>(Children(childIndex).Anim);
    if (sequence) {
        sequence->SetAnim(animSeqName);
        sequence->PlayAnim(sequence->bLooping, sequence->Rate, 0.f);
    }
    return sequence;
}

// 8219b818: a leg blends in while its attack plays and out when it is over
void UWarAnim_Corpser_BlendClaw::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    for (INT i = 0; i < Children.Num(); i++) {
        const UAnimNodeSequence* const sequence = Cast<UAnimNodeSequence>(Children(i).Anim);
        if (!sequence)
            continue;
        FLOAT& weight = Children(i).Weight;
        if (i == 0) {
            weight = 1.f;
        } else if (!sequence->bPlaying) {
            if (weight > 0.f)
                weight = deltaSeconds <= BlendTimeToGo(i) ? weight - weight / BlendTimeToGo(i) * deltaSeconds : 0.f;
        } else if (weight < TargetWeight(i)) {
            if (deltaSeconds <= BlendTimeToGo(i)) {
                weight += (TargetWeight(i) - weight) / BlendTimeToGo(i) * deltaSeconds;
            } else {
                weight = TargetWeight(i);
                BlendTimeToGo(i) = ChildBlendOutTime(i);
            }
        }
    }
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}
