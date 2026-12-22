// nodes that drive other nodes: synchronised groups, random lists, lists by physics and base, play rates, custom animations and slots.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnScript.h"

// fmod by 1, moved up to 0 to 1
static FLOAT WrapUnit(FLOAT position)
{
    const FLOAT wrapped = static_cast<FLOAT>(std::fmod(static_cast<DOUBLE>(position), 1.0));
    return wrapped >= 0.f ? wrapped : wrapped + 1.f;
}

// 823dffd8
FLOAT GetGroupRelativePosition(const UAnimNodeSequence* node)
{
    return node && node->AnimSeq ? WrapUnit(node->CurrentTime / node->AnimSeq->SequenceLength - node->SynchPosOffset) : 0.f;
}

// 823e0060
FLOAT FindGroupPosition(const UAnimNodeSequence* node, FLOAT groupRelativePosition)
{
    return node && node->AnimSeq ? node->AnimSeq->SequenceLength * WrapUnit(node->SynchPosOffset + groupRelativePosition) : 0.f;
}

// 823e00f8
FLOAT FindGroupRelativePosition(const UAnimNodeSequence* node, FLOAT groupRelativePosition)
{
    return node ? WrapUnit(node->SynchPosOffset + groupRelativePosition) : 0.f;
}

// 823dfd40
void UAnimNodeSynch::PostLoad()
{
    UObject::PostLoad();
    if (GetLinkerVersion() < 0x173)
        for (INT i = 0; i < Groups.Num(); i++)
            Groups(i).RateScale = 1.f;
}

// 823dfdb8
void UAnimNodeSynch::AddNodeToGroup(UAnimNodeSequence* node, FName groupName)
{
    if (!node || groupName == NAME_None)
        return;
    for (INT i = 0; i < Groups.Num(); i++)
        if (Groups(i).GroupName == groupName) {
            node->SynchGroupName = groupName;
            AddUniqueItem(Groups(i).SeqNodes, node);
            return;
        }
}

// 823dfed0
void UAnimNodeSynch::RemoveNodeFromGroup(UAnimNodeSequence* node, FName groupName)
{
    if (!node || groupName == NAME_None)
        return;
    for (INT i = 0; i < Groups.Num(); i++) {
        FSynchGroup& group = Groups(i);
        if (group.GroupName != groupName)
            continue;
        node->SynchGroupName = NAME_None;
        for (INT j = 0; j < group.SeqNodes.Num(); j++)
            if (group.SeqNodes(j) == node)
                group.SeqNodes.Remove(j--);
        if (group.MasterNode == node) {
            group.MasterNode = nullptr;
            UpdateMasterNodeForGroup(group);
        }
        return;
    }
}

// 823e0168
void UAnimNodeSynch::ForceRelativePosition(FName groupName, FLOAT relativePosition)
{
    for (INT i = 0; i < Groups.Num(); i++) {
        FSynchGroup& group = Groups(i);
        if (group.GroupName != groupName)
            continue;
        for (INT j = 0; j < group.SeqNodes.Num(); j++) {
            UAnimNodeSequence* node = group.SeqNodes(j);
            if (node && node->AnimSeq)
                node->SetPosition(FindGroupPosition(node, relativePosition), 0);
        }
    }
}

// 823e0248
FLOAT UAnimNodeSynch::GetRelativePosition(FName groupName)
{
    for (INT i = 0; i < Groups.Num(); i++)
        if (Groups(i).GroupName == groupName && Groups(i).MasterNode)
            return GetGroupRelativePosition(Groups(i).MasterNode);
    return 0.f;
}

// 823e02d8
UAnimNodeSequence* UAnimNodeSynch::GetMasterNodeOfGroup(FName groupName)
{
    for (INT i = 0; i < Groups.Num(); i++)
        if (Groups(i).GroupName == groupName)
            return Groups(i).MasterNode;
    return nullptr;
}

