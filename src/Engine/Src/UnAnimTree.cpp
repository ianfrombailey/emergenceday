// the root of an animation tree: its skeletal controls and morph nodes, and the copy a component makes of a template.
#include "Decomp.h"
#include "EngineNames.h"
#include "UnAnim.h"
#include "UnClass.h"
#include "UnScript.h"

// 82473c70
INT USkeletalMesh::MatchRefBone(FName boneName) const
{
    if (boneName == NAME_None)
        return -1;
    const INT* index = BoneIndexMap(this).Find(boneName);
    return index ? *index : -1;
}

// 823f18f0
INT USkeletalMeshComponent::MatchRefBone(FName boneName) const
{
    return boneName != NAME_None && SkeletalMesh ? SkeletalMesh->MatchRefBone(boneName) : -1;
}

// 823ed638
void USkeletalMeshComponent::BuildComposePriorityList(TArray<BYTE>& priorityList)
{
    if (!SkeletalMesh || !Animations)
        return;
    const UAnimTree* tree = Cast<UAnimTree>(Animations);
    if (!tree)
        return;
    const TArray<FMeshBone>& skeleton = RefSkeleton(SkeletalMesh);
    const INT numBones = skeleton.Num();
    priorityList.Empty();
    priorityList.AddZeroed(numBones);
    for (INT i = 0; i < tree->PrioritizedSkelBranches.Num(); i++) {
        const FName& boneName = tree->PrioritizedSkelBranches(i);
        if (boneName == NAME_None)
            continue;
        const INT boneIndex = SkeletalMesh->MatchRefBone(boneName);
        if (boneIndex == -1)
            continue;
        // the bone, its parents, and everything below it
        priorityList(boneIndex) = 1;
        for (INT parent = boneIndex; parent > 0;) {
            parent = skeleton(parent).ParentIndex;
            priorityList(parent) = 1;
        }
        for (INT child = boneIndex + 1; child < numBones && skeleton(child).ParentIndex >= boneIndex; child++)
            priorityList(child) = 1;
    }
}

// 823f2c18: each bone gets the number of its list of controls, 255 is none
void USkeletalMeshComponent::InitSkelControls()
{
    SkelControlIndex.Empty();
    const UAnimTree* tree = Cast<UAnimTree>(Animations);
    if (!SkeletalMesh || !tree || tree->SkelControlLists.Num() <= 0)
        return;
    SkelControlIndex.AddZeroed(RefSkeleton(SkeletalMesh).Num());
    for (INT i = 0; i < SkelControlIndex.Num(); i++)
        SkelControlIndex(i) = 255;
    for (INT i = 0; i < tree->SkelControlLists.Num(); i++) {
        const INT boneIndex = SkeletalMesh->MatchRefBone(tree->SkelControlLists(i).BoneName);
        if (boneIndex != -1 && SkelControlIndex(boneIndex) == 255)
            SkelControlIndex(boneIndex) = static_cast<BYTE>(i);
    }
}

// 823f28d0
void USkeletalMeshComponent::InitAnimTree()
{
    if (!Animations)
        return;
    UAnimTree* tree = Cast<UAnimTree>(Animations);
    TArray<UAnimNode*> nodes;
    Animations->GetNodes(nodes);
    for (INT i = 0; i < nodes.Num(); i++) {
        nodes(i)->ParentNodes.Empty();
        nodes(i)->SkelComponent = nullptr;
        nodes(i)->NodeTickTag = TickTag;
        nodes(i)->NodeTotalWeight = 0.f;
    }
    Animations->InitAnim(this, nullptr);

    TickTag++;
    AnimTickArray.Empty(nodes.Num());
    AnimTickArray.AddItem(Animations);
    Animations->NodeTickTag = TickTag;
    Animations->BuildTickArray(AnimTickArray);

    if (tree) {
        TArray<UMorphNodeBase*> morphNodes;
        tree->GetMorphNodes(morphNodes);
        for (INT i = 0; i < morphNodes.Num(); i++)
            morphNodes(i)->SkelComponent = nullptr;
        tree->InitTreeMorphNodes(this);
    }
    InitSkelControls();
    USkeletalMeshComponent* component = this;
    if (tree && Owner)
        Owner->ProcessEvent(Owner->FindFunctionChecked(ENGINE_PostInitAnimTree), &component);
}

