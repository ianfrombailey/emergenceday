// the nodes that mix morph targets: a pose names a target, a weight scales everything below it.
#include "Decomp.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnScript.h"

// 824ee218
UMorphTarget* UMorphTargetSet::FindMorphTarget(FName morphName)
{
    if (morphName == NAME_None)
        return nullptr;
    for (INT i = 0; i < Targets.Num(); i++)
        if (Targets(i)->GetFName() == morphName)
            return Targets(i);
    return nullptr;
}

// 824ee1d8
FString UMorphTargetSet::GetDesc() { return Printf(TEXT("%d MorphTargets"), Targets.Num()); }

// 823f2718: the last set that has the target wins
UMorphTarget* USkeletalMeshComponent::FindMorphTarget(FName morphName)
{
    if (morphName == NAME_None)
        return nullptr;
    for (INT i = MorphSets.Num() - 1; i >= 0; i--)
        if (MorphSets(i))
            if (UMorphTarget* target = MorphSets(i)->FindMorphTarget(morphName))
                return target;
    return nullptr;
}

// 824ee2f0
void UMorphNodeBase::InitMorphNode(USkeletalMeshComponent* component) { SkelComponent = component; }

// 824ee2f8
void UMorphNodeBase::GetNodes(TArray<UMorphNodeBase*>& nodes) { AddUniqueItem(nodes, this); }

// 824ee328
FIntPoint UMorphNodeBase::GetConnectionLocation(INT connType, INT connIndex)
{
    if (connType == 0)
        return {NodePosX - ConnectorOffset, OutDrawY};
    return {0, 0};
}

// 824ee358
void UMorphNodeWeightBase::GetNodes(TArray<UMorphNodeBase*>& nodes)
{
    AddUniqueItem(nodes, static_cast<UMorphNodeBase*>(this));
    for (INT i = 0; i < NodeConns.Num(); i++)
        for (INT j = 0; j < NodeConns(i).ChildNodes.Num(); j++)
            if (NodeConns(i).ChildNodes(j))
                NodeConns(i).ChildNodes(j)->GetNodes(nodes);
}

// 824eee28
FIntPoint UMorphNodeWeightBase::GetConnectionLocation(INT connType, INT connIndex)
{
    if (connType == 0)
        return {NodePosX - ConnectorOffset, OutDrawY};
    if (connType == 1)
        return {NodePosX + DrawWidth + ConnectorOffset, NodeConns(connIndex).DrawY};
    return {0, 0};
}

// 824eeea0
void UMorphNodeWeight::GetActiveMorphs(TArray<FActiveMorph>& morphs)
{
    if (NodeWeight < 0.01f)
        return;
    const FMorphNodeConn& conn = NodeConns(0);
    TArray<FActiveMorph> childMorphs;
    for (INT i = 0; i < conn.ChildNodes.Num(); i++) {
        if (!conn.ChildNodes(i))
            continue;
        childMorphs.Empty();
        conn.ChildNodes(i)->GetActiveMorphs(childMorphs);
        for (INT j = 0; j < childMorphs.Num(); j++)
            morphs.AddItem({childMorphs(j).Target, childMorphs(j).Weight * NodeWeight});
    }
}

// 824ef070
FLOAT UMorphNodeWeight::GetSliderPosition() { return NodeWeight; }

// 824eee98: one body for both
void UMorphNodeWeight::HandleSliderMove(FLOAT newValue) { NodeWeight = newValue; }
void UMorphNodeWeight::SetNodeWeight(FLOAT newWeight) { NodeWeight = newWeight; }

// 824ef078
void UMorphNodePose::PostEditChange(UProperty* property)
{
    SetMorphTarget(MorphName);
    UObject::PostEditChange(property);
}

// 824ef0c0
void UMorphNodePose::SetMorphTarget(FName morphName)
{
    MorphName = morphName;
    Target = nullptr;
    if (morphName != NAME_None && SkelComponent)
        Target = SkelComponent->FindMorphTarget(morphName);
}

// 824ef128
void UMorphNodePose::GetActiveMorphs(TArray<FActiveMorph>& morphs)
{
    if (Target)
        morphs.AddItem({Target, 1.f});
}

// 824ef170
void UMorphNodePose::InitMorphNode(USkeletalMeshComponent* component)
{
    SkelComponent = component;
    SetMorphTarget(MorphName);
}

// 82263528
void UMorphNodePose::execSetMorphTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(morphName);
    P_FINISH;
    SetMorphTarget(morphName);
}

// 82263848
void UMorphNodeWeight::execSetNodeWeight(FFrame& Stack, RESULT_DECL)
{
    P_GET_FLOAT(newWeight);
    P_FINISH;
    SetNodeWeight(newWeight);
}

// 82263a38
void UMorphTargetSet::execFindMorphTarget(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(morphName);
    P_FINISH;
    *static_cast<UMorphTarget**>(Result) = FindMorphTarget(morphName);
}