// 823e0340
void UAnimNodeSynch::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    RepopulateGroups();
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
}

// 823e0378
void UAnimNodeSynch::RepopulateGroups()
{
    if (!Children(0).Anim)
        return;
    TArray<UAnimNodeSequence*> nodes;
    Children(0).Anim->GetAnimSeqNodes(nodes);
    for (INT i = 0; i < Groups.Num(); i++) {
        FSynchGroup& group = Groups(i);
        group.SeqNodes.Empty();
        if (group.GroupName != NAME_None)
            for (INT j = 0; j < nodes.Num(); j++)
                if (nodes(j)->SynchGroupName == group.GroupName)
                    group.SeqNodes.AddItem(nodes(j));
        group.MasterNode = nullptr;
        UpdateMasterNodeForGroup(group);
    }
}

// 823e0548: the node with the highest weight leads
void UAnimNodeSynch::UpdateMasterNodeForGroup(FSynchGroup& group)
{
    UAnimNodeSequence* master = group.MasterNode;
    FLOAT highestWeight = master ? master->NodeTotalWeight : 0.f;
    if (master && master->NodeTotalWeight >= FULL_ANIMWEIGHT_THRESH)
        return;
    for (INT i = 0; i < group.SeqNodes.Num(); i++) {
        UAnimNodeSequence* node = group.SeqNodes(i);
        if (node && !node->bForceAlwaysSlave && !(node->NodeTotalWeight < highestWeight)) {
            master = node;
            highestWeight = node->NodeTotalWeight;
        }
    }
    group.MasterNode = master;
}

// 823e05e0
void UAnimNodeSynch::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
    for (INT i = 0; i < Groups.Num(); i++) {
        FSynchGroup& group = Groups(i);
        UpdateMasterNodeForGroup(group);
        UAnimNodeSequence* master = group.MasterNode;
        if (!master || !master->AnimSeq)
            continue;
        const FLOAT oldTime = master->CurrentTime;
        const FLOAT masterDelta = master->Rate * group.RateScale * master->AnimSeq->RateScale * deltaSeconds;
        if (master->bPlaying) {
            master->PreviousTime = oldTime;
            master->AdvanceBy(masterDelta, deltaSeconds, 1);
        }
        // a notify may have changed the group
        if (group.MasterNode != master || master->CurrentTime == oldTime || !master->AnimSeq || !(master->AnimSeq->SequenceLength > 0.f))
            continue;

        const FLOAT masterPosition = GetGroupRelativePosition(master);
        for (INT j = 0; j < group.SeqNodes.Num(); j++) {
            UAnimNodeSequence* slave = group.SeqNodes(j);
            if (!slave || slave == master || !slave->AnimSeq || !(slave->AnimSeq->SequenceLength > 0.f))
                continue;
            const FLOAT length = slave->AnimSeq->SequenceLength;
            FLOAT delta = static_cast<FLOAT>(std::fmod(FindGroupPosition(slave, masterPosition) - slave->CurrentTime, length));
            // it goes the same way as the master
            if (delta * masterDelta < 0.f)
                delta = delta < 0.f ? delta + length : delta - length;
            slave->PreviousTime = slave->CurrentTime;
            slave->AdvanceBy(delta, deltaSeconds, group.bFireSlaveNotifies);
        }
    }
}