// 823da9f0
void UAnimTree::InitAnim(USkeletalMeshComponent* meshComp, UAnimNodeBlendBase* parent)
{
    UAnimNodeBlendBase::InitAnim(meshComp, parent);
    if (meshComp)
        meshComp->BuildComposePriorityList(PriorityList);
}

// 823daa40
void UAnimTree::PostEditChange(UProperty* property)
{
    if (property) {
        if (property->GetFName() == FName(TEXT("PrioritizedSkelBranches"), 0, FNAME_Add, 1) && SkelComponent)
            SkelComponent->BuildComposePriorityList(PriorityList);
        if ((property->GetFName() == FName(TEXT("PreviewSkelMesh"), 0, FNAME_Add, 1) ||
                property->GetFName() == FName(TEXT("PreviewAnimSets"), 0, FNAME_Add, 1)) &&
            SkelComponent)
            SkelComponent->InitAnimTree();
    }
    UObject::PostEditChange(property);
}

// 823dabf8
void UAnimTree::GetSkelControls(TArray<USkelControlBase*>& controls)
{
    controls.Empty();
    for (INT i = 0; i < SkelControlLists.Num(); i++)
        for (USkelControlBase* control = SkelControlLists(i).ControlHead; control; control = control->NextControl)
            AddUniqueItem(controls, control);
}

// 823dac98
void UAnimTree::GetMorphNodes(TArray<UMorphNodeBase*>& nodes)
{
    nodes.Empty();
    for (INT i = 0; i < RootMorphNodes.Num(); i++)
        if (RootMorphNodes(i))
            RootMorphNodes(i)->GetNodes(nodes);
}

// 823dad28
void UAnimTree::InitTreeMorphNodes(USkeletalMeshComponent* component)
{
    TArray<UMorphNodeBase*> nodes;
    GetMorphNodes(nodes);
    for (INT i = 0; i < nodes.Num(); i++)
        if (nodes(i))
            nodes(i)->InitMorphNode(component);
}

// 823dadf8
USkelControlBase* UAnimTree::FindSkelControl(FName controlName)
{
    if (controlName == NAME_None)
        return nullptr;
    TArray<USkelControlBase*> controls;
    GetSkelControls(controls);
    for (INT i = 0; i < controls.Num(); i++)
        if (controls(i)->ControlName == controlName)
            return controls(i);
    return nullptr;
}

// 823daec8
UMorphNodeBase* UAnimTree::FindMorphNode(FName nodeName)
{
    if (nodeName == NAME_None)
        return nullptr;
    TArray<UMorphNodeBase*> nodes;
    GetMorphNodes(nodes);
    for (INT i = 0; i < nodes.Num(); i++)
        if (nodes(i)->NodeName == nodeName)
            return nodes(i);
    return nullptr;
}

namespace {

typedef TMap<UObject*, UObject*> FObjectCopies;

// the copy keeps the values of the source but gets the class default as archetype
UObject* CopyObject(UObject* source, UObject* outer)
{
    if (outer == INVALID_OBJECT)
        outer = UObject::GObjTransientPkg;
    UObject* copy = UObject::StaticConstructObject(source->Class, outer, NAME_None, 0, source);
    copy->SetArchetype(source->Class->GetDefaultObject());
    return copy;
}

template <class T>
void CopyObjects(const TArray<T*>& sources, UObject* outer, TArray<T*>& copies, FObjectCopies& map)
{
    for (INT i = 0; i < sources.Num(); i++) {
        T* copy = static_cast<T*>(CopyObject(sources(i), outer));
        copies.AddItem(copy);
        map.Set(sources(i), copy);
    }
}

// a reference to an object that was not copied stays as it is
template <class T>
void Redirect(T*& reference, FObjectCopies& map)
{
    if (reference)
        if (UObject** copy = map.Find(reference))
            reference = static_cast<T*>(*copy);
}

struct FUglyHackScope {
    const DWORD Saved = GUglyHackFlags;
    FUglyHackScope() { GUglyHackFlags |= 1; }
    ~FUglyHackScope() { GUglyHackFlags = Saved; }
};

} // namespace

