// the skeletal mesh actors of a matinee: animation and face animation as a track asks for it.
#include "EngineClasses.h"
#include "FxActor.h"
#include "FxActorInstance.h"
#include "UnAnim.h"
#include "UnMisc.h"

using namespace OC3Ent::Face;

static void RefreshPose(USkeletalMeshComponent* component, UBOOL bTickFaceFX = 0)
{
    component->UpdateSkelPose(0.f, bTickFaceFX);
    if (component->bAttached)
        component->UpdateTransform();
}

// 82473d88
void ASkeletalMeshActor::PreviewBeginAnimControl(const TArray<UAnimSet*>& animSets)
{
    SkeletalMeshComponent->AnimSets = animSets;
    SkeletalMeshComponent->InitAnimTree();
}

// 82473e30
void ASkeletalMeshActor::PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition)
{
    auto* const sequence = static_cast<UAnimNodeSequence*>(SkeletalMeshComponent->Animations);
    if (sequence->AnimSeqName != inAnimSeqName)
        sequence->SetAnim(inAnimSeqName);
    sequence->SetPosition(inPosition, 0);
    RefreshPose(SkeletalMeshComponent);
}

// 82473f08
void ASkeletalMeshActor::PreviewFinishAnimControl()
{
    static_cast<UAnimNodeSequence*>(SkeletalMeshComponent->Animations)->SetAnim(NAME_None);
    RefreshPose(SkeletalMeshComponent);
    SkeletalMeshComponent->AnimSets.Empty();
}

static FxName MakeFxName(const FString& text)
{
    TArray<char> ansi;
    for (const TCHAR* c = *text; *c; c++)
        ansi.AddItem(static_cast<char>(*c));
    ansi.AddItem(0);
    return FxName(&ansi(0));
}

// 82473fc8: forced, the face shows the animation at that place. inPosition does not count the part before its zero.
void ASkeletalMeshActor::PreviewUpdateFaceFX(UBOOL bForceAnim, const FString& groupName, const FString& seqName, FLOAT inPosition)
{
    if (bForceAnim) {
        auto* const instance = static_cast<FxActorInstance*>(SkeletalMeshComponent->FaceFXActorInstance);
        if (!instance)
            return;
        const FxName fxGroup = MakeFxName(groupName), fxAnim = MakeFxName(seqName);
        const u32 groupIndex = instance->Actor->FindAnimGroup(fxGroup);
        if (groupIndex == 0xffffffff)
            return;
        const FxArray<FxAnim>& anims = instance->Actor->GetAnimGroup(groupIndex).Anims;
        u32 i = 0;
        while (i < anims.Length() && !(anims[i].GetName() == fxAnim))
            i++;
        if (i == anims.Length())
            return;
        instance->EvaluateAnim(fxAnim, fxGroup, anims[i].StartTime + inPosition);
    }
    RefreshPose(SkeletalMeshComponent, !bForceAnim);
}

// 82474458
void ASkeletalMeshActor::PreviewActorPlayFaceFX(const FString& groupName, const FString& seqName)
{
    SkeletalMeshComponent->PlayFaceFXAnim(nullptr, seqName, groupName);
}

// 82474468
void ASkeletalMeshActor::PreviewActorStopFaceFX() { SkeletalMeshComponent->StopFaceFXAnim(); }
// 82474470
UAudioComponent* ASkeletalMeshActor::PreviewGetFaceFXAudioComponent() { return FacialAudioComp; }
// 82474478
UFaceFXAsset* ASkeletalMeshActor::PreviewGetActorFXAsset()
{
    return SkeletalMeshComponent->SkeletalMesh ? SkeletalMeshComponent->SkeletalMesh->FaceFXAsset : nullptr;
}

// 82474498: the slots of the tree are where the tracks put their animations
void ASkeletalMeshActorMAT::MAT_BeginAnimControl(const TArray<UAnimSet*>& inAnimSets)
{
    SkeletalMeshComponent->AnimSets = inAnimSets;
    SlotNodes.Empty();
    if (!SkeletalMeshComponent->Animations)
        return;
    TArray<UAnimNode*> nodes;
    SkeletalMeshComponent->Animations->GetNodesByClass(nodes, UAnimNodeSlot::StaticClass());
    for (INT i = 0; i < nodes.Num(); i++)
        if (auto* const slot = Cast<UAnimNodeSlot>(nodes(i)))
            SlotNodes.AddItem(slot);
}

// 82474608
void ASkeletalMeshActorMAT::MAT_SetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition, UBOOL bFireNotifies)
{
    for (INT i = 0; i < SlotNodes.Num(); i++)
        if (SlotNodes(i) && SlotNodes(i)->NodeName == slotName)
            SlotNodes(i)->MAT_SetAnimPosition(channelIndex, inAnimSeqName, inPosition, bFireNotifies);
}

// 824746b8
void ASkeletalMeshActorMAT::MAT_SetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos)
{
    for (INT i = 0; i < slotInfos.Num(); i++)
        for (INT j = 0; j < SlotNodes.Num(); j++)
            if (SlotNodes(j) && SlotNodes(j)->NodeName == slotInfos(i).SlotName)
                SlotNodes(j)->MAT_SetAnimWeights(slotInfos(i));
}

// 82474770
void ASkeletalMeshActorMAT::MAT_FinishAnimControl()
{
    SkeletalMeshComponent->AnimSets.Empty();
    SlotNodes.Empty();
}

// 824747f0: the first channel of a slot is the input of the tree itself
void ASkeletalMeshActorMAT::GetAnimControlSlotDesc(TArray<FAnimSlotDesc>& slotDescs)
{
    if (!SkeletalMeshComponent->Animations) {
        appMsgf(0, TEXT("SkeletalMeshActorMAT has no AnimTree Instance."));
        return;
    }
    for (INT i = 0; i < SlotNodes.Num(); i++) {
        const INT numChannels = SlotNodes(i)->Children.Num() - 1;
        if (SlotNodes(i)->NodeName == NAME_None || numChannels <= 0)
            continue;
        FAnimSlotDesc& desc = slotDescs(slotDescs.AddZeroed());
        desc.SlotName = SlotNodes(i)->NodeName;
        desc.NumChannels = numChannels;
    }
}

// 824748d8
void ASkeletalMeshActorMAT::PreviewBeginAnimControl(const TArray<UAnimSet*>& animSets)
{
    USkeletalMeshComponent* const component = SkeletalMeshComponent;
    if (!component->Animations && component->AnimTreeTemplate)
        component->Animations = component->AnimTreeTemplate->CopyAnimTree(component);
    MAT_BeginAnimControl(animSets);
    SkeletalMeshComponent->InitAnimTree();
}

// 82474960
void ASkeletalMeshActorMAT::PreviewSetAnimPosition(FName slotName, INT channelIndex, FName inAnimSeqName, FLOAT inPosition)
{
    MAT_SetAnimPosition(slotName, channelIndex, inAnimSeqName, inPosition, 0);
    RefreshPose(SkeletalMeshComponent);
}

// 824749d8
void ASkeletalMeshActorMAT::PreviewSetAnimWeights(const TArray<FAnimSlotInfo>& slotInfos) { MAT_SetAnimWeights(slotInfos); }

// 824749e8
void ASkeletalMeshActorMAT::PreviewFinishAnimControl()
{
    MAT_FinishAnimControl();
    SkeletalMeshComponent->Animations = nullptr;
    RefreshPose(SkeletalMeshComponent);
}