// 823e07b8: starts the child again while it has loops left, or picks another by chance
void UAnimNodeRandom::PlayPendingAnimation(UAnimNodeSequence* finishedChild)
{
    if (Children.Num() == 0)
        return;
    if (!finishedChild)
        ActiveChildIndex = -1;
    UBOOL bLoopAgain = 0;
    if (ActiveChildIndex >= 0 && ActiveChildIndex < RandomInfo.Num()) {
        if (Children(ActiveChildIndex).Anim != finishedChild)
            return;
        FRandomAnimInfo& info = RandomInfo(ActiveChildIndex);
        if (info.LoopCount != 0) {
            info.LoopCount--;
            bLoopAgain = 1;
        }
    }
    if (!bLoopAgain) {
        TArray<INT> candidates;
        FLOAT totalChance = 0.f;
        for (INT i = 0; i < Children.Num(); i++)
            if (i != ActiveChildIndex && i < RandomInfo.Num()) {
                candidates.AddItem(i);
                totalChance += RandomInfo(i).Chance;
            }
        if (candidates.Num() > 0) {
            const FLOAT scale = 1.f / totalChance;
            FLOAT random = static_cast<FLOAT>(appRand()) * (1.f / 32767.f);
            INT index = 0;
            for (; index < candidates.Num(); index++) {
                const FLOAT chance = RandomInfo(candidates(index)).Chance * scale;
                if (!(random > chance))
                    break;
                random -= chance;
            }
            // the original reads one past the list when rounding leaves a rest
            if (index == candidates.Num())
                index--;
            const INT childIndex = candidates(index);
            FRandomAnimInfo& info = RandomInfo(childIndex);
            if (info.LoopCountMax > info.LoopCountMin)
                info.LoopCount = static_cast<BYTE>(appRand() % (info.LoopCountMax - info.LoopCountMin) + info.LoopCountMin);
            SetActiveChild(childIndex, info.BlendInTime);
        }
    }
    if (ActiveChildIndex >= 0)
        if (UAnimNodeSequence* sequence = Cast<UAnimNodeSequence>(Children(ActiveChildIndex).Anim))
            sequence->PlayAnim(0, 1.f, 0.f);
}

// 823e0b00
void UAnimNodeRandom::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendList::InitAnim(meshComp, parent);
    if (ActiveChildIndex >= 0 && ActiveChildIndex < Children.Num()) {
        const UAnimNodeSequence* sequence = Cast<UAnimNodeSequence>(Children(ActiveChildIndex).Anim);
        if (sequence && sequence->bPlaying)
            return;
    }
    PlayPendingAnimation(nullptr);
}

// 823e0b90
void UAnimNodeRandom::OnChildAnimEnd(UAnimNodeSequence* child, FLOAT playedTime, FLOAT excessTime)
{
    UAnimNodeBlendBase::OnChildAnimEnd(child, playedTime, excessTime);
    PlayPendingAnimation(child);
}

// 823e0be0
void UAnimNodeBlendByPhysics::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (SkelComponent)
        if (const APawn* pawn = Cast<APawn>(SkelComponent->Owner))
            if (ActiveChildIndex != pawn->Physics)
                SetActiveChild(pawn->Physics, 0.1f);
    UAnimNodeBlendList::TickAnim(deltaSeconds, totalWeight);
}

// 823e0c78
void UAnimNodeBlendByBase::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (SkelComponent)
        if (const APawn* pawn = Cast<APawn>(SkelComponent->Owner)) {
            const AActor* base = pawn->Base;
            INT child = 0;
            if (base && ((Type == BBT_ByActorTag && base->Tag == ActorTag) || (Type == BBT_ByActorClass && base->Class == ActorClass)))
                child = 1;
            if (child != ActiveChildIndex)
                SetActiveChild(child, 0.1f);
        }
    UAnimNodeBlendList::TickAnim(deltaSeconds, totalWeight);
}

// 823d4aa0
FLOAT UAnimNodeScalePlayRate::GetScaleValue() { return ScaleByValue; }

// 823e0d60
void UAnimNodeScalePlayRate::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (Children(0).Anim) {
        TArray<UAnimNodeSequence*> nodes;
        Children(0).Anim->GetAnimSeqNodes(nodes);
        const FLOAT rate = GetScaleValue();
        for (INT i = 0; i < nodes.Num(); i++)
            nodes(i)->Rate = rate;
    }
    UAnimNodeBlendBase::TickAnim(deltaSeconds, totalWeight);
}