// 823daf98
static void CopyAnimNodes(const TArray<UAnimNode*>& sources, UObject* outer, TArray<UAnimNode*>& copies, FObjectCopies& map)
{
    FUglyHackScope hack;
    CopyObjects(sources, outer, copies, map);
    for (INT i = 0; i < copies.Num(); i++) {
        if (UAnimNodeBlendBase* blend = Cast<UAnimNodeBlendBase>(copies(i)))
            for (INT j = 0; j < blend->Children.Num(); j++)
                Redirect(blend->Children(j).Anim, map);
        copies(i)->ParentNodes.Empty();
    }
}

// 823db1f0
static void CopySkelControls(const TArray<USkelControlBase*>& sources, UObject* outer, TArray<USkelControlBase*>& copies, FObjectCopies& map)
{
    FUglyHackScope hack;
    CopyObjects(sources, outer, copies, map);
    for (INT i = 0; i < copies.Num(); i++)
        Redirect(copies(i)->NextControl, map);
}

// 823db3a8
static void CopyMorphNodes(const TArray<UMorphNodeBase*>& sources, UObject* outer, TArray<UMorphNodeBase*>& copies, FObjectCopies& map)
{
    FUglyHackScope hack;
    CopyObjects(sources, outer, copies, map);
    for (INT i = 0; i < copies.Num(); i++)
        if (UMorphNodeWeightBase* node = Cast<UMorphNodeWeightBase>(copies(i)))
            for (INT j = 0; j < node->NodeConns.Num(); j++)
                for (INT k = 0; k < node->NodeConns(j).ChildNodes.Num(); k++)
                    Redirect(node->NodeConns(j).ChildNodes(k), map);
}

// 823db5f8
UAnimTree* UAnimTree::CopyAnimTree(UObject* outer)
{
    UAnimTree* tree;
    {
        FUglyHackScope hack;
        // unlike the other nodes the tree keeps this one as its archetype
        tree = static_cast<UAnimTree*>(StaticConstructObject(UAnimTree::StaticClass(), outer == INVALID_OBJECT ? GObjTransientPkg : outer,
            NAME_None, 0, this));
    }

    TArray<UAnimNode*> nodes, nodeCopies;
    FObjectCopies nodeMap, controlMap, morphMap;
    GetNodes(nodes);
    for (INT i = 0; i < nodes.Num(); i++)
        if (nodes(i) == this)
            nodes.Remove(i--);
    CopyAnimNodes(nodes, tree, nodeCopies, nodeMap);

    TArray<USkelControlBase*> controls, controlCopies;
    GetSkelControls(controls);
    CopySkelControls(controls, tree, controlCopies, controlMap);

    TArray<UMorphNodeBase*> morphNodes, morphCopies;
    GetMorphNodes(morphNodes);
    CopyMorphNodes(morphNodes, tree, morphCopies, morphMap);

    Redirect(tree->Children(0).Anim, nodeMap);
    for (INT i = 0; i < tree->SkelControlLists.Num(); i++)
        Redirect(tree->SkelControlLists(i).ControlHead, controlMap);
    for (INT i = 0; i < tree->RootMorphNodes.Num(); i++)
        Redirect(tree->RootMorphNodes(i), morphMap);
    return tree;
}

// 822629d8
void UAnimTree::execFindSkelControl(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(controlName);
    P_FINISH;
    *static_cast<UObject**>(Result) = FindSkelControl(controlName);
}

// 82262a80
void UAnimTree::execFindMorphNode(FFrame& Stack, RESULT_DECL)
{
    P_GET_NAME(nodeName);
    P_FINISH;
    *static_cast<UObject**>(Result) = FindMorphNode(nodeName);
}