// 823e0e50
FLOAT UAnimNodeScaleRateBySpeed::GetScaleValue()
{
    if (!SkelComponent || !SkelComponent->Owner || !(BaseSpeed > KINDA_SMALL_NUMBER))
        return ScaleByValue;
    const FVector& v = SkelComponent->Owner->Velocity;
    return std::sqrt(v.X * v.X + v.Y * v.Y + v.Z * v.Z) / BaseSpeed;
}

// 823e0ea8
void UAnimNodePlayCustomAnim::TickAnim(FLOAT deltaSeconds, FLOAT totalWeight)
{
    if (bIsPlayingCustomAnim && !(CustomPendingBlendOutTime < 0.f)) {
        const UAnimNodeSequence* custom = Cast<UAnimNodeSequence>(Children(1).Anim);
        if (custom && custom->AnimSeq && !(custom->AnimSeq->SequenceLength - custom->CurrentTime > CustomPendingBlendOutTime))
            bIsPlayingCustomAnim = 0;
    }
    const FLOAT target = bIsPlayingCustomAnim ? 1.f : 0.f;
    if (target != Child2WeightTarget) {
        FLOAT blendTime = 0.f;
        // the way out takes the time that was asked for
        if (Child2WeightTarget == 1.f && !(CustomPendingBlendOutTime < 0.f)) {
            blendTime = CustomPendingBlendOutTime;
            CustomPendingBlendOutTime = -1.f;
        }
        SetBlendTarget(target, blendTime);
    }
    UAnimNodeBlend::TickAnim(deltaSeconds, totalWeight);
}

// 823e0fc8: returns how long the animation takes
FLOAT UAnimNodePlayCustomAnim::PlayCustomAnim(FName animName, FLOAT rate, FLOAT blendInTime, FLOAT blendOutTime, UBOOL bLoop, UBOOL bOverride)
{
    if (animName == NAME_None || !(rate > 0.f))
        return 0.f;
    UAnimNodeSequence* custom = Cast<UAnimNodeSequence>(Children(1).Anim);
    if (!custom)
        return 0.f;
    SetBlendTarget(1.f, blendInTime);
    bIsPlayingCustomAnim = 1;
    CustomPendingBlendOutTime = bLoop ? -1.f : blendOutTime;
    if (custom->AnimSeqName == animName && custom->bPlaying && !bOverride && static_cast<UBOOL>(custom->bLooping) == bLoop)
        return 0.f;
    if (custom->AnimSeqName != animName)
        custom->SetAnim(animName);
    custom->PlayAnim(bLoop, rate, 0.f);
    return custom->GetAnimPlaybackLength();
}

// 823e1140
void UAnimNodeSlot::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    if (Children.Num() <= 0)
        return;
    FLOAT weight = 0.f;
    for (INT i = 0; i < Children.Num(); i++)
        weight += Children(i).Weight;
    if (!(weight > ZERO_ANIMWEIGHT_THRESH))
        Children(0).Weight = 1.f;
}

// 823e11c8
void UAnimNodeSlot::MAT_SetAnimPosition(INT channelIndex, FName sequence, FLOAT position, UBOOL bFireNotifies)
{
    if (channelIndex + 1 >= Children.Num())
        return;
    UAnimNodeSequence* node = Cast<UAnimNodeSequence>(Children(channelIndex + 1).Anim);
    if (!node)
        return;
    if (node->AnimSeqName != sequence)
        node->SetAnim(sequence);
    node->SetPosition(position, bFireNotifies);
}

// 823e1278: the last channel counts first, the source gets what is left
void UAnimNodeSlot::MAT_SetAnimWeights(const FAnimSlotInfo& slotInfo)
{
    if (Children.Num() == 1) {
        Children(0).Weight = 1.f;
        return;
    }
    if (Children.Num() < 2)
        return;
    FLOAT accumulated = 0.f;
    for (INT i = Children.Num() - 1; i > 0; i--) {
        FLOAT weight = 0.f;
        if (i - 1 < slotInfo.ChannelWeights.Num()) {
            weight = slotInfo.ChannelWeights(i - 1);
            weight = weight < 0.f ? 0.f : weight < 1.f ? weight : 1.f;
        }
        Children(i).Weight = (1.f - accumulated) * weight;
        accumulated += Children(i).Weight;
    }
    Children(0).Weight = 1.f - accumulated;
}

// 823e14f8
void UAnimNodeSlot::RenameChildConnectors()
{
    if (Children.Num() <= 0)
        return;
    Children(0).Name = FName(TEXT("Source"), 0, FNAME_Add, 1);
    for (INT i = 1; i < Children.Num(); i++)
        Children(i).Name = FName(*Printf(TEXT("Channel %2d"), i - 1), 0, FNAME_Add, 1);
}

// 82261108
void UAnimNodePlayCustomAnim::execPlayCustomAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(animName);
    P_GET_FLOAT(rate);
    P_GET_OPTX(FLOAT, blendInTime, 0.f);
    P_GET_OPTX(FLOAT, blendOutTime, 0.f);
    P_GET_UBOOL_OPTX(bLoop, 0);
    P_GET_UBOOL_OPTX(bOverride, 0);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = PlayCustomAnim(animName, rate, blendInTime, blendOutTime, bLoop, bOverride);
}

// 82261320
void UAnimNodePlayCustomAnim::execPlayCustomAnimByDuration(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(animName);
    P_GET_FLOAT(duration);
    P_GET_OPTX(FLOAT, blendInTime, 0.f);
    P_GET_OPTX(FLOAT, blendOutTime, 0.f);
    P_GET_UBOOL_OPTX(bLoop, 0);
    P_GET_UBOOL_OPTX(bOverride, 0);
    P_FINISH;
    if (animName == NAME_None || !(duration > 0.f))
        return;
    if (const UAnimSequence* sequence = SkelComponent->FindAnimSequence(animName))
        PlayCustomAnim(animName, sequence->SequenceLength / duration, blendInTime, blendOutTime, bLoop, bOverride);
}

// 82261570
void UAnimNodePlayCustomAnim::execStopCustomAnim(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(blendOutTime);
    P_FINISH;
    if (bIsPlayingCustomAnim) {
        CustomPendingBlendOutTime = blendOutTime;
        bIsPlayingCustomAnim = 0;
    }
}

// 822624d0
void UAnimNodeSynch::execAddNodeToGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UAnimNodeSequence, node);
    P_GET_NAME(groupName);
    P_FINISH;
    AddNodeToGroup(node, groupName);
}

// 822625a8
void UAnimNodeSynch::execRemoveNodeFromGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_OBJECT(UAnimNodeSequence, node);
    P_GET_NAME(groupName);
    P_FINISH;
    RemoveNodeFromGroup(node, groupName);
}

// 82262680
void UAnimNodeSynch::execGetMasterNodeOfGroup(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(groupName);
    P_FINISH;
    *static_cast<UAnimNodeSequence**>(Result) = GetMasterNodeOfGroup(groupName);
}

// 82262728
void UAnimNodeSynch::execForceRelativePosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(groupName);
    P_GET_FLOAT(relativePosition);
    P_FINISH;
    ForceRelativePosition(groupName, relativePosition);
}

// 82262808
void UAnimNodeSynch::execGetRelativePosition(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(groupName);
    P_FINISH;
    *static_cast<FLOAT*>(Result) = GetRelativePosition(groupName);
}

// 822628b0
void UAnimNodeSynch::execSetGroupRateScale(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(groupName);
    P_GET_FLOAT(newRateScale);
    P_FINISH;
    for (INT i = 0; i < Groups.Num(); i++)
        if (Groups(i).GroupName == groupName)
            Groups(i).RateScale = newRateScale;
}
